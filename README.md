# ESP32 Camera with ePaper Display

A compact, battery-powered, offline digital camera built using a **Seeed Studio XIAO ESP32-S3 Sense with OV5640 camera** and a **Waveshare 3.97-inch ePaper display**.

The camera captures photos and displays them directly on an 800×480 monochrome ePaper screen. Designed to be portable and energy-efficient, the device uses deep sleep between photos and preserves the last displayed image even when powered off.

## Features

- **Camera capture:** Capture photos using the OV5640 camera sensor with autofocus.
- **ePaper display:** Convert and display photos in four grayscale levels on an 800×480 screen.
- **Physical shutter:** Use a single button to wake the camera and trigger photo capture.
- **Low-power operation:** Automatically enter deep sleep after displaying a photo or after two minutes without taking a picture.
- **Image persistence:** The ePaper display retains the last picture even when the device is powered off.
- **Battery-powered:** Operates using a rechargeable 3.7V LiPo battery.
- **Offline operation:** No networking, cloud services, or external storage required.

## Hardware

- Seeed Studio XIAO ESP32-S3 Sense with OV5640 camera
- Waveshare 3.97-inch ePaper HAT+ (800×480, four grayscale levels)
- A momentary push button used as the shutter and power button
- External ready LED with 1 kΩ resistor
- 3.7V LiPo battery (1000 mAh)
- Adafruit switched JST-PH breakout (#1863)

## How It Works

The camera uses a two-press interaction:

1. Press and release the shutter to wake the device.
2. Once the camera is initialized and ready, the external LED lights up.
3. Press the shutter again to focus and capture a photo.
4. The captured image is processed and converted into four grayscale levels before being displayed on the ePaper screen.
5. After the display refresh finishes, the ESP32 enters deep sleep.

If no photo is taken within two minutes of waking up, the device automatically returns to sleep.

The display is powered down after each refresh while retaining the image. This allows the camera to minimize power consumption without losing the last captured photo.

## Image Processing

The OV5640 captures images at 800×600 resolution. These images are cropped to 800×480 to match the display's aspect ratio, without stretching.

The image is then converted into four grayscale levels using dithering, allowing photographs to be displayed on the monochrome ePaper panel.

The resulting image is stored in a packed 96,000-byte buffer, with four grayscale levels represented using two bits per pixel.

## Hardware Connections

The components are connected to the XIAO ESP32-S3 Sense as follows.

### Waveshare 3.97-inch ePaper Display

The ePaper display uses an 8-bit SPI interface.

| Display Pin | XIAO Pin | GPIO |
|---|---|---|
| `VCC` | `3V3` | — |
| `GND` | `GND` | — |
| `DIN` | `D10` | 9 |
| `SCLK` | `D8` | 7 |
| `CS` | `D1` | 2 |
| `DC` | `D3` | 4 |
| `RST` | `D4` | 5 |
| `BUSY` | `D5` | 6 |
| `PWR` | `D6` | 43 |

The display's power control (`PWR`) is managed by the ESP32, allowing the firmware to turn off the display after a refresh.

### Shutter Button

A normally open momentary push button is connected between D0 and GND.

| Button Pin | XIAO Pin | GPIO |
|---|---|---|
| One terminal | `D0` | 1 |
| Other terminal | `GND` | — |

The internal pull-up resistor is enabled, so no external resistor is required.

### Ready LED

An external LED indicates when the camera is ready to capture a photo.

| LED Connection | XIAO Pin | GPIO |
|---|---|---|
| Anode (long leg) | `D7` through a 1 kΩ resistor | 44 |
| Cathode (short leg) | `GND` | — |

### Battery

The camera is powered by a 3.7V LiPo battery connected through an Adafruit switched JST-PH breakout (#1863).

| Breakout Pin | XIAO Connection |
|---|---|
| `Sw` | Underside `BAT+` |
| `GND` | Underside `BAT-` |
| `+` | Not connected |

The breakout's switch controls battery power to the XIAO. Battery charging is handled by the XIAO's onboard charging circuitry through USB-C.

**Note:** The battery connects to the dedicated BAT pads, not to the 3.3V or 5V pins. The display is powered separately through the regulated 3.3V output.

## Software Architecture

The firmware is written in C++ using the Arduino framework and PlatformIO.

The code is organized into several components:

- **Camera:** Handles camera initialization, autofocus, and image capture.
- **Image:** Handles cropping, grayscale conversion, dithering, and image buffering.
- **Display:** Implements the ePaper display driver, including SPI communication, grayscale rendering, refresh operations, and power management.
- **Shutter:** Handles button input and debouncing.
- **Sleep:** Configures deep sleep and wake-up behavior while maintaining the required GPIO states.
- **Config:** Centralizes GPIO assignments, operating modes, timing parameters, and camera orientation settings.

The firmware also includes diagnostic modes for testing the display and camera independently.

## Enclosure

The project includes custom 3D-printable enclosure parts:

- [Camera enclosure](case/camera_enclosure.stl)
- [Camera lid](case/camera_lid.stl)

## Technologies

- **Microcontroller:** ESP32-S3
- **Camera:** OV5640
- **Display:** Waveshare ePaper, 800×480
- **Language:** C++
- **Framework:** Arduino ESP32 3.3.3
- **Build system:** PlatformIO
- **Power management:** Deep sleep and GPIO-controlled peripheral power

## Example

<!-- Insert photos or video of the finished camera here -->

## References

- [Seeed board pin map](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)
- [Seeed battery wiring and USB charging](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/#battery-usage)
- [Seeed camera/autofocus guidance](https://wiki.seeedstudio.com/xiao_esp32s3_camera_usage/)
- [Waveshare manual](https://www.waveshare.com/wiki/3.97inch_e-Paper_HAT%2B_Manual)
- [Waveshare reference driver](https://github.com/waveshareteam/e-Paper/tree/d28b3c4cfc78eef1c6cd6e6e3013654e449d2864/E-paper_Separate_Program/3in97_e-Paper/Arduino_R4)
