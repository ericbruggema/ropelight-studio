// Opties per animatie: 12 vakjes van 1 byte, plus een masker welke vakjes zijn aangepast.
// De betekenis van een vakje staat in de animatiecode (P..-functies met standaardwaarde)
// en, voor de webpagina, in web/index.html (OPTS). Zie OPTIES.md.
#pragma once

#define NOPT 12

static uint8_t  optVal[NOPT];
static uint16_t optMask = 0;          // bit k = vakje k is aangepast (anders standaard)
static uint8_t  optMode = 255;        // voor welke modus optVal geldt

static String optKey(uint8_t m) { return String("o") + m; }

static void loadOpts(uint8_t m) {
  uint8_t b[NOPT + 2];
  optMode = m;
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

// Favorieten bestaan niet meer (ronde 3 van het menu). Oude NVS-sleutels bij het opstarten opruimen.
static void dropOldFavs() {
  for (const char *k : {"favs", "favshow", "favshow32"}) if (prefs.isKey(k)) prefs.remove(k);
}

static String optsJson(uint8_t m) {
  uint8_t keepMode = optMode;
  loadOpts(m);
  String j = "{\"m\":" + String(m) + ",\"set\":" + String(optMask) + ",\"v\":[";
  for (uint8_t k = 0; k < NOPT; k++) { if (k) j += ','; j += optVal[k]; }
  j += "]}";
  loadOpts(keepMode);
  return j;
}
