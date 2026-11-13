# ESP32 camera and ePaper display

USB-powered, offline camera for a **Seeed Studio XIAO ESP32-S3 Sense with OV5640**
and the **Waveshare 3.97inch e-Paper HAT+**, monochrome/four-gray-level, 800×480.
This firmware is not for the multicolor `(G)` panel.

Press the shutter to focus, capture, crop, dither to four gray levels, and replace
the displayed photo. The display sleeps and its power is disabled through PWR
afterward. Boot does not clear the panel or take a picture. No SD saving,
networking, or battery management is included.

**Status: PlatformIO build verified; not flashed or hardware-tested.** Follow
the staged hardware checks below before using the camera.

## 1. Wiring

Disconnect USB. Use short wires and the HAT's labeled nine-pin connector.
Identify connections by printed labels, not wire colors or connector order.

| HAT pin | XIAO label | GPIO |
| --- | --- | --- |
| VCC | **3V3** | — |
| GND | GND | — |
| DIN | D10 | 9 |
| SCLK | D8 | 7 |
| CS | D1 | 2 |
| DC | D3 | 4 |
| RST | D4 | 5 |
| BUSY | D5 | 6 |
| PWR | D6 | 43 |

Connect a **normally open momentary button between D0 (GPIO1) and GND**.
The internal pull-up is enabled; no resistor is needed for short button wires.
On a four-leg tactile switch, use opposite electrical sides; two legs on one
side are usually already connected.

Use 3.3 V for power and all signals. VCC supplies power; PWR is a separate
active-high control input and must also be connected. BUSY is an output from
the HAT to the ESP32. No MISO wire is needed. Keep the Sense camera attached.
Leave the microSD slot empty for initial tests: it shares clock/MOSI, and the
firmware keeps its chip select inactive. D6 is occupied, so use USB serial.

## 2. PlatformIO setup

1. Install [VS Code and the PlatformIO IDE extension](https://docs.platformio.org/en/latest/integration/ide/vscode.html#installation).
   Open this repository folder in VS Code, then open a PlatformIO terminal.
2. Connect the XIAO using a USB data cable.
3. Build from the repository root:

   ```sh
   pio run
   ```

4. Upload the firmware:

   ```sh
   pio run --target upload
   ```

5. Open the serial monitor at **115200 baud**:

   ```sh
   pio device monitor
   ```

You can also use PlatformIO's **Build**, **Upload**, and **Serial Monitor** buttons
in VS Code. Close the monitor with `Ctrl+C` before uploading again.

The checked-in [platformio.ini](platformio.ini) targets `seeed_xiao_esp32s3`, with
8MB flash, OPI PSRAM, USB CDC on boot, and the default 8MB partition layout.
It pins [pioarduino 55.03.33](https://github.com/pioarduino/platform-espressif32/releases/tag/55.03.33)
to use **Arduino ESP32 3.3.3**, and the
[OV5640 autofocus library](https://github.com/0015/ESP32-OV5640-AF/tree/b22b2bc1c1d3ac0f2f18c3f121f82b189889c79e)
to an exact revision. The standard PlatformIO IDE extension can build this
configuration. PlatformIO downloads the toolchain and dependencies on the first
build, so internet access is needed. Camera, JPEG conversion, and SPI support
come with the framework; no separate camera or Waveshare library is needed.

The existing sketch stays in `src/PhotoCamera/`; `src_dir` in `platformio.ini`
points PlatformIO there. Edit [Config.h](src/PhotoCamera/Config.h) for diagnostic
mode, pins, and orientation, then rebuild and upload after each change.

If automatic port selection fails, list devices and select the XIAO explicitly:

```sh
pio device list
pio run --target upload --upload-port /dev/cu.usbmodemXXXX
pio device monitor --port /dev/cu.usbmodemXXXX --baud 115200
```

Replace the example port with your device (`/dev/cu.usbmodem…` on macOS,
`/dev/ttyACM0` on Linux, or `COM3` on Windows). If upload fails, hold **BOOT**,
tap **RESET**, release **BOOT**, and select the new USB port before retrying.
For an unreliable connection, lower `upload_speed` to `115200` in `platformio.ini`.

### Optional: Arduino IDE

The sketch can also be built with Arduino IDE instead of PlatformIO:

1. Install Arduino IDE 2.x. In Settings/Preferences, add this Additional Boards
   Manager URL:

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

2. Install **esp32 by Espressif Systems, version 3.3.3** in Boards Manager.
   Camera, JPEG conversion, and SPI support come with the package; do not
   install another copy of `esp32-camera`.
3. Download the [pinned ESP32-OV5640-AF ZIP](https://github.com/0015/ESP32-OV5640-AF/archive/b22b2bc1c1d3ac0f2f18c3f121f82b189889c79e.zip).
   Install through **Sketch → Include Library → Add .ZIP Library**.
   It supplies `ESP32_OV5640_AF.h` and `ESP32_OV5640_cfg.h`. Keep the ZIP to
   reproduce your library revision. Avoid installing a second AF library.
4. Open **`src/PhotoCamera/PhotoCamera.ino`**, leaving all adjacent `.h` and
   `.cpp` files in that folder. The display driver is included; no Waveshare
   library installation is required.
5. Select **Tools → Board → esp32 → XIAO_ESP32S3**. Sense uses that target.
6. Where the board menu exposes them, select:

   | Setting | Value |
   | --- | --- |
   | USB CDC On Boot | Enabled |
   | PSRAM | OPI PSRAM |
   | Flash Size | 8MB (64Mb) |
   | Partition Scheme | Huge APP (3MB No OTA/1MB SPIFFS), or default if it fits |
   | Upload Speed | 460800; try 115200 if unreliable |

   Leave other settings at the board defaults. Some package versions fix
   flash/PSRAM in the board definition instead of showing menu entries.
7. Connect a USB data cable and select the XIAO's port.

## 3. Test the display: mode 1

1. In `src/PhotoCamera/Config.h`, set `constexpr int mode = 1;`. Save, run
   `pio run`, then `pio run --target upload`.
2. Open Serial Monitor at **115200 baud**. Tap the board's RESET button to see
   startup logs. Look for `Ready (mode 1)`.
3. The test pattern displays automatically at startup, without a shutter
   connected. Expect `Refreshing display...` then `Done... Display asleep.`
4. Check the upper-half bars: **black, dark gray, light gray, white**, left to
   right. The lower half contains a dithered gradient. A white square marks
   the top-left; a black square marks the bottom-right.
5. Press RESET to repeat the test. The shutter is ignored in this mode; the
   display refreshes only once per boot, with no automatic retries on failure.
6. Wait for `Done`, unplug USB, and check image retention. Reconnect USB; the
   pattern remains while unplugged and refreshes automatically on reconnect.

This mode skips camera initialization but needs PSRAM for the image buffer.
Refresh visibly flashes and takes several seconds. A disconnected BUSY line
can read idle: a success log alone does not prove wiring is correct. Visually
check the pattern too.

## 4. Test capture: mode 2

1. Set `mode = 2`, save, rebuild, and upload.
2. Check the sensor PID in Serial Monitor; OV5640 should report `0x5640`.
3. Aim at a textured subject in good light. Release and press the shutter.
4. Expect an **800×600 JPEG**, a nonzero byte count, and `Camera OK`.
   This mode neither displays nor saves the JPEG.
5. Repeat several captures and check available PSRAM stays stable after warm-up.

Autofocus runs at SXGA, then capture switches to SVGA. Focus status waits up
to 8 seconds; the AF library adds its own bounded initialization/command waits.
A focus failure aborts the shot. To isolate an autofocus fault, set
`autofocus = false`; an AF lens may then remain out of focus.

## 5. Use the camera: mode 0

1. Set `mode = 0`, save, rebuild, and upload.
2. Release then press the shutter. Hold the camera steady until capture finishes.
   Expect focus/capture, a JPEG report, refreshing, and `Done`.
3. Check sharpness and orientation. Change `mirror` and/or `flip` in `Config.h`
   and upload again if required by your mounting.
4. Capture another scene. Confirm it replaces the image and remains visible
   without periodic refreshes.
5. Try 20 consecutive shots. Check stable free PSRAM, one shot per held button,
   and discarded presses during processing. A fresh release is required afterward.
6. Wait for `Done`, unplug and reconnect USB; the image should persist.

The 800×600 photo loses 60 rows at both top and bottom to fit 800×480 without
stretching. Grayscale refresh is roughly 3.5 seconds; focusing, processing, and
transfer add time. There is no live viewfinder. The ESP32 stays awake while idle.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Missing `ESP32_OV5640_AF.h` | With PlatformIO, check dependency download errors and rebuild from the repo root. With Arduino IDE, install the AF ZIP. |
| PSRAM missing/allocation failure | XIAO board selection and OPI PSRAM setting; reset after upload. |
| Cannot upload | Hold BOOT, tap RESET, release BOOT; select the new USB port and retry. |
| No serial output | USB CDC enabled, correct port, 115200 baud; tap RESET with monitor open. |
| Camera initialization error | Confirm Sense board; disconnect power before reseating the ribbon. |
| Focus timeout | Better light, textured subject, greater subject distance; confirm AF OV5640 module. |
| BUSY timeout/no refresh | Check every wire, especially PWR and BUSY; confirm monochrome 3.97-inch HAT+, not `(G)`. |
| Wrong shades/orientation | Compare mode 1 bars/corner markers before diagnosing camera conversion. |
| Resets during use | Reliable USB supply/data cable and short jumpers. |

Capture/conversion failures leave the display untouched. A display timeout
switches PWR off and allows another press, but the panel may show an incomplete
image. Fix the wiring and retry. Avoid unplugging during normal refresh tests.

## Code and references

`Config.h` contains GPIOs, modes, timing, and orientation. `Camera.*` handles
capture/autofocus. `Image.*` crops and dithers into a 96,000-byte packed buffer.
`Display.*` handles SPI, grayscale planes, BUSY timeouts, and sleep/power.
`Shutter.h` debounces input; the sketch coordinates processing and diagnostics.

- [Seeed board pin map](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)
- [Seeed camera/autofocus guidance](https://wiki.seeedstudio.com/xiao_esp32s3_camera_usage/)
- [Waveshare manual](https://www.waveshare.com/wiki/3.97inch_e-Paper_HAT%2B_Manual)
- [Waveshare reference driver](https://github.com/waveshareteam/e-Paper/tree/d28b3c4cfc78eef1c6cd6e6e3013654e449d2864/E-paper_Separate_Program/3in97_e-Paper/Arduino_R4)
