#include "touch.h"

// Must match the #defines in main.cpp exactly (kept in sync manually
// until pins move into a shared config.h).
#define TOUCH_NEXT_PIN   4
#define TOUCH_MSG_PIN    5
#define TOUCH_THRESHOLD  40000

// Debounce state
static unsigned long lastNextTrigger = 0;
static unsigned long lastMsgTrigger = 0;
static const unsigned long DEBOUNCE_MS = 400;

void touchInit() {
  // touchAttachInterrupt() for *wake* is set up in the main sketch
  // right before esp_deep_sleep_start(). Here we just make sure the
  // pins are in a sane state for active polling while awake.
  // No pinMode() call needed for touch pins on ESP32 — the touch
  // peripheral manages them directly.
}

static bool touchActiveNow(uint8_t pin) {
  // touchRead() returns lower values as capacitance increases (finger present)
  // on classic ESP32; on ESP32-S3 the touch driver's default behavior is the
  // same polarity. Threshold should be tuned per your actual pad/finger/humidity.
  uint32_t val = touchRead(pin);
  return val < TOUCH_THRESHOLD;
}

int touchPollActive() {
  unsigned long now = millis();

  if (touchActiveNow(TOUCH_NEXT_PIN) && (now - lastNextTrigger > DEBOUNCE_MS)) {
    lastNextTrigger = now;
    return 1;
  }
  if (touchActiveNow(TOUCH_MSG_PIN) && (now - lastMsgTrigger > DEBOUNCE_MS)) {
    lastMsgTrigger = now;
    return 2;
  }
  return 0;
}
