#include "display.h"
#include <SPI.h>
#include <GxEPD2_BW.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <qrcode.h> // https://github.com/ricmoo/QRCode
#include "config.h"

// GxEPD2_420_GDEY042T81 is the correct driver for the Waveshare 4.2"
// e-Paper V2 module - that panel/controller pair is SSD1683 (GDEY042T81),
// not the plain GxEPD2_420 (UC8176/V1) driver. Using the wrong one here
// was confirmed against the panel's own datasheet and against this
// project's own hardware testing (EPDTest.ino, working build).
GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT> display(
  GxEPD2_420_GDEY042T81(/*CS=*/EPD_CS_PIN, /*DC=*/EPD_DC_PIN, /*RST=*/EPD_RST_PIN,
                         /*BUSY=*/EPD_BUSY_POLLING_ENABLED ? EPD_BUSY_PIN : -1)
);

static const char* HEADER_NAME_TITLE = "Leila Mureebe, MD — CHIO"; // customize me

void displayInit() {
  // Explicit SPI.begin() with the panel's actual SCK/MISO/MOSI/CS pins -
  // without this, SPI falls back to board defaults that don't necessarily
  // match how the panel is wired.
  SPI.begin(EPD_SCK_PIN, EPD_MISO_PIN, EPD_MOSI_PIN, EPD_CS_PIN);

  // GxEPD2's init() performs the datasheet's Section 13.1 sequence
  // internally: HW reset -> wait BUSY low -> SW reset (0x12) ->
  // gate driver output (0x01) -> RAM size (0x11/0x44/0x45) ->
  // border waveform (0x3C).
  display.init(115200, /*initial=*/true, /*reset_duration=*/20, /*pulldown_rst_mode=*/false);
  display.setRotation(0); // adjust if your enclosure mounts the panel landscape/portrait differently
}

// Draws a QR code by rendering each module as a filled rect —
// there's no image codec on this panel, so we generate the QR
// matrix in software (pure math, no image libraries needed).
static void drawQRCode(const String& url, int originX, int originY, int moduleSize) {
  QRCode qrcode;
  uint8_t qrcodeData[qrcode_getBufferSize(4)]; // version 4 QR handles a typical local IP URL comfortably

  // qrcode_initText returns non-zero if the text doesn't fit the chosen
  // version - e.g. if the URL scheme changes later (hostname instead of
  // IP, longer path, etc.) and outgrows version 4's ~78 byte capacity at
  // ECC_LOW. Bail out rather than rendering whatever half-built matrix
  // is left in qrcodeData.
  if (qrcode_initText(&qrcode, qrcodeData, 4, ECC_LOW, url.c_str()) != 0) {
    Serial.println("QR code generation failed - URL too long for version 4");
    return;
  }

  for (uint8_t y = 0; y < qrcode.size; y++) {
    for (uint8_t x = 0; x < qrcode.size; x++) {
      if (qrcode_getModule(&qrcode, x, y)) {
        display.fillRect(
          originX + x * moduleSize,
          originY + y * moduleSize,
          moduleSize,
          moduleSize,
          GxEPD_BLACK
        );
      }
    }
  }
}

void displayShowStatus(const Status& s, String qrURL) {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    // Name/title header
    display.setFont(&FreeSansBold9pt7b);
    display.setTextColor(GxEPD_BLACK);
    display.setCursor(10, 20);
    display.print(HEADER_NAME_TITLE);
    display.drawLine(0, 28, 400, 28, GxEPD_BLACK);

    // Big status headline
    display.setFont(&FreeSansBold18pt7b);
    display.setCursor(10, 100);
    display.print(s.headline);

    // Subtext
    display.setFont(&FreeSans9pt7b);
    display.setCursor(10, 130);
    display.print(s.subtext);

    // QR code + instructions, only if this status allows messages
    // and we actually have a URL (i.e. WiFi came up successfully)
    if (s.allowMessage && qrURL.length() > 0) {
      String fullURL = "http://" + qrURL + "/leave-message";
      drawQRCode(fullURL, 270, 150, 3);

      display.setFont(&FreeSans9pt7b);
      display.setCursor(255, 280);
      display.print("Scan to leave");
      display.setCursor(255, 295);
      display.print("a message");
    }
  } while (display.nextPage());
}

void displaySleep() {
  // Sends the panel's own deep sleep command (0x10, per datasheet
  // Section 7) so the driver ICs stop drawing standby current —
  // separate from the ESP32's own deep sleep.
  display.hibernate();
}
