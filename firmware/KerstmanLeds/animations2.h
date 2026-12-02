// Tweede reeks animaties (modus 23..33). Ingevoegd na animations.h; gebruikt
// dezelfde beeldbuffer (fb), hulpjes en onderdelen.
#pragma once

static bool isBlock(uint16_t i, uint16_t from, uint16_t to) { return i >= from && i <= to; }

// ---------------------------------------------------------------- 23 ho-ho-ho

static void animHoHoHo() {
  uint8_t hos = constrain(P(0, 3), 1, 5);
  float pause = Pr(1, 50, 1, 11), dim = 1 - Ps(3, 75);
  float cyc = fmodf(tsec(), hos * 0.6f + pause);
  float shake = 1.0f;
  if (cyc < hos * 0.6f)                                           // "ho": zacht weg en terug (geen harde knip)
    shake = dim + (1 - dim) * (0.5f + 0.5f * cosf(fmodf(cyc, 0.6f) / 0.6f * TWO_PI));
  fbBase(1.0f);
  fbScaleRole(ROLE_PULSE, shake);                                 // groepen met rol "puls" (het pak)
  if (Pb(2, true)) fbScaleRole(ROLE_TOP, shake);                  // en de muts (rol "top")
  fbPush();
}

// ---------------------------------------------------------------- 24 vuur

#define FIRE_W 32
#define FIRE_H 32
static void firePalette(uint8_t h, uint8_t kind, float &r, float &g, float &b) {
  float a = min(255, h * 3), m = h > 85 ? min(255, (h - 85) * 3) : 0, w = h > 170 ? (h - 170) * 3 : 0;
  switch (kind) {
    case 1: r = w * 0.6f; g = m * 0.6f; b = a; break;              // blauw gas
    case 2: r = m * 0.6f; g = a; b = w * 0.6f; break;              // groen
    case 3: { float rr, gg, bb; hsvF((uint16_t)(h * 200), rr, gg, bb); r = rr * a / 255; g = gg * a / 255; b = bb * a / 255; break; }
    default: r = a; g = m * 0.8f; b = w * 0.6f;                     // rood: zwart -> rood -> geel -> wit
  }
}

static void animFire() {
  static uint8_t (*heatP)[FIRE_H][FIRE_W] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(heatP)) return;
  uint8_t (&heat)[FIRE_H][FIRE_W] = *heatP;
  struct Spark { float x, y; bool on; };
  static Spark sparks[6];
  if (animFresh) { memset(heat, 0, sizeof(heat)); for (auto &s : sparks) s.on = false; }
  uint8_t cooling = 34 - 28 * Ps(0, 55), sparkPct = 25 + 60 * Ps(1, 50), kind = P(2, 0);
  static float acc = 0;
  acc += animDt;
  while (acc > 0.03f) {                               // vaste stap: ~33 per seconde
    acc -= 0.03f;
    for (int y = 0; y < FIRE_H; y++)                   // afkoelen
      for (int x = 0; x < FIRE_W; x++) {
        int c = esp_random() % (cooling + 1);
        heat[y][x] = heat[y][x] > c ? heat[y][x] - c : 0;
      }
    for (int y = 0; y < FIRE_H - 1; y++)               // warmte stijgt op (y=0 is boven)
      for (int x = 0; x < FIRE_W; x++) {
        int xl = x > 0 ? x - 1 : x, xr = x < FIRE_W - 1 ? x + 1 : x;
        heat[y][x] = (heat[y + 1][x] * 2 + heat[y + 1][xl] + heat[y + 1][xr]) / 4;
      }
    for (int x = 0; x < FIRE_W; x++)                   // vonken onderaan
      if (esp_random() % 100 < sparkPct) heat[FIRE_H - 1][x] = 160 + esp_random() % 96;
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t h = heat[posY(i) * FIRE_H / 256][posX(i) * FIRE_W / 256];
    float r, g, b; firePalette(h, kind, r, g, b);
    fbSet(i, r, g, b);
  }
  if (Pb(3, false))                                     // losse vonken die opstijgen
    for (auto &s : sparks) {
      if (!s.on) { if (esp_random() % 100 < 3) s = {frand(20, 236), 250, true}; continue; }
      s.y -= 90 * animDt; s.x += frand(-20, 20) * animDt;
      if (s.y < 0) { s.on = false; continue; }
      for (uint16_t i = 0; i < NUM_LEDS; i++)
        if (fabsf(posX(i) - s.x) < 4 && fabsf(posY(i) - s.y) < 4) fbAdd(i, 255, 220, 120);
    }
  fbPush();
}

// ---------------------------------------------------------------- 25 bliksem

static void animLightning() {
  static uint16_t path[160];
  static uint8_t len = 0;
  static float age = 99, next = 1, rumbleT = 0, rumbleLen = 1, sheetT = 0, sheetX = 128;
  struct Drop { float x, y; };
  static Drop rain[20];
  if (animFresh) { fbClear(); age = 99; next = 1; rumbleT = 0; sheetT = 0; for (auto &d : rain) d = {frand(0, 255), frand(0, 255)}; }
  float every = Pr(0, 40, 10, 1), branch = Ps(1, 30) * 30;   // hoe hoger, hoe vaker
  float rMin = Ps(5, 50), rMax = max(rMin, Ps(7, 80));            // sterkte gerommel: min en max
  float nMin = Pr(6, 30, 1, 20), nMax = max(nMin, Pr(8, 60, 1, 20)); // narommelen na een flits: min en max seconden
  static const uint8_t col[3][3] = {{255, 255, 255}, {150, 180, 255}, {200, 140, 255}};
  const uint8_t *c = col[min<uint8_t>(P(4, 0), 2)];
  fbFade(0.05f);
  if ((next -= animDt) <= 0) {                         // nieuwe flits: van boven naar beneden
    len = 0; age = 0; next = every * frand(0.5f, 1.5f);
    rumbleT = rumbleLen = frand(nMin, nMax);           // daarna rommelt het een tijd na
    // Start: bovenkant = de hoogste led rond een willekeurige plek in de breedte; overal = een willekeurige led
    uint16_t cur = esp_random() % NUM_LEDS;
    if (P(9, 0) == 0) {
      int rx = esp_random() % 256, best = 9999;
      for (uint16_t i = 0; i < NUM_LEDS; i++) {
        int sc = posY(i) + 3 * abs((int)posX(i) - rx);
        if (sc < best) { best = sc; cur = i; }
      }
    }
    int zig = (int)Pr(10, 40, 6, 34);                  // hoe ver hij per stap opzij mag
    int stopY = posY(cur) + (int)(Pr(11, 100, 0.2f, 1.0f) * 256);   // lengte (vullen tot)
    uint16_t heads[3] = {cur, 0, 0}; uint8_t nh = 1;
    path[len++] = cur;
    for (uint8_t step = 0; step < 60 && len < 160; step++) {
      for (uint8_t h = 0; h < nh && len < 160; h++) {
        // willekeurig kiezen uit ALLE leds net eronder (niet steeds de eerste paar in de lijst)
        uint16_t pick = 0xFFFF, pick2 = 0xFFFF, n = 0; int cy = posY(heads[h]), cx = posX(heads[h]);
        if (cy >= stopY) continue;
        for (uint16_t i = 0; i < NUM_LEDS; i++) {
          int dx = (int)posX(i) - cx, dy = (int)posY(i) - cy;
          if (dy > 2 && dy < 16 && abs(dx) < zig) {
            n++;
            if (esp_random() % n == 0) { pick2 = pick; pick = i; }
            else if (pick2 == 0xFFFF || esp_random() % n == 0) pick2 = i;
          }
        }
        if (!n) continue;
        heads[h] = pick;
        path[len++] = pick;
        if (nh < 3 && pick2 != 0xFFFF && esp_random() % 100 < branch) heads[nh++] = pick2;   // vertakking
      }
    }
  }
  if (age < 0.6f) {                                    // flits, eventueel flikkert hij twee keer na
    age += animDt;
    bool after = Pb(2, true);
    bool on = age < 0.08f || (after && ((age > 0.16f && age < 0.22f) || (age > 0.32f && age < 0.36f)));
    if (on) {
      for (uint8_t k = 0; k < len; k++) fbSet(path[k], c[0], c[1], c[2]);
      for (uint16_t i = 0; i < NUM_LEDS; i++) fbAdd(i, 25, 25, 40);   // lucht licht op
    }
  }
  if (Pb(3, false))                                     // regen: korte blauwe streepjes
    for (auto &d : rain) {
      d.y += 220 * animDt; d.x -= 30 * animDt;
      if (d.y > 260) d = {frand(0, 280), frand(-20, 0)};
      for (uint16_t i = 0; i < NUM_LEDS; i++)
        if (fabsf(posX(i) - d.x) < 3 && posY(i) > d.y - 10 && posY(i) < d.y) fbAdd(i, 30, 50, 90);
    }
  // Gerommel: altijd een beetje onrust in de wolken, en na een flits een tijd harder.
  float t = tsec();
  float noise = 0.5f + 0.25f * sinf(t * 3.1f) + 0.15f * sinf(t * 7.3f + 1.7f) + 0.1f * sinf(t * 13.7f + 4.1f);
  if (rumbleT > 0) rumbleT -= animDt;
  float slow = 0.5f + 0.5f * sinf(t * 0.37f) * sinf(t * 0.11f + 2);   // golft langzaam tussen min en max
  float rumbleBase = rMin + (rMax - rMin) * slow;
  float level = rumbleBase * 0.25f * noise + (rumbleT > 0 ? clamp01(rumbleT / rumbleLen) * 0.6f * noise : 0);
  if ((rumbleT > 0 || rumbleBase > 0.1f) && sheetT <= 0 && esp_random() % 1000 < (rumbleT > 0 ? 25 : 4) * rumbleBase + 1) {
    sheetT = frand(0.06f, 0.18f); sheetX = frand(20, 236);        // weerlicht ergens in de wolken
  }
  if (sheetT > 0) sheetT -= animDt;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float sky = clamp01(1 - posY(i) / 190.0f);                   // vooral bovenin
    float v = level * sky;
    if (sheetT > 0) v += 0.5f * clamp01(1 - fabsf(posX(i) - sheetX) / 70) * sky;
    uint8_t r = min(255, (int)(fb[i][0] + 70 * v)), g = min(255, (int)(fb[i][1] + 80 * v)), b = min(255, (int)(fb[i][2] + 130 * v));
    r = max<uint8_t>(r, baseCol[i][0] * 0.03f); g = max<uint8_t>(g, baseCol[i][1] * 0.03f); b = max<uint8_t>(b, baseCol[i][2] * 0.03f);
    strip.setPixelColor(i, strip.gamma8(r), strip.gamma8(g), strip.gamma8(b));
  }
  doShow();
}

// ---------------------------------------------------------------- 26 noorderlicht

static void animAurora() {
  float t = tsec(), sc = Pr(1, 50, 0.5f, 2.0f), bright = Ps(2, 100), ex = 1 + 2 * Ps(3, 50);
  uint8_t pal = P(0, 0);
  float h0 = pal == 0 ? 24000 : pal == 1 ? 46000 : 0, span = pal == 2 ? 65535 : (pal == 1 ? 16000 : 20000);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i) / sc, y = posY(i) / sc;
    float hue = h0 + span * (0.5f + 0.5f * sinf(x / 45.0f + t * 0.25f + sinf(y / 60.0f + t * 0.1f)));
    float v = 0.5f + 0.5f * sinf(x / 25.0f + t * 0.6f + 1.5f * sinf(y / 35.0f + t * 0.35f));
    v = (0.08f + 0.92f * powf(v, ex)) * bright;
    float r, g, b; hsvF((uint16_t)hue, r, g, b);
    fbSet(i, r * v, g * v, b * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 27 kaarsjes

static void animCandles() {
  static uint8_t (*levelP)[MAX_LEDS] = nullptr, (*targetP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(levelP) || !scratch(targetP)) return;
  uint8_t (&level)[MAX_LEDS] = *levelP, (&target)[MAX_LEDS] = *targetP;
  static uint16_t (*outTimerP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(outTimerP)) return;
  uint16_t (&outTimer)[MAX_LEDS] = *outTimerP;
  if (animFresh) for (uint16_t i = 0; i < NUM_LEDS; i++) { level[i] = target[i] = 180; outTimer[i] = 0; }
  float flick = Ps(0, 50), warm = Ps(1, 30), bright = Ps(3, 100);
  uint8_t chance = 2 + flick * 25, lo = 200 - flick * 120;
  bool blowOut = Pb(2, false);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    if (outTimer[i]) { outTimer[i]--; target[i] = 0; }
    else if (esp_random() % 100 < chance) target[i] = lo + esp_random() % (256 - lo);   // nieuwe vlamhoogte
    if (blowOut && esp_random() % 20000 < 3) outTimer[i] = 40 + esp_random() % 60;      // even uitgewaaid
    level[i] += ((int)target[i] - level[i]) / 3;
    float v = level[i] / 255.0f * bright;
    fbSet(i, 255 * v, (150 + 100 * warm) * v, (30 + 90 * warm) * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 28 pac-man

static void animPacman() {
  const uint8_t MAXG = 50;
  static Walker pac, ghosts[MAXG];
  static uint8_t eaten[(MAX_LEDS + 7) / 8];
  static uint16_t pellets[4];
  static float power = 0, roundT = 0;
  uint8_t ng = min<uint8_t>(P(0, 3), MAXG);
  bool dots = Pb(1, true), usePellets = Pb(2, true);
  float rate = Pr(3, 40, 6, 40);                        // stappen per seconde
  auto isDot = [](uint16_t i) { return i % 3 == 0; };
  auto resetRound = [&]() {
    memset(eaten, 0, sizeof(eaten));
    for (auto &p : pellets) p = esp_random() % NUM_LEDS;
    roundT = 0;
  };
  if (animFresh) {
    walkerStart(pac, esp_random() % NUM_LEDS);
    for (uint8_t g = 0; g < MAXG; g++) walkerStart(ghosts[g], esp_random() % NUM_LEDS);
    resetRound(); power = 0;
  }
  roundT += animDt;
  if (power > 0) power -= animDt;
  pac.acc += animDt * rate;
  while (pac.acc >= 1) {
    pac.acc -= 1;
    walkStep(pac, 35);
    eaten[pac.cur / 8] |= 1 << (pac.cur % 8);
    for (auto &p : pellets) if (usePellets && p == pac.cur) { power = 6; p = 0xFFFF; }
  }
  for (uint8_t g = 0; g < ng; g++) {
    Walker &w = ghosts[g];
    w.acc += animDt * rate * (power > 0 ? 0.5f : 0.85f);
    while (w.acc >= 1) { w.acc -= 1; walkStep(w, 50); }
    if (power > 0 && (w.cur == pac.cur || w.prev == pac.cur)) walkerStart(w, esp_random() % NUM_LEDS);   // opgegeten
  }
  uint16_t left = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) if (isDot(i) && !(eaten[i / 8] & (1 << (i % 8)))) left++;
  if (left < 5 || roundT > 90) resetRound();
  fbClear();
  if (dots)
    for (uint16_t i = 0; i < NUM_LEDS; i++)
      if (isDot(i) && !(eaten[i / 8] & (1 << (i % 8)))) fbSet(i, 150, 125, 95);  // stippen (gamma maakt lage waarden onzichtbaar)
  bool blink = fmodf(tsec(), 0.3f) < 0.15f;
  if (usePellets) for (auto &p : pellets) if (p != 0xFFFF && blink) fbSet(p, 255, 255, 255);   // krachtpillen
  static const uint8_t gc[4][3] = {{255, 0, 0}, {255, 120, 200}, {0, 220, 255}, {255, 140, 0}};
  for (uint8_t g = 0; g < ng; g++) {
    const uint8_t *c = gc[g % 4];
    bool scared = power > 0, flash = power < 2 && blink;
    float r = scared ? (flash ? 255 : 30) : c[0], gg = scared ? (flash ? 255 : 60) : c[1], b = scared ? 255 : c[2];
    fbSet(ghosts[g].cur, r, gg, b); fbSet(ghosts[g].prev, r * 0.5f, gg * 0.5f, b * 0.5f);
  }
  fbSet(pac.cur, 255, 220, 0);
  if (!blink) fbSet(pac.prev, 255, 220, 0);             // "hap-hap"
  fbPush();
}

// ---------------------------------------------------------------- 29 meteorenregen

struct Meteor { bool on; float x, y, v, dx, dy; uint16_t hue; };
static Meteor meteors[8];
struct Impact { bool on; float x, y, age; uint16_t hue; };
static Impact impacts[4];

static void animMeteors() {
  if (animFresh) { for (auto &m : meteors) m.on = false; for (auto &im : impacts) im.on = false; fbClear(); }
  float rate = Pr(0, 40, 0.3f, 6), R = Pr(3, 50, 5, 15), speed = Pr(5, 50, 0.4f, 1.6f);
  uint8_t dirMode = P(2, 0), colKind = P(4, 2);           // standaard willekeurige kleuren
  bool impact = Pb(6, false);
  fbFade(powf(10, -2.3f + 1.9f * Ps(1, 60)));          // lange of korte staarten
  if (frand(0, 1) < rate * animDt)
    for (auto &m : meteors)
      if (!m.on) {
        uint8_t d = dirMode == 3 ? esp_random() % 3 : dirMode;
        float dx = d == 0 ? -0.8f : (d == 1 ? 0.8f : 0), dy = d == 2 ? 1.0f : 0.6f;
        float sx = d == 0 ? frand(120, 330) : (d == 1 ? frand(-75, 135) : frand(10, 245));
        m = {true, sx, frand(-40, 20), frand(110, 190) * speed, dx, dy,
             (uint16_t)(colKind == 1 ? accentHue : esp_random())};
        break;
      }
  for (auto &m : meteors) {
    if (!m.on) continue;
    m.x += m.v * m.dx * animDt; m.y += m.v * m.dy * animDt;
    if (m.y > 245 && impact) {                           // inslag
      for (auto &im : impacts) if (!im.on) { im = {true, m.x, 245, 0, m.hue}; break; }
      m.on = false; continue;
    }
    if (m.x < -20 || m.x > 275 || m.y > 275) { m.on = false; continue; }
    float cr = 230, cg = 240, cb = 255;
    if (colKind) hsvF(m.hue, cr, cg, cb);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float dx = posX(i) - m.x, dy = posY(i) - m.y;
      if (fabsf(dx) > R || fabsf(dy) > R) continue;
      float d = sqrtf(dx * dx + dy * dy);
      if (d < R) { float v = 1 - d / R; fbAdd(i, cr * v, cg * v, cb * v); }
    }
  }
  for (auto &im : impacts) {                             // explosie bij de inslag
    if (!im.on) continue;
    im.age += animDt;
    if (im.age > 0.8f) { im.on = false; continue; }
    float rad = im.age * 90, I = 1 - im.age / 0.8f, cr = 255, cg = 200, cb = 120;
    if (colKind) hsvF(im.hue, cr, cg, cb);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float dx = posX(i) - im.x, dy = posY(i) - im.y;
      if (fabsf(dx) > rad + 8 || fabsf(dy) > rad + 8) continue;
      float ring = fabsf(sqrtf(dx * dx + dy * dy) - rad);
      if (ring < 8) { float v = I * (1 - ring / 8); fbAdd(i, cr * v, cg * v, cb * v); }
    }
  }
  fbPush(0.05f);
}

// ---------------------------------------------------------------- 30 ruitenwisser

static void animWiper() {
  if (animFresh) fbClear();
  uint8_t piv = P(2, 0), wipers = constrain(P(1, 1), 1, 2), colKind = P(4, 0);
  float px = piv == 0 ? hatTopX : (piv == 1 ? bellyX : 128), py = piv == 0 ? hatTopY : (piv == 1 ? bellyY : 255);
  float base = piv == 2 ? -HALF_PI : HALF_PI;            // vanaf midden onder wijst hij omhoog
  float len = Pr(5, 100, 60, 400), sw = sinf(tsec() * Pr(3, 50, 0.6f, 2.6f));
  // zwaaien van net buiten de ene kant van het ontwerp tot net buiten de andere kant
  float lo = 1e9f, hi = -1e9f, bx = cosf(base), by = sinf(base);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float dx = posX(i) - px, dy = posY(i) - py, d2 = dx * dx + dy * dy;
    if (d2 < 1600 || d2 > len * len) continue;           // vlak bij het scharnier (muts) of buiten bereik
    float rel = atan2f(dy * bx - dx * by, dx * bx + dy * by);   // hoek t.o.v. de rustrichting
    lo = min(lo, rel); hi = max(hi, rel);
  }
  if (lo > hi) { lo = -1; hi = 1; }
  float margin = Pr(0, 20, 0, 0.5f);                     // "voorbij de rand": 0..~30 graden
  float mid = (lo + hi) / 2, amp = min((hi - lo) / 2 + margin, PI);
  fbFade(0.02f);
  float cr, cg, cb; hsvF(accentHue, cr, cg, cb, 120);   // lichte tint van de accentkleur
  if (colKind == 1) cr = cg = cb = 255;
  for (uint8_t w = 0; w < wipers; w++) {
    float a = base + mid + amp * (w ? -sw : sw);        // tweede wisser spiegelt
    float ux = cosf(a), uy = sinf(a);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float dx = posX(i) - px, dy = posY(i) - py;
      float along = dx * ux + dy * uy, across = fabsf(dx * uy - dy * ux);
      if (along > 0 && along < len && across < 6) {
        float v = 1 - across / 6;
        if (colKind == 2) hsvF(hueOf(along * 300), cr, cg, cb);
        fbAdd(i, cr * v, cg * v, cb * v);
      }
    }
  }
  fbPush(0.12f);
}

// ---------------------------------------------------------------- 31 pixel-explosie

static void animExplode() {
  static float cx = 128, cy = 128;
  static int lastCyc = -1;
  float D = Pr(5, 50, 2.5f, 0.6f), hold = Pr(2, 30, 0.2f, 3), thick = Pr(1, 50, 6, 22);
  bool outOnly = Pb(3, false);
  uint8_t c = P(0, 0), colKind = P(4, 0);
  float total = outOnly ? hold + D + hold + 0.8f : hold + D + hold + D;
  int n = (int)(tsec() / total);
  float cyc = fmodf(tsec(), total), r;
  if (n != lastCyc) {                                    // nieuw middelpunt per ronde
    lastCyc = n;
    if (c == 0) { cx = bellyX; cy = bellyY; } else if (c == 1) { cx = faceX; cy = faceY; }
    else { uint16_t i = esp_random() % NUM_LEDS; cx = posX(i); cy = posY(i); }
  }
  if (cyc < hold) { fbBase(1.0f); fbPush(); return; }
  cyc -= hold;
  bool out = cyc < D;
  if (out) r = cyc / D * 220;
  else if ((cyc -= D) < hold) { fbClear(); fbPush(); return; }
  else if (outOnly) { fbBase(clamp01((cyc - hold) / 0.8f)); fbPush(); return; }   // langzaam terug
  else r = 220 - (cyc - hold) / D * 220;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float dx = posX(i) - cx, dy = posY(i) - cy, d = sqrtf(dx * dx + dy * dy);
    float ring = fabsf(d - r);
    if (ring < thick) {                                  // de wegvliegende rand
      float v = 1 - ring / thick, cr, cg, cb;
      if (colKind == 1) hsvF(accentHue, cr, cg, cb);
      else if (colKind == 2) hsvF((uint16_t)(fmodf(d * 60, 9000)), cr, cg, cb);
      else hsvF((uint16_t)((atan2f(dy, dx) + PI) / TWO_PI * 65535), cr, cg, cb);
      fbSet(i, cr * v, cg * v, cb * v);
    } else if (d > r) fbSet(i, baseCol[i][0], baseCol[i][1], baseCol[i][2]);   // nog heel
    else fbSet(i, 0, 0, 0);                              // al weggevlogen
  }
  fbPush();
}

// ---------------------------------------------------------------- 32 aftellen

// Instellingen van "aftellen" worden ook gebruikt door de automatische oud-en-nieuw,
// ook als er een andere animatie draait. Daarom apart bijgehouden.
static uint8_t cdSeconds = 60, cdMinutes = 10, cdHue = 28;
static bool cdFlash = true;
static void refreshCountdownOpts() {
  uint8_t b[NOPT + 2];
  uint16_t mask = 0;
  if (prefs.getBytes(optKey(32).c_str(), b, sizeof(b)) == sizeof(b)) mask = b[NOPT] | (b[NOPT + 1] << 8);
  auto get = [&](uint8_t k, uint8_t def) { return (mask >> k) & 1 ? b[k] : def; };
  static const uint8_t secs[3] = {10, 30, 60};
  cdSeconds = secs[min<uint8_t>(get(0, 2), 2)];
  cdMinutes = constrain(get(1, 10), 1, 30);
  cdHue = get(2, 28);
  cdFlash = get(3, 1);
}

// Aftellen: de balk loopt leeg en het knipperen gaat van langzaam naar heel snel.
static void drawCountdown(float secLeft, float total) {
  fbClear();
  float tau = total - secLeft;                          // verstreken tijd
  float f0 = 0.5f, f1 = 8.0f;                           // knipperfrequentie loopt op
  float phase = TWO_PI * (f0 * tau + (f1 - f0) * tau * tau / (2 * total));
  float pulse = 0.35f + 0.65f * (0.5f + 0.5f * cosf(phase));
  if (cdFlash && secLeft < 10) pulse = fmodf(secLeft, 1.0f) > 0.5f ? 1.0f : 0.15f;   // laatste 10 s per seconde
  uint16_t n = (uint16_t)(NUM_LEDS * clamp01(secLeft / total));
  float r, g, b; hsvF(cdHue * 256, r, g, b);
  for (uint16_t i = 0; i < n; i++) fbSet(i, r * pulse, g * pulse, b * pulse);
  fbPush();
}

// Echte tijd: is het 31 dec in de laatste minuten of 1 jan net na middernacht?
// Geeft seconden tot middernacht (positief) of seconden erna (negatief); 9999 = niet rond oud en nieuw.
static float newYearOffset() {
  struct tm t;
  if (!getLocalTime(&t, 0)) return 9999;
  float frac = (millis() % 1000) / 1000.0f;
  if (t.tm_mon == 11 && t.tm_mday == 31 && t.tm_hour == 23) {
    float left = 3600 - (t.tm_min * 60 + t.tm_sec) - frac;
    if (left <= cdSeconds) return left;
  }
  if (t.tm_mon == 0 && t.tm_mday == 1 && t.tm_hour == 0 && t.tm_min < cdMinutes)
    return -(t.tm_min * 60 + t.tm_sec);
  return 9999;
}

static void animCountdown() {
  static bool boom = false;
  float off = newYearOffset(), total = cdSeconds;
  if (off == 9999) {                                    // geen oud en nieuw: demo
    total = min<uint8_t>(cdSeconds, 15);
    float cyc = fmodf(tsec(), total + 12);
    off = cyc < total ? total - cyc : -(cyc - total);
  }
  if (off > 0) { boom = false; drawCountdown(off, total); return; }
  if (!boom) {                                          // pats boem: alles wit, dan vuurwerk
    boom = true;
    for (uint16_t i = 0; i < NUM_LEDS; i++) fbSet(i, 255, 255, 255);
    fbPush();
    return;
  }
  FwShow o = FW_DEFAULT; o.rate = 2.5f;                 // feestelijker dan de gewone show
  fireworksShow(o);
}

// ---------------------------------------------------------------- 33 klok

static void animClock() {
  struct tm t;
  bool haveTime = getLocalTime(&t, 0);
  float hour, minute, second;
  if (haveTime) { second = t.tm_sec + (millis() % 1000) / 1000.0f; minute = t.tm_min + second / 60; hour = (t.tm_hour % 12) + minute / 60.0f; }
  else { second = fmodf(tsec() * 6, 60); minute = fmodf(tsec(), 60.0f); hour = fmodf(tsec() / 12.0f, 12.0f); }   // geen tijd: demo
  float thick = Pr(0, 50, 0.5f, 1.5f);
  static const uint8_t pal[3][2][3] = {{{255, 170, 0}, {255, 255, 255}}, {{255, 0, 0}, {0, 220, 0}}, {{0, 90, 255}, {255, 255, 255}}};
  uint8_t set = min<uint8_t>(P(3, 0), 2);
  float hc[3] = {(float)pal[set][0][0], (float)pal[set][0][1], (float)pal[set][0][2]};
  float mc[3] = {(float)pal[set][1][0], (float)pal[set][1][1], (float)pal[set][1][2]};
  if (Pb(6, false)) {                                   // elke minuut andere kleuren
    uint16_t seed = haveTime ? t.tm_hour * 60 + t.tm_min : (uint16_t)minute;
    hsvF(seed * 9973, hc[0], hc[1], hc[2]); hsvF(seed * 9973 + 30000, mc[0], mc[1], mc[2]);
  }
  fbBase(Ps(4, 18));
  auto hand = [&](float turns, float length, float w, const float *c) {
    float a = turns * TWO_PI - HALF_PI;                 // 12 uur = recht omhoog
    float ux = cosf(a), uy = sinf(a);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float dx = posX(i) - bellyX, dy = posY(i) - bellyY;
      float along = dx * ux + dy * uy, across = fabsf(dx * uy - dy * ux);
      float ww = (w + along * 0.35f) * thick;           // wig: breder naar buiten
      if (along > 4 && along < length && across < ww) { float v = 1 - across / ww; fbAdd(i, c[0] * v, c[1] * v, c[2] * v); }
    }
  };
  hand(hour / 12.0f, 95, 8, hc);                        // uurwijzer
  hand(minute / 60.0f, 170, 5, mc);                     // minutenwijzer
  if (Pb(1, false)) { const float sc[3] = {255, 0, 0}; hand(second / 60.0f, 190, 2, sc); }   // secondewijzer
  if (haveTime && Pb(2, true) && t.tm_min % 15 == 0 && t.tm_sec < 6) drawWave(tsec());   // kwartier: zwaaien
  if (haveTime && Pb(5, true) && (t.tm_min == 0 || t.tm_min == 30) && t.tm_sec < 10 && fmodf(tsec(), 0.5f) < 0.25f)
    for (uint16_t i = 0; i < NUM_LEDS; i++) fbAdd(i, 90, 90, 90);   // knipperen op het hele en halve uur
  fbPush();
}
