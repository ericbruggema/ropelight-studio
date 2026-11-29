// Simulatie (WebAssembly): vervanger van de Arduino-kern voor de ESP32.
// Alleen wat de firmware van KerstmanLeds echt gebruikt. Tijd is virtueel: sim_main.cpp
// zet hem vooruit per beeld (Sim.frame(ms)), zodat de animaties precies zo rekenen als op de ESP.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>
#include <algorithm>
#include <functional>

using std::min;
using std::max;

#define PROGMEM
#define IRAM_ATTR
#define RTC_NOINIT_ATTR
#define PGM_P const char *
#define F(s) (s)
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define memcpy_P memcpy
#define strlen_P strlen
#define ESP_ARDUINO_VERSION_MAJOR 3
#define ESP_ARDUINO_VERSION_MINOR 0
#define ESP_ARDUINO_VERSION_PATCH 0

#define PI 3.1415926535897932384626433832795
#define HALF_PI 1.5707963267948966192313216916398
#define TWO_PI 6.283185307179586476925286766559
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105
#define radians(deg) ((deg) * DEG_TO_RAD)
#define degrees(rad) ((rad) * RAD_TO_DEG)
#define sq(x) ((x) * (x))
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#define bitSet(value, bit) ((value) |= (1UL << (bit)))
#define bitClear(value, bit) ((value) &= ~(1UL << (bit)))
#define HEX 16
#define DEC 10
#define BIN 2

typedef bool boolean;
typedef uint8_t byte;
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1

// ---- virtuele tijd (sim_main.cpp)
extern uint64_t g_simUs;
static inline uint32_t millis() { return (uint32_t)(g_simUs / 1000); }
static inline uint32_t micros() { return (uint32_t)g_simUs; }
static inline int64_t esp_timer_get_time() { return (int64_t)g_simUs; }
static inline void delay(uint32_t) {}            // niet echt wachten: de tijd loopt per beeld
static inline void delayMicroseconds(uint32_t) {}
static inline void yield() {}

// ---- willekeur (xorshift, zaad uit JS)
extern uint32_t g_simRand;
static inline uint32_t esp_random() {
  uint32_t x = g_simRand;
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  return g_simRand = x;
}
static inline long random(long howbig) { return howbig <= 0 ? 0 : (long)(esp_random() % (uint32_t)howbig); }
static inline long random(long howsmall, long howbig) { return howsmall >= howbig ? howsmall : howsmall + random(howbig - howsmall); }
static inline void randomSeed(unsigned long s) { if (s) g_simRand = (uint32_t)s; }
static inline long map(long x, long in_min, long in_max, long out_min, long out_max) {
  return in_max == in_min ? out_min : (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// ---- Arduino String (binair veilig: lengte wordt bijgehouden)
class String {
  char *buf = nullptr;
  unsigned len = 0, cap = 0;
  bool grow(unsigned n) {
    if (n <= cap && buf) return true;
    unsigned c = cap ? cap : 16;
    while (c < n) c *= 2;
    char *nb = (char *)realloc(buf, c + 1);
    if (!nb) return false;
    if (!buf) nb[0] = 0;
    buf = nb; cap = c;
    return true;
  }
  void setNum(long long v, int base) {
    char t[72]; int k = 0; bool neg = v < 0 && base == 10;
    unsigned long long u = neg ? (unsigned long long)(-v) : (unsigned long long)v;
    if (base < 2 || base > 36) base = 10;
    do { int d = u % base; t[k++] = d < 10 ? '0' + d : 'a' + d - 10; u /= base; } while (u);
    if (neg) t[k++] = '-';
    char o[72]; for (int i = 0; i < k; i++) o[i] = t[k - 1 - i];
    copy(o, k);
  }
  void setUNum(unsigned long long u, int base) {
    char t[72]; int k = 0;
    if (base < 2 || base > 36) base = 10;
    do { int d = u % base; t[k++] = d < 10 ? '0' + d : 'a' + d - 10; u /= base; } while (u);
    char o[72]; for (int i = 0; i < k; i++) o[i] = t[k - 1 - i];
    copy(o, k);
  }
  void setFloat(double v, int dec) { char t[64]; int n = snprintf(t, sizeof(t), "%.*f", dec, v); copy(t, n); }
 public:
  String() {}
  String(const char *s) { if (s) copy(s, strlen(s)); }
  String(const char *s, unsigned n) { if (s) copy(s, n); }
  String(const String &o) { copy(o.buf, o.len); }
  String(String &&o) noexcept : buf(o.buf), len(o.len), cap(o.cap) { o.buf = nullptr; o.len = o.cap = 0; }
  explicit String(char c) { copy(&c, 1); }
  String(unsigned char v, unsigned char base = 10) { setUNum(v, base); }
  String(int v, unsigned char base = 10) { if (base == 10) setNum(v, 10); else setUNum((unsigned)v, base); }
  String(unsigned int v, unsigned char base = 10) { setUNum(v, base); }
  String(long v, unsigned char base = 10) { if (base == 10) setNum(v, 10); else setUNum((unsigned long)v, base); }
  String(unsigned long v, unsigned char base = 10) { setUNum(v, base); }
  String(long long v, unsigned char base = 10) { setNum(v, base); }
  String(unsigned long long v, unsigned char base = 10) { setUNum(v, base); }
  String(short v) { setNum(v, 10); }
  String(unsigned short v) { setUNum(v, 10); }
  String(float v, unsigned char dec = 2) { setFloat(v, dec); }
  String(double v, unsigned char dec = 2) { setFloat(v, dec); }
  ~String() { free(buf); }

  String &copy(const char *s, unsigned n) {
    if (!grow(n)) { len = 0; return *this; }
    if (n) memmove(buf, s, n);
    buf[n] = 0; len = n;
    return *this;
  }
  String &operator=(const String &o) { if (this != &o) copy(o.buf, o.len); return *this; }
  String &operator=(String &&o) noexcept {
    if (this != &o) { free(buf); buf = o.buf; len = o.len; cap = o.cap; o.buf = nullptr; o.len = o.cap = 0; }
    return *this;
  }
  String &operator=(const char *s) { if (s) copy(s, strlen(s)); else { len = 0; if (buf) buf[0] = 0; } return *this; }

  bool reserve(unsigned n) { return grow(n); }
  unsigned length() const { return len; }
  bool isEmpty() const { return len == 0; }
  const char *c_str() const { return buf ? buf : ""; }
  char *begin() { return buf; }
  char *end() { return buf + len; }
  const char *begin() const { return buf; }
  const char *end() const { return buf + len; }

  bool concat(const char *s, unsigned n) {
    if (!n) return true;
    if (!grow(len + n)) return false;
    memmove(buf + len, s, n);
    len += n; buf[len] = 0;
    return true;
  }
  bool concat(const String &s) { return concat(s.c_str(), s.len); }
  bool concat(const char *s) { return s ? concat(s, strlen(s)) : false; }
  bool concat(char c) { return concat(&c, 1); }
  String &operator+=(const String &s) { concat(s); return *this; }
  String &operator+=(const char *s) { concat(s); return *this; }
  String &operator+=(char c) { concat(c); return *this; }
  String &operator+=(signed char v) { concat(String((int)v)); return *this; }
  String &operator+=(unsigned char v) { concat(String(v)); return *this; }
  String &operator+=(short v) { concat(String((int)v)); return *this; }
  String &operator+=(unsigned short v) { concat(String((unsigned)v)); return *this; }
  String &operator+=(int v) { concat(String(v)); return *this; }
  String &operator+=(unsigned int v) { concat(String(v)); return *this; }
  String &operator+=(long v) { concat(String(v)); return *this; }
  String &operator+=(unsigned long v) { concat(String(v)); return *this; }
  String &operator+=(long long v) { concat(String(v)); return *this; }
  String &operator+=(unsigned long long v) { concat(String(v)); return *this; }
  String &operator+=(float v) { concat(String(v)); return *this; }
  String &operator+=(double v) { concat(String(v)); return *this; }

  char charAt(unsigned i) const { return i < len ? buf[i] : 0; }
  char operator[](unsigned i) const { return i < len ? buf[i] : 0; }
  char &operator[](unsigned i) { static char dummy; if (i >= len) { dummy = 0; return dummy; } return buf[i]; }
  void setCharAt(unsigned i, char c) { if (i < len) buf[i] = c; }

  int compareTo(const String &s) const {
    unsigned n = len < s.len ? len : s.len;
    int r = n ? memcmp(c_str(), s.c_str(), n) : 0;
    return r ? r : (int)len - (int)s.len;
  }
  bool equals(const String &s) const { return len == s.len && (!len || memcmp(buf, s.buf, len) == 0); }
  bool equals(const char *s) const { return s ? (strlen(s) == len && (!len || memcmp(buf, s, len) == 0)) : len == 0; }
  bool equalsIgnoreCase(const String &s) const {
    if (len != s.len) return false;
    for (unsigned i = 0; i < len; i++) if (tolower((unsigned char)buf[i]) != tolower((unsigned char)s.buf[i])) return false;
    return true;
  }
  bool operator==(const String &s) const { return equals(s); }
  bool operator==(const char *s) const { return equals(s); }
  bool operator!=(const String &s) const { return !equals(s); }
  bool operator!=(const char *s) const { return !equals(s); }
  bool operator<(const String &s) const { return compareTo(s) < 0; }
  bool operator>(const String &s) const { return compareTo(s) > 0; }

  bool startsWith(const String &p, unsigned off = 0) const {
    return off + p.len <= len && (!p.len || memcmp(buf + off, p.buf, p.len) == 0);
  }
  bool endsWith(const String &p) const { return p.len <= len && (!p.len || memcmp(buf + len - p.len, p.buf, p.len) == 0); }

  int indexOf(char c, unsigned from = 0) const {
    for (unsigned i = from; i < len; i++) if (buf[i] == c) return i;
    return -1;
  }
  int indexOf(const String &s, unsigned from = 0) const {
    if (!s.len) return from <= len ? (int)from : -1;
    for (unsigned i = from; i + s.len <= len; i++) if (memcmp(buf + i, s.buf, s.len) == 0) return i;
    return -1;
  }
  int indexOf(const char *s, unsigned from = 0) const { return indexOf(String(s), from); }
  int lastIndexOf(char c) const { for (int i = (int)len - 1; i >= 0; i--) if (buf[i] == c) return i; return -1; }
  int lastIndexOf(char c, unsigned from) const {
    for (int i = (int)(from < len ? from : len - 1); i >= 0; i--) if (buf[i] == c) return i;
    return -1;
  }
  int lastIndexOf(const String &s) const {
    if (s.len > len) return -1;
    for (int i = (int)(len - s.len); i >= 0; i--) if (!s.len || memcmp(buf + i, s.buf, s.len) == 0) return i;
    return -1;
  }

  String substring(unsigned from) const { return substring(from, len); }
  String substring(unsigned from, unsigned to) const {
    if (from > to) { unsigned t = from; from = to; to = t; }
    if (from >= len) return String();
    if (to > len) to = len;
    return String(buf + from, to - from);
  }

  void replace(char a, char b) { for (unsigned i = 0; i < len; i++) if (buf[i] == a) buf[i] = b; }
  void replace(const String &a, const String &b) {
    if (!a.len || !len) return;
    String o; o.reserve(len);
    unsigned i = 0;
    while (i < len) {
      if (i + a.len <= len && memcmp(buf + i, a.buf, a.len) == 0) { o.concat(b); i += a.len; }
      else { o.concat(buf[i]); i++; }
    }
    *this = static_cast<String &&>(o);
  }
  void remove(unsigned index) { if (index < len) { len = index; buf[len] = 0; } }
  void remove(unsigned index, unsigned count) {
    if (index >= len) return;
    if (count > len - index) count = len - index;
    memmove(buf + index, buf + index + count, len - index - count);
    len -= count; buf[len] = 0;
  }
  void toLowerCase() { for (unsigned i = 0; i < len; i++) buf[i] = tolower((unsigned char)buf[i]); }
  void toUpperCase() { for (unsigned i = 0; i < len; i++) buf[i] = toupper((unsigned char)buf[i]); }
  void trim() {
    if (!len) return;
    unsigned a = 0, b = len;
    while (a < b && isspace((unsigned char)buf[a])) a++;
    while (b > a && isspace((unsigned char)buf[b - 1])) b--;
    if (a) memmove(buf, buf + a, b - a);
    len = b - a; buf[len] = 0;
  }
  long toInt() const { return len ? atol(buf) : 0; }
  float toFloat() const { return len ? (float)atof(buf) : 0; }
  double toDouble() const { return len ? atof(buf) : 0; }
  void getBytes(unsigned char *out, unsigned n, unsigned index = 0) const {
    if (!n || !out) return;
    unsigned k = 0;
    for (unsigned i = index; i < len && k + 1 < n; i++) out[k++] = buf[i];
    out[k] = 0;
  }
  void toCharArray(char *out, unsigned n, unsigned index = 0) const { getBytes((unsigned char *)out, n, index); }
};

template <typename T> static inline String operator+(const String &a, const T &b) { String r(a); r += b; return r; }
static inline String operator+(const char *a, const String &b) { String r(a); r += b; return r; }
static inline String operator+(char a, const String &b) { String r(a); r += b; return r; }
static inline bool operator==(const char *a, const String &b) { return b.equals(a); }

// ---- seriële poort: tekst gaat naar de JS-console (alleen als dat aanstaat)
void simConsole(const char *s, size_t n);
class SimSerial {
 public:
  void begin(unsigned long) {}
  explicit operator bool() const { return true; }
  int available() { return 0; }
  int read() { return -1; }
  size_t print(const char *s) { simConsole(s, strlen(s)); return strlen(s); }
  size_t print(const String &s) { return print(s.c_str()); }
  size_t println(const char *s = "") { print(s); print("\n"); return strlen(s) + 1; }
  size_t println(const String &s) { return println(s.c_str()); }
  size_t printf(const char *fmt, ...) {
    char b[256]; va_list ap; va_start(ap, fmt); int n = vsnprintf(b, sizeof(b), fmt, ap); va_end(ap);
    print(b); return n;
  }
  void flush() {}
};
extern SimSerial Serial;

// ---- ESP
class SimESP {
 public:
  void restart() {}
  uint32_t getFreeHeap() { return 160000; }
  uint32_t getMaxAllocHeap() { return 110000; }
  uint32_t getHeapSize() { return 300000; }
  uint32_t getMinFreeHeap() { return 150000; }
  uint32_t getSketchSize() { return 0; }
  uint32_t getFreeSketchSpace() { return 0; }
  uint32_t getFlashChipSize() { return 4194304; }
  uint32_t getFlashChipSpeed() { return 80000000; }
  uint32_t getCpuFreqMHz() { return 0; }
  uint8_t getChipRevision() { return 0; }
  const char *getChipModel() { return "simulatie (WebAssembly)"; }
  uint8_t getChipCores() { return 1; }
};
extern SimESP ESP;

typedef enum {
  ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT,
  ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT, ESP_RST_SDIO
} esp_reset_reason_t;
static inline esp_reset_reason_t esp_reset_reason() { return ESP_RST_SW; }
static inline const char *esp_err_to_name(esp_err_t) { return "sim"; }
static inline float temperatureRead() { return 0; }

// ---- tijd van de browser (lokale tijd); false = geen tijd
bool getLocalTime(struct tm *info, uint32_t ms = 5000);
static inline void configTzTime(const char *, const char *, const char * = nullptr, const char * = nullptr) {}

// ---- FreeRTOS (alleen voor de debug-cijfers)
typedef void *TaskHandle_t;
static inline uint32_t uxTaskGetStackHighWaterMark(TaskHandle_t) { return 0; }
