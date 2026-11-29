// Simulatie: firmware bijwerken kan niet
#pragma once
#include <Arduino.h>
#define UPDATE_SIZE_UNKNOWN 0xFFFFFFFF
class SimUpdate {
 public:
  bool begin(size_t = UPDATE_SIZE_UNKNOWN) { return false; }
  size_t write(uint8_t *, size_t) { return 0; }
  bool end(bool = false) { return false; }
  bool hasError() { return true; }
  const char *errorString() { return "niet in de simulatie"; }
};
extern SimUpdate Update;
