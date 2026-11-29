// Simulatie: vervangt firmware/KerstmanLeds/leddriver.h (RMT). Er gaat niets naar echte leds;
// de zendbuffer bestaat wel, want het mengen van show-overgangen (xfStart) leest hem.
#pragma once
#define LED_RESET_US 300
static uint8_t  *ledTx = nullptr;
static uint16_t  ledMax = 0;
static int8_t    ledPin = -1;
static uint32_t  ledErrors = 0;
static void     *ledChan = nullptr;
static uint8_t   ledChanDummy;
static bool ledInit(uint8_t pin, uint16_t maxLeds) {
  if (!ledTx) { ledTx = (uint8_t *)calloc((size_t)maxLeds * 3, 1); ledMax = ledTx ? maxLeds : 0; }
  ledPin = pin; ledChan = &ledChanDummy;
  return ledTx != nullptr;
}
static bool ledReconfigure(uint8_t pin) { ledPin = pin; ledChan = &ledChanDummy; return true; }
static bool ledWait() { return ledChan != nullptr; }
static uint8_t *ledBegin() { return ledChan ? ledTx : nullptr; }
static bool ledSend(uint16_t) { return ledChan != nullptr; }
static bool ledShow(const uint8_t *grb, uint16_t n) {
  uint8_t *out = ledBegin();
  if (!out || !grb) return false;
  if (n > ledMax) n = ledMax;
  memcpy(out, grb, (size_t)n * 3);
  return true;
}
static uint32_t ledFrameUs() { return 0; }
