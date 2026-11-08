# Waveshare protocol reference

`src/PhotoCamera/Display.cpp` adapts controller settings, reset timings, refresh
commands, and grayscale plane encoding from `EPD_3in97.cpp`, by the Waveshare
team in `waveshareteam/e-Paper`, reference revision
`d28b3c4cfc78eef1c6cd6e6e3013654e449d2864`.

The upstream permission notice follows:

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

# External dependencies

Espressif's Arduino ESP32 package supplies camera, JPEG conversion, and SPI
support under its upstream licenses. These dependencies are not vendored here.

ESP32-OV5640-AF by Eric Nam is downloaded by PlatformIO at the revision pinned
in `platformio.ini`, or installed separately for Arduino IDE. Its source headers
state it is released into the public domain; firmware data stays in that library.
