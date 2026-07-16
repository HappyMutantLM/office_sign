#pragma once
#include <Arduino.h>

void startWebServer();
void stopWebServer();
String getDeviceIP();

bool webserverHasStatusChange();
int  webserverConsumeStatusChange();
