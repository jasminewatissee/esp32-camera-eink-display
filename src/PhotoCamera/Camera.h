#pragma once
#include "esp_camera.h"
class Camera {
 public:
  bool begin();
  camera_fb_t* capture(); // Caller must return via esp_camera_fb_return.
 private:
  bool ready_ = false;
  bool afReady_ = false;
  bool focus();
  bool discard(unsigned count);
};
