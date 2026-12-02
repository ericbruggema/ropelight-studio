// Animatie 110 "afbeelding": een plaatje of (geanimeerde) GIF afspelen, per ontwerp opgeslagen.
//
// De browser (web/image.js) doet het zware werk: plaatje inlezen, over de led-posities van het ontwerp
// leggen, per led de kleur nemen en terugbrengen tot hoogstens 256 kleuren. Hier staat alleen het
// afspelen en de opslag. Bestand /img<ontwerp>.bin (LittleFS), alles little-endian:
//   "RLI1"  u16 leds  u16 beelden  u16 kleuren  u16 0      (kop, 12 bytes)
//   kleuren x RGB                                          (palet)
//   per beeld: u16 duur in ms + leds x kleurnummer
// In het werkgeheugen staan alleen het palet en het huidige beeld (scratch); elk nieuw beeld wordt
// uit het bestand gelezen.
//
// Web-API (i = ontwerp, standaard het actieve):
//   GET    /api/image?i=N           -> {"has":..,"size":..,"leds":..,"frames":..,"colors":..,"max":..}
//   GET    /api/image?i=N&raw=1     -> het bestand zelf (voorbeeld in de browser, simulatie)
//   POST   /api/image?i=N&off=K&size=S   body: stuk als hex-tekst (max 4 KB data). off=0 begint opnieuw;
//                                    is het bestand compleet (off + stuk = S) en klopt het, dan vervangt het het oude
//   DELETE /api/image?i=N
#pragma once

#define IMG_MAX   24576                     // grootste bestand (LittleFS is 128 KB voor alles)
#define IMG_HEAD  12

static uint16_t imgLeds = 0, imgFrames = 0, imgColors = 0, imgCur = 0, imgDelay = 100;
static float    imgT = 0;                  // ms in het huidige beeld
static bool     imgOk = false;
static uint8_t  imgGen = 1, imgGenLoaded = 0;   // nieuw bestand of gewist: opnieuw inlezen
struct ImgBuf { uint8_t pal[256][3]; uint8_t idx[MAX_LEDS]; };

static String imgPath(uint8_t i) { return "/img" + String(i) + ".bin"; }

static uint16_t imgU16(const uint8_t *p) { return p[0] | (p[1] << 8); }

// Kop lezen en controleren; geeft het aantal leds (0 = onbruikbaar)
static uint16_t imgHead(File &f, uint16_t &frames, uint16_t &colors) {
  uint8_t h[IMG_HEAD];
  if (f.readBytes((char *)h, IMG_HEAD) != IMG_HEAD || memcmp(h, "RLI1", 4)) return 0;
  uint16_t n = imgU16(h + 4); frames = imgU16(h + 6); colors = imgU16(h + 8);
  if (!n || n > MAX_LEDS || !frames || !colors || colors > 256) return 0;
  if ((uint32_t)f.size() != IMG_HEAD + 3UL * colors + (uint32_t)frames * (2 + n)) return 0;
  return n;
}

// Beeld k lezen (duur + kleurnummers)
static bool imgReadFrame(ImgBuf &b, uint16_t k) {
  File f = LittleFS.open(imgPath(profIdx), "r");
  if (!f) return false;
  bool ok = f.seek(IMG_HEAD + 3UL * imgColors + (uint32_t)k * (2 + imgLeds));
  uint8_t d[2];
  ok = ok && f.readBytes((char *)d, 2) == 2 && f.readBytes((char *)b.idx, imgLeds) == imgLeds;
  f.close();
  if (ok) imgDelay = max<uint16_t>(imgU16(d), 10);
  return ok;
}

static bool imgLoad(ImgBuf &b) {
  imgOk = false;
  if (!fsOk || profIdx >= MAX_PROFILES || !LittleFS.exists(imgPath(profIdx))) return false;
  File f = LittleFS.open(imgPath(profIdx), "r");
  if (!f) return false;
  imgLeds = imgHead(f, imgFrames, imgColors);
  bool ok = imgLeds && f.readBytes((char *)b.pal, 3 * imgColors) == 3 * imgColors;
  f.close();
  imgCur = 0; imgT = 0;
  return imgOk = ok && imgReadFrame(b, 0);
}

static void animImage() {
  static ImgBuf *bP = nullptr;
  if (!scratch(bP)) return;
  ImgBuf &b = *bP;
  if (animFresh || imgGenLoaded != imgGen) { imgGenLoaded = imgGen; imgLoad(b); }
  float bri = Ps(1, 100), fade = Ps(2, 0);
  if (!imgOk) {                                       // nog geen afbeelding: zachte, langzame kleurvlakken
    float t = tsec();
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float r, g, bl, v = 0.25f + 0.12f * fastSin(t * 0.7f + posX(i) * 0.03f);
      hsvF(hueOf((posX(i) + posY(i)) * 90.0f + t * 1500), r, g, bl, 140);
      fbSet(i, r * v * bri, g * v * bri, bl * v * bri);
    }
    fbPush();
    return;
  }
  if (imgFrames > 1) {
    imgT += animDt * 1000 * powf(4, Ps(0, 50) * 2 - 1);  // snelheid 0.25x .. 4x
    bool loop = Pb(3, true), moved = false;
    for (uint8_t n = 0; imgT >= imgDelay && n < 8; n++) {   // te ver achter: niet alles inhalen
      if (imgCur + 1 >= imgFrames && !loop) { imgT = 0; break; }
      imgT -= imgDelay;
      imgCur = imgCur + 1 >= imgFrames ? 0 : imgCur + 1;
      if (!imgReadFrame(b, imgCur)) { imgOk = false; break; }
      moved = true;
    }
    if (imgT >= imgDelay && moved) imgT = 0;
  }
  // overvloeien: zacht naar het nieuwe beeld, in ~fade x de duur van het beeld
  float k = fade > 0.01f && !animFresh ? 1 - expf(-animDt * 1000 * 3 / (fade * imgDelay)) : 1;
  uint16_t n = min<uint16_t>(NUM_LEDS, imgLeds);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t ci = i < n ? b.idx[i] : 0;
    const uint8_t *c = b.pal[ci < imgColors ? ci : 0];
    for (uint8_t j = 0; j < 3; j++) {
      int d = (i < n ? (int)(c[j] * bri + 0.5f) : 0) - fb[i][j], s = (int)(d * k);
      fb[i][j] += s || !d ? s : (d > 0 ? 1 : -1);
    }
  }
  fbPush();
}

static int imgArgIdx() {
  int i = server.hasArg("i") ? server.arg("i").toInt() : profIdx;
  return i >= 0 && i < MAX_PROFILES && (i == profIdx || profileExists(i)) ? i : -1;
}
static size_t imgFileSize(const String &p) {
  if (!LittleFS.exists(p)) return 0;
  File f = LittleFS.open(p, "r");
  size_t s = f ? f.size() : 0;
  f.close();
  return s;
}
// Zoveel bytes mag een afbeelding voor ontwerp i zijn (vrije ruimte + het oude bestand, met marge)
static size_t imgRoom(uint8_t i) {
  long fr = (long)LittleFS.totalBytes() - (long)LittleFS.usedBytes() + (long)imgFileSize(imgPath(i)) - 12288;
  return fr < 0 ? 0 : min<size_t>(IMG_MAX, fr);
}
static void imgSendInfo(uint8_t i) {
  String j = "{\"has\":";
  File f;
  if (LittleFS.exists(imgPath(i))) f = LittleFS.open(imgPath(i), "r");
  uint16_t fr = 0, co = 0, n = f ? imgHead(f, fr, co) : 0;
  j += n ? "true" : "false";
  if (n) j += ",\"size\":" + String(f.size()) + ",\"leds\":" + n + ",\"frames\":" + fr + ",\"colors\":" + co;
  f.close();
  j += ",\"max\":" + String(imgRoom(i)) + "}";
  server.send(200, "application/json", j);
}
static int imgHex(char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; }

static void imageWeb() {
  server.on("/api/image", HTTP_ANY, [] {
    int i = imgArgIdx();
    if (!fsOk || i < 0) { server.send(404, "text/plain", "ontwerp bestaat niet"); return; }
    String path = imgPath(i), tmp = "/img" + String(i) + ".tmp";
    HTTPMethod m = server.method();
    if (m == HTTP_DELETE) {
      if (LittleFS.exists(path)) LittleFS.remove(path);
      imgGen++;
      imgSendInfo(i);
      return;
    }
    if (m != HTTP_POST) {
      if (!server.hasArg("raw")) { imgSendInfo(i); return; }
      File f;
      if (LittleFS.exists(path)) f = LittleFS.open(path, "r");
      if (!f) { server.send(404, "text/plain", "geen afbeelding"); return; }
      server.setContentLength(f.size());
      server.send(200, "application/octet-stream", "");
      char buf[512];
      size_t r;
      while ((r = f.readBytes(buf, sizeof buf)) > 0) server.sendContent(buf, r);
      f.close();
      return;
    }
    // POST: een stuk als hex-tekst
    const String &hx = server.hasArg("plain") ? server.arg("plain") : server.arg("d");
    size_t off = server.arg("off").toInt(), size = server.arg("size").toInt(), len = hx.length() / 2;
    if (size < IMG_HEAD || len > 4096 || off + len > size) { server.send(400, "text/plain", "verkeerd stuk"); return; }
    if (!off && size > imgRoom(i)) { server.send(413, "text/plain", "te groot: max " + String(imgRoom(i)) + " bytes"); return; }
    if (off != (off ? imgFileSize(tmp) : 0)) { server.send(409, "text/plain", "verkeerde volgorde, begin opnieuw"); return; }
    File f = LittleFS.open(tmp, off ? "a" : "w");
    if (!f) { server.send(500, "text/plain", "kan niet schrijven"); return; }
    uint8_t buf[256];
    size_t k = 0, put = 0;
    for (size_t p = 0; p < len; p++) {
      int a = imgHex(hx[2 * p]), b = imgHex(hx[2 * p + 1]);
      if (a < 0 || b < 0) break;
      buf[k++] = a << 4 | b;
      if (k == sizeof buf || p + 1 == len) { put += f.write(buf, k); k = 0; }
    }
    f.close();
    if (put != len) { LittleFS.remove(tmp); server.send(400, "text/plain", "schrijven mislukt (vol of foute tekens)"); return; }
    if (off + len < size) { server.send(200, "application/json", "{\"got\":" + String(off + len) + "}"); return; }
    f = LittleFS.open(tmp, "r");
    uint16_t fr, co, n = imgHead(f, fr, co);
    f.close();
    if (!n) { LittleFS.remove(tmp); server.send(400, "text/plain", "geen geldige afbeelding"); return; }
    if (LittleFS.exists(path)) LittleFS.remove(path);
    LittleFS.rename(tmp, path);
    imgGen++;
    LOG("afbeelding ontwerp %d: %u beelden, %u kleuren, %u bytes\n", i, fr, co, (unsigned)size);
    imgSendInfo(i);
  });
}
