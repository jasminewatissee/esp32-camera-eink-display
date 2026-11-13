#include <Arduino.h>
#include <esp_heap_caps.h>
#include "img_converters.h"
#include "Camera.h"
#include "Config.h"
#include "Display.h"
#include "Image.h"
#include "Shutter.h"

Camera camera;
Display display;
Shutter shutter;
uint8_t* packed = nullptr;
uint8_t* bgr = nullptr;
bool ready = false;

void takePhoto();

void setup() {
  Serial.begin(115200);
  delay(1500); // Bounded USB enumeration time; works without a serial monitor.
  Serial.println("\nPhotoCamera starting");
  // GPIO21 is also the user LED: do not toggle it as an LED on Sense.
  pinMode(config::sdCs, OUTPUT);
  digitalWrite(config::sdCs, HIGH);
  if (config::mode != 1) shutter.begin();
  display.begin();
  if (config::mode != 1 && !camera.begin()) {
    Serial.println("ERROR: camera unavailable; reset after fixing the cause.");
    return;
  }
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
      return;
    }
  }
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
