#pragma once
#include <stddef.h>
#include <stdint.h>

namespace config {
// GPIO numbers, not Arduino D-label numbers. See README for wiring.
constexpr int shutter = 1;
constexpr int readyLed = 44; // XIAO D7
constexpr uint32_t readyWindowMs = 120000;
constexpr int epdCs = 2;
constexpr int epdDc = 4;
constexpr int epdReset = 5;
constexpr int epdBusy = 6;
constexpr int epdPower = 43;
constexpr int spiClock = 7;
constexpr int spiMosi = 9;
constexpr int sdCs = 21;
constexpr uint16_t width = 800;
constexpr uint16_t height = 480;
constexpr size_t imageBytes = size_t(width) * height / 4;
constexpr uint32_t busyTimeoutMs = 15000;
constexpr uint32_t focusTimeoutMs = 8000;
constexpr uint32_t debounceMs = 30;
constexpr bool autofocus = true;
constexpr bool mirror = false;
constexpr bool flip = false;
// 0 = photo camera; 1 = display pattern (no camera); 2 = camera only.
constexpr int mode = 0;
static_assert(mode >= 0 && mode <= 2, "Unknown diagnostic mode");
}
