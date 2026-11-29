// Simulatie: de pixelbuffer van Adafruit_NeoPixel, met dezelfde rekenregels (helderheid,
// ColorHSV, gamma) als de echte bibliotheek (1.15), zodat het beeld bit voor bit gelijk is.
// show() doet niets: versturen bestaat niet in de simulatie.
#pragma once
#include <Arduino.h>

#define NEO_GRB ((1 << 6) | (1 << 4) | (0 << 2) | (2))
#define NEO_RGB ((0 << 6) | (0 << 4) | (1 << 2) | (2))
#define NEO_KHZ800 0x0000
typedef uint16_t neoPixelType;

static const uint8_t _NeoPixelGammaTable[256] = {
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   1,   1,   1,   1,   1,   1,
    1,   1,   1,   1,   1,   1,   2,   2,   2,   2,   2,   2,   2,   2,   3,
    3,   3,   3,   3,   3,   4,   4,   4,   4,   5,   5,   5,   5,   5,   6,
    6,   6,   6,   7,   7,   7,   8,   8,   8,   9,   9,   9,   10,  10,  10,
    11,  11,  11,  12,  12,  13,  13,  13,  14,  14,  15,  15,  16,  16,  17,
    17,  18,  18,  19,  19,  20,  20,  21,  21,  22,  22,  23,  24,  24,  25,
    25,  26,  27,  27,  28,  29,  29,  30,  31,  31,  32,  33,  34,  34,  35,
    36,  37,  38,  38,  39,  40,  41,  42,  42,  43,  44,  45,  46,  47,  48,
    49,  50,  51,  52,  53,  54,  55,  56,  57,  58,  59,  60,  61,  62,  63,
    64,  65,  66,  68,  69,  70,  71,  72,  73,  75,  76,  77,  78,  80,  81,
    82,  84,  85,  86,  88,  89,  90,  92,  93,  94,  96,  97,  99,  100, 102,
    103, 105, 106, 108, 109, 111, 112, 114, 115, 117, 119, 120, 122, 124, 125,
    127, 129, 130, 132, 134, 136, 137, 139, 141, 143, 145, 146, 148, 150, 152,
    154, 156, 158, 160, 162, 164, 166, 168, 170, 172, 174, 176, 178, 180, 182,
    184, 186, 188, 191, 193, 195, 197, 199, 202, 204, 206, 209, 211, 213, 215,
    218, 220, 223, 225, 227, 230, 232, 235, 237, 240, 242, 245, 247, 250, 252,
    255};

static const uint8_t _NeoPixelSineTable[256] = {
    128, 131, 134, 137, 140, 143, 146, 149, 152, 155, 158, 162, 165, 167, 170,
    173, 176, 179, 182, 185, 188, 190, 193, 196, 198, 201, 203, 206, 208, 211,
    213, 215, 218, 220, 222, 224, 226, 228, 230, 232, 234, 235, 237, 238, 240,
    241, 243, 244, 245, 246, 248, 249, 250, 250, 251, 252, 253, 253, 254, 254,
    254, 255, 255, 255, 255, 255, 255, 255, 254, 254, 254, 253, 253, 252, 251,
    250, 250, 249, 248, 246, 245, 244, 243, 241, 240, 238, 237, 235, 234, 232,
    230, 228, 226, 224, 222, 220, 218, 215, 213, 211, 208, 206, 203, 201, 198,
    196, 193, 190, 188, 185, 182, 179, 176, 173, 170, 167, 165, 162, 158, 155,
    152, 149, 146, 143, 140, 137, 134, 131, 128, 124, 121, 118, 115, 112, 109,
    106, 103, 100, 97,  93,  90,  88,  85,  82,  79,  76,  73,  70,  67,  65,
    62,  59,  57,  54,  52,  49,  47,  44,  42,  40,  37,  35,  33,  31,  29,
    27,  25,  23,  21,  20,  18,  17,  15,  14,  12,  11,  10,  9,   7,   6,
    5,   5,   4,   3,   2,   2,   1,   1,   1,   0,   0,   0,   0,   0,   0,
    0,   1,   1,   1,   2,   2,   3,   4,   5,   5,   6,   7,   9,   10,  11,
    12,  14,  15,  17,  18,  20,  21,  23,  25,  27,  29,  31,  33,  35,  37,
    40,  42,  44,  47,  49,  52,  54,  57,  59,  62,  65,  67,  70,  73,  76,
    79,  82,  85,  88,  90,  93,  97,  100, 103, 106, 109, 112, 115, 118, 121,
    124};

class Adafruit_NeoPixel {
  uint16_t numLEDs = 0, numBytes = 0;
  uint8_t brightness = 0;
  uint8_t *pixels = nullptr;
  uint8_t rOffset = 1, gOffset = 0, bOffset = 2;     // NEO_GRB
 public:
  Adafruit_NeoPixel(uint16_t n, int16_t = 6, neoPixelType = NEO_GRB + NEO_KHZ800) { updateLength(n); }
  Adafruit_NeoPixel() {}
  ~Adafruit_NeoPixel() { free(pixels); }
  void begin() {}
  void show() {}
  bool canShow() { return true; }
  void updateLength(uint16_t n) {
    free(pixels);
    numBytes = n * 3;
    if ((pixels = (uint8_t *)malloc(numBytes ? numBytes : 1))) { memset(pixels, 0, numBytes); numLEDs = n; }
    else numLEDs = numBytes = 0;
  }
  void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b) {
    if (n >= numLEDs) return;
    if (brightness) { r = (r * brightness) >> 8; g = (g * brightness) >> 8; b = (b * brightness) >> 8; }
    uint8_t *p = &pixels[n * 3];
    p[rOffset] = r; p[gOffset] = g; p[bOffset] = b;
  }
  void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b, uint8_t) { setPixelColor(n, r, g, b); }
  void setPixelColor(uint16_t n, uint32_t c) { setPixelColor(n, (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c); }
  void fill(uint32_t c = 0, uint16_t first = 0, uint16_t count = 0) {
    if (first >= numLEDs) return;
    uint16_t end;
    if (count == 0) end = numLEDs;
    else { end = first + count; if (end > numLEDs) end = numLEDs; }
    for (uint16_t i = first; i < end; i++) setPixelColor(i, c);
  }
  void setBrightness(uint8_t b) {
    uint8_t newBrightness = b + 1;
    if (newBrightness != brightness) {
      uint8_t c, *ptr = pixels, oldBrightness = brightness - 1;
      uint16_t scale;
      if (oldBrightness == 0) scale = 0;
      else if (b == 255) scale = 65535 / oldBrightness;
      else scale = (((uint16_t)newBrightness << 8) - 1) / oldBrightness;
      for (uint16_t i = 0; i < numBytes; i++) { c = *ptr; *ptr++ = (c * scale) >> 8; }
      brightness = newBrightness;
    }
  }
  uint8_t getBrightness() const { return brightness - 1; }
  void clear() { if (pixels) memset(pixels, 0, numBytes); }
  uint8_t *getPixels() const { return pixels; }
  uint16_t numPixels() const { return numLEDs; }
  uint32_t getPixelColor(uint16_t n) const {
    if (n >= numLEDs) return 0;
    uint8_t *p = &pixels[n * 3];
    if (brightness)
      return (((uint32_t)(p[rOffset] << 8) / brightness) << 16) | (((uint32_t)(p[gOffset] << 8) / brightness) << 8) |
             ((uint32_t)(p[bOffset] << 8) / brightness);
    return ((uint32_t)p[rOffset] << 16) | ((uint32_t)p[gOffset] << 8) | (uint32_t)p[bOffset];
  }
  static uint8_t sine8(uint8_t x) { return _NeoPixelSineTable[x]; }
  static uint8_t gamma8(uint8_t x) { return _NeoPixelGammaTable[x]; }
  static uint32_t Color(uint8_t r, uint8_t g, uint8_t b) { return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b; }
  static uint32_t Color(uint8_t r, uint8_t g, uint8_t b, uint8_t w) { return ((uint32_t)w << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b; }
  static uint32_t gamma32(uint32_t x) {
    uint8_t *y = (uint8_t *)&x;
    for (uint8_t i = 0; i < 4; i++) y[i] = gamma8(y[i]);
    return x;
  }
  static uint32_t ColorHSV(uint16_t hue, uint8_t sat = 255, uint8_t val = 255) {
    uint8_t r, g, b;
    hue = (hue * 1530L + 32768) / 65536;
    if (hue < 510) { b = 0; if (hue < 255) { r = 255; g = hue; } else { r = 510 - hue; g = 255; } }
    else if (hue < 1020) { r = 0; if (hue < 765) { g = 255; b = hue - 510; } else { g = 1020 - hue; b = 255; } }
    else if (hue < 1530) { g = 0; if (hue < 1275) { r = hue - 1020; b = 255; } else { r = 255; b = 1530 - hue; } }
    else { r = 255; g = b = 0; }
    uint32_t v1 = 1 + val;
    uint16_t s1 = 1 + sat;
    uint8_t s2 = 255 - sat;
    return ((((((r * s1) >> 8) + s2) * v1) & 0xff00) << 8) | (((((g * s1) >> 8) + s2) * v1) & 0xff00) |
           (((((b * s1) >> 8) + s2) * v1) >> 8);
  }
};
