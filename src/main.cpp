#include <WiFi.h>
#include <esp_sleep.h>
#include "statuses.h"
#include "display.h"
#include "touch.h"
#include "webserver.h"
#include "storage.h"

// Corrected Pin assignments for Seeed Studio XIAO ESP32-S3
#define EPD_CS_PIN       10   // D9  -> GPIO 10 (Hardware SPI CS target)
#define EPD_DC_PIN       1    // D0  -> GPIO 1 (Data/Command)
#define EPD_RST_PIN      2    // D1  -> GPIO 2 (Reset)
#define EPD_BUSY_PIN     3    // D2  -> GPIO 3 (Busy)

#define TOUCH_NEXT_PIN   4    // D3  -> GPIO 4 (Touch Channel 4)
#define TOUCH_MSG_PIN    5    // D4  -> GPIO 5 (Touch Channel 5)

// Threshold for S3 touch sleep. Lower = more sensitive.
#define TOUCH_SLEEP_THRESHOLD 35000 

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

  // ESP32-S3 only supports waking on 1 touchpad from deep sleep.
  // Set TOUCH_NEXT_PIN (GPIO 4) to wake the sign up and advance status.
  touchSleepWakeUpEnable(TOUCH_NEXT_PIN, TOUCH_SLEEP_THRESHOLD);

  // Wake periodically to check for remote status changes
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
  touchInit();

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  wakeStart = millis();

  if (cause == ESP_SLEEP_WAKEUP_TOUCHPAD) {
    // Since deep sleep touch wakeup is only active on TOUCH_NEXT_PIN,
    // we know it was a status cycle press! Advance status immediately.
    currentStatusIndex = (currentStatusIndex + 1) % STATUS_COUNT;
    renderCurrentStatus(false);
  } else {
    // Power-on / timer wake / reset
    connectWiFi();
    if (wifiActive) startWebServer();
    renderCurrentStatus(false);
  }

  lastRefreshEpoch = time(nullptr);
}

void loop() {
  // Active touch polling while awake (both buttons work!)
  int activeTouch = touchPollActive();
  if (activeTouch == 1) {
    currentStatusIndex = (currentStatusIndex + 1) % STATUS_COUNT;
    renderCurrentStatus(false);
    wakeStart = millis(); // reset awake timer
  } else if (activeTouch == 2) {
    // Visitor wants to leave a message — bring up WiFi + QR code
    if (!wifiActive) {
      connectWiFi();
      if (wifiActive) startWebServer();
    }
    if (wifiActive) {
      renderCurrentStatus(true);
    }
    wakeStart = millis(); // reset awake timer
  }

  // Check for a remote status change pushed via web interface
  if (wifiActive && webserverHasStatusChange()) {
    currentStatusIndex = webserverConsumeStatusChange();
    renderCurrentStatus(false);
    wakeStart = millis(); // reset awake timer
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