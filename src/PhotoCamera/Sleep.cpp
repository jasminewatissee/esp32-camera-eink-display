#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include "Config.h"
#include "Sleep.h"

namespace {
RTC_DATA_ATTR bool waitingForRelease = false;
constexpr int heldLow[] = {config::readyLed, config::epdPower, config::epdCs, config::epdDc,
                          config::epdReset, config::spiClock, config::spiMosi, 10};
constexpr gpio_num_t shutterPin = gpio_num_t(config::shutter);
constexpr uint64_t shutterMask = 1ULL << config::shutter;
static_assert(config::shutter >= 0 && config::shutter <= 21,
              "Deep-sleep shutter must use an ESP32-S3 RTC GPIO");

void restoreOutput(int pin, int level) {
  // Configure the output latch before releasing retention to avoid a PWR pulse.
  pinMode(pin, OUTPUT);
  digitalWrite(pin, level);
  gpio_hold_dis(gpio_num_t(pin));
}

bool released() {
  // Treat any LOW during the debounce interval as still held. No unbounded
  // awake wait: a held/bouncing button gets HIGH-level deep-sleep wake instead.
  const uint32_t started = millis();
  do {
    if (digitalRead(config::shutter) == LOW) return false;
    delay(1);
  } while (millis() - started < config::debounceMs);
  return true;
}
}

bool sleepControl::begin() {
  const bool shutterWake = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1 &&
      (esp_sleep_get_ext1_wakeup_status() & shutterMask) != 0;
  const bool pressWake = shutterWake && !waitingForRelease;
  if (!shutterWake) waitingForRelease = false; // RESET is never a photo request.
  for (int pin : heldLow) restoreOutput(pin, LOW);
  restoreOutput(config::sdCs, HIGH);
  gpio_deep_sleep_hold_dis();
  rtc_gpio_hold_dis(shutterPin);
  rtc_gpio_deinit(shutterPin);
  pinMode(config::shutter, INPUT_PULLUP);
  return pressWake;
}

void sleepControl::enter() {
  waitingForRelease = !released();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  rtc_gpio_init(shutterPin);
  rtc_gpio_set_direction(shutterPin, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en(shutterPin);
  rtc_gpio_pulldown_dis(shutterPin);
  const esp_err_t result = esp_sleep_enable_ext1_wakeup_io(
      shutterMask, waitingForRelease ? ESP_EXT1_WAKEUP_ANY_HIGH : ESP_EXT1_WAKEUP_ANY_LOW);
  if (result != ESP_OK) {
    // Do not enter an unwakeable sleep. Retry setup after a bounded delay.
    Serial.printf("ERROR: shutter wake setup failed: 0x%x\n", result);
    delay(1000);
    ESP.restart();
  }
  for (int pin : heldLow) gpio_hold_en(gpio_num_t(pin));
  gpio_hold_en(gpio_num_t(config::sdCs));
  gpio_deep_sleep_hold_en();
  Serial.println(waitingForRelease ? "Sleeping until shutter release." :
                                     "Sleeping until shutter press.");
  // Do not wait for USB to enumerate or drain serial output before sleeping.
  esp_deep_sleep_start();
}
