#include <Arduino.h>
#include <atomic>
#include <esp_sleep.h>
#include <esp_heap_caps.h>
#include "img_converters.h"
#include "Camera.h"
#include "Config.h"
#include "Display.h"
#include "Image.h"
#include "Shutter.h"
#include "Sleep.h"

Camera camera;
Display display;
Shutter shutter;
uint8_t* packed = nullptr;
uint8_t* bgr = nullptr;
bool ready = false;

void takePhoto();

enum class PressState { waitingForRelease, armed, queued };
std::atomic<PressState> pressState{PressState::waitingForRelease};

// Only this task samples the shutter during a photo session. Camera/AF setup
// can block for seconds, so preserve one debounced press until setup finishes.
void sampleShutter(void*) {
  for (;;) {
    if (shutter.pressed()) {
      pressState.store(PressState::queued);
      vTaskSuspend(nullptr); // Owner deletes the sampler before capture or sleep.
    } else if (shutter.armed()) {
      pressState.store(PressState::armed);
    }
    vTaskDelay(1);
  }
}

bool allocateImages() {
  if (config::mode != 2) {
    packed = static_cast<uint8_t*>(heap_caps_malloc(
        config::imageBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (config::mode == 0) {
      bgr = static_cast<uint8_t*>(heap_caps_malloc(
          800u * 600u * 3u, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    }
    if (!packed || (config::mode == 0 && !bgr)) {
      free(packed); free(bgr); packed = nullptr; bgr = nullptr;
      Serial.println("ERROR: image buffer allocation failed; check PSRAM.");
      return false;
    }
  }
  return true;
}

void runPhotoSession() {
  TaskHandle_t sampler = nullptr;
  shutter.begin();
  if (xTaskCreatePinnedToCore(sampleShutter, "shutter", 3072, nullptr,
                              uxTaskPriorityGet(nullptr) + 1, &sampler,
                              xPortGetCoreID()) != pdPASS) {
    Serial.println("ERROR: shutter sampler unavailable.");
    return;
  }

  bool capture = false;
  if (camera.begin() && allocateImages()) {
    const uint32_t started = millis();
    bool lit = false;
    while (millis() - started < config::readyWindowMs) {
      const auto state = pressState.load();
      if (state == PressState::queued) {
        capture = true;
        break;
      }
      if (!lit && state == PressState::armed) {
        digitalWrite(config::readyLed, HIGH);
        lit = true;
      }
      delay(1);
    }
  }
  digitalWrite(config::readyLed, LOW);
  vTaskDelete(sampler);
  if (capture) takePhoto();
}

void setup() {
  const bool pressWake = sleepControl::begin();
  Serial.begin(115200);
  if (config::mode != 0) delay(1500); // Allow a diagnostic monitor to attach.
  Serial.println("\nPhotoCamera starting");
  pinMode(config::sdCs, OUTPUT);
  digitalWrite(config::sdCs, HIGH);
  display.begin();
  if (config::mode == 0) {
    if (pressWake) {
      runPhotoSession();
    } else if (esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_EXT1) {
      // Put the sensor into a known standby state on power-on or RESET.
      camera.begin();
    }
    camera.end();
    display.prepareSleep();
    free(packed);
    free(bgr);
    sleepControl::enter();
    return;
  }
  if (config::mode == 2) {
    shutter.begin();
    if (!camera.begin()) return;
  }
  if (!allocateImages()) return;
  if (config::mode == 1) {
    Serial.println("Ready (mode 1). Displaying test pattern; reset to repeat.");
    takePhoto();
    return;
  }
  ready = true;
  shutter.reset();
  Serial.printf("Ready (mode %d). Release then press shutter.\n", config::mode);
}

void takePhoto() {
  const uint32_t started = millis();
  if (config::mode == 1) {
    image::pattern(packed);
  } else {
    Serial.println("Focusing and capturing...");
    camera_fb_t* frame = camera.capture();
    if (!frame) { Serial.println("ERROR: capture failed; display unchanged."); return; }
    Serial.printf("JPEG: %ux%u, %u bytes\n", unsigned(frame->width),
                  unsigned(frame->height), unsigned(frame->len));
    if (config::mode == 2) {
      esp_camera_fb_return(frame);
      Serial.printf("Camera OK; free PSRAM: %u\n", ESP.getFreePsram());
      return;
    }
    const bool decoded = fmt2rgb888(frame->buf, frame->len, frame->format, bgr);
    esp_camera_fb_return(frame);
    if (!decoded || !image::dither(bgr, 800, 600, packed, config::imageBytes)) {
      Serial.println("ERROR: conversion failed; display unchanged.");
      return;
    }
  }
  Serial.println("Refreshing display...");
  if (display.show(packed, config::imageBytes)) {
    Serial.printf("Done in %lu ms. Display asleep. Free PSRAM: %u\n",
                  static_cast<unsigned long>(millis() - started), ESP.getFreePsram());
  } else {
    Serial.println("ERROR: refresh failed; panel may show an incomplete image.");
  }
}

void loop() {
  if (ready && shutter.pressed()) {
    takePhoto();
    shutter.reset(); // Drop all presses during the operation; require release.
  }
  delay(5);
}
