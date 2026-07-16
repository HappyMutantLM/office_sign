#include <WiFi.h>
#include <esp_sleep.h>
#include "statuses.h"
#include "display.h"
#include "touch.h"
#include "webserver.h"
#include "storage.h"

// ---- Config ----
// Pin assignments for Seeed Studio XIAO ESP32-S3
// (silkscreen D-labels shown in comments; GPIO numbers per Seeed's official pinout diagram)
#define EPD_CS_PIN       8    // D9  -> e-paper CS
#define EPD_DC_PIN       1    // D0  -> e-paper DC
#define EPD_RST_PIN      2    // D1  -> e-paper RST
#define EPD_BUSY_PIN     3    // D2  -> e-paper BUSY
// SPI CLK/MOSI use the XIAO's hardware SPI pins automatically (D8/D10 -> GPIO7/GPIO9)

#define TOUCH_NEXT_PIN   4    // D3 (GPIO4, TOUCH4) -> cycle status forward
#define TOUCH_MSG_PIN    5    // D4 (GPIO5, TOUCH5) -> leave-a-message mode
#define TOUCH_THRESHOLD  40000   // tune per your pad; lower = more sensitive
#define WIFI_SSID        "REDACTED_WIFI_SSID"
#define WIFI_PASS        "REDACTED_WIFI_PASSWORD"
#define AWAKE_TIMEOUT_MS 120000  // stay awake 2 min after activity before sleeping
#define FORCE_REFRESH_HOURS 24   // per datasheet precaution: refresh at least daily

RTC_DATA_ATTR static time_t lastRefreshEpoch = 0;

unsigned long wakeStart = 0;
bool wifiActive = false;

void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 8000) {
    delay(200);
  }
  wifiActive = (WiFi.status() == WL_CONNECTED);
}

void goToSleep() {
  if (wifiActive) {
    stopWebServer();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }
  displaySleep(); // put e-paper into deep sleep per datasheet Command 0x10

  // Wake on either touch pad going active
  touchAttachInterrupt(TOUCH_NEXT_PIN, NULL, TOUCH_THRESHOLD);
  touchAttachInterrupt(TOUCH_MSG_PIN, NULL, TOUCH_THRESHOLD);
  esp_sleep_enable_touchpad_wakeup();

  // Also wake periodically to allow app-based status changes to be picked up
  esp_sleep_enable_timer_wakeup(30ULL * 60 * 1000000); // 30 min

  esp_deep_sleep_start();
}

void renderCurrentStatus(bool showQR) {
  const Status& s = STATUS_LIST[currentStatusIndex];
  displayShowStatus(s, showQR ? getDeviceIP() : "");
}

void setup() {
  Serial.begin(115200);
  storageInit();
  displayInit();

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  wakeStart = millis();

  if (cause == ESP_SLEEP_WAKEUP_TOUCHPAD) {
    touch_pad_t pad = esp_sleep_get_touchpad_wakeup_status();
    if (pad == (touch_pad_t)TOUCH_NEXT_PIN) {
      currentStatusIndex = (currentStatusIndex + 1) % STATUS_COUNT;
      renderCurrentStatus(false);
    } else if (pad == (touch_pad_t)TOUCH_MSG_PIN) {
      // Visitor wants to leave a message — bring up WiFi + QR
      connectWiFi();
      if (wifiActive) {
        startWebServer();
        renderCurrentStatus(true);
      }
    }
  } else {
    // Power-on / timer wake / reset
    connectWiFi();
    if (wifiActive) startWebServer();
    renderCurrentStatus(false);
  }

  lastRefreshEpoch = time(nullptr);
}

void loop() {
  // Web server (if active) handles requests asynchronously.
  // Check for a pending status change pushed via the app.
  if (wifiActive && webserverHasStatusChange()) {
    currentStatusIndex = webserverConsumeStatusChange();
    renderCurrentStatus(false);
    wakeStart = millis(); // reset inactivity timer
  }

  // Force a refresh every 24h even with no interaction (anti-ghosting, per datasheet Section 16)
  if (time(nullptr) - lastRefreshEpoch > FORCE_REFRESH_HOURS * 3600) {
    renderCurrentStatus(false);
    lastRefreshEpoch = time(nullptr);
  }

  if (millis() - wakeStart > AWAKE_TIMEOUT_MS) {
    goToSleep();
  }

  delay(50);
}
