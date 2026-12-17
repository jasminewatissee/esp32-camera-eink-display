#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <initializer_list>
#include "Config.h"

class Display {
 public:
  void begin(); // Sets up GPIO/SPI only; does not clear or refresh the panel.
  bool show(const uint8_t* packed, size_t size);
  void prepareSleep(); // No panel commands; show() already sleeps/powers off.
 private:
  void write(bool data, uint8_t value);
  void reg(uint8_t address, std::initializer_list<uint8_t> values);
  bool waitIdle();
  bool wake();
  void powerOff(bool sleep);
};
