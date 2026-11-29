// Simulatie: geen mDNS
#pragma once
#include <Arduino.h>
class SimMDNS {
 public:
  bool begin(const char *) { return true; }
  void end() {}
  void addService(const char *, const char *, uint16_t) {}
};
extern SimMDNS MDNS;
