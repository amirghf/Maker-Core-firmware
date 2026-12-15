#pragma once
// UI MESSAGE screen for Error, Warning, and Info (step 10.1).
// No ST headers included here.
#include <stdint.h>
#include "../config/mc_config.h"

#ifdef __cplusplus
extern "C" {
#endif

extern volatile uint32_t mc_dbg_464_msg_force;         // Write-only: 0 = no effect. 1 = Error andneither, 2 = Warning andneither, 3 = Info andneither. UI value  0 ‌.
extern volatile uint32_t mc_dbg_465_msg_sample;        // Write-only:  andneither text 0 to 3 (default 0).
extern volatile uint32_t mc_dbg_466_msg_shown;         // Read-only: 1 = MESSAGE screen now display  ‌and, 0 = neither.
extern volatile uint32_t mc_dbg_467_msg_type;          // Read-only: and message : 0 = , 1 = Error, 2 = Warning, 3 = Info.
extern volatile uint32_t mc_dbg_468_msg_show_cnt;      // Read-only: Count of times message was displayed.
extern volatile uint32_t mc_dbg_469_msg_close_cnt;     // Read-only: Count of times message was closed via OK or encoder.
extern volatile uint32_t mc_dbg_470_msg_close_src;     // Read-only: source  : 0 = and, 1 = button andin, 2 =  button OK.
extern volatile uint32_t mc_dbg_471_msg_refused;       // Read-only: Count of times message display request was rejected.
extern volatile uint32_t mc_dbg_472_msg_refuse_reason; // Read-only: last refuse reason: 0 = and, 1 = screen  0 and or UI  and, 2 = and/andneither invalid.
extern volatile uint32_t mc_dbg_494_msg_queue_depth;   // Read-only: Count of messages in  and from (step 10.13)
extern volatile uint32_t mc_dbg_495_msg_queue_drop_cnt; // Read-only: Count of dropped messages due to full queue (step 10.13)
extern volatile uint32_t mc_dbg_564_msg_enable_mask; // Write-only: 0 error, 1 , 2 info
extern volatile uint32_t mc_dbg_565_msg_blocked_cnt; // Read-only: Count of blocked messages

#ifdef __cplusplus
}

namespace mc {

enum class MsgType : uint8_t { None = 0, Error = 1, Warning = 2, Info = 3 };
bool mc_ui_msg_enabled(MsgType type);
enum class MsgUiResult : uint8_t { Stay = 0, Closed = 1 };

// message   display ‌. text‌   with    ‌ (and  andor).
void mc_ui_msg_show(MsgType type, const char* text, const char* detail);
// step‌   from and and ‌ and entry‌    and ‌.
void mc_ui_msg_open();
//  and mc_ui_poll and screen 12    with call made ‌and.
MsgUiResult mc_ui_msg_poll();
// message  and  error and ‌.
void mc_ui_msg_abort();
// and message  (None  message is not).
MsgType mc_ui_msg_type();
// value and  (from mc_ui_init call made and).
void mc_ui_msg_init();
//   debug .  and mc_ui_poll call made ‌and.
void mc_ui_msg_test_poll();
// or message  from  on HOME screen 
bool mc_ui_msg_pending();

}  // namespace mc
#endif
