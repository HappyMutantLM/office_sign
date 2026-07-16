#include "display.h"
#include <GxEPD2_BW.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <qrcode.h> // https://github.com/ricmoo/QRCode

// Pin assignments per door_sign.ino config block (Seeed XIAO ESP32-S3)
#define EPD_CS_PIN     10
#define EPD_DC_PIN     1
#define EPD_RST_PIN    2
#define EPD_BUSY_PIN   3

// GxEPD2_420 covers the SSD1683-family 400x300 controller used by
// the Waveshare 4.2" e-Paper V2 (confirmed against datasheet Section 7
// command table — 0x01/0x11/0x44/0x45/0x3C/0x24/0x26/0x20/0x22/0x10
// all match the GxEPD2_420 driver's expected command set).
GxEPD2_BW<GxEPD2_420, GxEPD2_420::HEIGHT> display(
  GxEPD2_420(/*CS=*/EPD_CS_PIN, /*DC=*/EPD_DC_PIN, /*RST=*/EPD_RST_PIN, /*BUSY=*/EPD_BUSY_PIN)
);

static const char* HEADER_NAME_TITLE = "Your Name — Your Title"; // customize me

void displayInit() {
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
  qrcode_initText(&qrcode, qrcodeData, 4, ECC_LOW, url.c_str());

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
