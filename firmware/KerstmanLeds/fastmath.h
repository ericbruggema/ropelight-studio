// Snelle benaderingen van de wiskundefuncties voor de animaties.
// De ESP32-C3 heeft geen rekenchip voor kommagetallen: sinf/sqrtf/atan2f/powf kosten
// daar tientallen tot honderden microseconden. Met 516 leds per beeld is dat de
// grootste rem op het aantal beelden per seconde. Deze versies zijn ruim nauwkeurig
// genoeg voor licht (fout < 0,1%) en vele malen sneller.
//
// Alleen actief voor de animatiebestanden: zie fastmath_end.h.
#pragma once

#define FM_SIN_N 512                                   // punten per hele cirkel
static float fmSinTab[FM_SIN_N + 1];

static void fastMathInit() {
  for (int k = 0; k <= FM_SIN_N; k++) fmSinTab[k] = sin(k * 6.283185307179586 / FM_SIN_N);
}

static inline float fastSin(float x) {
  float p = x * (FM_SIN_N / 6.2831853f);
  if (p > 2.0e9f || p < -2.0e9f) p = fmodf(p, (float)FM_SIN_N);   // heel grote hoeken
  int32_t i = (int32_t)p;
  if (p < i) i--;                                      // naar beneden afronden (ook negatief)
  float f = p - i;
  i &= FM_SIN_N - 1;
  return fmSinTab[i] + (fmSinTab[i + 1] - fmSinTab[i]) * f;
}
static inline float fastCos(float x) { return fastSin(x + 1.5707963f); }

static inline float fastSqrt(float x) {                // via 1/wortel met 2 Newton-stappen
  if (x <= 0) return 0;
  union { float f; uint32_t u; } v = {x};
  v.u = 0x5f3759df - (v.u >> 1);
  float y = v.f;
  y = y * (1.5f - 0.5f * x * y * y);
  y = y * (1.5f - 0.5f * x * y * y);
  return x * y;
}
static inline float fastHypot(float a, float b) { return fastSqrt(a * a + b * b); }

static inline float fastAtan2(float y, float x) {     // fout < 0,0015 rad
  float ax = fabsf(x), ay = fabsf(y);
  if (ax == 0 && ay == 0) return 0;
  float a = ax > ay ? ay / ax : ax / ay, s = a * a;
  float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
  if (ay > ax) r = 1.57079637f - r;
  if (x < 0) r = 3.14159274f - r;
  return y < 0 ? -r : r;
}

static inline float fastLog2(float x) {                // x > 0
  union { float f; uint32_t u; } v = {x};
  float e = (float)((int32_t)((v.u >> 23) & 255) - 128);
  v.u = (v.u & 0x007FFFFF) | 0x3F800000;              // mantisse 1..2
  float m = v.f;
  return e + ((-0.34484843f * m + 2.02466578f) * m - 0.67487759f);
}
static inline float fastExp2(float p) {
  if (p < -126) return 0;
  if (p > 127) p = 127;
  int32_t w = (int32_t)p; if (p < w) w--;
  float z = p - w;
  float f = 1 + z * (0.6960656f + z * (0.2244022f + z * 0.0794133f));   // 2^z op 0..1
  union { float f; uint32_t u; } v = {f};
  v.u += (uint32_t)w << 23;
  return v.f;
}
static inline float fastPow(float a, float b) {
  if (a <= 0) return b == 0 ? 1 : 0;
  return fastExp2(b * fastLog2(a));
}
static inline float fastExp(float x) { return fastExp2(x * 1.44269504f); }

// Vanaf hier gebruiken de animaties de snelle versies
#define sinf   fastSin
#define cosf   fastCos
#define sqrtf  fastSqrt
#define hypotf fastHypot
#define atan2f fastAtan2
#define powf   fastPow
#define expf   fastExp
// Arduino's PI/TWO_PI zijn 'double': dat maakt elke berekening nog trager
#pragma push_macro("PI")
#pragma push_macro("TWO_PI")
#pragma push_macro("HALF_PI")
#undef PI
#undef TWO_PI
#undef HALF_PI
#define PI      3.14159265f
#define TWO_PI  6.28318531f
#define HALF_PI 1.57079633f
