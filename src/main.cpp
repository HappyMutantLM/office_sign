#include <WiFi.h>
#include <ESPmDNS.h>
#include <esp_sleep.h>
#include "config.h"
#include "statuses.h"
#include "display.h"
#include "webserver.h"
#include "storage.h"
#include "secrets.h" // defines WIFI_SSID / WIFI_PASS - gitignored, copy from secrets.h.example

#define AWAKE_TIMEOUT_MS 120000  // stay awake 2 min after activity before sleeping
#define FORCE_REFRESH_HOURS 24   // per datasheet precaution: refresh at least daily

RTC_DATA_ATTR static time_t lastRefreshEpoch = 0;
RTC_DATA_ATTR int currentStatusIndex = 0;

unsigned long wakeStart = 0;
bool wifiActive = false;
static bool mdnsStarted = false;

void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 8000) {
    delay(200);
  }
  wifiActive = (WiFi.status() == WL_CONNECTED);

  if (wifiActive) {
    Serial.print("Connected, IP address: ");
    Serial.println(WiFi.localIP());

    // MDNS.begin() only needs to run once per boot - WiFi reconnecting
    // after a timer wakeup doesn't need a repeat call.
    if (!mdnsStarted) {
      if (MDNS.begin("doorsign")) {
        Serial.println("mDNS ready: http://doorsign.local");
        mdnsStarted = true;
      } else {
        Serial.println("mDNS setup failed");
      }
    }

    // Sync real time over NTP so message timestamps (storage.cpp) are
    // meaningful. Without this, time(nullptr) just free-runs from an
    // arbitrary post-boot value and can eventually drift past storage.cpp's
    // "synced yet?" sentinel and stamp messages with bogus 1970-ish dates.
    // Non-blocking-ish: getLocalTime() below (called from storage.cpp) will
    // simply report "not synced" until this completes in the background.
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  }
}

void goToSleep() {
  if (wifiActive) {
    stopWebServer();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }
  displaySleep(); // put e-paper into deep sleep per datasheet Command 0x10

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

  wakeStart = millis();

  // Power-on / timer wake / reset - status changes come from the web UI.
  connectWiFi();
  if (wifiActive) startWebServer();
  renderCurrentStatus(false);

  lastRefreshEpoch = time(nullptr);
}

void loop() {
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