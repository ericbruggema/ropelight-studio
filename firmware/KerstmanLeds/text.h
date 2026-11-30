// Animatie 89: tekstscroller. Eigen 5x7-lettertype (font5x7.h, gemaakt door tools/make_font.py).
// 8 teksten per ontwerp (regels "text=k|..." in het ontwerpbestand, max TXT_MAX bytes); optie 8 kiest welke.
// Tekst 1 zonder eigen regel: de oude NVS "txt", anders de standaardtekst. Met | scheid je teksten die om de beurt komen.
// Vervangers: %tijd% %datum% %dag% %maand% %jaar% %kerst% %nieuwjaar% %naam% %hart% %ster% %boom% %temp% %weer%.
// Op een raster (bv. 100x10) is elke tekstpixel precies één led; op een vrije vorm (de kerstman)
// wordt het raster geschat uit de ledafstand.
#include "font5x7.h"

#define TXT_MAX 120
#define TXT_SLOTS 8
static char texts[TXT_SLOTS][TXT_MAX + 1];
static bool txtDirty = true;                             // tekst gewijzigd: opnieuw opbouwen
static bool saveActiveProfile();                         // profiles.h
String wxText(uint8_t what);                             // clock.h: 0 = temperatuur, 1 = weer

static void textsReset() {                               // nieuw ontwerp geladen: alleen tekst 1 (oude tekst of standaard)
  memset(texts, 0, sizeof texts);
  size_t n = prefs.getBytesLength("txt");
  if (n && n <= TXT_MAX) prefs.getBytes("txt", texts[0], n);
  else strcpy(texts[0], "Fijne kerst! %boom% Het is %tijd%");
  txtDirty = true;
}
static void textLoad() { if (!texts[0][0]) textsReset(); }
static String textsProfileText() {
  String s;
  for (uint8_t k = 0; k < TXT_SLOTS; k++) if (texts[k][0]) { s += "text="; s += k; s += '|'; s += texts[k]; s += '\n'; }
  return s;
}
static void textClean(char *t) { for (char *p = t; *p; p++) if (*p == '\r' || *p == '\n') *p = ' '; }
static bool textProfileLine(const String &line) {
  if (!line.startsWith("text=")) return false;
  int bar = line.indexOf('|');
  int k = bar > 5 ? line.substring(5, bar).toInt() : -1;
  if (k >= 0 && k < TXT_SLOTS) {
    String t = line.substring(bar + 1);
    size_t n = min<size_t>(t.length(), TXT_MAX);
    memcpy(texts[k], t.c_str(), n); texts[k][n] = 0;
    textClean(texts[k]);
  }
  return true;
}
static void textSave(uint8_t k, const String &s) {
  if (k >= TXT_SLOTS) return;
  size_t n = min<size_t>(s.length(), TXT_MAX);
  memcpy(texts[k], s.c_str(), n); texts[k][n] = 0;
  textClean(texts[k]);
  saveActiveProfile();
  txtDirty = true;                                       // niet animFresh: een lopende show begint dan niet opnieuw
}
static String textJsonStr(const char *p) {
  String j = "\"";
  for (; *p; p++) { if (*p == '"' || *p == '\\') { j += '\\'; j += *p; } else if ((uint8_t)*p >= 32) j += *p; }
  return j + "\"";
}

// ---- tekst klaarmaken: vervangers invullen, UTF-8 naar het lettertype
static const char *const TXT_DAG[] = {"zondag", "maandag", "dinsdag", "woensdag", "donderdag", "vrijdag", "zaterdag"};
static const char *const TXT_MAAND[] = {"januari", "februari", "maart", "april", "mei", "juni", "juli", "augustus",
                                        "september", "oktober", "november", "december"};
static int txtDaysTo(const struct tm &t, int mon, int mday) {   // dagen tot de eerstvolgende mon/mday (0 = vandaag)
  struct tm a = t, b = t;
  a.tm_hour = b.tm_hour = 12; a.tm_min = b.tm_min = a.tm_sec = b.tm_sec = 0; a.tm_isdst = b.tm_isdst = -1;
  b.tm_mon = mon; b.tm_mday = mday;
  time_t ta = mktime(&a), tb = mktime(&b);
  if (tb < ta) { b.tm_year++; tb = mktime(&b); }
  return (int)((tb - ta + 43200) / 86400);
}
// Eén stuk tekst (zonder |) met vervangers ingevuld
static String txtExpand(const char *s, int len) {
  String o;
  struct tm t; bool clk = getLocalTime(&t, 0);
  char buf[24];
  for (int k = 0; k < len; k++) {
    if (s[k] == '%') {
      int e = k + 1; while (e < len && e - k < 12 && s[e] != '%') e++;
      if (e < len && s[e] == '%') {
        String w = String(s + k + 1).substring(0, e - k - 1); w.toLowerCase();
        bool ok = true;
        if (w == "tijd") { if (clk) { snprintf(buf, sizeof buf, "%02d:%02d", t.tm_hour, t.tm_min); o += buf; } else o += "--:--"; }
        else if (w == "datum") { if (clk) { snprintf(buf, sizeof buf, "%d-%d-%d", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900); o += buf; } else o += "?"; }
        else if (w == "dag") o += clk ? TXT_DAG[t.tm_wday] : "?";
        else if (w == "maand") o += clk ? TXT_MAAND[t.tm_mon] : "?";
        else if (w == "jaar") o += clk ? String(t.tm_year + 1900) : String("?");
        else if (w == "kerst") o += clk ? String(txtDaysTo(t, 11, 25)) : String("?");
        else if (w == "nieuwjaar") o += clk ? String(txtDaysTo(t, 0, 1)) : String("?");
        else if (w == "naam") o += profName;
        else if (w == "hart") o += (char)127;
        else if (w == "ster") o += (char)128;
        else if (w == "boom") o += (char)129;
        else if (w == "temp") o += wxText(0);
        else if (w == "weer") o += wxText(1);
        else ok = false;
        if (ok) { k = e; continue; }
      }
    }
    uint8_t c = s[k];
    if (c >= 0x80) {                                     // UTF-8: accenten zonder accent, een paar tekens apart
      uint8_t c2 = k + 1 < len ? (uint8_t)s[k + 1] : 0;
      if (c == 0xC3 && c2) {
        k++;
        static const char MAP[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";   // C3 80..BF
        o += c2 >= 0x80 && c2 <= 0xBF ? MAP[c2 - 0x80] : '?';
      } else if (c == 0xC2 && c2 == 0xB0) { k++; o += (char)130; }                  // graden
      else if (c == 0xE2 && k + 2 < len) {
        uint8_t c3 = s[k + 2]; k += 2;
        if (c2 == 0x82 && c3 == 0xAC) o += 'E';                                         // euro
        else if (c2 == 0x99 && c3 == 0xA5) o += (char)127;                              // hart
        else if (c2 == 0x98 && c3 == 0x85) o += (char)128;                              // ster
        else o += '?';
      } else {                                           // overige: overslaan
        while (k + 1 < len && ((uint8_t)s[k + 1] & 0xC0) == 0x80) k++;
      }
      continue;
    }
    if (c >= 32) o += (char)c;
  }
  return o;
}

// ---- kolommen van de tekst: bit 0..6 = rij; per kolom ook het lettertje (voor de kleur per letter)
static uint8_t txtCols[900], txtChr[900];
static uint16_t txtW = 0;
static void txtBuild(const String &s, bool bold) {
  txtW = 0;
  for (uint16_t n = 0; n < s.length(); n++) {
    uint8_t c = s[n];
    if (c < FONT_FIRST || c > FONT_LAST) c = '?';
    const uint8_t *g = FONT5X7[c - FONT_FIRST];
    int a = 0, b = 4;
    if (c == ' ') { a = 0; b = 2; }
    else { while (a < 4 && !g[a]) a++; while (b > a && !g[b]) b--; }
    uint8_t prev = 0;
    for (int x = a; x <= b + (bold && c != ' ' ? 1 : 0) && txtW < sizeof(txtCols) - 1; x++) {
      uint8_t v = c == ' ' || x > b ? 0 : g[x];
      txtCols[txtW] = bold ? (v | prev) : v; prev = v; txtChr[txtW++] = n;   // vet: elke kolom ook een led naar rechts
    }
    if (txtW < sizeof(txtCols)) { txtCols[txtW] = 0; txtChr[txtW++] = n; }   // ruimte tussen letters
  }
  if (txtW) txtW--;                                      // geen ruimte na de laatste letter
}

static void anim6Text() {
  float speed = Pr(0, 40, 3, 30);                        // kolommen per seconde
  uint8_t move = P(1, 0), sizeK = P(2, 0), style = P(3, 0), colMode = P(4, 0);
  uint16_t hue = P(5, 28) * 256;
  float bg = Ps(6, 0);
  bool glitter = Pb(7, false);
  bool bold = style & 1, italic = style & 2;
  const char *scrollTxt = texts[P(8, 0) % TXT_SLOTS];
  static const char *lastTxt = nullptr;
  if (scrollTxt != lastTxt) { lastTxt = scrollTxt; txtDirty = true; }

  // raster: op een raster het aantal echte rijen/kolommen, anders geschat uit de ledafstand.
  // Alleen opnieuw bij een nieuwe start of ander aantal leds (vorm wijzigen zet animFresh).
  static int x0, y0, cols, rows; static float px, py; static uint16_t gridN = 0;
  if (animFresh || gridN != NUM_LEDS) {
  gridN = NUM_LEDS;
  uint32_t seenX[8] = {0}, seenY[8] = {0};
  int x1 = 0, y1 = 0; x0 = 255; y0 = 255;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int x = GX(i), y = GY(i);
    seenX[x >> 5] |= 1UL << (x & 31); seenY[y >> 5] |= 1UL << (y & 31);
    if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
  }
  if (x1 < x0) { x0 = 0; x1 = 255; } if (y1 < y0) { y0 = 0; y1 = 255; }
  int nx = 0, ny = 0;
  for (uint8_t k = 0; k < 8; k++) { nx += __builtin_popcount(seenX[k]); ny += __builtin_popcount(seenY[k]); }
  if (ny <= 48 && nx <= 200 && NUM_LEDS >= (uint16_t)(nx * ny * 9 / 10)) {   // vol raster
    cols = nx; rows = ny;
    px = cols > 1 ? (x1 - x0) / (float)(cols - 1) : 1; py = rows > 1 ? (y1 - y0) / (float)(rows - 1) : 1;
  } else {
    px = py = max(2.0f, ledStep);
    cols = (int)((x1 - x0) / px) + 1; rows = (int)((y1 - y0) / py) + 1;
  }
  }
  const float ipx = 1 / px, ipy = 1 / py;
  int k = sizeK == 0 ? max(1, rows / 8) : min<int>(sizeK, 8);                  // tekstpixel = k x k leds (passend of 1x..4x)
  int r0 = (rows - 7 * k) / 2;                           // verticaal in het midden

  // welk stuk tekst, en waar
  static uint8_t seg = 0;
  static float t0 = 0;
  static uint32_t builtAt = 0;
  static uint8_t builtSeg = 255;
  float t = tsec();
  if (animFresh || txtDirty || t < t0) { seg = 0; t0 = t; builtSeg = 255; txtDirty = false; }
  int nseg = 1; for (const char *p = scrollTxt; *p; p++) if (*p == '|') nseg++;
  if (seg >= nseg) seg = 0;
  if (builtSeg != seg || millis() - builtAt > 1000) {   // elke seconde opnieuw: %tijd% loopt door
    const char *p = scrollTxt; for (uint8_t s = 0; s < seg; s++) { p = strchr(p, '|'); p = p ? p + 1 : scrollTxt + strlen(scrollTxt); }
    const char *e = strchr(p, '|'); int len = e ? e - p : strlen(p);
    while (len && *p == ' ') { p++; len--; }
    while (len && p[len - 1] == ' ') len--;
    txtBuild(txtExpand(p, len), bold);
    if (italic) for (uint8_t e = 0; e < 3 && txtW < sizeof(txtCols); e++) { txtCols[txtW] = 0; txtChr[txtW] = txtW ? txtChr[txtW - 1] : 0; txtW++; }                             // cursief: bovenkant schuift tot 3 kolommen op
    builtSeg = seg; builtAt = millis();
  }
  int W = txtW * k;                                      // breedte in leds
  float el = (t - t0) * k;                               // grotere letters: even snel leesbaar
  int shift;                                             // led-kolom waar de tekst begint
  if (move == 2) {                                       // stil in het midden; te lang: toch schuiven
    if (W <= cols) { shift = (cols - W) / 2; if (nseg > 1 && t - t0 > 4) { seg = (seg + 1) % nseg; t0 = t; } }   // 4 s per tekst
    else { int off = (int)(el * speed); shift = cols - off; if (off > cols + W) { seg = (seg + 1) % nseg; t0 = t; } }
  } else {
    int off = (int)(el * speed);
    shift = move == 0 ? cols - off : off - W;
    if (off > cols + W) { seg = (seg + 1) % nseg; t0 = t; }
  }

  float br, bgG, bb;
  hsvF(hue + 32768, br, bgG, bb, 200);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int c = (int)floorf((GX(i) - x0) * ipx + 0.5f), r = (int)floorf((GY(i) - y0) * ipy + 0.5f);
    int dc = c - shift, dr = r - r0;
    bool on = false; uint8_t ch = 0;
    if (dc >= 0 && dr >= 0 && dc < W && dr < 7 * k) {
      int fr = dr / k, tc = dc / k - (italic ? (6 - fr) / 2 : 0);
      if (tc >= 0 && tc < (int)txtW) { on = (txtCols[tc] >> fr) & 1; ch = txtChr[tc]; }
    }
    if (!on) { fbSet(i, br * bg * 0.35f, bgG * bg * 0.35f, bb * bg * 0.35f); continue; }
    float R, G, B;
    switch (colMode) {
      case 1: hsvF(hueOf(c * 900.0f + t * 9000), R, G, B); break;                 // regenboog
      case 2: hsvF(hueOf(ch * 11000.0f), R, G, B); break;                           // per letter
      case 3: if (ch & 1) { R = 0; G = 220; B = 40; } else { R = 255; G = 20; B = 20; } break;   // rood-groen
      default: hsvF(hue, R, G, B);
    }
    if (glitter && esp_random() % 100 < 6) R = G = B = 255;
    fbSet(i, R, G, B);
  }
  fbPush();
}
