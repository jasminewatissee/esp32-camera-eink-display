# ESP32 camera and ePaper display

Battery-powered, offline camera for a **Seeed Studio XIAO ESP32-S3 Sense with OV5640**
and the **Waveshare 3.97inch e-Paper HAT+**, monochrome/four-gray-level, 800×480.
The multicolor `(G)` variant uses a different controller sequence.

Press and release the shutter to wake the camera. When the ready LED lights,
press again to focus, capture, and display a four-gray-level photo. The ESP32
returns to deep sleep after refresh, or after two minutes ready without a shot.
After a successful refresh, the firmware puts the display to sleep and drives
PWR low. In the default photo mode, power-on and RESET preserve the picture.
No SD saving,
networking or battery monitoring is included. Battery charging is
handled by the XIAO hardware; USB-C is used for charging, programming, and debugging.

**Status: PlatformIO build verified; USB operation reported working. The two-press shutter, LED, and battery
operation still need testing on the assembled camera.**
Follow the staged hardware checks below when changing the wiring.

## 1. Wiring

Disconnect USB and the battery. Use short wires and the HAT's labeled nine-pin connector.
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

| Ready LED connection | XIAO connection |
| --- | --- |
| Red LED anode (long leg) | D7 (GPIO44) through a **1 kΩ series resistor** |
| LED cathode (short leg, flat side) | GND |

D7 drives the external ready LED HIGH. The XIAO's onboard charging indicator
has a separate function. D9 shares the Sense microSD MISO line.

Connect a **normally open momentary button between D0 (GPIO1) and GND**.
The internal pull-up is enabled; no resistor is needed for short button wires.
On a four-leg tactile switch, use opposite electrical sides; two legs on one
side are usually already connected.

Use 3.3 V for power and all signals. VCC supplies power; PWR is a separate
active-high control input and must also be connected. BUSY is an output from
the HAT to the ESP32. No MISO wire is needed. Keep the Sense camera attached.
Leave the microSD slot empty for initial tests: it shares clock/MOSI, and the
firmware keeps its chip select inactive. D6 is occupied, so use USB serial.

### 3.7V LiPo battery and power switch

The selected parts are the **Adafruit #1863 switched JST-PH breakout**
([product](https://www.adafruit.com/product/1863),
[supplied datasheet](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/2276/1863_Web.pdf))
and the **AKZYTUE 803040, 3.7 V, 1000 mAh LiPo**, ASIN B07BTWK13N
([battery listing](https://www.amazon.com/dp/B07BTWK13N)). The seller lists a
protection board, including over-discharge protection. This is a suitable battery
type in principle: single-cell (1S), rechargeable LiPo, using a 4.2 V charger.
The listing does not establish the polarity of the actual pack in hand or a
verified discharge-current limit; check those before use. Capacity in mAh is
not a maximum-current rating. The breakout itself is only a connector and switch,
with no charging or battery-protection circuit.

The XIAO has underside battery solder pads, rather than a JST battery socket.
[Seeed's battery guide](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/#battery-usage)
shows the negative pad nearest USB-C and the positive pad farther from USB-C.
Identify them against the guide and the markings on your board before soldering.

The #1863 has four labeled holes: **GND, +, Sw, GND**. Either GND hole works;
**Sw** is switched battery positive, while **+** is always connected to battery
positive. This is confirmed by the
[Adafruit PCB design](https://github.com/adafruit/Adafruit-SMT-Breakout-PCBs/blob/master/JST2%20switch.brd).
Wire it as follows:

| Adafruit #1863 connection | Destination |
| --- | --- |
| JST-PH socket | Battery plug, after checking polarity |
| **Sw** | XIAO underside **BAT+** pad |
| Either **GND** | XIAO underside **BAT-** pad |
| **+** | Leave unconnected; using it would bypass the switch |
| Other **GND** | Leave unconnected |

```text
LiPo JST-PH plug --> matching socket on breakout
                    Sw ------------------------> XIAO BAT+ pad
                    GND -----------------------> XIAO BAT- pad

XIAO 3V3 -------------------------------------> HAT VCC (existing wire)
XIAO GND -------------------------------------> HAT GND (existing wire)
```

**Verify polarity before connecting the XIAO:** with USB and the XIAO wires
disconnected from the breakout, plug the battery into the breakout alone.
Measure between **+** (red meter probe) and **GND** (black probe): the reading
must be positive, up to approximately 4.2 V. Then switch on and check the same
positive voltage between **Sw** and **GND**. If the sign is negative, disconnect
the battery and correct the connector polarity before proceeding. A matching
JST housing alone does not establish polarity. Remove the battery again before
soldering, then insulate and secure the connections. Perform any continuity
checks only with all power disconnected.

Adafruit rates the switch for **up to 600 mA**. Keep the complete battery load,
including camera/ESP32 and display peaks, within that rating. Peak current for
this assembled OV5640 setup has not been measured; if it exceeds 600 mA, use a
higher-current switch arrangement. The breakout adds no current regulation.

**Do not connect raw battery positive to 3V3, a GPIO, or the 5V pin.** Keep the
display on the XIAO's regulated **3V3** output, with its other wires and shutter
unchanged. Seeed documents that the 5V pin has no output on battery power; this
setup does not need a 5V boost converter. The
[HAT supports a 3.3 V supply](https://www.waveshare.com/wiki/3.97inch_e-Paper_HAT%2B_Manual).

**Charging and switching:** connect USB-C to the XIAO to charge through its
onboard charger; no firmware or separate charger is needed for a compatible
pack. With a series battery switch as shown, the switch must be **on** to charge.
Switching it off disconnects the battery, but USB can still power the camera.
The switch therefore turns the camera off when USB is unplugged. Wait for a
refresh to finish before switching off; the displayed photo remains visible.

Leave the switch **ON** during normal use and charging. The camera sleeps
between photos. Switch **OFF** after refresh for storage.

Battery percentage or a software low-battery warning would require added sensing hardware
(a suitably scaled ADC divider or fuel gauge) and firmware; the standard Sense
has no built-in battery-voltage ADC connection. Never connect BAT+ directly to
an ADC pin. These sensing features are not implemented here.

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
   | Partition Scheme | Default with spiffs (3MB APP/1.5MB SPIFFS), matching `default_8MB.csv` |
   | Upload Speed | 460800; try 115200 if unreliable |

   Leave other settings at the board defaults. Some package versions fix
   flash/PSRAM in the board definition instead of showing menu entries.
7. Connect a USB data cable, select the XIAO's port, and click **Upload**.
   For either diagnostic mode, open Serial Monitor at **115200 baud** and tap RESET.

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
6. After refresh finishes, unplug USB and switch the battery OFF to check image
   retention. Switch ON to repeat the test.

This mode skips camera initialization but needs PSRAM for the image buffer.
Refresh visibly flashes and takes several seconds. A disconnected BUSY line
can read idle: a success log alone does not prove wiring is correct. Visually
check the pattern too.

For repeated display tests and photos, Waveshare recommends at least 180 seconds
between refreshes. The firmware refreshes on request and does not enforce that
interval. Mode 2 can exercise the shutter and camera without refreshing the panel.
[Waveshare panel manual](https://www.waveshare.com/wiki/3.97inch_e-Paper_HAT%2B_Manual)

## 4. Test capture: mode 2

1. Set `mode = 2`, save, rebuild, and upload.
2. Check the sensor PID in Serial Monitor; OV5640 should report `0x5640`.
3. Aim at a textured subject in good light. Release and press the shutter.
4. Expect an **800×600 JPEG**, a nonzero byte count, and `Camera OK`.
   This mode neither displays nor saves the JPEG.
5. Repeat several captures and check available PSRAM stays stable after warm-up.

With the default `autofocus = true`, the OV5640 focuses at SXGA, then capture
switches to SVGA. The firmware skips autofocus for other sensor PIDs. Focus status waits up
to 8 seconds; the AF library adds its own bounded initialization/command waits.
A focus failure aborts the shot. To isolate an autofocus fault, set
`autofocus = false`; an AF lens may then remain out of focus.

## 5. Use the camera: mode 0

1. Set `mode = 0`, save, rebuild, and upload.
2. Leave the battery switch ON. Power-on and RESET preserve the image and
   initialize the camera for standby, then enter sleep. Once startup finishes,
   press and release the shutter to wake the camera.
3. The D7 LED lights once camera setup finishes and the wake press has been
   released. Press again to take one photo. The LED goes off when the shot is
   accepted. Hold the camera steady through autofocus and capture.
4. A distinct second press during camera initialization queues one shot. In
   that case the firmware skips the ready light. The sampler must see a stable
   release and then a stable press (30 ms each by default). A tap completed
   before monitoring starts cannot be recorded.
5. After refresh, the ESP32 sleeps with the picture visible. Without a second
   press, it sleeps two minutes after initialization. Adjust `readyWindowMs` in
   `Config.h` to change this window. If the shutter is held when the camera
   goes to sleep, releasing it rearms the next wake press. A hold never repeats a shot.
6. On battery, try 20 wake/capture cycles including a held wake press, an early
   second press, and a two-minute timeout. Check that the LED stays dark during
   refresh and sleep. Measure second-press-to-capture time separately from the
   roughly 3.5-second display refresh. Measure settled sleep current with USB
   disconnected to estimate battery life.

Normal mode skips the USB startup delay. Each shutter wake initializes the
camera and autofocus before the ready window. A failed attempt returns to
sleep. USB serial can disappear during sleep. To recover the upload port,
hold BOOT, tap RESET, release BOOT, then upload using the new port.
Diagnostic modes 1 and 2 stay awake with the ready LED off.

The 800×600 photo loses 60 rows at both top and bottom to fit 800×480 without
stretching. For a reversed or upside-down photo, adjust `mirror` (horizontal)
or `flip` (vertical) in `Config.h`, then rebuild and upload. Both default to
`false` and affect camera images only. There is no live viewfinder.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Missing `ESP32_OV5640_AF.h` | With PlatformIO, check dependency download errors and rebuild from the repo root. With Arduino IDE, install the AF ZIP. |
| PSRAM missing/allocation failure | XIAO board selection and OPI PSRAM setting; reset after upload. |
| Cannot upload | Hold BOOT, tap RESET, release BOOT; select the new USB port and retry. |
| No serial output | Mode 0 can sleep before USB enumerates. Use mode 1 or 2 for startup logs, enable USB CDC, select the correct port at 115200 baud, and tap RESET with the monitor open. |
| Camera initialization error | Confirm Sense board; disconnect power before reseating the ribbon. |
| Focus timeout | Better light, textured subject, greater subject distance; confirm AF OV5640 module. |
| BUSY timeout/no refresh | Check every wire, especially PWR and BUSY; confirm monochrome 3.97-inch HAT+, not `(G)`. |
| Wrong shades/orientation | Compare mode 1 bars/corner markers before diagnosing camera conversion. |
| Resets during use | Check battery charge, pack current capability, switch contacts, and power wiring. |
| Runs on USB but not battery | Battery polarity, underside BAT pads, switch on, and charged pack; HAT VCC must use 3V3. |
| Battery does not charge with switch off | The series switch disconnects it from the XIAO charger; turn it on while USB is connected. |

Capture or conversion failures leave the previous picture intact. If BUSY
stays HIGH for 15 seconds during any idle wait, the driver switches PWR off.
The panel may show an incomplete image. After checking the wiring, wake and
shoot again in mode 0, or press RESET to repeat the pattern in mode 1.
In mode 2, release and press again after a capture error. A camera setup
error in mode 2 requires RESET after the cause is fixed.

## Code and references

`Config.h` contains GPIOs, modes, timing, and orientation. `Camera.*` handles
capture/autofocus. `Image.*` crops and dithers into a 96,000-byte packed buffer.
`Display.*` handles SPI, grayscale planes, BUSY timeouts, and sleep/power.
`Shutter.h` debounces input. `Sleep.cpp` configures shutter wake and holds the
output pins during deep sleep. The sketch coordinates processing and diagnostics.
Printable parts are available for the [enclosure](case/camera_enclosure.stl)
and [lid](case/camera_lid.stl).

- [Seeed board pin map](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)
- [Seeed battery wiring and USB charging](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/#battery-usage)
- [Seeed camera/autofocus guidance](https://wiki.seeedstudio.com/xiao_esp32s3_camera_usage/)
- [Waveshare manual](https://www.waveshare.com/wiki/3.97inch_e-Paper_HAT%2B_Manual)
- [Waveshare reference driver](https://github.com/waveshareteam/e-Paper/tree/d28b3c4cfc78eef1c6cd6e6e3013654e449d2864/E-paper_Separate_Program/3in97_e-Paper/Arduino_R4)
