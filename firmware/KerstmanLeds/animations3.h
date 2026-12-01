// Derde reeks animaties (modus 34..50). Ingevoegd na animations2.h; gebruikt
// dezelfde beeldbuffer (fb), hulpjes en onderdelen.
#pragma once

static inline bool isRedBase(uint16_t i) { return baseCol[i][0] > 200 && baseCol[i][1] < 50; }

// ---------------------------------------------------------------- 34 hartslag

static void animHeartbeat() {
  float period = 60.0f / constrain(P(0, 55), 40, 160);
  float ph = fmodf(tsec(), period), k = 5 * 1.1f / period;
  float p = expf(-ph * k) + 0.7f * (ph > period * 0.23f ? expf(-(ph - period * 0.23f) * k) : 0);   // "ba-dum"
  p = clamp01(p);
  float glowAmt = Ps(1, 60) * 1.33f, rest = Ps(2, 50);
  float hr, hg, hb; hsvF(P(3, 0) * 256, hr, hg, hb);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    if (isRedBase(i)) { float v = 0.45f + 0.55f * p; fbSet(i, hr * v, hg * v, hb * v); continue; }
    float d = hypotf(posX(i) - bellyX, posY(i) - bellyY);
    float glow = p * clamp01(1 - d / 150) * glowAmt;     // gloed naar buiten
    fbSet(i, baseCol[i][0] * rest + hr * glow, baseCol[i][1] * rest + hg * glow, baseCol[i][2] * rest + hb * glow);
  }
  fbPush();
}

// ---------------------------------------------------------------- 35 snoepstok

static void animCandyCane() {
  float period = Pr(0, 40, 8, 45), a = Ps(1, 25) * PI;  // 25% = schuin (zoals eerst)
  float ux = cosf(a), uy = sinf(a), t = tsec() * (P(3, 0) ? -0.6f : 0.6f);
  static const uint8_t second[3][3] = {{255, 255, 255}, {0, 200, 0}, {255, 170, 0}};
  const uint8_t *c2 = second[min<uint8_t>(P(2, 0), 2)];
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float u = (posX(i) * ux + posY(i) * uy) * 1.414f / period + t;
    float f = u - floorf(u);
    float red = clamp01((fabsf(f - 0.5f) - 0.18f) * 8);           // zachte rand
    fbSet(i, 255 * red + c2[0] * (1 - red), c2[1] * (1 - red), c2[2] * (1 - red));
  }
  fbPush();
}

// ---------------------------------------------------------------- 36 kerstboomlichtjes

static void animTreeLights() {
  static const uint8_t pal[4][5][3] = {
    {{255, 0, 0}, {0, 200, 0}, {255, 160, 0}, {0, 60, 255}, {255, 60, 0}},          // klassiek
    {{255, 170, 70}, {255, 150, 50}, {255, 190, 100}, {255, 160, 60}, {255, 180, 90}},  // warm wit
    {{180, 200, 255}, {0, 120, 255}, {255, 255, 255}, {120, 160, 255}, {200, 230, 255}},  // koud
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}};                        // regenboog (berekend)
  float t = tsec(), hz = Pr(0, 40, 0.1f, 1.0f);
  uint8_t groups = constrain(P(1, 4), 2, 6), set = min<uint8_t>(P(2, 0), 3);
  bool soft = Pb(3, false);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t c = (i * 7 + i / 5) % 5, g = (i / 3) % groups;
    float s = sinf(t * TWO_PI * hz + g * TWO_PI / groups);
    float v = soft ? 0.12f + 0.88f * (0.5f + 0.5f * s) : (s > -0.2f ? 1.0f : 0.12f);
    float r = pal[set][c][0], gg = pal[set][c][1], b = pal[set][c][2];
    if (set == 3) hsvF((uint16_t)(c * 13107), r, gg, b);
    fbSet(i, r * v, gg * v, b * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 37 rijp

static void animFrost() {
  float freeze = Pr(0, 50, 9, 1), hold = Pr(1, 30, 0, 6);  // hoe hoger, hoe sneller bevriezen
  float cyc = fmodf(tsec(), freeze * 2 + hold), edge;
  if (cyc < freeze) edge = bellyReach * (1 - cyc / freeze);       // bevriezen van buiten naar binnen
  else if (cyc < freeze + hold) edge = 0;                          // helemaal bevroren
  else edge = bellyReach * (cyc - freeze - hold) / freeze;          // ontdooien van binnen naar buiten
  uint8_t sparkle = Ps(2, 40) * 10;                                // kans in procenten
  static const uint8_t ice[3][3] = {{230, 240, 255}, {150, 200, 255}, {200, 150, 255}};
  const uint8_t *c = ice[min<uint8_t>(P(3, 1), 2)];
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float d = hypotf(posX(i) - bellyX, posY(i) - bellyY);
    if (d > edge) {
      float s = esp_random() % 100 < sparkle ? 255 : 0;            // glinsterende kristallen
      fbSet(i, c[0] + s * 0.4f, c[1] + s * 0.2f, c[2]);
    } else fbSet(i, baseCol[i][0], baseCol[i][1], baseCol[i][2]);
  }
  fbPush();
}

// ---------------------------------------------------------------- 38 sterrenhemel

static void animStarSky() {
  static uint8_t (*twP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(twP)) return;
  uint8_t (&tw)[MAX_LEDS] = *twP;
  if (animFresh) memset(tw, 0, sizeof(tw));
  float keep = powf(10, -1.7f + 1.5f * Ps(3, 50));
  uint16_t k = (uint16_t)(256.0f * powf(keep, animDt));
  for (uint16_t i = 0; i < NUM_LEDS; i++) tw[i] = (tw[i] * k) >> 8;
  int spawn = (int)(animDt * Pr(0, 40, 5, 60) * max(1.0f, NUM_LEDS / 250.0f) + frand(0, 1));   // meer leds: meer sterren
  while (spawn-- > 0) tw[esp_random() % NUM_LEDS] = 200 + esp_random() % 56;
  float nr, ng, nb; hsvF(P(2, 170) * 256, nr, ng, nb);
  nr *= 0.3f; ng *= 0.3f; nb *= 0.3f;                               // donkere nacht in de gekozen kleur
  // af en toe een lange vallende ster: 1,2 s over het hele beeld
  float every = Pr(1, 40, 2, 15), cyc = fmodf(tsec(), every), hx = 0, hy = 0;
  bool star = cyc < 1.2f;
  const float dx = -0.8f, dy = 0.6f;
  if (star) { hx = 300 - cyc / 1.2f * 400; hy = -20 + cyc / 1.2f * 300; }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float r = nr + tw[i] * 0.85f, g = ng + tw[i] * 0.9f, b = nb + tw[i];
    if (star) {
      float px = posX(i) - hx, py = posY(i) - hy;
      float behind = -(px * dx + py * dy), side = fabsf(px * dy - py * dx);
      if (behind > -5 && behind < 90 && side < 5) {
        float v = (1 - clamp01(behind / 90)) * (1 - side / 5) * 255;
        r += v; g += v; b += v;
      }
    }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 39 cadeautjes-regen

struct Gift { bool on, landed; float x, y, v; uint16_t hue; };
static Gift gifts[48];

static void animGifts() {
  static float ground[16];
  static float next = 0;
  if (animFresh) { for (auto &g : gifts) g.on = false; for (auto &h : ground) h = 255; next = 0; }
  float every = Pr(0, 50, 0.8f, 0.06f), half = Pr(1, 50, 4, 14), speed = Pr(2, 50, 30, 180);
  uint8_t pal = P(3, 2);
  if ((next -= animDt) <= 0) {
    next = every * frand(0.6f, 1.4f);
    static const uint16_t xmas[4] = {0, 21845, 7000, 0};           // rood, groen, goud, (wit apart)
    for (auto &g : gifts)
      if (!g.on) {
        uint16_t hue = pal == 0 ? xmas[esp_random() % 3] : (uint16_t)(esp_random() & 0xFFFF);
        g = {true, false, frand(8, 248), -half, speed * frand(0.8f, 1.2f), hue};
        break;
      }
  }
  bool full = false;
  for (auto &g : gifts) {
    if (!g.on || g.landed) continue;
    g.y += g.v * animDt;
    int col = constrain((int)(g.x / 16), 0, 15);
    if (g.y >= ground[col] - half) {                               // op de stapel
      g.y = ground[col] - half; g.landed = true; ground[col] -= half * 2;
      if (ground[col] < 110) full = true;
    }
  }
  if (full) { for (auto &g : gifts) g.on = false; for (auto &h : ground) h = 255; }   // stapel vol: opnieuw
  fbBase(0.12f);
  for (auto &g : gifts) {
    if (!g.on) continue;
    float r, gg, b; hsvF(g.hue, r, gg, b, pal == 1 ? 110 : 255);   // pastel = minder verzadigd
    for (uint16_t i = 0; i < NUM_LEDS; i++)
      if (fabsf(posX(i) - g.x) < half && fabsf(posY(i) - g.y) < half) fbSet(i, r, gg, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 40 lavalamp

struct Blob { float x, y, vy, r, ph; uint16_t hue; };
static Blob blobs[8];

static void animLava() {
  uint8_t n = constrain(P(0, 5), 2, 8), pal = P(2, 0);
  float size = Pr(1, 50, 0.5f, 1.5f);
  if (animFresh)
    for (uint8_t k = 0; k < 8; k++)
      blobs[k] = {frand(30, 226), frand(0, 255), -frand(12, 28), frand(28, 45), frand(0, 6), (uint16_t)(k * 8192)};
  for (uint8_t k = 0; k < n; k++) {
    Blob &b = blobs[k];
    b.y += b.vy * animDt;
    if (b.y < -b.r * size) { b.y = 255 + b.r * size; b.x = frand(30, 226); }
  }
  float t = tsec();
  float br, bg, bb; hsvF(P(3, 213) * 256, br, bg, bb);
  br *= 0.15f; bg *= 0.15f; bb *= 0.15f;
  float bxs[8], bys[8], r2s[8];                          // per blob één keer uitrekenen
  for (uint8_t k = 0; k < n; k++) {
    bxs[k] = blobs[k].x + 18 * sinf(t * 0.5f + blobs[k].ph);
    bys[k] = blobs[k].y;
    r2s[k] = blobs[k].r * size * blobs[k].r * size;
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float best = 0, field = 0; uint8_t who = 0;
    float px = posX(i), py = posY(i);
    for (uint8_t k = 0; k < n; k++) {
      float dx = px - bxs[k], dy = py - bys[k];
      float f = r2s[k] / (dx * dx + dy * dy + 1);
      field += f;
      if (f > best) { best = f; who = k; }
    }
    float v = clamp01((field - 0.5f) * 1.5f), r, g, b;
    uint16_t hue;
    switch (pal) {
      case 1: hue = (who * 2300 + hueOf(t * 300)) % 10000; break;          // warm
      case 2: hue = 30000 + (who * 2600 + hueOf(t * 300)) % 15000; break;  // koud
      case 3: hue = who % 3 == 0 ? 0 : (who % 3 == 1 ? 21845 : 7000); break;    // kerst
      default: hue = blobs[who].hue + hueOf(t * 800);                      // regenboog
    }
    hsvF(hue, r, g, b);
    fbSet(i, br + r * v, bg + g * v, bb + b * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 41 plasma

static void animPlasma() {
  float t = tsec() * Pr(2, 50, 0.3f, 2.0f), sc = Pr(0, 50, 2.0f, 0.5f), bright = Ps(3, 100);
  uint8_t pal = P(1, 0);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i) * sc, y = posY(i) * sc, dx = x - 128 * sc, dy = y - 128 * sc;
    float v = sinf(x / 16 + t) + sinf(y / 12 + t * 1.3f) + sinf((x + y) / 20 + t * 0.7f) +
              sinf(sqrtf(dx * dx + dy * dy) / 10 - t * 1.1f);
    float u = (v + 4) / 8, r, g, b;                    // 0..1
    switch (pal) {
      case 1: hsvF((uint16_t)(u * 9000), r, g, b); break;                         // vuur
      case 2: hsvF((uint16_t)(30000 + u * 14000), r, g, b, 140 + u * 115); break; // ijs
      case 3: hsvF(u < 0.5f ? 0 : 21845, r, g, b, 255); { float m = fabsf(u - 0.5f) * 2; r *= m; g *= m; b *= m; } break;   // kerst
      default: hsvF(hueOf(u * 65535 + t * 2000), r, g, b);
    }
    fbSet(i, r * bright, g * bright, b * bright);
  }
  fbPush();
}

// ---------------------------------------------------------------- 42 kleurenwiel vanuit het hoofd

static void animColorWheel() {
  uint8_t c = P(0, 0), rounds = constrain(P(2, 1), 1, 4);
  float cx = c == 0 ? faceX : (c == 1 ? bellyX : 128), cy = c == 0 ? faceY : (c == 1 ? bellyY : 128);
  float rot = tsec() * 0.6f * (P(1, 0) ? -1 : 1), D = 600 - 450 * Ps(3, 50);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float dx = posX(i) - cx, dy = posY(i) - cy;
    float a = atan2f(dy, dx) + rot, d = sqrtf(dx * dx + dy * dy);
    float r, g, b; hsvF(hueOf(a / TWO_PI * 65536 * rounds), r, g, b);
    float v = max(0.25f, 1 - d / D);
    fbSet(i, r * v, g * v, b * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 43 discobal

// Vlekjes draaien in cirkels rond het midden; "Vullen van/tot" zet de kleinste en grootste baan
// als deel van de afstand tot de verste led, zodat 0..100% het hele ontwerp raakt.
static void animDisco() {
  static float rot = 0, maxR = 180;
  if (animFresh) {
    maxR = 1;
    for (uint16_t i = 0; i < NUM_LEDS; i++) maxR = max(maxR, hypotf(posX(i) - 128, posY(i) - 128));
  }
  rot += animDt * Pr(2, 50, 0.3f, 2.1f) * (P(6, 0) ? -1 : 1);
  uint8_t n = 6 + Ps(0, 50) * 54;
  float R0 = Pr(1, 40, 5, 40);
  float lo = Ps(4, 0), hi = Ps(5, 100);
  if (lo > hi) { float t = lo; lo = hi; hi = t; }
  bool white = Pb(3, false);
  fbBase(Ps(7, 5));
  for (uint8_t s = 0; s < n; s++) {
    float f = fmodf(s * 0.618034f + 0.3f, 1.0f);                  // vaste baan per vlekje, gelijk verdeeld
    float a = s * 2.4f + rot, R = (lo + (hi - lo) * f) * (maxR + R0 * 0.5f);
    float sx = 128 + R * cosf(a), sy = 128 + R * sinf(a);
    float r, g, b;
    if (white || s % 3 == 0) { r = g = b = 255; } else hsvF(s * 9000, r, g, b);
    int ix = (int)sx, iy = (int)sy, ir = (int)R0 + 1;    // snelle voorselectie met hele getallen
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int ddx = (int)posX(i) - ix, ddy = (int)posY(i) - iy;
      if (ddx > ir || ddx < -ir || ddy > ir || ddy < -ir) continue;
      float dx = posX(i) - sx, dy = posY(i) - sy;
      float d = sqrtf(dx * dx + dy * dy);
      if (d < R0) { float v = 1 - d / R0; fbAdd(i, r * v, g * v, b * v); }
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 44 spotlicht

static void spotPos(float t, float phase, bool face, float &sx, float &sy) {
  float cyc = fmodf(t + phase * 5, 10.0f);
  float wx = 128 + 95 * sinf(t * 0.45f + phase), wy = 128 + 85 * sinf(t * 0.31f + 1 + phase * 2);   // zoeken
  if (!face || cyc < 6) { sx = wx; sy = wy; return; }
  float f = clamp01((cyc - 6) / 1.2f); f = f * f * (3 - 2 * f);                   // naar het gezicht
  sx = wx + (faceX - wx) * f; sy = wy + (faceY - wy) * f;
}

static void animSpotlight() {
  float t = tsec(), R = Pr(0, 40, 15, 80);
  bool face = Pb(1, true), two = Pb(3, false);
  uint8_t col = P(2, 0);
  float sx1, sy1, sx2 = -999, sy2 = -999;
  spotPos(t, 0, face, sx1, sy1);
  if (two) spotPos(t, 3.1f, false, sx2, sy2);
  float ar, ag, ab; hsvF(accentHue, ar, ag, ab);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float d = min(hypotf(posX(i) - sx1, posY(i) - sy1), hypotf(posX(i) - sx2, posY(i) - sy2));
    float l = powf(clamp01(1 - d / R), 0.8f);
    float r = baseCol[i][0], g = baseCol[i][1], b = baseCol[i][2];
    if (col == 1) { r = g = b = 255; } else if (col == 2) { r = ar; g = ag; b = ab; }
    float v = 0.05f + 0.95f * l;
    fbSet(i, (col ? baseCol[i][0] * 0.05f : 0) + r * (col ? l : v), (col ? baseCol[i][1] * 0.05f : 0) + g * (col ? l : v),
          (col ? baseCol[i][2] * 0.05f : 0) + b * (col ? l : v));
  }
  fbPush();
}

// ---------------------------------------------------------------- 45 vijver

struct Drop { bool on; float x, y, age; };
static Drop drops[10];

static void animPond() {
  static float next = 0;
  if (animFresh) { for (auto &d : drops) d.on = false; next = 0; }
  float every = Pr(0, 50, 1.6f, 0.2f), gap = Pr(1, 50, 10, 34), speed = Pr(3, 50, 30, 110);
  uint8_t water = P(2, 0);
  float wr = 120, wg = 220, wb = 255;
  if (water == 1) { wr = 100; wg = 255; wb = 160; } else if (water == 2) hsvF(accentHue, wr, wg, wb);
  if ((next -= animDt) <= 0) {
    next = every * frand(0.6f, 1.4f);
    for (auto &d : drops) if (!d.on) { d = {true, frand(20, 236), frand(20, 236), 0}; break; }
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) fbSet(i, wr * 0.03f, wg * 0.05f, wb * 0.1f);
  for (auto &d : drops) {
    if (!d.on) continue;
    d.age += animDt;
    if (d.age > 2.5f) { d.on = false; continue; }
    float I = 1 - d.age / 2.5f, outer = d.age * speed;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float dx = posX(i) - d.x, dy = posY(i) - d.y;
      if (fabsf(dx) > outer + 8 || fabsf(dy) > outer + 8) continue;
      float dist = sqrtf(dx * dx + dy * dy);
      for (uint8_t k = 0; k < 2; k++) {                   // twee ringen per druppel
        float ring = fabsf(dist - (outer - k * gap));
        if (ring < 8) { float v = (1 - ring / 8) * I * (k ? 0.6f : 1); fbAdd(i, wr * v, wg * v, wb * v); }
      }
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 46 snake

static void animSnake() {
  const uint16_t MAXL = 300;
  static uint16_t body[MAXL], head = 0, len = 6;
  static Walker w;
  static uint16_t apples[6], bonus = 0xFFFF;
  static float bonusT = 0, roundT = 0, flash = 0;
  uint8_t napples = 1 + Ps(1, 50) * 5;
  float rate = Pr(3, 40, 8, 60);
  bool rainbow = Pb(4, false), useBonus = Pb(5, true);
  auto restart = [&]() {
    walkerStart(w, esp_random() % NUM_LEDS);
    len = constrain(P(0, 6), 2, 40); head = 0;
    for (uint16_t k = 0; k < MAXL; k++) body[k] = w.cur;
    for (auto &a : apples) a = esp_random() % NUM_LEDS;
    bonus = 0xFFFF; roundT = 0;
  };
  if (animFresh) { restart(); flash = 0; }
  if (flash > 0) {                                     // te lang geworden: wit en opnieuw
    flash -= animDt;
    for (uint16_t i = 0; i < NUM_LEDS; i++) fbSet(i, 200, 200, 200);
    if (flash <= 0) restart();
    fbPush();
    return;
  }
  roundT += animDt;
  w.acc += animDt * rate;
  static uint8_t occ[(MAX_LEDS + 7) / 8];
  while (w.acc >= 1) {
    w.acc -= 1;
    memset(occ, 0, sizeof(occ));                        // het lijf, zonder het puntje van de staart (dat schuift door)
    for (uint16_t k = 0; k + 1 < len; k++) { uint16_t i = body[(head + MAXL - k) % MAXL]; occ[i >> 3] |= 1 << (i & 7); }
    if (!walkStep(w, 30, occ)) {
      bool deadEnd = true;                              // eind van een los stuk slang (bv. een letter): niet dood,
      for (uint8_t k = 0; k < nbCount[w.cur]; k++)      // maar ergens anders verder (zoals door de rand in Snake)
        if (nb[w.cur][k] != w.prev) deadEnd = false;
      if (!deadEnd) { flash = 0.4f; break; }            // echt ingesloten door het eigen lijf: game over
      uint16_t j = esp_random() % NUM_LEDS;
      for (uint16_t tries = 0; tries < 50 && occAt(occ, j); tries++) j = esp_random() % NUM_LEDS;
      walkerStart(w, j);
    }
    head = (head + 1) % MAXL; body[head] = w.cur;
    for (uint8_t k = 0; k < napples; k++)
      if (apples[k] == w.cur) { len = min<uint16_t>(MAXL - 1, len + 4); apples[k] = esp_random() % NUM_LEDS; }
    if (bonus != 0xFFFF && (w.cur == bonus || (nbCount[bonus] && w.cur == nb[bonus][0]))) {
      len = min<uint16_t>(MAXL - 1, len + 10); bonus = 0xFFFF;
    }
  }
  if (useBonus) {                                      // af en toe een gouden bonusblokje (8 s)
    if (bonus == 0xFFFF && esp_random() % 1000 < 5) { bonus = esp_random() % NUM_LEDS; bonusT = 8; }
    if (bonus != 0xFFFF && (bonusT -= animDt) <= 0) bonus = 0xFFFF;
  }
  if (len >= 250 || roundT > 120) flash = 0.4f;
  fbClear();
  bool blink = fmodf(tsec(), 0.4f) < 0.25f;
  for (uint8_t k = 0; k < napples; k++) if (blink) fbSet(apples[k], 255, 0, 0);
  if (bonus != 0xFFFF) {
    fbSet(bonus, 255, 190, 0);
    for (uint8_t k = 0; k < min<uint8_t>(2, nbCount[bonus]); k++) fbSet(nb[bonus][k], 255, 160, 0);
  }
  float cr, cg, cb; hsvF(P(2, 85) * 256, cr, cg, cb);
  for (uint16_t k = len; k-- > 0;) {                    // van staart naar kop
    uint16_t i = body[(head + MAXL - k) % MAXL];
    float v = k == 0 ? 1.0f : 0.85f - 0.6f * k / len;
    if (rainbow) hsvF((uint16_t)(k * 2500 + animMs * 20), cr, cg, cb);
    if (k == 0) fbSet(i, 255, 255, 255); else fbSet(i, cr * v, cg * v, cb * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 47 tetris

static void animTetris() {
  static uint16_t grid[16][16];                        // 0 = leeg, anders kleur (hue | 1)
  static int px = 0, py = -1, target = 0; static uint16_t phue = 0;
  static uint8_t colorIdx = 0;
  static float fall = 0, flash = 0;
  static bool colHasLed[16];
  uint8_t w = 1 + min<uint8_t>(P(1, 1), 2), pal = P(2, 0);
  bool randomCol = Pb(3, true);
  if (animFresh) {
    memset(grid, 0, sizeof(grid)); py = -1; flash = 0;
    for (int x = 0; x < 16; x++) colHasLed[x] = false;
    for (uint16_t i = 0; i < NUM_LEDS; i++) colHasLed[posX(i) / 16] = true;
  }
  if (flash > 0) {                                     // vol: wit en leeg
    flash -= animDt;
    for (uint16_t i = 0; i < NUM_LEDS; i++) fbSet(i, 200, 200, 200);
    if (flash <= 0) { memset(grid, 0, sizeof(grid)); py = -1; }
    fbPush();
    return;
  }
  auto height = [&](int x) { int y = 0; while (y < 16 && !grid[y][x]) y++; return y; };   // eerste bezette rij
  if (py < 0) {                                         // nieuw blokje: kies zelf de laagste plek
    int bestX = -1, bestY = -1;
    for (int x = 0; x + w <= 16; x++) {
      bool hasLed = false; for (int k = 0; k < w; k++) hasLed |= colHasLed[x + k];
      if (!hasLed) continue;
      int land = 16; for (int k = 0; k < w; k++) land = min(land, height(x + k));
      if (land > bestY || (land == bestY && esp_random() % 2)) { bestY = land; bestX = x; }
    }
    if (bestY <= 1) { flash = 0.5f; fbPush(); return; }   // nergens meer plek: veld is vol
    target = bestX; px = esp_random() % (17 - w); py = 0;
    static const uint16_t xmas[4] = {1, 21845, 7001, 43691};
    if (pal == 1) phue = xmas[randomCol ? esp_random() % 4 : colorIdx++ % 4];
    else phue = randomCol ? (esp_random() & 0xFFFE) | 1 : (uint16_t)((colorIdx++ * 9000) | 1);
  }
  fall += animDt * Pr(0, 50, 2, 14);
  while (fall >= 1 && py >= 0) {
    fall -= 1;
    if (px < target) px++; else if (px > target) px--;  // schuift onderweg naar zijn plek
    bool blocked = py + 1 >= 16;
    for (int k = 0; k < w && !blocked; k++) blocked = grid[py + 1][px + k];
    if (blocked) { for (int k = 0; k < w; k++) grid[py][px + k] = phue; py = -1; break; }
    py++;
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int x = posX(i) / 16, y = posY(i) / 16;
    uint16_t c = grid[y][x];
    if (!c && py >= 0 && y == py && x >= px && x < px + w) c = phue;
    if (c) { float r, g, b; hsvF(c, r, g, b, (c == 43691 && pal == 1) ? 0 : 255); fbSet(i, r, g, b); }
    else fbSet(i, baseCol[i][0] * 0.05f, baseCol[i][1] * 0.05f, baseCol[i][2] * 0.05f);
  }
  fbPush();
}

// ---------------------------------------------------------------- 48 pingpong

static void animPingPong() {
  static float bx = 128, by = 128, vx = 120, vy = 70, ly = 128, ry = 128;
  float R = Pr(0, 50, 5, 17), bat = Pr(1, 50, 12, 48), sp = Pr(3, 50, 0.5f, 1.5f);
  bx += vx * sp * animDt; by += vy * sp * animDt;
  if (by < 8 || by > 248) { vy = -vy; by = constrain(by, 8, 248); }
  if (bx < 18 || bx > 238) { vx = -vx; bx = constrain(bx, 18, 238); vy += frand(-30, 30); }
  ly += (by - ly) * clamp01(animDt * (vx < 0 ? 4 : 1));          // batjes volgen de bal
  ry += (by - ry) * clamp01(animDt * (vx > 0 ? 4 : 1));
  fbFade(0.02f);
  float cr, cg, cb; hsvF(accentHue, cr, cg, cb);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i), y = posY(i);
    if ((x < 22 && fabsf(y - ly) < bat) || (x > 234 && fabsf(y - ry) < bat)) fbSet(i, 255, 255, 255);
    float d = hypotf(x - bx, y - by);
    if (d < R) { float v = 1 - d / R; fbAdd(i, cr * v, cg * v, cb * v); }
  }
  fbPush(Pb(2, false) ? 0.3f : 0.05f);
}

// ---------------------------------------------------------------- 49 wind

struct Streak { float x, y, v, len; uint8_t dir; uint16_t hue; bool black; };
static Streak streaks[24];

static void newStreak(Streak &st, bool anywhere, uint8_t dirMode, uint8_t colKind, float lenK) {
  st.dir = dirMode == 3 ? esp_random() % 3 : dirMode;          // 0 naar links, 1 naar rechts, 2 omlaag
  st.v = frand(200, 350); st.len = frand(40, 90) * lenK;
  st.hue = esp_random();
  st.black = colKind == 2 ? esp_random() % 2 : (colKind == 3 ? esp_random() % 4 == 0 : false);
  float along = anywhere ? frand(-100, 300) : (st.dir == 1 ? frand(-150, -st.len) : frand(260, 400));
  if (st.dir == 2) { st.x = frand(0, 255); st.y = anywhere ? frand(-100, 255) : frand(-150, -st.len); }
  else { st.y = frand(0, 255); st.x = along; }
}

static void animWind() {
  uint8_t n = 4 + Ps(0, 50) * 20, dirMode = P(2, 0), colKind = P(4, 0);
  float lenK = Pr(1, 50, 0.5f, 1.5f);
  if (animFresh) for (auto &st : streaks) newStreak(st, true, dirMode, colKind, lenK);
  fbBase(Ps(3, 60));
  for (uint8_t k = 0; k < n; k++) {
    Streak &st = streaks[k];
    float &pos = st.dir == 2 ? st.y : st.x;
    pos += (st.dir == 0 ? -st.v : st.v) * animDt;                // tegenwind: standaard naar links
    if ((st.dir == 0 && st.x + st.len < 0) || (st.dir == 1 && st.x > 260) || (st.dir == 2 && st.y > 260))
      newStreak(st, false, dirMode, colKind, lenK);
    float cr = 255, cg = 255, cb = 255;
    if (colKind == 1 || (colKind == 3 && !st.black)) hsvF(st.hue, cr, cg, cb);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float a = st.dir == 2 ? posY(i) : posX(i), side = fabsf((st.dir == 2 ? posX(i) : posY(i)) - (st.dir == 2 ? st.x : st.y));
      float start = st.dir == 2 ? st.y : st.x;
      if (side >= 6) continue;
      float f = st.dir == 0 ? (a - start) / st.len : (start - a) / st.len;   // 0 = kop
      if (st.dir != 0 && st.dir != 1 && st.dir != 2) continue;
      if (st.dir == 0 ? (a < start || a > start + st.len) : (a > start || a < start - st.len)) continue;
      float v = (1 - f) * (1 - side / 6);
      if (st.black) fbSet(i, fb[i][0] * (1 - v), fb[i][1] * (1 - v), fb[i][2] * (1 - v));   // zwarte streep
      else fbAdd(i, cr * v, cg * v, cb * v);
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 50 matrix

static void animMatrix() {
  const uint8_t MAXC = 40;
  static float headY[MAXC], speed[MAXC];
  static uint16_t hue[MAXC];
  uint8_t cols = 8 + Ps(0, 50) * 32, colKind = P(2, 0);
  float tail = Pr(1, 50, 20, 120), sp = Pr(3, 50, 0.4f, 1.6f);
  if (animFresh) for (uint8_t c = 0; c < MAXC; c++) { headY[c] = frand(-200, 255); speed[c] = frand(60, 160); hue[c] = esp_random(); }
  for (uint8_t c = 0; c < cols; c++) {
    headY[c] += speed[c] * sp * animDt;
    if (headY[c] > 255 + tail) { headY[c] = frand(-120, -10); speed[c] = frand(60, 160); hue[c] = esp_random(); }
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t c = min<uint8_t>(cols - 1, posX(i) * cols / 256);
    float d = headY[c] - posY(i);                                  // hoe ver boven de kop
    if (d < 0 || d > tail) { fbSet(i, 0, 0, 0); continue; }
    float r = 0, g = 230, b = 40;                                  // groen
    if (colKind == 1) { r = 0; g = 90; b = 255; } else if (colKind == 2) { r = 255; g = 20; b = 0; }
    else if (colKind == 3) hsvF(accentHue, r, g, b); else if (colKind == 4) hsvF(hue[c], r, g, b);
    if (d < 5) fbSet(i, 120 + r * 0.5f, 120 + g * 0.5f, 120 + b * 0.5f);   // kop: licht
    else { float v = 1 - d / tail; fbSet(i, r * v, g * v, b * v); }
  }
  fbPush();
}

// ---------------------------------------------------------------- 2 regenboog (met opties)

static void animRainbowOpt() {
  float width = Pr(0, 40, 40, 300), sat = Ps(2, 100);
  uint8_t dir = P(1, 0);
  float t = (float)((animMs * 10) & 0xFFFF) * (Pb(3, false) ? -1 : 1);   // tint rond: alleen de laatste 16 bits tellen
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float pos;
    switch (dir) {
      case 1: pos = posX(i) * 3.0f; break;                                   // links-rechts
      case 2: pos = posY(i) * 3.0f; break;                                   // boven-onder
      case 3: pos = (atan2f(posY(i) - bellyY, posX(i) - bellyX) + PI) / TWO_PI * width; break;   // rond
      default: pos = i;                                                       // langs de strip
    }
    uint16_t hue = hueOf(t + pos * 65536.0f / width);
    float r, g, b; hsvF(hue, r, g, b, 255 * sat);
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 3/4 vegen, 5 vanuit midden (met opties)

static void animSweepOpt(bool vertical) {
  float W = Pr(0, 40, 10, 120), bg = Ps(3, 0);
  uint8_t colKind = P(1, 0);
  bool pingpong = Pb(2, false);
  float t = tsec() / 2, head;
  if (pingpong) { float f = fmodf(t, 2.0f); head = (f < 1 ? f : 2 - f) * 255; }
  else head = fmodf(t, 1.0f) * (255 + W);
  float ar, ag, ab; hsvF(accentHue, ar, ag, ab);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float p = vertical ? posY(i) : posX(i);
    float v = pingpong ? clamp01(1 - fabsf(p - head) / (W / 2)) : (head - p >= 0 && head - p < W ? 1 - (head - p) / W : 0);
    float r, g, b;
    if (colKind == 1) { r = ar; g = ag; b = ab; }
    else if (colKind == 2) { r = baseCol[i][0]; g = baseCol[i][1]; b = baseCol[i][2]; }
    else hsvF((uint16_t)(animMs * 4 + (uint32_t)(p * 64)), r, g, b);
    fbSet(i, baseCol[i][0] * bg + r * v, baseCol[i][1] * bg + g * v, baseCol[i][2] * bg + b * v);
  }
  fbPush();
}

static void animCenterOpt() {
  uint8_t c = P(1, 0), colKind = P(3, 0);
  float cx = c == 1 ? bellyX : (c == 2 ? faceX : 128), cy = c == 1 ? bellyY : (c == 2 ? faceY : 128);
  float L = Pr(0, 50, 9, 36), depth = Ps(4, 100), sp = Pr(5, 50, 1, 7) * (P(2, 0) ? -1 : 1);
  float t = tsec();
  float ar, ag, ab; hsvF(accentHue, ar, ag, ab);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float dx = posX(i) - cx, dy = posY(i) - cy, r = sqrtf(dx * dx + dy * dy);
    float w = sinf(r / L - t * sp);
    float v = (1 - depth) + depth * (w > 0 ? w : 0);
    float cr, cg, cb;
    if (colKind == 1) { cr = ar; cg = ag; cb = ab; }
    else if (colKind == 2) { cr = baseCol[i][0]; cg = baseCol[i][1]; cb = baseCol[i][2]; }
    else hsvF(hueOf(r * 200), cr, cg, cb);
    fbSet(i, cr * v, cg * v, cb * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 0 looplicht (met opties)

static void animChaseOpt() {
  static float pos = 0;
  static uint16_t lastLog = 0xFFFF;
  if (animFresh) pos = 0;
  pos += animDt * Pr(0, 50, 5, 30) * (100.0f / animSpeed);    // leds per seconde (niet met de algemene snelheid)
  if (pos >= NUM_LEDS) pos -= NUM_LEDS;
  uint8_t every = constrain(P(1, 50), 5, 100), L = constrain(P(2, 1), 1, 20);
  uint16_t p = (uint16_t)pos;
  fbClear();
  for (uint8_t k = 0; k < L; k++) {
    uint16_t i = (p + NUM_LEDS - k) % NUM_LEDS;
    if (i % every == 0) fbSet(i, 255, 0, 0); else fbSet(i, 255, 255, 255);
  }
  if (p % 10 == 0 && p != lastLog) { LOG("chase led %u\n", p); lastLog = p; }
  fbPush();
}
