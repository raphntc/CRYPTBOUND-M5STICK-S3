// Stub de Preferences (NVS) em memoria, persistente entre begin/end.
#pragma once
#include "Arduino.h"
#include <map>

extern std::map<std::string, double> g_nvs;   // chave -> valor
class Preferences {
 public:
  bool begin(const char* ns, bool) { ns_ = ns; return true; }
  void end() {}
  void clear() { g_nvs.clear(); }
#define P(T, N) \
  void put##N(const char* k, T v) { g_nvs[ns_ + "/" + k] = (double)v; } \
  T get##N(const char* k, T d) { auto it = g_nvs.find(ns_ + "/" + k); \
    return it == g_nvs.end() ? d : (T)it->second; }
  P(uint8_t, UChar) P(int8_t, Char) P(uint16_t, UShort) P(uint32_t, UInt)
  P(float, Float) P(bool, Bool)
#undef P
 private:
  std::string ns_;
};
