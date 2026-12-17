#pragma once

namespace sleepControl {
// Restore held outputs and return true only for a shutter press wake.
bool begin();
// Caller must shut down the camera/display and release image buffers first.
void enter();
}
