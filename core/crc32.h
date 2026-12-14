#pragma once
// Standard CRC32 calculation (polynomial 0xEDB88320, initial value 0xFFFFFFFF, inverted output) (step 7.2).
// No ST headers are included here.
#include <stdint.h>

namespace mc {

// CRC32 over len bytes of data. Correct example: data "123456789" yields result 0xCBF43926.
uint32_t mc_crc32(const uint8_t* data, uint16_t len);

}  // namespace mc
