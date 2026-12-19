#include "gcode_handlers.h"

namespace mc {
namespace {

// Command table. To add a new command: create a file in gcode and add one line to this table.
const GcodeEntry kTable[] = {
    // Letter, number, subcode (-1 = no subcode), handler function
    { 'G', 0U,   -1, mc_gcode_g0 },
    { 'G', 1U,   -1, mc_gcode_g1 },
    { 'G', 2U,   -1, mc_gcode_g2 },
    { 'G', 3U,   -1, mc_gcode_g3 },
    { 'G', 4U,   -1, mc_gcode_g4 },
    { 'G', 17U,  -1, mc_gcode_g17 },
    { 'G', 28U,  -1, mc_gcode_g28 },
    { 'G', 30U,  -1, mc_gcode_g30 },
    { 'G', 90U,  -1, mc_gcode_g90 },
    { 'G', 91U,  -1, mc_gcode_g91 },
    { 'G', 92U,  -1, mc_gcode_g92 },
    { 'M', 17U,  -1, mc_gcode_m17 },
    { 'M', 18U,  -1, mc_gcode_m18 },
    { 'M', 82U,  -1, mc_gcode_m82 },
    { 'M', 83U,  -1, mc_gcode_m83 },
    { 'M', 84U,  -1, mc_gcode_m84 },
    { 'M', 92U,  -1, mc_gcode_m92 },
    { 'M', 201U, -1, mc_gcode_m201 },
    { 'M', 203U, -1, mc_gcode_m203 },
    { 'M', 204U, -1, mc_gcode_m204 },
    { 'M', 205U, -1, mc_gcode_m205 },
    { 'M', 211U, -1, mc_gcode_m211 },
    { 'M', 280U, -1, mc_gcode_m280 },
    { 'M', 401U, -1, mc_gcode_m401 },
    { 'M', 402U, -1, mc_gcode_m402 },
    { 'M', 851U, -1, mc_gcode_m851 },
    { 'M', 302U, -1, mc_gcode_m302 },
    { 'M', 104U, -1, mc_gcode_m104 },
    { 'M', 105U, -1, mc_gcode_m105 },
    { 'M', 106U, -1, mc_gcode_m106 },
    { 'M', 107U, -1, mc_gcode_m107 },
    { 'M', 108U, -1, mc_gcode_m108 },
    { 'M', 109U, -1, mc_gcode_m109 },
    { 'M', 110U, -1, mc_gcode_m110 },
    { 'M', 114U, -1, mc_gcode_m114 },
    { 'M', 115U, -1, mc_gcode_m115 },
    { 'M', 117U, -1, mc_gcode_m117 },
    { 'M', 119U, -1, mc_gcode_m119 },
    { 'M', 140U, -1, mc_gcode_m140 },
    { 'M', 155U, -1, mc_gcode_m155 },
    { 'M', 190U, -1, mc_gcode_m190 },
    { 'M', 220U, -1, mc_gcode_m220 },
    { 'M', 221U, -1, mc_gcode_m221 },
    { 'M', 300U, -1, mc_gcode_m300 },
    { 'M', 301U, -1, mc_gcode_m301 },
    { 'M', 303U, -1, mc_gcode_m303 },
    { 'M', 400U, -1, mc_gcode_m400 },
    { 'M', 500U, -1, mc_gcode_m500 },
    { 'M', 501U, -1, mc_gcode_m501 },
    { 'M', 502U, -1, mc_gcode_m502 },
    { 'M', 503U, -1, mc_gcode_m503 },
    { 'M', 600U, -1, mc_gcode_m600 },
    { 'M', 701U, -1, mc_gcode_m701 },
    { 'M', 702U, -1, mc_gcode_m702 },
    { 'M', 412U, -1, mc_gcode_m412 },
    { 'M', 20U,  -1, mc_gcode_m20 },
    { 'M', 21U,  -1, mc_gcode_m21 },
    { 'M', 22U,  -1, mc_gcode_m22 },
    { 'M', 23U,  -1, mc_gcode_m23 },
    { 'M', 24U,  -1, mc_gcode_m24 },
    { 'M', 25U,  -1, mc_gcode_m25 },
    { 'M', 26U,  -1, mc_gcode_m26 },
    { 'M', 27U,  -1, mc_gcode_m27 },
    { 'M', 31U,  -1, mc_gcode_m31 },
    { 'M', 73U,  -1, mc_gcode_m73 },
    { 'M', 524U, -1, mc_gcode_m524 },
    { 'M', 112U, -1, mc_gcode_m112 },
    { 'M', 410U, -1, mc_gcode_m410 },
    { 'M', 999U, -1, mc_gcode_m999 },
    { 'G', 10U,  -1, mc_gcode_g10 },
    { 'G', 11U,  -1, mc_gcode_g11 },
    { 'G', 20U,  -1, mc_gcode_g20 },
    { 'G', 21U,  -1, mc_gcode_g21 },
    { 'M', 80U,  -1, mc_gcode_m80 },
    { 'M', 81U,  -1, mc_gcode_m81 },
    { 'M', 200U, -1, mc_gcode_m200 },
    { 'M', 207U, -1, mc_gcode_m207 },
    { 'M', 208U, -1, mc_gcode_m208 },
    { 'G', 29U,  -1, mc_gcode_g29 },
    { 'M', 900U, -1, mc_gcode_m900 },
    { 'M', 420U, -1, mc_gcode_m420 },
    { 'M', 593U, -1, mc_gcode_m593 },
    { 'M', 595U, -1, mc_gcode_m595 },
    { 'M', 596U, -1, mc_gcode_m596 },
    { 'M', 290U, -1, mc_gcode_m290 },
    { 'M', 9999U, -1, mc_gcode_m9999 }   // Test command for step 3.5 (temporary)
};

constexpr uint16_t kTableCount = static_cast<uint16_t>(sizeof(kTable) / sizeof(kTable[0]));


}  // namespace

const GcodeEntry* mc_gcode_find(char letter, uint16_t number, int8_t sub) {
    for (uint16_t i = 0U; i < kTableCount; ++i) {
        const GcodeEntry& e = kTable[i];
        if ((e.letter == letter) && (e.number == number) && (e.sub == sub)) {
            return &e;
        }
    }
    return nullptr;
}

}  // namespace mc
