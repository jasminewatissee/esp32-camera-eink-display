// Controller settings and grayscale mapping adapted from Waveshare EPD_3in97.
// Attribution and upstream license: THIRD_PARTY_NOTICES.md.
#include "Display.h"

void Display::begin() {
  // Arduino ESP32 requires output mode before digitalWrite().
  pinMode(config::epdPower, OUTPUT);
  digitalWrite(config::epdPower, LOW);
  pinMode(config::epdCs, OUTPUT);
  digitalWrite(config::epdCs, HIGH);
  pinMode(config::epdDc, OUTPUT);
  pinMode(config::epdReset, OUTPUT);
  digitalWrite(config::epdReset, LOW);
  pinMode(config::epdBusy, INPUT);
  SPI.begin(config::spiClock, -1, config::spiMosi, config::epdCs);
}

void Display::write(bool data, uint8_t value) {
  digitalWrite(config::epdDc, data ? HIGH : LOW);
  digitalWrite(config::epdCs, LOW);
  SPI.transfer(value);
  digitalWrite(config::epdCs, HIGH);
}

void Display::reg(uint8_t address, std::initializer_list<uint8_t> values) {
  write(false, address);
  for (uint8_t value : values) write(true, value);
}

bool Display::waitIdle() {
  delay(100); // Allow BUSY to assert after a command.
  const uint32_t started = millis();
  while (digitalRead(config::epdBusy) == HIGH) {
    if (millis() - started >= config::busyTimeoutMs) {
      Serial.println("ERROR: display BUSY timeout; check wiring and power.");
      return false;
    }
    delay(10);
  }
  return true;
}

bool Display::wake() {
  digitalWrite(config::epdPower, HIGH);
  delay(100);
  digitalWrite(config::epdReset, HIGH);
  delay(20);
  digitalWrite(config::epdReset, LOW);
  delay(2);
  digitalWrite(config::epdReset, HIGH);
  delay(20);
  if (!waitIdle()) return false;
  reg(0x12, {}); // Software reset.
  if (!waitIdle()) return false;
  reg(0x0C, {0xAE, 0xC7, 0xC3, 0xC0, 0x80});
  reg(0x01, {uint8_t((config::height - 1) & 255),
             uint8_t((config::height - 1) >> 8), 0x02});
  reg(0x11, {0x01});
  reg(0x44, {0, 0, uint8_t((config::width - 1) & 255),
                    uint8_t((config::width - 1) >> 8)});
  reg(0x45, {uint8_t((config::height - 1) & 255),
             uint8_t((config::height - 1) >> 8), 0, 0});
  reg(0x4E, {0, 0});
  reg(0x4F, {0, 0});
  if (!waitIdle()) return false;
  reg(0x3C, {0x01});
  reg(0x18, {0x80});
  reg(0x1A, {0x5A}); // Four grayscale waveform, not the B/W fast waveform.
  return true;
}

void Display::powerOff(bool sleep) {
  if (sleep) {
    reg(0x10, {0x01});
    delay(100);
  }
  // Keep signal lines low when the HAT supply is disabled.
  digitalWrite(config::epdReset, LOW);
  digitalWrite(config::epdDc, LOW);
  digitalWrite(config::epdCs, LOW);
  digitalWrite(config::epdPower, LOW);
}

void Display::prepareSleep() {
  powerOff(false); // Also safe when no refresh was attempted or wake() failed.
  SPI.end();
  pinMode(config::spiClock, OUTPUT);
  pinMode(config::spiMosi, OUTPUT);
  digitalWrite(config::spiClock, LOW);
  digitalWrite(config::spiMosi, LOW);
}

bool Display::show(const uint8_t* packed, size_t size) {
  if (!packed || size != config::imageBytes) return false;
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
  bool ok = wake();
  if (ok) {
    // Input levels: 0 black, 1 dark gray, 2 light gray, 3 white.
    // Waveshare's two RAM planes use a different bit mapping.
    const uint8_t planeBits[2][4] = {{1, 0, 1, 0}, {1, 1, 0, 0}};
    for (int plane = 0; plane < 2; ++plane) {
      write(false, plane == 0 ? 0x24 : 0x26);
      for (size_t offset = 0; offset < size; offset += 2) {
        uint8_t out = 0;
        for (int pixel = 0; pixel < 8; ++pixel) {
          const uint8_t level = (packed[offset + pixel / 4] >>
                                (6 - 2 * (pixel % 4))) & 3;
          out = uint8_t((out << 1) | planeBits[plane][level]);
        }
        write(true, out);
        if (offset % 2000 == 0) delay(1);
      }
      delay(1);
    }
    reg(0x22, {0xD7});
    reg(0x20, {});
    ok = waitIdle();
  }
  powerOff(ok);
  SPI.endTransaction();
  return ok;
}
