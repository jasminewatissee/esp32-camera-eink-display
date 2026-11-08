#pragma once
#include "Config.h"
namespace image {
// BGR888 matches the ESP32 camera fmt2rgb888 converter.
bool dither(const uint8_t* bgr, uint16_t width, uint16_t height,
            uint8_t* packed, size_t capacity);
void pattern(uint8_t* packed);
}
