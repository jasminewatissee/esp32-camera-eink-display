#include <Arduino.h>
#include <ESP32_OV5640_AF.h>
#include "Camera.h"
#include "Config.h"

namespace { OV5640 autofocus; }

bool Camera::discard(unsigned count) {
  while (count--) {
    camera_fb_t* frame = esp_camera_fb_get();
    if (!frame) return false;
    esp_camera_fb_return(frame);
  }
  return true;
}

bool Camera::begin() {
  if (!psramFound()) {
    Serial.println("ERROR: PSRAM missing. Select OPI PSRAM in Tools.");
    return false;
  }
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = 15; c.pin_d1 = 17; c.pin_d2 = 18; c.pin_d3 = 16;
  c.pin_d4 = 14; c.pin_d5 = 12; c.pin_d6 = 11; c.pin_d7 = 48;
  c.pin_xclk = 10; c.pin_pclk = 13; c.pin_vsync = 38; c.pin_href = 47;
  c.pin_sccb_sda = 40; c.pin_sccb_scl = 39;
  c.pin_pwdn = -1; c.pin_reset = -1;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  // Allocate large camera buffers before switching resolution for autofocus.
  c.frame_size = FRAMESIZE_UXGA;
  c.jpeg_quality = 12;
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  const esp_err_t result = esp_camera_init(&c);
  if (result != ESP_OK) {
    Serial.printf("ERROR: camera init 0x%x\n", result);
    return false;
  }
  initialized_ = true;
  sensor_t* sensor = esp_camera_sensor_get();
  if (!sensor) return false;
  Serial.printf("Camera sensor PID: 0x%04x\n", sensor->id.PID);
  sensor->set_hmirror(sensor, config::mirror);
  sensor->set_vflip(sensor, config::flip);
  if (config::autofocus && sensor->id.PID == OV5640_PID) {
    afReady_ = autofocus.start(sensor) && autofocus.focusInit() == 0;
    if (!afReady_) {
      Serial.println("ERROR: autofocus initialization failed.");
      return false;
    }
  }
  ready_ = sensor->set_framesize(sensor, FRAMESIZE_SVGA) == 0;
  return ready_;
}

void Camera::end() {
  if (initialized_) {
    sensor_t* sensor = esp_camera_sensor_get();
    // PWDN is not wired on Sense. Request OV5640 software power-down while
    // SCCB and XCLK are still running, before tearing down the driver.
    if (sensor && sensor->id.PID == OV5640_PID &&
        sensor->set_reg(sensor, 0x3008, 0x40, 0x40) != 0) {
      Serial.println("WARNING: camera standby failed; sleep current may be higher.");
    }
    if (esp_camera_deinit() != ESP_OK) {
      Serial.println("WARNING: camera deinit failed.");
    }
  }
  initialized_ = ready_ = afReady_ = false;
  pinMode(10, OUTPUT); // Camera XCLK, stopped after driver teardown.
  digitalWrite(10, LOW);
}

bool Camera::focus() {
  sensor_t* sensor = esp_camera_sensor_get();
  if (!config::autofocus || sensor->id.PID != OV5640_PID) return true;
  if (!afReady_) return false;
  if (sensor->set_framesize(sensor, FRAMESIZE_SXGA) != 0) return false;
  delay(300);
  bool ok = discard(3) && autofocus.autoFocusMode() == 0;
  const uint32_t started = millis();
  bool focused = false;
  while (ok && millis() - started < config::focusTimeoutMs) {
    if (autofocus.getFWStatus() == 0x10) { focused = true; break; }
    delay(100);
  }
  // Pause continuous autofocus to retain the lens position at SVGA.
  const bool paused = sensor->set_reg(sensor, 0x3022, 0xff, 0x06) == 0;
  const bool restored = sensor->set_framesize(sensor, FRAMESIZE_SVGA) == 0;
  if (!focused) Serial.println("ERROR: autofocus failed or timed out.");
  return ok && focused && paused && restored;
}

camera_fb_t* Camera::capture() {
  if (!ready_ || !focus()) return nullptr;
  delay(300);
  if (!discard(3)) return nullptr;
  camera_fb_t* frame = esp_camera_fb_get();
  if (frame && (frame->width != 800 || frame->height != 600 ||
                frame->format != PIXFORMAT_JPEG)) {
    esp_camera_fb_return(frame);
    return nullptr;
  }
  return frame;
}
