// Animaties voor de kerstman (modus 7..22). Wordt ingevoegd in KerstmanLeds.ino
// na strip, doShow(), blocks, posX()/posY(), animMs/animDt, animSpeed en accentHue.
//
// Alle animaties tekenen in een eigen beeldbuffer `fb` (RGB) zodat sporen kunnen
// uitdoven; fbPush() zet hem met gamma-correctie op de strip.
// Tijd: animMs/animDt lopen sneller of langzamer met de snelheidsinstelling.
#pragma once

static uint8_t fb[MAX_LEDS][3];
// baseCol (basiskleur per led) staat in groups.h
#define MAX_WHEELS 4
static uint8_t wheelOf[MAX_LEDS];        // 0 = geen wiel, anders wiel nr. 1..MAX_WHEELS
static uint8_t numWheels = 0;
static float wheelCx[MAX_WHEELS + 1], wheelCy[MAX_WHEELS + 1], wheelR[MAX_WHEELS + 1];
// Middelpunt (rol "midden", was de buik) en hoe ver de verste led daarvan ligt
static float bellyX = 128, bellyY = 128, bellyReach = 200;
// Tweede middelpunt (rol "focus", was het gezicht) en de bovenste punt (rol "top", was de muts)
static float faceX = 150, faceY = 60;
static float hatTopX = 150, hatTopY = 0;
static bool animFresh = true;            // eerste beeld na het wisselen van animatie
#include "animscratch.h"                // werkgeheugen van animaties op aanvraag

// ---------------------------------------------------------------- hulpjes

extern uint32_t animEpoch;
static inline float tsec() { return (animMs - animEpoch) / 1000.0f; }
// Kommagetal -> tint 0..65535 die rondloopt (een te groot getal rechtstreeks omzetten is ongedefinieerd: in de simulatie werd dat altijd rood)
static inline uint16_t hueOf(float v) { return (uint16_t)(int32_t)fmodf(v, 65536.0f); }
static inline float frand(float a, float b) { return a + (b - a) * (esp_random() / 4294967296.0f); }
static inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static inline float wrapPi(float a) {               // naar -pi..pi
  a = fmodf(a + PI, TWO_PI);
  if (a < 0) a += TWO_PI;
  return a - PI;
}

static void hsvF(uint16_t h, float &r, float &g, float &b, uint8_t s = 255) {
  uint32_t c = strip.ColorHSV(h, s, 255);
  r = (c >> 16) & 255; g = (c >> 8) & 255; b = c & 255;
}

static void fbClear() { memset(fb, 0, sizeof(fb)); }

// Laat alles uitdoven: `perSecond` = deel dat na 1 seconde over is
static void fbFade(float perSecond) {
  uint16_t k = (uint16_t)(256.0f * powf(perSecond, animDt));
  for (uint16_t i = 0; i < NUM_LEDS; i++)
    for (uint8_t c = 0; c < 3; c++) fb[i][c] = (fb[i][c] * k) >> 8;
}

static inline void fbAdd(uint16_t i, float r, float g, float b) {
  int v;
  v = fb[i][0] + (int)r; fb[i][0] = v > 255 ? 255 : v;
  v = fb[i][1] + (int)g; fb[i][1] = v > 255 ? 255 : v;
  v = fb[i][2] + (int)b; fb[i][2] = v > 255 ? 255 : v;
}

static inline void fbSet(uint16_t i, float r, float g, float b) {
  fb[i][0] = r > 255 ? 255 : (r < 0 ? 0 : r);
  fb[i][1] = g > 255 ? 255 : (g < 0 ? 0 : g);
  fb[i][2] = b > 255 ? 255 : (b < 0 ? 0 : b);
}

// Originele kleuren op sterkte f (0..1)
static void fbBase(float f) {
  for (uint16_t i = 0; i < NUM_LEDS; i++)
    fbSet(i, baseCol[i][0] * f, baseCol[i][1] * f, baseCol[i][2] * f);
}

static void fbScaleRange(uint16_t from, uint16_t to, float f) {
  for (uint16_t i = from; i <= to; i++)
    fbSet(i, fb[i][0] * f, fb[i][1] * f, fb[i][2] * f);
}
// Alle leds van groepen met deze rol op sterkte f
static void fbScaleRole(uint8_t role, float f) {
  for (uint16_t i = 0; i < NUM_LEDS; i++)
    if (ledHasRole(i, role)) fbSet(i, fb[i][0] * f, fb[i][1] * f, fb[i][2] * f);
}
// De n-de groep met deze rol (of 255)
static uint8_t nthGroupWithRole(uint8_t role, uint8_t n) {
  for (uint8_t g = 0; g < numGroups; g++) if ((groups[g].roles & role) && n-- == 0) return g;
  return 255;
}
static void fbScaleGroup(uint8_t g, float f) {
  if (g >= numGroups) return;
  for (uint16_t i = 0; i < NUM_LEDS; i++) if (inGroup(g, i)) fbSet(i, fb[i][0] * f, fb[i][1] * f, fb[i][2] * f);
}

// Scènes (scenes.h) laten animaties in een eigen buffer tekenen: dan niet naar de strip
static bool layerMode = false, layerPushed = false;

// Naar de strip; `floor` = minimale sterkte van de originele kleuren (silhouet)
static void fbPush(float floor = 0) {
  if (layerMode) { layerPushed = true; return; }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t r = fb[i][0], g = fb[i][1], b = fb[i][2];
    if (floor > 0) {
      r = max<uint8_t>(r, baseCol[i][0] * floor);
      g = max<uint8_t>(g, baseCol[i][1] * floor);
      b = max<uint8_t>(b, baseCol[i][2] * floor);
    }
    strip.setPixelColor(i, strip.gamma8(r), strip.gamma8(g), strip.gamma8(b));
  }
  doShow();
}

// Onderdelen opzoeken via de rollen van de groepen. Opnieuw na elke nieuwe kaart of groep.
static void centroidOfRole(uint8_t role, float &x, float &y, bool &found) {
  float sx = 0, sy = 0; uint16_t n = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) if (ledHasRole(i, role)) { sx += posX(i); sy += posY(i); n++; }
  found = n > 0;
  if (found) { x = sx / n; y = sy / n; }
}

static void initGeometry() {
  applyGroupColors();
  memset(wheelOf, 0, sizeof(wheelOf));
  numWheels = 0;
  for (uint8_t w = 0; w <= MAX_WHEELS; w++) { wheelCx[w] = wheelCy[w] = 128; wheelR[w] = 0; }
  // Wielen: per groep met rol "wiel" de cirkel zoeken waar de meeste leds op liggen
  // (RANSAC). Leds buiten de groep of buiten de cirkel (frame) horen er niet bij.
  // hulplijst alleen tijdens het rekenen (was een vaste buffer van 2 KB)
  struct TmpCand { uint16_t *p; ~TmpCand() { free(p); } } tmpCand{(uint16_t *)malloc(sizeof(uint16_t) * (size_t)max<uint16_t>(NUM_LEDS, 1))};
  uint16_t *cand = tmpCand.p;
  for (uint8_t g = 0; cand && g < numGroups && numWheels < MAX_WHEELS; g++) {
    if (!(groups[g].roles & ROLE_WHEEL)) continue;
    uint16_t n = 0;
    for (uint16_t i = 0; i < NUM_LEDS; i++) if (inGroup(g, i)) cand[n++] = i;
    if (n < 3) continue;
    uint8_t w = ++numWheels;
    uint16_t *c = cand;
    uint32_t seed = 12345;                      // vast: elke keer dezelfde uitkomst
    auto rnd = [&](uint16_t m) { seed = seed * 1103515245 + 12345; return (uint16_t)((seed >> 16) % m); };
    int best = -1; float bx = 128, by = 128, br = 40;
    uint16_t iters = min<uint32_t>(1500, 160000UL / n);   // grote groep: minder pogingen (blijft < ~0,3 s)
    for (uint16_t it = 0; it < iters; it++) {
      uint16_t i0 = rnd(n), j = rnd(n), k = rnd(n);
      float ax = posX(c[i0]), ay = posY(c[i0]);
      float px = posX(c[j]), py = posY(c[j]), qx = posX(c[k]), qy = posY(c[k]);
      float a11 = 2 * (px - ax), a12 = 2 * (py - ay), a21 = 2 * (qx - ax), a22 = 2 * (qy - ay);
      float det = a11 * a22 - a12 * a21;
      if (fabsf(det) < 1e-3f) continue;
      float r1 = px * px + py * py - ax * ax - ay * ay, r2 = qx * qx + qy * qy - ax * ax - ay * ay;
      float cx = (r1 * a22 - a12 * r2) / det, cy = (a11 * r2 - a21 * r1) / det;
      float R = hypotf(ax - cx, ay - cy);
      if (R < 12 || R > 100) continue;
      int in = 0;
      for (uint16_t m = 0; m < n; m++) if (fabsf(hypotf(posX(c[m]) - cx, posY(c[m]) - cy) - R) < 3.5f) in++;
      if (in > best) { best = in; bx = cx; by = cy; br = R; }
    }
    wheelCx[w] = bx; wheelCy[w] = by; wheelR[w] = br;
    for (uint16_t m = 0; m < n; m++)            // wiel = velg + spaken: alles binnen de velg
      if (hypotf(posX(c[m]) - bx, posY(c[m]) - by) <= br + 4) wheelOf[c[m]] = w;
  }
  // Middelpunt: rol "midden", anders het midden van alle leds
  bool found;
  centroidOfRole(ROLE_CENTER, bellyX, bellyY, found);
  if (!found) {
    float sx = 0, sy = 0;
    for (uint16_t i = 0; i < NUM_LEDS; i++) { sx += posX(i); sy += posY(i); }
    bellyX = sx / max(1, (int)NUM_LEDS); bellyY = sy / max(1, (int)NUM_LEDS);
  }
  bellyReach = 20;
  for (uint16_t i = 0; i < NUM_LEDS; i++) bellyReach = max(bellyReach, hypotf(posX(i) - bellyX, posY(i) - bellyY) + 4);
  // Tweede middelpunt: rol "focus", anders halverwege midden en bovenkant
  centroidOfRole(ROLE_FOCUS, faceX, faceY, found);
  // Bovenste punt: hoogste led met rol "top", anders de hoogste led
  hatTopY = 255; hatTopX = 128;
  for (int pass = 0; pass < 2 && hatTopY == 255; pass++)
    for (uint16_t i = 0; i < NUM_LEDS; i++)
      if ((pass || ledHasRole(i, ROLE_TOP)) && posY(i) < hatTopY) { hatTopY = posY(i); hatTopX = posX(i); }
  if (!found) { faceX = (bellyX + hatTopX) / 2; faceY = (bellyY + hatTopY) / 2; }
}


// ---------------------------------------------------------------- buren-netwerk (voor Pac-Man en Snake)
// Per led de dichtstbijzijnde leds, ook op een andere slang. Zo kunnen figuren afslaan
// waar slangen elkaar kruisen in plaats van alleen de nummering te volgen.
#define MAXNB 6
static uint16_t (*nb)[MAXNB] = nullptr;                // buren per led: zo groot als het ontwerp (groeit alleen), niet vast MAX_LEDS
static uint16_t nbCap = 0;
static uint8_t nbCount[MAX_LEDS];

static float ledStep = 6;                               // gewone afstand tussen twee leds (echte kaart)
#define GX(i) ((int)mapX[i])                            // echte kaart: bij een uitgerekt ontwerp kloppen de afstanden anders niet
#define GY(i) ((int)mapY[i])
static void buildGraph() {
  uint16_t hist[64] = {0};                              // typische afstand tussen buren in de strip
  for (uint16_t i = 0; i + 1 < NUM_LEDS; i++) {
    int dx = GX(i) - GX(i + 1), dy = GY(i) - GY(i + 1);
    hist[min(63, (int)sqrtf(dx * dx + dy * dy))]++;
  }
  uint16_t acc = 0, step = 6;
  for (uint8_t b = 0; b < 64; b++) { acc += hist[b]; if (acc > NUM_LEDS / 2) { step = max<uint8_t>(b, 2); break; } }
  ledStep = step;
  if (NUM_LEDS > nbCap) {
    free(nb);
    nb = (uint16_t(*)[MAXNB])malloc(sizeof(*nb) * (size_t)NUM_LEDS);
    nbCap = nb ? NUM_LEDS : 0;
  }
  if (!nb) { memset(nbCount, 0, sizeof(nbCount)); LOG("buren: te weinig geheugen\n"); return; }   // dan lopen de lopers niet
  int maxD2 = (int)((step * 1.8f + 1) * (step * 1.8f + 1));
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int bestD[MAXNB]; nbCount[i] = 0;
    for (uint16_t j = 0; j < NUM_LEDS; j++) {
      if (j == i) continue;
      int dx = GX(i) - GX(j), dy = GY(i) - GY(j), d2 = dx * dx + dy * dy;
      if (d2 > maxD2) continue;
      uint8_t n = nbCount[i], k = n;                     // gesorteerd invoegen, dichtstbij eerst
      while (k > 0 && bestD[k - 1] > d2) k--;
      if (k >= MAXNB) continue;
      for (uint8_t m = min<uint8_t>(n, MAXNB - 1); m > k; m--) { nb[i][m] = nb[i][m - 1]; bestD[m] = bestD[m - 1]; }
      nb[i][k] = j; bestD[k] = d2;
      if (n < MAXNB) nbCount[i]++;
    }
  }
}

// Een figuurtje dat over het netwerk loopt: meestal rechtdoor, op kruispunten soms afslaan.
struct Walker { uint16_t cur, prev; float acc; };

static void walkerStart(Walker &w, uint16_t at) {
  w.cur = at; w.prev = nbCount[at] ? nb[at][0] : at; w.acc = 0;
}

// occ (bits per led): die leds overslaan (Snake: niet over het eigen lijf). Geeft false als alles bezet is.
static inline bool occAt(const uint8_t *occ, uint16_t i) { return occ && (occ[i >> 3] >> (i & 7) & 1); }
static bool walkStep(Walker &w, uint8_t turnPct, const uint8_t *occ = nullptr) {
  uint8_t n = nbCount[w.cur];
  if (!n) { w.prev = w.cur; w.cur = esp_random() % NUM_LEDS; return true; }
  float hx = GX(w.cur) - GX(w.prev), hy = GY(w.cur) - GY(w.prev);
  float hl = sqrtf(hx * hx + hy * hy) + 0.01f; hx /= hl; hy /= hl;
  uint16_t best = 0xFFFF, other = 0xFFFF; float bestDot = -2, bestAng = 0;
  for (uint8_t k = 0; k < n; k++) {
    uint16_t c = nb[w.cur][k];
    if (c == w.prev || occAt(occ, c)) continue;
    float dx = GX(c) - GX(w.cur), dy = GY(c) - GY(w.cur), l = sqrtf(dx * dx + dy * dy) + 0.01f;
    float dot = (dx * hx + dy * hy) / l;
    if (dot > bestDot) { bestDot = dot; best = c; bestAng = atan2f(dy, dx); }
  }
  for (uint8_t k = 0; k < n; k++) {                      // een echte zijweg: vooruit, maar duidelijk andere richting
    uint16_t c = nb[w.cur][k];
    if (c == w.prev || c == best || occAt(occ, c)) continue;
    float dx = GX(c) - GX(w.cur), dy = GY(c) - GY(w.cur), l = sqrtf(dx * dx + dy * dy) + 0.01f;
    if ((dx * hx + dy * hy) / l > -0.2f && fabsf(wrapPi(atan2f(dy, dx) - bestAng)) > 0.7f) { other = c; break; }
  }
  uint16_t next = best;
  if (next == 0xFFFF || bestDot < -0.5f) next = w.prev;  // doodlopend: omkeren
  if (other != 0xFFFF && esp_random() % 100 < turnPct) next = other;
  if (occAt(occ, next)) return false;                    // ingesloten (omkeren kan niet: daar zit het lijf)
  w.prev = w.cur; w.cur = next;
  return true;
}

// ---------------------------------------------------------------- 7 zwaaiende hand

// Hand op sterkte; zwaait 4 s, rust 2 s. De punt loopt iets achter: lijkt op bewegen.
// Zwaaiende hand. hz = zwaaien per seconde, dur/rest in seconden, hue < 0 = eigen kleur
static void drawWaveP(float t, float hz, float dur, float rest, int hue) {
  float cyc = fmodf(t, dur + rest);
  uint16_t n = 0, first = 0xFFFF;
  for (uint16_t i = 0; i < NUM_LEDS; i++) if (ledHasRole(i, ROLE_WAVE)) { if (first == 0xFFFF) first = i; n++; }
  if (!n) return;
  float hr = baseCol[first][0], hg = baseCol[first][1], hb = baseCol[first][2];
  if (hue >= 0) hsvF(hue, hr, hg, hb);
  uint16_t k = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    if (!ledHasRole(i, ROLE_WAVE)) continue;
    float frac = n > 1 ? (float)(k++) / (n - 1) : 0;    // de punt loopt iets achter
    float v = 1.0f;
    if (cyc < dur) v = 0.1f + 0.9f * (0.5f + 0.5f * sinf(cyc * TWO_PI * hz - frac * 1.6f));
    fbSet(i, hr * v, hg * v, hb * v);
  }
}
static void drawWave(float t) { drawWaveP(t, 1.25f, 4, 2, -1); }

static void animWave() {
  fbBase(1.0f);
  drawWaveP(tsec(), Pr(0, 50, 0.4f, 2.1f), Pr(1, 50, 1, 7), Pr(2, 40, 0, 5), P(3, 85) * 256);
  fbPush();
}

// ---------------------------------------------------------------- 8 draaiende wielen

// Drie lichte "spaken" draaien rond; de rest van het wiel brandt op `rest`.
static void drawWheels(float rot, float rest) {
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t w = wheelOf[i];
    if (!w) continue;
    float a = atan2f(posY(i) - wheelCy[w], posX(i) - wheelCx[w]);
    float best = 0;
    for (uint8_t k = 0; k < 3; k++) {
      float d = fabsf(wrapPi(a - rot - k * TWO_PI / 3));
      best = max(best, 1.0f - d / 0.7f);
    }
    float v = rest + (1 - rest) * clamp01(best);
    fbSet(i, 255 * v, 255 * v, 255 * v);
  }
}

static void animWheels() {
  float dir = P(1, 0) ? -1 : 1;                         // 0 = vooruit (met de klok mee: hij rijdt naar rechts)
  fbBase(1.0f);
  drawWheels(tsec() * TWO_PI * Pr(0, 40, 0.1f, 1.35f) * dir, 0.25f);
  fbPush();
}

// ---------------------------------------------------------------- 9 fietsen

static void animCycling() {
  float t = tsec(), rot = t * TWO_PI * Pr(0, 40, 0.1f, 1.35f);
  fbBase(1.0f);
  drawWheels(Pb(3, true) ? rot : t * TWO_PI * 0.6f, 0.25f);
  if (Pb(2, true)) {                                    // schoenen om de beurt: trappen in de maat
    float p1 = 0.25f + 0.75f * clamp01(sinf(rot)), p2 = 0.25f + 0.75f * clamp01(-sinf(rot));
    fbScaleGroup(nthGroupWithRole(ROLE_PEDAL, 0), p1);   // groepen met rol "trap"
    fbScaleGroup(nthGroupWithRole(ROLE_PEDAL, 1), p2);
  }
  if (Pb(1, true)) drawWave(t);
  fbPush();
}

// ---------------------------------------------------------------- 10 glans over het hoofd

static void animShine() {
  float width = Pr(0, 40, 8, 60), a = Ps(1, 50) * PI - PI / 4;   // 50% = schuin 45 graden (zoals eerst)
  float ux = cosf(a), uy = sinf(a);
  float rest = Pr(2, 50, 0, 5);
  float maxY = P(3, 2) == 0 ? 80 : (P(3, 2) == 1 ? 140 : 256);   // hoofd / bovenlijf / alles (standaard)
  fbBase(0.6f);
  float lo = 1e9, hi = -1e9;
  for (uint16_t i = 0; i < NUM_LEDS; i++) { float u = posX(i) * ux + posY(i) * uy; lo = min(lo, u); hi = max(hi, u); }
  float cyc = fmodf(tsec(), 2.5f + rest);
  if (cyc < 2.5f) {
    float c = lo - width + cyc / 2.5f * (hi - lo + 2 * width);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      if (posY(i) > maxY) continue;
      float d = fabsf(posX(i) * ux + posY(i) * uy - c);
      if (d < width) { float v = (1 - d / width) * 230; fbAdd(i, v, v, v); }
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 11/13 vuurwerk

struct Rocket { bool on; float x, ty, t, hue, big; bool crackle; };
static Rocket rockets[10];
const float ROCKET_UP = 0.7f, BURST_TIME = 1.4f;

// Kleur van een nieuwe pijl. kind: 0 willekeurig, 1 accent, 2 goud, 3 kerst (rood/groen/wit)
static float rocketHue(uint8_t kind) {
  if (kind == 1) return accentHue;
  if (kind == 2) return 7000;
  if (kind == 3) { static const float x[3] = {0, 21845, -1}; return x[esp_random() % 3]; }
  return frand(0, 65535);
}

static void spawnRocket(bool big, float hue, bool crackle = false) {
  for (auto &r : rockets)
    if (!r.on) {
      r.on = true; r.x = frand(40, 215); r.ty = frand(25, 120); r.t = 0;
      r.hue = hue; r.big = big; r.crackle = crackle;
      return;
    }
}

// size: groeisnelheid van de ring, sparks: vonken per 1000. Knetteren bepaalt elke pijl zelf.
static void drawRockets(float size, float sparks) {
  for (auto &r : rockets) {
    if (!r.on) continue;
    r.t += animDt;
    if (r.t < ROCKET_UP) {                              // omhoog schieten
      float y = 255 - (255 - r.ty) * powf(r.t / ROCKET_UP, 0.7f);
      for (uint16_t i = 0; i < NUM_LEDS; i++) {
        float dx = posX(i) - r.x, dy = posY(i) - y;
        if (fabsf(dx) > 9 || fabsf(dy) > 9) continue;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < 9) { float v = (1 - d / 9) * 255; fbAdd(i, v, v * 0.8f, v * 0.4f); }
      }
      continue;
    }
    float e = r.t - ROCKET_UP;                          // ontploffen
    bool crackle = r.crackle;
    if (e > BURST_TIME + (crackle ? 0.7f : 0)) { r.on = false; continue; }
    float rad = e * size * (r.big ? 1.5f : 1), I = max(0.0f, 1 - e / BURST_TIME);
    float cr = 255, cg = 255, cb = 255;
    if (r.hue >= 0) hsvF((uint16_t)r.hue, cr, cg, cb);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float dx = posX(i) - r.x, dy = posY(i) - r.ty;
      if (fabsf(dx) > rad + 11 || fabsf(dy) > rad + 11) continue;
      float d = sqrtf(dx * dx + dy * dy), ring = fabsf(d - rad);
      if (I > 0 && ring < 11) { float v = I * (1 - ring / 11); fbAdd(i, cr * v, cg * v, cb * v); }
      else if (I > 0 && d < rad && esp_random() % 1000 < sparks) fbAdd(i, 255 * I, 255 * I, 255 * I);   // vonken
      if (crackle && e > BURST_TIME * 0.5f && d < rad * 0.8f && esp_random() % 1000 < 8) fbAdd(i, 255, 230, 180);
    }
  }
}

static void animRocket() {
  static float wait = 0;
  static uint8_t salvoLeft = 0;
  if (animFresh) { for (auto &r : rockets) r.on = false; fbClear(); wait = 0; salvoLeft = 0; }
  uint8_t salvo = constrain(P(5, 1), 1, 6);
  fbFade(0.02f);
  bool any = false;
  for (auto &r : rockets) any |= r.on;
  wait += animDt;
  float crackleChance = Ps(4, 50) * 100;                 // kans per pijl dat hij nog even knettert
  if (salvoLeft && wait > 0.18f) {
    spawnRocket(false, rocketHue(P(3, 0)), esp_random() % 100 < crackleChance); salvoLeft--; wait = 0;
  } else if (!any && !salvoLeft && wait > Pr(2, 30, 0.1f, 2.0f)) {
    spawnRocket(false, rocketHue(P(3, 0)), esp_random() % 100 < crackleChance); salvoLeft = salvo - 1; wait = 0;
  }
  drawRockets(Pr(0, 50, 60, 160), Ps(1, 40) * 15);
  fbPush(0.06f);
}

// Vuurwerkshow met losse instellingen (ook gebruikt door "aftellen")
struct FwShow { float rate, size, floor, sparks; bool big, randomTimes; uint8_t colors; };
static void fireworksShow(const FwShow &o) {
  static float next = 0, nextBig = 8;
  if (animFresh) { for (auto &r : rockets) r.on = false; fbClear(); next = 0; nextBig = 8; }
  fbFade(0.02f);
  if ((next -= animDt) <= 0) {
    spawnRocket(false, rocketHue(o.colors), esp_random() % 100 < 30);   // af en toe een knetteraar
    next = o.randomTimes ? frand(0.4f, 1.6f) / o.rate : 1.0f / o.rate;
  }
  if (o.big && (nextBig -= animDt) <= 0) {              // grote klapper: alles even wit
    spawnRocket(true, rocketHue(o.colors));
    for (uint16_t i = 0; i < NUM_LEDS; i++) fbAdd(i, 120, 120, 120);
    nextBig = frand(6, 11);
  }
  drawRockets(o.size, o.sparks);
  fbPush(o.floor);
}
static const FwShow FW_DEFAULT = {1.3f, 105, 0.06f, 6, true, true, 0};

static void animFireworksShow() {
  FwShow o = {Pr(0, 50, 0.3f, 2.3f), Pr(2, 50, 60, 150), Ps(4, 25) * 0.25f, Ps(6, 30) * 20,
              Pb(1, true), Pb(5, true), P(3, 0)};
  fireworksShow(o);
}

// ---------------------------------------------------------------- 12 vuurrad

static void animPinwheel() {
  static float rot = 0;
  if (animFresh) { rot = 0; fbClear(); }
  uint8_t arms = constrain(P(0, 4), 2, 8);
  float burn = Pr(2, 50, 4, 20), maxSpin = Pr(1, 50, 0.5f, 4.5f), reach = bellyReach * Pr(5, 50, 0.5f, 1.5f);
  float dir = P(3, 0) ? -1 : 1, spacing = TWO_PI / arms;
  uint8_t colors = P(4, 3);                               // 0 regenboog, 1 vuur, 2 eigen kleur, 3 willekeurig
  static int lastRound = -1; static uint16_t roundHue = 0;
  int roundNr = (int)(tsec() / burn);
  if (roundNr != lastRound) { lastRound = roundNr; roundHue = esp_random(); }   // elk rad een nieuwe kleur
  float cyc = fmodf(tsec(), burn);
  float spin = 0.3f + (maxSpin - 0.3f) * clamp01(cyc / (burn / 2));   // versnelt
  float I = cyc < burn - 2 ? 1.0f : (burn - cyc) / 2;                  // dooft uit
  rot += animDt * TWO_PI * spin * dir;
  fbFade(0.01f);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float dx = posX(i) - bellyX, dy = posY(i) - bellyY, d = sqrtf(dx * dx + dy * dy);
    if (d > reach) continue;                            // armen tot het ingestelde bereik
    float a = atan2f(dy, dx) * dir - rot * dir + d * 0.03f;   // spiraalarmen
    float k = floorf((a + spacing / 2) / spacing);
    float diff = fabsf(a - k * spacing);
    float v = clamp01(1 - diff / 0.35f) * (1 - 0.55f * d / reach) * I;
    if (v > 0) {
      float r, g, b;
      if (colors == 1) { int h = ((int)(k * 2500) + (int)((animMs * 2) % 9000)) % 9000; hsvF(h < 0 ? h + 9000 : h, r, g, b); }   // vuur
      else if (colors == 2) hsvF(P(6, 28) * 256, r, g, b);
      else if (colors == 3) hsvF(roundHue + (uint16_t)k * 6000, r, g, b);
      else hsvF((uint16_t)((int)k * (65536 / arms) + animMs * 8), r, g, b);
      fbAdd(i, r * v, g * v, b * v);
    }
    if (d > reach * 0.5f && esp_random() % 1000 < 4 * I) fbAdd(i, 255, 200, 120);   // vonken aan de rand
  }
  fbPush(0.05f);
}

// ---------------------------------------------------------------- 14 stuiterende lijnen

struct BLine { float theta, u, v; uint16_t hue; };
static BLine blines[4];

static void animBounceLines() {
  uint8_t n = constrain(P(1, 2), 1, 4), colors = P(5, 2);
  float thick = Pr(0, 40, 3, 15), speed = Pr(4, 50, 0.3f, 1.7f);
  bool cross = Pb(2, true), randomDir = Pb(6, false);
  if (animFresh)
    for (uint8_t k = 0; k < 4; k++) {
      float th = randomDir ? frand(0, PI) : (k % 2 ? HALF_PI : 0);      // afwisselend staand en liggend
      blines[k] = {th, frand(30, 220), (k % 2 ? 70.0f : 95.0f) * (k < 2 ? 1 : -1), (uint16_t)(k * 16384 + 32768 * (k % 2))};
    }
  fbFade(powf(10, -3 + 2.5f * Ps(3, 50)));
  for (uint8_t k = 0; k < n; k++) {
    BLine &l = blines[k];
    l.u += l.v * speed * animDt;
    float lo = min(0.0f, 255 * cosf(l.theta)) + min(0.0f, 255 * sinf(l.theta));
    float hi = max(0.0f, 255 * cosf(l.theta)) + max(0.0f, 255 * sinf(l.theta));
    if (l.u < lo || l.u > hi) {
      l.v = -l.v; l.u = constrain(l.u, lo, hi);
      if (randomDir) l.theta = frand(0, PI);
      if (colors == 2) l.hue = esp_random();
    }
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t hits = 0; float r = 0, g = 0, b = 0;
    for (uint8_t k = 0; k < n; k++) {
      BLine &l = blines[k];
      float a = clamp01(1 - fabsf(posX(i) * cosf(l.theta) + posY(i) * sinf(l.theta) - l.u) / thick);
      if (a <= 0) continue;
      hits++;
      float cr, cg, cb;
      if (colors == 0) hsvF(accentHue + (k % 2) * 32768, cr, cg, cb);
      else if (colors == 1) hsvF((uint16_t)(animMs * 10 + k * 16384), cr, cg, cb);
      else hsvF(l.hue, cr, cg, cb);
      r += cr * a; g += cg * a; b += cb * a;
    }
    if (hits >= 2 && cross) fbAdd(i, 255, 255, 255);   // kruispunt: wit
    else if (hits) fbAdd(i, r, g, b);
  }
  fbPush(0.05f);
}

// ---------------------------------------------------------------- 15 radar

static void animRadar() {
  static float rot = 0;
  static uint16_t blip[8]; static float blipLvl[8];
  static uint16_t randHue = 0;
  if (animFresh) { for (uint8_t k = 0; k < 8; k++) { blip[k] = esp_random() % NUM_LEDS; blipLvl[k] = 0; } randHue = esp_random(); }
  float prev = rot;
  rot += animDt * TWO_PI * Pr(5, 40, 0.1f, 1.1f);
  if (floorf(prev / TWO_PI) != floorf(rot / TWO_PI)) randHue = esp_random();   // nieuwe ronde: nieuwe kleur
  uint8_t c = P(1, 0), colKind = P(4, 3);
  float cx = c == 1 ? bellyX : (c == 2 ? faceX : 128), cy = c == 1 ? bellyY : (c == 2 ? faceY : 128);
  float beam = Pr(0, 50, 0.4f, 2.4f), floorV = Ps(2, 10) * 0.4f;
  bool blips = Pb(3, false);
  float cr, cg, cb;
  if (colKind == 1) { cr = 0; cg = 255; cb = 40; }
  else if (colKind == 3) hsvF(randHue, cr, cg, cb);
  else hsvF(accentHue, cr, cg, cb);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float a = atan2f(posY(i) - cy, posX(i) - cx);
    float behind = fmodf(rot - a + 4 * TWO_PI, TWO_PI);  // hoe ver de bundel al voorbij is
    float v = behind < beam ? powf(1 - behind / beam, 2) : 0;
    v = max(v, floorV);
    if (colKind == 2) hsvF((uint16_t)((a + PI) / TWO_PI * 65535), cr, cg, cb);
    fbSet(i, cr * v, cg * v, cb * v);
  }
  if (blips)
    for (uint8_t k = 0; k < 8; k++) {
      float a = atan2f(posY(blip[k]) - cy, posX(blip[k]) - cx);
      if (fmodf(rot - a + 4 * TWO_PI, TWO_PI) < 0.15f) blipLvl[k] = 1;
      blipLvl[k] *= powf(0.3f, animDt);
      if (blipLvl[k] < 0.02f && esp_random() % 500 == 0) blip[k] = esp_random() % NUM_LEDS;
      fbAdd(blip[k], 255 * blipLvl[k], 255 * blipLvl[k], 255 * blipLvl[k]);
    }
  fbPush();
}

// ---------------------------------------------------------------- 16 scanner

static void animScanner() {
  float pass = Pr(4, 40, 5, 0.5f), pause = Pr(3, 0, 0, 4), half = Pr(0, 40, 4, 20);
  uint8_t dir = P(1, 0);
  float br = 255, bgc = 255, bb = 255;
  if (P(2, 0)) hsvF(accentHue, br, bgc, bb);
  float cyc = fmodf(tsec(), 2 * (pass + pause));
  bool wipe = cyc >= pass + pause;
  float ph = clamp01(fmodf(cyc, pass + pause) / pass);
  float c = ph * (255 + 2 * half + 20) - half - 10;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float y = dir == 2 ? posX(i) : (dir == 1 ? 255 - posY(i) : posY(i)), d = fabsf(y - c);
    if (d < half && ph < 1) { float v = 1 - d / half; fbSet(i, br * v + 60, bgc * v + 60, bb * v + 60); }
    else if ((y < c) != wipe) fbSet(i, baseCol[i][0], baseCol[i][1], baseCol[i][2]);
    else fbSet(i, 0, 0, 0);
  }
  fbPush();
}

// ---------------------------------------------------------------- 17 stuiterbal

struct Ball { float x, y, vx, vy; uint16_t hue; float restT; };
static Ball balls[5];

// height = hoogste vulling (0..1), low = laagste; dirMode 3 = willekeurige plek, valt recht omlaag
// met een kleine zijwaartse duw en blijft binnen het ontwerp.
static void resetBall(Ball &b, uint8_t k, uint8_t dirMode, float height, float low = -1) {
  float h = low < 0 ? height : frand(min(low, height), height);
  b.y = 245 - h * 235; b.vy = 0; b.restT = 0; b.hue = esp_random();
  if (dirMode == 3) { b.x = frand(15, 240); b.vx = frand(-50, 50); return; }
  bool rtl = dirMode == 1 || (dirMode == 2 && k % 2);
  b.x = rtl ? 270 + k * 25 : -15 - k * 25; b.vx = rtl ? -45 : 45;
}

static void animBall() {
  uint8_t n = constrain(P(2, 1), 1, 5), colKind = P(4, 3), dirMode = P(6, 3), endMode = P(10, 0);
  float height = Ps(0, 100), low = Ps(11, 50), bounce = Pr(1, 75, 0.4f, 0.92f), R = Pr(3, 50, 8, 36), g = Pr(7, 50, 200, 1000);
  const float ground = 245;
  bool rnd = dirMode == 3;
  if (animFresh) {
    for (uint8_t k = 0; k < 5; k++) { resetBall(balls[k], k, dirMode, height, rnd ? low : -1); if (rnd) balls[k].vy = frand(-40, 0); }
    fbClear();
  }
  fbFade(powf(10, -3 + 2.5f * Ps(5, 50)));
  bool flash = false;
  for (uint8_t k = 0; k < n; k++) {
    Ball &b = balls[k];
    if (b.restT > 0) {                                   // ligt stil op de grond
      b.restT += animDt;
      if (b.restT > (rnd && endMode == 0 ? 0.4f : 4)) resetBall(b, k, dirMode, height, rnd ? low : -1);
    } else {
      b.vy += g * animDt; b.y += b.vy * animDt; b.x += b.vx * animDt;
      if (b.y > ground) {
        b.y = ground;
        if (fabsf(b.vy) > 60 && Pb(9, false)) flash = true;
        b.vy = -b.vy * bounce;
        if ((endMode == 1 || rnd) && fabsf(b.vy) < 40) { b.vy = 0; b.restT = 0.001f; }   // blijven liggen
      }
      if ((dirMode >= 2) && (b.x < 5 || b.x > 250)) { b.vx = -b.vx; b.x = constrain(b.x, 5, 250); }
      if (b.x > 275 || b.x < -20) resetBall(b, k, dirMode, height);
    }
    float cr, cg, cb;
    if (colKind == 0) hsvF(accentHue, cr, cg, cb);
    else if (colKind == 1) hsvF(accentHue + k * 13107, cr, cg, cb);
    else if (colKind == 2) hsvF((uint16_t)(animMs * 20 + k * 9000), cr, cg, cb);
    else hsvF(b.hue, cr, cg, cb);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float dx = posX(i) - b.x, dy = posY(i) - b.y;
      if (fabsf(dx) > R || fabsf(dy) > R) continue;
      float d = sqrtf(dx * dx + dy * dy);
      if (d < R) { float v = powf(1 - d / R, 0.7f); fbAdd(i, cr * v, cg * v, cb * v); }
    }
  }
  if (flash) for (uint16_t i = 0; i < NUM_LEDS; i++) fbAdd(i, 70, 70, 70);   // flits bij een harde stuit
  fbPush(Pb(8, true) ? 0.06f : 0);
}

// ---------------------------------------------------------------- 18 sneeuw

struct Flake { float x, y, v, landY, stop; bool on; };
static Flake (*flakesP)[56] = nullptr;   // op aanvraag (animscratch.h)

static void resetFlake(Flake &f, bool top) {
  f.on = true; f.x = frand(-40, 295); f.y = top ? frand(-30, -5) : frand(0, 255);
  f.v = frand(25, 55); f.stop = 0; f.landY = 999;
  if (numWheels && Pb(3, true) && esp_random() % 3 == 0) {   // een op de drie blijft even op een wiel liggen
    uint8_t w = 1 + esp_random() % numWheels;
    float dx = f.x - wheelCx[w];
    if (fabsf(dx) < wheelR[w]) f.landY = wheelCy[w] - sqrtf(wheelR[w] * wheelR[w] - dx * dx);
  }
}

static void animSnow() {
  if (!scratch(flakesP)) return;
  Flake (&flakes)[56] = *flakesP;
  uint8_t n = 4 + Ps(0, 50) * 52;                       // aantal vlokken
  float R = Pr(1, 40, 3, 12), wind = Pr(2, 50, -60, 60);
  if (animFresh) for (auto &f : flakes) resetFlake(f, false);
  fbBase(Ps(4, 30));
  for (uint8_t k = 0; k < n; k++) {
    Flake &f = flakes[k];
    float fade = 1;
    if (f.y < f.landY) { f.y += f.v * animDt; f.x += wind * animDt; }
    else { f.stop += animDt; fade = 1 - f.stop / 2.0f; if (fade <= 0) resetFlake(f, true); }
    if (f.y > 265 || f.x < -50 || f.x > 305) resetFlake(f, true);
    int ix = (int)f.x, iy = (int)f.y, ir = (int)R + 1;   // snelle voorselectie met hele getallen
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int ddx = (int)posX(i) - ix, ddy = (int)posY(i) - iy;
      if (ddx > ir || ddx < -ir || ddy > ir || ddy < -ir) continue;
      float dx = posX(i) - f.x, dy = posY(i) - f.y;
      float d = sqrtf(dx * dx + dy * dy);
      if (d < R) { float v = (1 - d / R) * 255 * fade; fbAdd(i, v, v, v); }
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 19 ademgolf

static void animBreathWave() {
  float t = tsec() * Pr(0, 50, 0.5f, 4.0f), depth = Ps(2, 85), L = Pr(3, 50, 10, 60);
  uint8_t dir = P(1, 0);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float ph = dir == 0 ? t - posY(i) / L : dir == 1 ? t + posY(i) / L
             : t - hypotf(posX(i) - bellyX, posY(i) - bellyY) / L;
    float v = (1 - depth) + depth * (0.5f + 0.5f * sinf(ph));
    fbSet(i, baseCol[i][0] * v, baseCol[i][1] * v, baseCol[i][2] * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 20 twinkelende sterren

static void animTwinkle() {
  static uint8_t (*twP)[MAX_LEDS] = nullptr, (*twHueP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(twP) || !scratch(twHueP)) return;
  uint8_t (&tw)[MAX_LEDS] = *twP, (&twHue)[MAX_LEDS] = *twHueP;
  if (animFresh) memset(tw, 0, sizeof(tw));
  float keep = powf(10, -3 + 2.5f * Ps(1, 50));        // hoeveel er na 1 s over is
  uint16_t k = (uint16_t)(256.0f * powf(keep, animDt));
  for (uint16_t i = 0; i < NUM_LEDS; i++) tw[i] = (tw[i] * k) >> 8;
  int spawn = (int)(animDt * Pr(0, 40, 5, 100) + frand(0, 1));
  while (spawn-- > 0) { uint16_t i = esp_random() % NUM_LEDS; tw[i] = 255; twHue[i] = esp_random() & 0xFF; }
  float bg = Ps(2, 55);
  uint8_t col = P(3, 0);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float r = 255, g = 255, b = 255;                    // wit
    if (col == 1) { g = 190; b = 60; }                  // goud
    else if (col == 2) hsvF(accentHue, r, g, b);
    else if (col == 3) hsvF(twHue[i] << 8, r, g, b);
    else if (col == 4) {                                // warm & koud door elkaar
      float f = (twHue[i] >> 1) / 127.0f;
      if (twHue[i] & 1) { r = 255; g = 130 + 100 * f; b = 20 + 140 * f; }   // amber .. warm wit
      else { r = 80 + 120 * f; g = 140 - 20 * f; b = 255; }                  // ijsblauw .. violet
    }
    float v = tw[i] / 255.0f;
    fbSet(i, baseCol[i][0] * bg + r * v, baseCol[i][1] * bg + g * v, baseCol[i][2] * bg + b * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 21 kleurverf

static void animPaint() {
  static float p = 0, flash = 0;
  static uint8_t round = 0;
  static uint16_t randHue = 0;
  if (animFresh) { p = 0; flash = 0; round = 0; randHue = esp_random(); }
  float brush = Pr(3, 30, 2, 20);
  if (flash > 0) {                                     // klaar: alles even wit
    flash -= animDt;
    for (uint16_t i = 0; i < NUM_LEDS; i++) fbSet(i, 255, 255, 255);
    if (flash <= 0) { p = 0; round++; randHue = esp_random(); }
    fbPush();
    return;
  }
  p += animDt * Pr(0, 40, 15, 150);
  uint8_t order = P(1, 0), kind = order == 0 ? round % 3 : order - 1;   // 0 eigen, 1 accent, 2 regenboog, 3 willekeurig
  float ar, ag, ab; hsvF(kind == 3 ? randHue : accentHue, ar, ag, ab);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float d = p - i;
    if (d < 0) { fbSet(i, 0, 0, 0); continue; }
    if (d < brush) { float v = 255 * (1 - d / brush); fbSet(i, v, v, v); continue; }   // de kwast
    if (kind == 0) fbSet(i, baseCol[i][0], baseCol[i][1], baseCol[i][2]);
    else if (kind == 2) { float r, g, b; hsvF(i * 65536UL / 120, r, g, b); fbSet(i, r, g, b); }
    else fbSet(i, ar, ag, ab);
  }
  if (p > NUM_LEDS + brush + 4) {
    if (Pb(2, true)) flash = 0.35f; else { p = 0; round++; randHue = esp_random(); }
  }
  fbPush();
}

// ---------------------------------------------------------------- 6 kleuren (met opties)

static void pal4(uint8_t idx, uint8_t set, float &r, float &g, float &b) {
  // set 0: rood/groen/blauw/wit, 1: groen/rood/blauw/wit, 2: wit/goud/zilver/(regenboog)
  static const uint8_t c[3][4][3] = {
    {{255, 0, 0}, {0, 255, 0}, {0, 60, 255}, {255, 255, 255}},
    {{0, 255, 0}, {255, 0, 0}, {0, 60, 255}, {255, 255, 255}},
    {{255, 255, 255}, {255, 170, 0}, {150, 160, 180}, {0, 0, 0}}};
  idx = min<uint8_t>(idx, 3);
  r = c[set][idx][0]; g = c[set][idx][1]; b = c[set][idx][2];
}

static void animColors() {
  uint8_t hat = P(0, 0), hands = P(1, 0), wheels = P(2, 0);
  float v = Pb(3, false) ? 0.55f + 0.45f * sinf(tsec() * 1.2f) : 1.0f;
  float hr, hg, hb, gr, gg, gb, wr, wg, wb;
  pal4(hat, 0, hr, hg, hb); pal4(hands, 1, gr, gg, gb); pal4(wheels, 2, wr, wg, wb);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float r = baseCol[i][0], g = baseCol[i][1], b = baseCol[i][2];
    bool green = g > 200 && r < 50;
    if (ledHasRole(i, ROLE_TOP)) { r = hr; g = hg; b = hb; }        // muts (rol "top")
    else if (green) { r = gr; g = gg; b = gb; }                      // handen en schoenen
    else if (wheelOf[i]) {
      if (wheels == 3) {                                             // regenboog rond het wiel
        uint8_t w = wheelOf[i];
        hsvF((uint16_t)((atan2f(posY(i) - wheelCy[w], posX(i) - wheelCx[w]) + PI) / TWO_PI * 65535), r, g, b);
      } else { r = wr; g = wg; b = wb; }
    }
    fbSet(i, r * v, g * v, b * v);
  }
  fbPush();
}
