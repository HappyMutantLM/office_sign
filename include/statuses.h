#pragma once
#include <Arduino.h>

struct Status {
  const char* id;
  const char* headline;     // big text on screen
  const char* subtext;      // smaller descriptive line
  bool allowMessage;        // show QR code for messages?
};

static const Status STATUS_LIST[] = {
  { "online",     "ONLINE",                              "Available - stop by",           true  },
  { "compiling",  "COMPILING...",                        "Do not interrupt",              true  },
  { "meeting",    "IN THE MATRIX",                        "In a meeting",                  true  },
  { "dnd",        "DO NOT DISTURB",                       "Critical process running",      true  },
  { "away",       "404",                                  "Human not found",               true  },
  { "lunch",      "REFUELING",                            "Out to lunch",                  true  },
  { "flow",       "FLOW STATE ENGAGED",                   "Interrupt at your own risk",    true  },
  { "open",       "PORT OPEN",                            "Come on in!",                   false },
  { "eod",        "PROCESS TERMINATED",                   "Gone for the day",              true  },
};

static const int STATUS_COUNT = sizeof(STATUS_LIST) / sizeof(Status);

// Persisted current index (survives deep sleep via RTC memory).
// Declared here, defined once in main.cpp - `static` at header scope would
// give every .cpp that includes this its own private copy instead of one
// shared variable, which defeats the point of RTC_DATA_ATTR persistence.
extern RTC_DATA_ATTR int currentStatusIndex;
