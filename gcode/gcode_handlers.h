#pragma once
// Command handler function types and command table. Each G-code command lives in a separate file in gcode folder.
// No ST headers included here.
#include <stdint.h>
#include "gcode_parser.h"

namespace mc {

// Execution result of a command
enum class GcodeStatus : uint8_t {
    Done        = 0,   // Command completed
    Busy        = 1,   // In progress; call again next cycle without fetching next command
    Error       = 2,   // Counted, logged, sends Error:... and ok to host (step 3.6)
    DoneReplied = 3    // Completed and replied ok directly; dispatcher skips sending extra ok
};

// Command handler function. first_call is true on initial invocation only; if Busy returned,
// called again with same cmd and first_call = false.
// Handler must not block (no loops); return Busy to wait.
using GcodeHandler = GcodeStatus (*)(const GcodeCommand& cmd, bool first_call);

struct GcodeEntry {
    char         letter;    // 'G', 'M', or 'T'
    uint16_t     number;    // e.g. 28
    int8_t       sub;       // Subcode (G38.2 -> 2), or -1 if no subcode
    GcodeHandler handler;
};

// Looks up command in table (gcode_table.cpp). nullptr = unknown command.
const GcodeEntry* mc_gcode_find(char letter, uint16_t number, int8_t sub);

GcodeStatus mc_gcode_g4(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m104(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m105(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m106(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m107(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m109(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m110(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m114(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m115(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m119(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m140(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m155(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m190(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m301(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m303(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m400(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g90(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g91(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g92(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g28(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m82(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m83(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m92(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m302(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g0(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g1(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m17(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m18(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m84(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m201(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m203(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m204(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m205(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m211(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m220(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m221(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m117(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m300(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m280(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m401(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m402(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g30(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m851(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m500(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m501(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m502(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m503(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m20(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m21(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m22(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m23(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m24(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m25(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m26(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m27(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m31(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m73(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m524(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m108(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m112(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m410(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m600(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m701(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m702(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m412(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m999(const GcodeCommand& cmd, bool first_call);

GcodeStatus mc_gcode_g2(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g3(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g10(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g11(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g17(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g20(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_g21(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m80(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m81(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m200(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m207(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m208(const GcodeCommand& cmd, bool first_call);

// Advanced features (stage 14)
GcodeStatus mc_gcode_g29(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m900(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m420(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m593(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m290(const GcodeCommand& cmd, bool first_call);

// Quiet mode and resonance (stage 16)
GcodeStatus mc_gcode_m595(const GcodeCommand& cmd, bool first_call);
GcodeStatus mc_gcode_m596(const GcodeCommand& cmd, bool first_call);

// Test command for this step: M9999 (file m9999.cpp)
GcodeStatus mc_gcode_m9999(const GcodeCommand& cmd, bool first_call);

}  // namespace mc
