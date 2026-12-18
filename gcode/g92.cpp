// G92: Set current position without motion. Example: G92 X10 Y0 E0
// Only axes specified in command are modified. No params: does nothing.
// If any value is invalid (missing value or abs > 99999), none are applied and Error is returned.
// Waits while motion blocks are in queue or executing (Busy).
#include "gcode_handlers.h"
#include "machine_state.h"
#include "motion_modes.h"
#include "motion_queue.h"
#include "endstop_guard.h"   // step 6.2
#include "soft_limits.h"    // step 10.6
#include "homing.h"         // step 10.6
#include "host_reply.h"     // step 10.6
#include "kinematics.h"      // step 15.7 part A

namespace mc {

GcodeStatus mc_gcode_g92(const GcodeCommand& cmd, bool first_call) {
    (void)first_call;
    static const char kLetters[4] = { 'X', 'Y', 'Z', 'E' };
    bool  has[4];
    float val[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

    for (uint8_t i = 0U; i < 4U; ++i) {
        has[i] = mc_gcode_has(cmd, kLetters[i]);
        if (!has[i]) { continue; }
        if (!mc_gcode_has_value(cmd, kLetters[i])) {
            mc_mode_note_refused();
            return GcodeStatus::Error;
        }
        val[i] = mc_gcode_value(cmd, kLetters[i], 0.0f);
        if (!((val[i] >= -kModeMaxPositionMm) && (val[i] <= kModeMaxPositionMm))) {   // Rejects NaN as well
            mc_mode_note_refused();
            return GcodeStatus::Error;
        }
    }

    if (mc_mq_busy()) { return GcodeStatus::Busy; }

    // step 10.6 & 15.7 A: G92 on homed axis / workspace limits
    if (mc_softlimit_enabled_get()) {
        const Mechanism m = mc_kin_active();
        if (mc_kin_is_linear(m)) {
            const uint8_t homed_mask = mc_homing_homed_mask();
            for (uint8_t i = 0U; i < 3U; ++i) {
                if (has[i] && ((homed_mask & (1U << i)) != 0U)) {
                    if (!mc_softlimit_allows(i, val[i])) {
                        mc_softlimit_note_homed_refused(3U);  // 3 = G92
                        mc_softlimit_note_refused();
                        mc_mode_note_refused();
                        mc_reply_error("G92 position out of bounds for homed axis");
                        return GcodeStatus::DoneReplied;
                    }
                }
            }
        } else {
            float target_pos[3];
            for (uint8_t i = 0U; i < 3U; ++i) {
                target_pos[i] = has[i] ? val[i] : mc_position_get(i);
            }
            if (!mc_softlimit_allows_point(target_pos)) {
                mc_softlimit_note_homed_refused(3U);  // 3 = G92
                mc_softlimit_note_refused();
                mc_mode_note_refused();
                mc_reply_error("G92 position out of bounds for homed axis");
                return GcodeStatus::DoneReplied;
            }
        }
    }

    bool any = false;
    for (uint8_t i = 0U; i < 4U; ++i) {
        if (has[i]) {
            mc_position_set(i, val[i]);
            any = true;
        }
    }
    if (any) {
        mc_mode_note_applied();
        mc_eguard_snapshot();   // step 6.2: queue is empty (Busy returned earlier otherwise)
    }
    return GcodeStatus::Done;
}

}  // namespace mc
