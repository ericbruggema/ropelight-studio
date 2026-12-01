// Animaties 98..103. Opties en uitleg: web/opts8.js, OPTIES.md.
// Gebruikt de hulpjes uit animations.h (fb*, hsvF, frand, P/Ps/Pr/Pb), animations4.h (a4Hash, a4Dot),
// animations5.h (a5Bounds) en animations6.h (a6Pal).
#pragma once

// ---------------------------------------------------------------- 98 zeepbellen
// Bellen stijgen wiebelend op: dunne glanzende rand met verschuivende tinten, bijna doorzichtig midden.

// Kleurtoon uit een kommagetal, rond (een te grote float naar uint16_t omzetten is niet gedefinieerd)
static inline uint16_t a8Hue(float h) { return (uint16_t)(int32_t)h; }

struct A8Bubble { float x, y, R, vy, ph, popY, hue; float pop; bool on; };

static void anim8Bubbles() {
  static A8Bubble bb[16];
  static float spawnT = 0;
  if (animFresh) { for (auto &b : bb) b.on = false; spawnT = 0; }
  a5Bounds();
  uint8_t n = constrain(P(0, 6), 1, 16), sheen = P(5, 0);
  float w = a5X1 - a5X0, h = a5Y1 - a5Y0, ref = (w + h) * 0.5f;
  float r0 = Pr(1, 30, 0.04f, 0.3f) * ref, r1 = Pr(2, 70, 0.04f, 0.3f) * ref;
  if (r1 < r0) { float t = r0; r0 = r1; r1 = t; }
  float speed = Pr(3, 40, 0.1f, 0.9f) * h, wob = Ps(4, 50);
  bool popping = Pb(6, true);
  float f0 = Ps(7, 40), f1 = Ps(8, 100);
  if (f1 < f0) { float t = f0; f0 = f1; f1 = t; }
  uint8_t alive = 0;
  for (auto &b : bb) if (b.on) alive++;
  spawnT -= animDt;
  for (uint8_t k = 0; k < 16 && alive < n && spawnT <= 0; k++) {
    A8Bubble &b = bb[k];
    if (b.on) continue;
    b.on = true; b.pop = 0;
    b.R = frand(r0, r1 + 0.01f);
    b.x = frand(a5X0, a5X1); b.y = a5Y1 + b.R;
    b.vy = speed * frand(0.7f, 1.3f) * (0.6f + 0.4f * r0 / b.R);   // grote bellen iets trager
    b.ph = frand(0, 6.28f); b.hue = frand(0, 65535);
    b.popY = a5Y1 - h * frand(f0, f1);
    alive++; spawnT = frand(0.1f, 0.6f) * 6 / n;
  }
  fbClear();
  float t = tsec();
  for (auto &b : bb) {
    if (!b.on) continue;
    if (b.pop > 0) {                                           // spatje: druppeltjes vliegen weg
      b.pop += animDt * 2.5f;
      if (b.pop >= 1) { b.on = false; continue; }
      float rr = b.R * (0.6f + 1.2f * b.pop), k = (1 - b.pop) * (1 - b.pop);
      for (uint8_t d = 0; d < 6; d++) {
        float a = b.ph + d * 1.047f;
        a4Dot(b.x + rr * cosf(a), b.y + rr * sinf(a) + 20 * b.pop * b.pop, max(3.0f, b.R * 0.18f), 220, 230, 255, k);
      }
      continue;
    }
    b.ph += animDt * (1.5f + 1.5f * wob);
    b.y -= b.vy * animDt;
    b.x += sinf(b.ph) * wob * b.R * 0.9f * animDt * 2;
    if (b.y < b.popY || b.y < a5Y0 - b.R) {
      if (popping && b.y > a5Y0 - b.R * 0.5f) b.pop = 0.01f; else b.on = false;
      continue;
    }
    // vlies: tint verschuift langs de rand (via dx, dy) en in de tijd
    float R = b.R * (1 + 0.04f * sinf(b.ph * 1.7f)), R2o = (R + 3) * (R + 3), iR = 1 / R;
    float rim = max(4.0f, R * 0.3f), hx = b.x - R * 0.4f, hy = b.y - R * 0.45f;
    float sr, sg, sbl;
    if (sheen == 2) hsvF(accentHue, sr, sg, sbl, 150);
    int ix0 = (int)(b.x - R - 3), ix1 = (int)(b.x + R + 3), iy0 = (int)(b.y - R - 3), iy1 = (int)(b.y + R + 3);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int px = posX(i), py = posY(i);
      if (px < ix0 || px > ix1 || py < iy0 || py > iy1) continue;
      float dx = px - b.x, dy = py - b.y, d2 = dx * dx + dy * dy;
      if (d2 > R2o) continue;
      float d = sqrtf(d2), e = fabsf(d - R * 0.9f) / rim;
      float v = e < 1 ? (1 - e) * (1 - e) : 0;                 // dunne rand
      v += d < R ? 0.1f : 0;                            // bijna doorzichtig midden
      float cr, cg, cb;
      if (sheen == 0) hsvF(a8Hue(b.hue + (dx - dy) * iR * 10000 + fmodf(t, 60) * 9000), cr, cg, cb, 170);
      else if (sheen == 1) {                                   // zilver met een zweem blauw
        float s = 0.75f + 0.25f * sinf((dx + dy) * iR * 2 + t * 2);
        cr = 200 * s; cg = 215 * s; cb = 255 * s;
      } else { cr = sr; cg = sg; cb = sbl; }
      float hdx = px - hx, hdy = py - hy, hd = (hdx * hdx + hdy * hdy) / (rim * rim * 1.6f);
      float gl = hd < 1 ? (1 - hd) * 0.9f : 0;                 // glimlichtje linksboven
      fbAdd(i, cr * v + 255 * gl, cg * v + 255 * gl, cb * v + 255 * gl);
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 99 wolken
// Zachte kleurwolken van gelaagde waardenruis die langzaam over de figuur drijven.

// Waardenruis in vaste komma (geen kommagetallen per led: de ESP32-C3 heeft geen FPU).
// Hoek (ix, iy) + positie in de cel fx, fy (0..65535). Uitkomst 0..~2^20 (= 0..1).
static inline uint32_t a8Smooth(uint32_t f16) {                 // 3t^2 - 2t^3, 0..1023
  uint32_t t = f16 >> 6;
  return (t * t * (3072 - 2 * t)) >> 20;
}
static inline int32_t a8NoiseQ(int32_t ix, int32_t iy, uint32_t fx, uint32_t fy, uint32_t seed) {
  int32_t sx = a8Smooth(fx), sy = a8Smooth(fy);
  uint32_t hx0 = (uint32_t)ix * 73856093U, hx1 = hx0 + 73856093U;
  uint32_t hy0 = ((uint32_t)iy * 19349663U) ^ seed, hy1 = ((uint32_t)iy * 19349663U + 19349663U) ^ seed;
  int32_t a = a4Hash(hx0 ^ hy0) & 1023, b = a4Hash(hx1 ^ hy0) & 1023;
  int32_t c = a4Hash(hx0 ^ hy1) & 1023, d = a4Hash(hx1 ^ hy1) & 1023;
  int32_t top = a * 1024 + (b - a) * sx, bot = c * 1024 + (d - c) * sx;
  return top + (((bot - top) * sy) >> 10);
}
// Per beeld: ruislaag = schaal * positie + verschuiving, in 16.16 vaste komma (geheel deel apart: blijft ook na uren goed)
struct A8NoiseAx { int32_t mul, ip; uint32_t fp; };
static inline void a8Axis(A8NoiseAx &a, float mul, float off) {
  float fl = floorf(off);
  a.mul = (int32_t)(mul * 65536 + 0.5f); a.ip = (int32_t)fl; a.fp = (uint32_t)((off - fl) * 65536);
}
static inline int32_t a8NoiseAt(const A8NoiseAx &ax, const A8NoiseAx &ay, uint8_t px, uint8_t py, uint32_t seed) {
  uint32_t X = px * ax.mul + ax.fp, Y = py * ay.mul + ay.fp;
  return a8NoiseQ(ax.ip + (int32_t)(X >> 16), ay.ip + (int32_t)(Y >> 16), X & 0xFFFF, Y & 0xFFFF, seed);
}

static const uint8_t A8_SKY[3][4][3] = {
  {{255, 150, 190}, {170, 140, 255}, {120, 200, 255}, {140, 255, 190}},   // pastel
  {{120, 20, 140}, {230, 30, 40}, {255, 110, 20}, {255, 190, 60}},        // avondrood
  {{230, 0, 0}, {0, 150, 20}, {255, 170, 40}, {255, 230, 200}}};          // kerst

static void anim8Clouds() {
  static float ox = 0, oy = 0, ev = 0;
  static uint32_t seed = 1;
  static uint8_t cpal[65][3];                                   // kleur langs c (rondlopend), 64 stappen + slot
  static uint8_t ck[257];                                       // helderheid (contrast, sterkte) langs de ruiswaarde
  static int16_t palKey = -1; static uint16_t hueKey = 0; static int32_t kKey = -1;
  if (animFresh) { seed = esp_random(); ox = frand(0, 100); oy = frand(0, 100); ev = 0; palKey = -1; kKey = -1; }
  a5Bounds();
  uint8_t pal = P(0, 0), dir = P(1, 0);
  float spd = Pr(2, 30, 0.02f, 0.6f), scale = Pr(3, 50, 25, 140);
  float vx = dir == 0 ? 1 : dir == 1 ? -1 : dir == 4 ? 0.7f : 0, vy = dir == 2 ? -1 : dir == 3 ? 1 : dir == 4 ? 0.7f : 0;
  ox -= vx * spd * animDt; oy -= vy * spd * animDt;           // wolken bewegen met de wind mee
  ev += animDt * (0.03f + spd * 0.15f);                         // en veranderen langzaam van vorm
  if (palKey != pal || (pal >= 3 && hueKey != accentHue)) {     // kleurtabel alleen bij een andere keuze
    palKey = pal; hueKey = accentHue;
    float ar, ag, ab;
    hsvF(accentHue, ar, ag, ab);
    for (uint8_t j = 0; j <= 64; j++) {
      float c = (j & 63) / 64.0f, r, g, b;
      if (pal < 3) a6Pal(A8_SKY[pal], 4, c, false, r, g, b);
      else {                                                     // tinten van de accentkleur
        float m = c < 0.5f ? c * 2 : 2 - c * 2;
        r = ar + (255 - ar) * m * 0.55f; g = ag + (255 - ag) * m * 0.55f; b = ab + (255 - ab) * m * 0.55f;
      }
      cpal[j][0] = r + 0.5f; cpal[j][1] = g + 0.5f; cpal[j][2] = b + 0.5f;
    }
  }
  int32_t key = P(4, (35 * 255 + 50) / 100) | P(5, (80 * 255 + 50) / 100) << 8;
  if (key != kKey) {                                            // helderheidskromme alleen bij andere opties
    kKey = key;
    float con = Ps(4, 35), bri = Pr(5, 80, 0.15f, 1), lo = con * 0.45f;
    for (uint16_t j = 0; j <= 256; j++) {
      float n = (j / 256.0f - 0.25f) * 2;                       // ruis zit grofweg in 0.25..0.75
      float v = clamp01((n - lo) / (1 - lo + 0.001f));
      v = v * v * (3 - 2 * v);
      v = (1 - con) * 0.3f + v * (1 - (1 - con) * 0.3f);       // weinig contrast: nooit helemaal donker
      ck[j] = v * bri * 255 + 0.5f;
    }
  }
  float is = 1 / scale;
  A8NoiseAx ax[4], ay[4];                     // vier lagen: vorm (3) en kleur (1)
  a8Axis(ax[0], is, ox);                          a8Axis(ay[0], is, oy);
  a8Axis(ax[1], is * 2.1f, ox * 1.6f + ev);       a8Axis(ay[1], is * 2.1f, oy * 1.6f - ev * 0.5f);
  a8Axis(ax[2], is * 4.3f, ox * 2.4f - ev);       a8Axis(ay[2], is * 4.3f, oy * 2.4f);
  a8Axis(ax[3], is * 0.6f, ox * 0.5f + ev * 0.3f); a8Axis(ay[3], is * 0.6f, oy * 0.5f);
  float ce = ev * 0.05f;
  uint32_t cOff = (uint32_t)((ce - floorf(ce)) * 65536);
  uint32_t s2 = seed ^ 0x55, s3 = seed ^ 0xAA, s4 = seed ^ 0x1234;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t px = posX(i), py = posY(i);
    int32_t n = (141 * a8NoiseAt(ax[0], ay[0], px, py, seed) + 77 * a8NoiseAt(ax[1], ay[1], px, py, s2)
               + 38 * a8NoiseAt(ax[2], ay[2], px, py, s3)) >> 8;      // 0.55 / 0.3 / 0.15, 0..2^20
    if (n < 0) n = 0;
    uint32_t nj = (uint32_t)n >> 12, nf = ((uint32_t)n >> 4) & 255;
    if (nj >= 256) { nj = 255; nf = 255; }
    int32_t k = ck[nj] + (((ck[nj + 1] - ck[nj]) * (int32_t)nf) >> 8);
    uint32_t c = ((((uint32_t)a8NoiseAt(ax[3], ay[3], px, py, s4) >> 4) * 6554 >> 12) + cOff) & 0xFFFF;   // *1.6 + ev*0.05, rond
    uint32_t cj = c >> 10, cf = (c >> 2) & 255;
    const uint8_t *A = cpal[cj], *B = cpal[cj + 1];
    k = k * 257;                                                // 0..65535
    for (uint8_t q = 0; q < 3; q++) {
      int32_t col = A[q] + (((B[q] - A[q]) * (int32_t)cf) >> 8);
      fb[i][q] = (uint8_t)((col * k) >> 16);
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 100 dansende schaduwen
// Zachte lichtvlekken die op eigen tempo heen en weer schuiven en elkaar overlappen (licht door bladeren).

struct A8Spot { float ax, ay, fx1, fx2, fy1, fy2, px1, px2, py1, py2, sz; uint16_t hue; };

static void anim8Shadows() {
  static A8Spot sp[10];
  static float t = 0;
  if (animFresh) {
    t = frand(0, 100);
    for (auto &s : sp) {
      s.ax = frand(0.25f, 0.5f); s.ay = frand(0.2f, 0.45f);
      s.fx1 = frand(0.15f, 0.45f); s.fx2 = frand(0.5f, 1.3f); s.fy1 = frand(0.12f, 0.4f); s.fy2 = frand(0.6f, 1.4f);
      s.px1 = frand(0, 6.28f); s.px2 = frand(0, 6.28f); s.py1 = frand(0, 6.28f); s.py2 = frand(0, 6.28f);
      s.sz = frand(0.75f, 1.3f); s.hue = esp_random();
    }
  }
  a5Bounds();
  uint8_t n = constrain(P(0, 5), 2, 10), col = P(3, 0);
  float size = Pr(1, 45, 0.1f, 0.45f), bg = Pr(4, 10, 0, 0.4f);
  bool inv = Pb(5, false);
  t += animDt * Pr(2, 40, 0.3f, 2.5f);
  float w = a5X1 - a5X0, h = a5Y1 - a5Y0, cx = (a5X0 + a5X1) * 0.5f, cy = (a5Y0 + a5Y1) * 0.5f, ref = max(w, h);
  static const uint8_t warm[4][3] = {{255, 190, 90}, {255, 230, 160}, {200, 255, 120}, {255, 150, 50}};
  // Per vlek in 1/16 led, als hele getallen: midden, straal, 2^32/straal^2 en kleur (x0,7 x256).
  // Per led dan alleen nog gehele bewerkingen (de ESP32-C3 rekent kommagetallen in software).
  int32_t X[10], Y[10], Rq[10], C[10][3];
  uint32_t R2[10], iR2[10];
  for (uint8_t k = 0; k < n; k++) {
    A8Spot &s = sp[k];
    X[k] = (int32_t)(16 * (cx + w * s.ax * (0.7f * sinf(t * s.fx1 + s.px1) + 0.3f * sinf(t * s.fx2 + s.px2))));
    Y[k] = (int32_t)(16 * (cy + h * s.ay * (0.7f * sinf(t * s.fy1 + s.py1) + 0.3f * sinf(t * s.fy2 + s.py2))));
    float R = 16 * ref * size * s.sz * (1 + 0.08f * sinf(t * 3.1f + s.px2));     // bladeren trillen een beetje
    float r2 = R * R < 2 ? 2 : R * R;
    R2[k] = (uint32_t)r2; iR2[k] = (uint32_t)(4294967295.0f / r2); Rq[k] = (int32_t)R + 1;
    float fl = 0.85f + 0.15f * sinf(t * (2.3f + s.fx2) + s.py1), cr, cg, cb;
    if (col == 1) { hsvF(s.hue + a8Hue(fmodf(t, 1000) * 2000), cr, cg, cb); }
    else if (col == 3) hsvF(accentHue + (k % 3) * 2500, cr, cg, cb, 230 - (k % 2) * 60);
    else { cr = warm[k & 3][0]; cg = warm[k & 3][1]; cb = warm[k & 3][2]; }
    fl *= 0.7f * 256;
    C[k][0] = cr * fl; C[k][1] = cg * fl; C[k][2] = cb * fl;
  }
  int32_t bgq = bg * 256, kMin = bg * 0.5f * 32768;
  int32_t hOff = (int32_t)(fmodf(t, 1000) * 1500);
  float lr0 = 255, lg0 = 210, lb0 = 140;
  if (col == 3) hsvF(accentHue, lr0, lg0, lb0, 200);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int32_t px = posX(i), py = posY(i), PX = px << 4, PY = py << 4, r = 0, g = 0, b = 0, sum = 0;
    const uint8_t *bc = baseCol[i];
    for (uint8_t k = 0; k < n; k++) {
      int32_t dx = PX - X[k], dy = PY - Y[k];
      if (dx >= Rq[k] || dx <= -Rq[k] || dy >= Rq[k] || dy <= -Rq[k]) continue;
      uint32_t d2 = dx * dx + dy * dy;
      if (d2 >= R2[k]) continue;
      int32_t q = (65536 - (int32_t)(((uint64_t)d2 * iR2[k]) >> 16)) >> 1;   // 1 - d^2/R^2, x32768
      q = (q * q) >> 15;                                         // zachte rand
      sum += q;
      if (col == 2) { r += (bc[0] * q) >> 7; g += (bc[1] * q) >> 7; b += (bc[2] * q) >> 7; }
      else { r += (C[k][0] * q) >> 15; g += (C[k][1] * q) >> 15; b += (C[k][2] * q) >> 15; }
    }
    if (inv) {                                                   // licht vlak, donkere schaduwen
      int32_t lr, lg, lb;
      if (col == 2) { lr = bc[0]; lg = bc[1]; lb = bc[2]; }
      else if (col == 1) {
        uint32_t c = strip.ColorHSV((uint16_t)(px * 200 + hOff), 200, 255);
        lr = (c >> 16) & 255; lg = (c >> 8) & 255; lb = c & 255;
      } else { lr = lr0; lg = lg0; lb = lb0; }
      int32_t k = 32768 - (((sum > 32768 ? 32768 : sum) * 942) >> 10);   // 1 - 0,92 * som
      if (k < kMin) k = kMin;
      fb[i][0] = (lr * k) >> 15; fb[i][1] = (lg * k) >> 15; fb[i][2] = (lb * k) >> 15;
    } else {
      r = (r + bc[0] * bgq) >> 8; g = (g + bc[1] * bgq) >> 8; b = (b + bc[2] * bgq) >> 8;
      fb[i][0] = r > 255 ? 255 : r; fb[i][1] = g > 255 ? 255 : g; fb[i][2] = b > 255 ? 255 : b;
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 101 popcorn
// Korrels ploppen onderaan open, vliegen in een boog omhoog, vallen terug en blijven even liggen.

struct A8Corn { float x, y, vx, vy, life; uint16_t hue; uint8_t st; };   // st: 0 vrij, 1 vliegt, 2 ligt

static void anim8Popcorn() {
  static A8Corn pc[40];
  static float acc = 0;
  if (animFresh) { for (auto &c : pc) c.st = 0; acc = 0; fbClear(); }
  a5Bounds();
  float w = a5X1 - a5X0, h = a5Y1 - a5Y0;
  float rate = Pr(0, 45, 0.5f, 14);
  float f0 = Ps(1, 30), f1 = Ps(2, 90);
  if (f1 < f0) { float t = f0; f0 = f1; f1 = t; }
  float g = Pr(3, 50, 0.6f, 3.5f) * max(h, 60.0f);
  uint8_t col = P(4, 0);
  float rad = Pr(5, 40, 0.03f, 0.1f) * (w + h) * 0.5f + 3;
  bool pan = Pb(6, true);
  float floorY = a5Y1 - rad * 0.3f;
  acc += animDt * rate * frand(0.3f, 1.7f);                     // onregelmatig ploppen
  while (acc >= 1) {
    acc -= 1;
    for (auto &c : pc) {
      if (c.st) continue;
      c.st = 1; c.life = 0;
      c.x = frand(a5X0 + w * 0.05f, a5X1 - w * 0.05f); c.y = floorY;
      float H = h * frand(f0, f1) + 4;
      c.vy = -sqrtf(2 * g * H);                                  // precies tot de gekozen hoogte
      c.vx = frand(-0.3f, 0.3f) * w * g / (-2 * c.vy);              // zijwaarts, schaal met vluchtduur
      c.hue = esp_random();
      break;
    }
  }
  fbClear();
  if (pan) {                                                     // gloeiende pan onderaan
    float band = max(8.0f, h * 0.2f), fl = 0.8f + 0.2f * sinf(tsec() * 7) * sinf(tsec() * 2.3f);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float d = (a5Y1 - posY(i)) / band;
      if (d < 1) { float v = (1 - d) * (1 - d) * fl; fbAdd(i, 200 * v, 50 * v, 0); }
    }
  }
  for (auto &c : pc) {
    if (!c.st) continue;
    float cr, cg, cb;
    if (col == 1) hsvF(c.hue, cr, cg, cb, 140);
    else if (col == 2) hsvF(accentHue, cr, cg, cb, 170);
    else { float y = (c.hue & 255) / 255.0f; cr = 255; cg = 225 + 25 * y; cb = 150 + 80 * y; }   // boterig geel-wit
    c.life += animDt;
    if (c.st == 1) {
      c.vy += g * animDt; c.x += c.vx * animDt; c.y += c.vy * animDt;
      if (c.x < a5X0 || c.x > a5X1) { c.vx = -c.vx * 0.5f; c.x = constrain(c.x, (float)a5X0, (float)a5X1); }
      if (c.y >= floorY && c.vy > 0) { c.st = 2; c.y = floorY; c.life = 0; }
      float k = c.life < 0.1f ? 2.5f : 1.6f;                    // plop-flits
      a4Dot(c.x, c.y, rad * (c.life < 0.1f ? 1.6f : 1), cr, cg, cb, k);
    } else {
      float left = 1 - c.life / 1.2f;                            // ligt even en dooft
      if (left <= 0) { c.st = 0; continue; }
      a4Dot(c.x, c.y, rad, cr, cg, cb, left * 1.3f);
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 102 game of life
// Conway's Game of Life op een raster over de figuur (rondom verbonden). Elke led toont zijn cel.

static void anim8Life() {
  static const uint8_t GW = 48, GH = 48;
  static uint8_t cur[GW * GH / 8], nxt[GW * GH / 8], hasLed[GW * GH / 8];
  static uint8_t (*ageP)[GW * GH] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(ageP)) return;
  uint8_t (&age)[GW * GH] = *ageP;
  static uint32_t hist[8];
  static uint8_t W = 0, H = 0, histN = 0;
  static uint16_t cells = 0;
  static float stepT = 0, stallT = 0;
  static uint16_t gens = 0;
  uint8_t want = constrain(P(0, 24), 8, 48);
  float dens = Pr(4, 35, 0.12f, 0.6f);
  auto get = [&](const uint8_t *bs, int x, int y) { int k = y * W + x; return (bs[k >> 3] >> (k & 7)) & 1; };
  auto cellOf = [&](uint16_t i) {
    int x = (posX(i) - a5X0) * W / (a5X1 - a5X0 + 1), y = (posY(i) - a5Y0) * H / (a5Y1 - a5Y0 + 1);
    return y * W + x;
  };
  auto seed = [&]() {
    memset(cur, 0, sizeof(cur)); memset(age, 0, sizeof(age));
    for (int k = 0; k < W * H; k++)
      if (((hasLed[k >> 3] >> (k & 7)) & 1) && frand(0, 1) < dens) { cur[k >> 3] |= 1 << (k & 7); age[k] = 1; }
    histN = 0; stallT = 0; gens = 0;
  };
  a5Bounds();
  float w = a5X1 - a5X0 + 1, h = a5Y1 - a5Y0 + 1;
  int cap = (int)(1.5f * sqrtf(NUM_LEDS * w / h));                // niet veel fijner dan de leds
  if (want > cap) want = max(8, cap);
  uint8_t nw = want, nh = constrain((int)(want * h / w + 0.5f), 3, 48);
  if (want * h / w > 48) nw = constrain((int)(48 * w / h), 3, 48);
  if (animFresh || nw != W || nh != H) {
    W = nw; H = nh;
    memset(hasLed, 0, sizeof(hasLed));
    for (uint16_t i = 0; i < NUM_LEDS; i++) { int k = cellOf(i); hasLed[k >> 3] |= 1 << (k & 7); }
    cells = 0;
    for (int k = 0; k < W * H; k++) cells += (hasLed[k >> 3] >> (k & 7)) & 1;
    seed(); stepT = 0;
  }
  stepT += animDt * Pr(1, 35, 1, 15);
  if (stepT > 3) stepT = 3;
  while (stepT >= 1) {                                          // een generatie verder
    stepT -= 1;
    memset(nxt, 0, sizeof(nxt));
    uint32_t hs = 2166136261U; uint16_t pop = 0, vis = 0;
    for (int y = 0; y < H; y++) {
      int ym = (y + H - 1) % H, yp = (y + 1) % H;
      for (int x = 0; x < W; x++) {
        int xm = (x + W - 1) % W, xp = (x + 1) % W;
        int c = get(cur, xm, ym) + get(cur, x, ym) + get(cur, xp, ym) + get(cur, xm, y) + get(cur, xp, y)
              + get(cur, xm, yp) + get(cur, x, yp) + get(cur, xp, yp);
        int k = y * W + x;
        bool alive = get(cur, x, y) ? (c == 2 || c == 3) : c == 3;
        if (alive) {
          nxt[k >> 3] |= 1 << (k & 7); if (age[k] < 255) age[k]++;
          pop++; if ((hasLed[k >> 3] >> (k & 7)) & 1) vis++;
          hs = (hs ^ k) * 16777619U;
        } else age[k] = 0;
      }
    }
    memcpy(cur, nxt, sizeof(cur));
    gens++;
    bool rep = false;                                            // stilstand of korte herhaling?
    for (uint8_t j = 0; j < histN; j++) if (hist[j] == hs) rep = true;
    memmove(hist + 1, hist, sizeof(hist) - sizeof(hist[0])); hist[0] = hs; if (histN < 8) histN++;
    if (Pb(5, true)) {
      if (vis < 3) stallT += 4; else if (rep || vis * 25 < cells) stallT += 1; else stallT = 0;
      if (stallT > 12 || gens > 1500) seed();
    }
  }
  uint8_t col = P(2, 0);
  uint16_t k8 = (uint16_t)(256.0f * powf(Pr(3, 50, 0.002f, 0.5f), animDt));   // nagloeien
  float t = tsec();
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int k = cellOf(i);
    if (!((cur[k >> 3] >> (k & 7)) & 1)) {
      for (uint8_t c = 0; c < 3; c++) fb[i][c] = (fb[i][c] * k8) >> 8;
      continue;
    }
    uint8_t a = age[k];
    float r, g, b;
    switch (col) {
      case 1: hsvF(a8Hue((k % W) * 2200 + (k / W) * 1300 + fmodf(t, 1000) * 4000), r, g, b); break;
      case 2: hsvF(accentHue, r, g, b, a < 3 ? 120 : 255); break;
      case 3: if (a < 2) { r = 180; g = 255; b = 160; } else { r = 0; g = a < 6 ? 220 : 150; b = 20; } break;
      default:                                                   // jong wit-geel, ouder groen, blauw, paars
        if (a < 2) { r = 255; g = 240; b = 170; }
        else hsvF(a8Hue(16000 + min<int>(a, 40) * 1100), r, g, b);
    }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 103 verkeerslicht
// Rood, oranje, groen met echte tijden. Banden over de figuur of drie ronde lampen in het midden.

static void anim8Traffic() {
  static uint8_t ph = 0;                                         // 0 groen, 1 groen knippert, 2 oranje, 3 rood
  static float t = 0, lv[3] = {0, 0, 0};
  if (animFresh) { ph = 0; t = frand(0, 4); lv[0] = lv[1] = lv[2] = 0; }
  a5Bounds();
  float tg = Pr(0, 30, 4, 40), to = Pr(1, 30, 2, 6), tr = Pr(2, 30, 4, 40);
  uint8_t lay = P(3, 0);
  bool night = Pb(4, false), blink = Pb(5, false);
  float bg = Pr(6, 12, 0, 0.4f);
  t += animDt;
  float tgt[3] = {0, 0, 0};                                      // rood, oranje, groen
  if (night) { tgt[1] = fmodf(t, 1.0f) < 0.5f ? 1 : 0; }
  else {
    float len = ph == 0 ? (blink ? max(1.0f, tg - 2) : tg) : ph == 1 ? 2 : ph == 2 ? to : tr;
    if (t >= len) { t = 0; ph = ph == 0 ? (blink ? 1 : 2) : (ph + 1) & 3; }
    if (ph == 0) tgt[2] = 1;
    else if (ph == 1) tgt[2] = fmodf(t, 0.5f) < 0.25f ? 1 : 0;
    else if (ph == 2) tgt[1] = 1;
    else tgt[0] = 1;
  }
  float kk = 1 - powf(0.0005f, animDt);                           // gloeilamp: snel maar niet hard aan/uit
  for (uint8_t j = 0; j < 3; j++) lv[j] += (tgt[j] - lv[j]) * kk;
  static const uint8_t LC[3][3] = {{255, 0, 0}, {255, 140, 0}, {0, 255, 60}};
  float cx = (a5X0 + a5X1) * 0.5f, cy = (a5Y0 + a5Y1) * 0.5f, w = a5X1 - a5X0, h = a5Y1 - a5Y0;
  float R = min(w * 0.45f, h / 6.2f), gap = R * 2.1f;
  if (R < 4) R = 4;
  // Kleur per lamp voor dit beeld, x257 (0..65535 bij volle sterkte): per led dan alleen hele getallen
  int32_t LQ[3][3];
  for (uint8_t j = 0; j < 3; j++) {
    float v = (bg + (1 - bg) * lv[j]) * 257;
    for (uint8_t c = 0; c < 3; c++) LQ[j][c] = LC[j][c] * v;
  }
  if (lay != 2) {                                                // banden met een zachte overgang
    // Aandeel rood (m0) en groen (m2) hangt maar van een coördinaat af: tabel per x of y, opnieuw als vorm of keuze verandert
    static uint8_t band[256][2];
    static int16_t bKey[5] = {-1, -1, -1, -1, -1};
    int16_t key[5] = {lay, (int16_t)a5X0, (int16_t)a5Y0, (int16_t)a5X1, (int16_t)a5Y1};
    if (memcmp(key, bKey, sizeof(key))) {
      memcpy(bKey, key, sizeof(key));
      for (uint16_t p = 0; p < 256; p++) {
        float u = lay == 1 ? (p - a5X0) / max(1.0f, w) : (p - a5Y0) / max(1.0f, h);
        float s = 0.03f;
        band[p][0] = clamp01((1.0f / 3 - u) / s + 0.5f) * 255 + 0.5f;
        band[p][1] = clamp01((u - 2.0f / 3) / s + 0.5f) * 255 + 0.5f;
      }
    }
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      const uint8_t *m = band[lay == 1 ? posX(i) : posY(i)];
      int32_t m0 = m[0], m2 = m[1], m1 = 255 - m0 - m2;
      if (m1 < 0) m1 = 0;
      for (uint8_t c = 0; c < 3; c++) {
        uint32_t v = m0 * LQ[0][c] + m1 * LQ[1][c] + m2 * LQ[2][c];   // m0 + m1 + m2 = 255
        fb[i][c] = (v * 257) >> 24;                              // /255 /256
      }
    }
  } else {                                                       // drie ronde lampen boven elkaar (1/16 led)
    int32_t cxq = cx * 16, Rq = R * 16 + 1, R2 = Rq * Rq, cyq[3];
    for (uint8_t j = 0; j < 3; j++) cyq[j] = (cy + (j - 1) * gap) * 16;
    float iE = 255 / (R * 0.25f);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int32_t dx = (posX(i) << 4) - cxq, py = posY(i) << 4;
      fb[i][0] = fb[i][1] = fb[i][2] = 0;
      if (dx >= Rq || dx <= -Rq) continue;                      // de meeste leds: geen lamp
      uint32_t acc[3] = {0, 0, 0};
      for (uint8_t j = 0; j < 3; j++) {
        int32_t dy = py - cyq[j];
        if (dy >= Rq || dy <= -Rq) continue;
        int32_t d2 = dx * dx + dy * dy;
        if (d2 >= R2) continue;
        float e = (R - sqrtf((float)d2) * (1.0f / 16)) * iE;    // rand: zacht over een kwart straal
        if (e <= 0) continue;
        uint32_t m = e >= 255 ? 255 : (uint32_t)e;
        for (uint8_t c = 0; c < 3; c++) acc[c] += m * LQ[j][c];
      }
      for (uint8_t c = 0; c < 3; c++) { uint32_t v = acc[c] >> 16; fb[i][c] = v > 255 ? 255 : v; }
    }
  }
  fbPush();
}
