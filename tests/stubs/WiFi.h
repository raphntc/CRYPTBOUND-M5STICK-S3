#pragma once
#include "Arduino.h"
enum { WIFI_OFF = 0, WIFI_AP = 2 };
struct IPAddress { uint8_t a, b, c, d; };
struct FakeWiFi {
  void mode(int m) { mode_ = m; }
  bool softAP(const char*) { return true; }
  IPAddress softAPIP() { return {192, 168, 4, 1}; }
  void softAPdisconnect(bool) {}
  int mode_ = 0;
};
extern FakeWiFi WiFi;
