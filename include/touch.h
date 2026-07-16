#pragma once
#include <Arduino.h>

// Sets up touch pin interrupts for active (awake) polling.
// Deep-sleep wake is configured separately in the main .ino
// via esp_sleep_enable_touchpad_wakeup(), since that's a
// sleep-specific API rather than a runtime one.
void touchInit();

// Call periodically from loop() while awake to detect taps
// that happen *after* the device is already running (e.g.
// second touch while the message QR screen is showing).
// Returns 0 = none, 1 = next-pin tapped, 2 = msg-pin tapped.
int touchPollActive();
