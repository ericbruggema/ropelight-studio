// Opties per animatie: 12 vakjes van 1 byte, plus een masker welke vakjes zijn aangepast.
// De betekenis van een vakje staat in de animatiecode (P..-functies met standaardwaarde)
// en, voor de webpagina, in web/index.html (OPTS). Zie OPTIES.md.
//
// Favorieten: een animatie + zijn opties onder een eigen naam, ook te kiezen in de show.
#pragma once

#define NOPT 12
#define NFAV 32

static uint8_t  optVal[NOPT];
static uint16_t optMask = 0;          // bit k = vakje k is aangepast (anders standaard)
static uint8_t  optMode = 255;        // voor welke modus optVal geldt
static int8_t   optFav = -1;          // >= 0: opties komen uit favoriet nr.

static String optKey(uint8_t m) { return String("o") + m; }

static void loadOpts(uint8_t m) {
  uint8_t b[NOPT + 2];
  optMode = m; optFav = -1;
  if (prefs.getBytes(optKey(m).c_str(), b, sizeof(b)) == sizeof(b)) {
    memcpy(optVal, b, NOPT); optMask = b[NOPT] | (b[NOPT + 1] << 8);
  } else { memset(optVal, 0, NOPT); optMask = 0; }
}

// Een vakje van modus m instellen (k = 255: alles terug naar standaard)
static void setOpt(uint8_t m, uint8_t k, uint8_t v) {
  uint8_t b[NOPT + 2];
  if (prefs.getBytes(optKey(m).c_str(), b, sizeof(b)) != sizeof(b)) memset(b, 0, sizeof(b));
  uint16_t mask = b[NOPT] | (b[NOPT + 1] << 8);
  if (k == 255) { prefs.remove(optKey(m).c_str()); }
  else if (k < NOPT) {
    b[k] = v; mask |= 1 << k;
    b[NOPT] = mask & 0xFF; b[NOPT + 1] = mask >> 8;
    prefs.putBytes(optKey(m).c_str(), b, sizeof(b));
  }
  if (optMode == m) loadOpts(m);
}

// ---- uitlezen in de animaties
static inline uint8_t P(uint8_t k, uint8_t def) { return (optMask >> k) & 1 ? optVal[k] : def; }
// schuif als 0..1; standaard in procenten
static inline float Ps(uint8_t k, uint8_t defPct) { return P(k, (defPct * 255 + 50) / 100) / 255.0f; }
// schuif als waarde tussen lo en hi
static inline float Pr(uint8_t k, uint8_t defPct, float lo, float hi) { return lo + (hi - lo) * Ps(k, defPct); }
static inline bool Pb(uint8_t k, bool def) { return P(k, def ? 1 : 0) != 0; }

// ---- favorieten
struct Fav { uint8_t mode; char name[17]; uint8_t val[NOPT]; uint16_t mask; };
static Fav favs[NFAV];
static uint32_t favShowMask = 0;      // welke favorieten in de show zitten

static void loadFavs() {
  for (auto &f : favs) { f.mode = 255; f.name[0] = 0; }
  size_t n = prefs.getBytesLength("favs");
  if (n && n <= sizeof(favs) && n % sizeof(Fav) == 0) prefs.getBytes("favs", favs, n);   // ook oude lijst met 12
  favShowMask = prefs.isKey("favshow32") ? prefs.getULong("favshow32", 0) : prefs.getUShort("favshow", 0);
}
static void saveFavs() { prefs.putBytes("favs", favs, sizeof(favs)); prefs.putULong("favshow32", favShowMask); }

static void applyFavOpts(int8_t i) {
  memcpy(optVal, favs[i].val, NOPT); optMask = favs[i].mask; optMode = favs[i].mode; optFav = i;
}

// Bewaar de huidige opties van modus m als favoriet; geeft het nummer of -1 (vol)
static int8_t addFav(uint8_t m, const String &name) {
  for (int8_t i = 0; i < NFAV; i++)
    if (favs[i].mode == 255) {
      uint8_t keepMode = optMode; int8_t keepFav = optFav;
      loadOpts(m);
      favs[i].mode = m;
      memcpy(favs[i].val, optVal, NOPT); favs[i].mask = optMask;
      String n = name; n.trim();
      if (!n.length()) n = "Favoriet " + String(i + 1);
      memset(favs[i].name, 0, sizeof(favs[i].name));
      for (uint8_t c = 0, o = 0; c < n.length() && o < 16; c++) {
        char ch = n[c];                               // alleen veilige tekens (JSON zonder escapes)
        if (isalnum((unsigned char)ch) || ch == ' ' || ch == '-' || ch == '_') favs[i].name[o++] = ch;
      }
      if (keepFav >= 0) applyFavOpts(keepFav); else loadOpts(keepMode);
      saveFavs();
      return i;
    }
  return -1;
}

static String favsJson() {
  String j = "[";
  for (uint8_t i = 0; i < NFAV; i++) {
    if (favs[i].mode == 255) continue;
    if (j.length() > 1) j += ',';
    j += "{\"i\":" + String(i) + ",\"m\":" + String(favs[i].mode) + ",\"name\":\"" + favs[i].name +
         "\",\"show\":" + ((favShowMask >> i) & 1UL ? "true" : "false") + "}";
  }
  return j + "]";
}

static String optsJson(uint8_t m) {
  uint8_t keepMode = optMode; int8_t keepFav = optFav;
  loadOpts(m);
  String j = "{\"m\":" + String(m) + ",\"set\":" + String(optMask) + ",\"v\":[";
  for (uint8_t k = 0; k < NOPT; k++) { if (k) j += ','; j += optVal[k]; }
  j += "]}";
  if (keepFav >= 0) applyFavOpts(keepFav); else loadOpts(keepMode);
  return j;
}
