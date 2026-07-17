#pragma once

// Single source of truth for pin assignments and shared tuning constants.
// Every file that touches these pins includes this header instead of
// redefining its own copy - that duplication is what caused the CS pin
// to drift out of sync with the actual soldered hardware.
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
//
// Touch input (status-cycle button, leave-a-message button) has been
// removed for now - this build is display + web control only. Status
// changes come from the web UI's /set-status endpoint. See git history
// (touch.h/touch.cpp) if touch support needs to come back later.

// e-Paper SPI + control pins
#define EPD_CS_PIN     D0
#define EPD_DC_PIN     D1
#define EPD_RST_PIN    D2
#define EPD_BUSY_PIN   D3
#define EPD_SCK_PIN    D8
#define EPD_MISO_PIN   D9   // not used by the panel, but SPI.begin() wants a value
#define EPD_MOSI_PIN   D10

// Set to 0 to bypass BUSY-pin polling entirely. GxEPD2_EPD::_waitWhileBusy()
// (GxEPD2_EPD.cpp) only reads the BUSY GPIO when busy >= 0; passed -1, it
// falls back to a fixed delay instead (1200ms for a full refresh, per
// GxEPD2_420_GDEY042T81.h's full_refresh_time). Workaround for a BUSY line
// (D3) that reads stuck HIGH the whole 10s timeout ("Busy Timeout!" /
// "_Update_Full : 100010xx" in the serial log - 10,000,000us is this
// driver's exact configured _busy_timeout, so that log is BUSY never
// dropping LOW, not a coincidence). Flip back to 1 once D3's solder joint
// is confirmed good with a meter - polling is more robust than a fixed
// delay if the wire is actually fine.
#define EPD_BUSY_POLLING_ENABLED 0
