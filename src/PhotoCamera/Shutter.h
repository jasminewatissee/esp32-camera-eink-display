#pragma once
#include <Arduino.h>
#include "Config.h"

class Shutter {
 public:
  void begin() { pinMode(config::shutter, INPUT_PULLUP); reset(); }
  // Require a stable release after startup or a blocking capture operation.
  void reset() {
    raw_ = digitalRead(config::shutter);
    stable_ = LOW;
    armed_ = false;
    changed_ = millis();
  }
  bool armed() const { return armed_; }
  bool pressed() {
    const int raw = digitalRead(config::shutter);
    if (raw != raw_) { raw_ = raw; changed_ = millis(); }
    if (millis() - changed_ < config::debounceMs) return false;
    if (raw_ == HIGH) { stable_ = HIGH; armed_ = true; return false; }
    if (stable_ == HIGH && armed_) {
      stable_ = LOW;
      armed_ = false;
      return true;
    }
    return false;
  }
 private:
  int raw_ = HIGH;
  int stable_ = LOW;
  bool armed_ = false;
  uint32_t changed_ = 0;
};
