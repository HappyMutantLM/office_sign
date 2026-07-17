#pragma once

// Single source of truth for pin assignments and shared tuning constants.
// Every file that touches these pins includes this header instead of
// redefining its own copy - that duplication is what caused the CS pin
// and touch threshold to drift out of sync with each other and with the
// actual soldered hardware.
//
// Matches the physical wiring on the confirmed-working DoorSign board
// (Seeed XIAO ESP32-S3 + Waveshare 4.2" e-Paper V2 / SSD1683 / GDEY042T81):
//   e-paper VCC  -> XIAO 3V3
//   e-paper GND  -> XIAO GND
//   e-paper DIN  -> XIAO D10 (MOSI)
//   e-paper CLK  -> XIAO D8  (SCK)
//   e-paper CS   -> XIAO D0
//   e-paper DC   -> XIAO D1
//   e-paper RST  -> XIAO D2
//   e-paper BUSY -> XIAO D3
//   touch next   -> XIAO D4  (also the deep-sleep wake source)
//   touch msg    -> XIAO D5  (active-poll only - ESP32-S3 supports only
//                             one touchpad as a deep-sleep wake source,
//                             so this pad can't wake the board on its own)

// e-Paper SPI + control pins
#define EPD_CS_PIN     D0
#define EPD_DC_PIN     D1
#define EPD_RST_PIN    D2
#define EPD_BUSY_PIN   D3
#define EPD_SCK_PIN    D8
#define EPD_MISO_PIN   D9   // not used by the panel, but SPI.begin() wants a value
#define EPD_MOSI_PIN   D10

// Touch pads
#define TOUCH_NEXT_PIN   D4
#define TOUCH_MSG_PIN    D5

// touchRead() reads LOWER as capacitance increases (finger present).
// Untouched baseline measured on this exact board (TouchPadTest.ino,
// earlier calibration run) was ~14,757 - the old value of 35000 was
// above that baseline, so the pad read as "touched" permanently, which
// is what caused the continuous auto-cycling. 8000 gives headroom below
// the known baseline; re-tune from the live boot printout below if a
// real touch still doesn't register or if it still free-runs.
#define TOUCH_THRESHOLD  8000
