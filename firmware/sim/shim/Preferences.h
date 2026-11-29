// Simulatie: NVS-instellingen in het geheugen. Wordt bij het openen van een ontwerp gevuld
// met de back-up van de echte kerstman (opties, favorieten, show-lijst), zodat animaties en
// favorieten er hetzelfde uitzien.
#pragma once
#include <Arduino.h>

class Preferences {
  enum { MAX_KEYS = 160 };
  struct Entry { char key[16]; uint8_t *data; size_t len; };
  Entry e[MAX_KEYS];
  int n = 0;
  int find(const char *k) const { for (int i = 0; i < n; i++) if (!strcmp(e[i].key, k)) return i; return -1; }
  size_t put(const char *k, const void *v, size_t len) {
    if (!k || strlen(k) > 15) return 0;
    int i = find(k);
    if (i < 0) { if (n >= MAX_KEYS) return 0; i = n++; strcpy(e[i].key, k); e[i].data = nullptr; e[i].len = 0; }
    uint8_t *d = (uint8_t *)malloc(len ? len : 1);
    if (!d) return 0;
    if (len) memcpy(d, v, len);
    free(e[i].data); e[i].data = d; e[i].len = len;
    return len;
  }
  template <typename T> T getT(const char *k, T def) const {
    int i = find(k);
    if (i < 0) return def;
    T v = 0; memcpy(&v, e[i].data, e[i].len < sizeof(T) ? e[i].len : sizeof(T));
    return v;
  }
 public:
  Preferences() {}
  bool begin(const char *, bool = false) { return true; }
  void end() {}
  bool clear() { for (int i = 0; i < n; i++) free(e[i].data); n = 0; return true; }
  bool remove(const char *k) {
    int i = find(k);
    if (i < 0) return false;
    free(e[i].data); e[i] = e[--n];
    return true;
  }
  bool isKey(const char *k) const { return find(k) >= 0; }
  size_t putUChar(const char *k, uint8_t v) { return put(k, &v, 1); }
  size_t putChar(const char *k, int8_t v) { return put(k, &v, 1); }
  size_t putUShort(const char *k, uint16_t v) { return put(k, &v, 2); }
  size_t putShort(const char *k, int16_t v) { return put(k, &v, 2); }
  size_t putULong(const char *k, uint32_t v) { return put(k, &v, 4); }
  size_t putLong(const char *k, int32_t v) { return put(k, &v, 4); }
  size_t putUInt(const char *k, uint32_t v) { return put(k, &v, 4); }
  size_t putInt(const char *k, int32_t v) { return put(k, &v, 4); }
  size_t putULong64(const char *k, uint64_t v) { return put(k, &v, 8); }
  size_t putBool(const char *k, bool v) { uint8_t b = v; return put(k, &b, 1); }
  size_t putFloat(const char *k, float v) { return put(k, &v, 4); }
  size_t putString(const char *k, const String &v) { return put(k, v.c_str(), v.length() + 1); }
  size_t putString(const char *k, const char *v) { return put(k, v, strlen(v) + 1); }
  size_t putBytes(const char *k, const void *v, size_t len) { return put(k, v, len); }
  uint8_t getUChar(const char *k, uint8_t d = 0) const { return getT<uint8_t>(k, d); }
  int8_t getChar(const char *k, int8_t d = 0) const { return getT<int8_t>(k, d); }
  uint16_t getUShort(const char *k, uint16_t d = 0) const { return getT<uint16_t>(k, d); }
  int16_t getShort(const char *k, int16_t d = 0) const { return getT<int16_t>(k, d); }
  uint32_t getULong(const char *k, uint32_t d = 0) const { return getT<uint32_t>(k, d); }
  int32_t getLong(const char *k, int32_t d = 0) const { return getT<int32_t>(k, d); }
  uint32_t getUInt(const char *k, uint32_t d = 0) const { return getT<uint32_t>(k, d); }
  int32_t getInt(const char *k, int32_t d = 0) const { return getT<int32_t>(k, d); }
  uint64_t getULong64(const char *k, uint64_t d = 0) const { return getT<uint64_t>(k, d); }
  bool getBool(const char *k, bool d = false) const { return getT<uint8_t>(k, d ? 1 : 0) != 0; }
  float getFloat(const char *k, float d = 0) const { int i = find(k); if (i < 0 || e[i].len != 4) return d; float v; memcpy(&v, e[i].data, 4); return v; }
  String getString(const char *k, const String &d = String()) const {
    int i = find(k);
    if (i < 0) return d;
    size_t l = e[i].len && e[i].data[e[i].len - 1] == 0 ? e[i].len - 1 : e[i].len;
    return String((const char *)e[i].data, l);
  }
  size_t getBytesLength(const char *k) const { int i = find(k); return i < 0 ? 0 : e[i].len; }
  size_t getBytes(const char *k, void *buf, size_t maxLen) const {
    int i = find(k);
    if (i < 0 || e[i].len > maxLen) return 0;          // zoals NVS: past niet = niets
    memcpy(buf, e[i].data, e[i].len);
    return e[i].len;
  }
};
