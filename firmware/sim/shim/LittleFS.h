// Simulatie: bestanden in het geheugen (profielbestanden /pN.txt, afbeeldingen /imgN.bin).
#pragma once
#include <Arduino.h>

struct SimFileData { String path, data; bool used = false; };
#define SIM_MAX_FILES 20
extern SimFileData g_simFiles[SIM_MAX_FILES];

class File {
  SimFileData *f = nullptr;
  bool wr = false;
  size_t pos = 0;
 public:
  File() {}
  File(SimFileData *d, bool write) : f(d), wr(write) {}
  explicit operator bool() const { return f != nullptr; }
  void close() { f = nullptr; }
  size_t print(const String &s) { if (!f || !wr) return 0; f->data += s; return s.length(); }
  size_t print(const char *s) { return print(String(s)); }
  size_t write(const uint8_t *b, size_t n) { if (!f || !wr) return 0; f->data.concat((const char *)b, n); return n; }
  int available() { return f ? (int)(f->data.length() - pos) : 0; }
  int read() { return f && pos < f->data.length() ? (uint8_t)f->data[pos++] : -1; }
  size_t readBytes(char *buf, size_t n) {
    if (!f) return 0;
    size_t k = 0;
    while (k < n && pos < f->data.length()) buf[k++] = f->data[pos++];
    return k;
  }
  String readString() { if (!f) return String(); String s = f->data.substring(pos); pos = f->data.length(); return s; }
  String readStringUntil(char t) {
    if (!f) return String();
    int e = f->data.indexOf(t, pos);
    String s = f->data.substring(pos, e < 0 ? f->data.length() : e);
    pos = e < 0 ? f->data.length() : e + 1;
    return s;
  }
  size_t size() const { return f ? f->data.length() : 0; }
  bool seek(size_t p) { if (!f || p > f->data.length()) return false; pos = p; return true; }
};

class SimLittleFS {
  SimFileData *find(const String &p) { for (auto &f : g_simFiles) if (f.used && f.path == p) return &f; return nullptr; }
 public:
  bool begin(bool = false) { return true; }
  bool exists(const String &p) { return find(p) != nullptr; }
  bool remove(const String &p) { SimFileData *f = find(p); if (!f) return false; f->used = false; f->data = String(); return true; }
  bool rename(const String &a, const String &b) {
    SimFileData *f = find(a);
    if (!f) return false;
    remove(b);
    f->path = b;
    return true;
  }
  File open(const String &p, const char *mode) {
    SimFileData *f = find(p);
    bool w = mode && (mode[0] == 'w' || mode[0] == 'a');   // "a": aanvullen
    if (w) {
      if (!f) for (auto &x : g_simFiles) if (!x.used) { f = &x; f->used = true; f->path = p; break; }
      if (!f) return File();
      if (mode[0] == 'w') f->data = String();
    }
    return f ? File(f, w) : File();
  }
  size_t usedBytes() { size_t s = 0; for (auto &f : g_simFiles) if (f.used) s += f.data.length(); return s; }
  size_t totalBytes() { return 131072; }
  void clearAll() { for (auto &f : g_simFiles) { f.used = false; f.data = String(); f.path = String(); } }
};
extern SimLittleFS LittleFS;
