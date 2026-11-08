#include "Image.h"
#include <string.h>
#include <utility>
#include <Arduino.h>

namespace {
void put(uint8_t* image, size_t index, uint8_t level) {
  const unsigned shift = 6 - 2 * (index % 4);
  image[index / 4] = uint8_t((image[index / 4] & ~(3u << shift)) |
                            (level << shift));
}
}

bool image::dither(const uint8_t* bgr, uint16_t width, uint16_t height,
                   uint8_t* packed, size_t capacity) {
  if (!bgr || !packed || width != 800 || height != 600 ||
      capacity < config::imageBytes) return false;
  // Errors are stored in sixteenths of a luminance step, with guard columns.
  static int32_t errors[2][config::width + 2];
  memset(errors, 0, sizeof(errors));
  memset(packed, 0, config::imageBytes);
  int32_t* current = errors[0];
  int32_t* next = errors[1];
  const int top = (height - config::height) / 2;
  for (int y = 0; y < config::height; ++y) {
    for (int x = 0; x < config::width; ++x) {
      const uint8_t* p = bgr + (size_t(y + top) * width + x) * 3;
      int value = (29 * p[0] + 150 * p[1] + 77 * p[2] + 128) / 256;
      value = constrain(value + current[x + 1] / 16, 0, 255);
      const uint8_t level = (value + 42) / 85;
      put(packed, size_t(y) * config::width + x, level);
      const int error = value - level * 85;
      current[x + 2] += error * 7;
      next[x] += error * 3;
      next[x + 1] += error * 5;
      next[x + 2] += error;
    }
    std::swap(current, next);
    memset(next, 0, sizeof(errors[0]));
    delay(1);
  }
  return true;
}

void image::pattern(uint8_t* packed) {
  memset(packed, 0, config::imageBytes);
  for (int y = 0; y < config::height; ++y) {
    for (int x = 0; x < config::width; ++x) {
      uint8_t level = x / 200;
      // Four bars across top; dithered ramp across lower half.
      if (y >= 240) {
        const int value = x * 255 / (config::width - 1);
        const int base = value / 85;
        const int threshold[2][2] = {{0, 2}, {3, 1}};
        level = base + (base < 3 && (value % 85) * 4 >
                                     threshold[y % 2][x % 2] * 85);
      }
      // White square marks top-left; black square marks bottom-right.
      if (x < 30 && y < 30) level = 3;
      if (x >= 770 && y >= 450) level = 0;
      put(packed, size_t(y) * config::width + x, level);
    }
  }
}
