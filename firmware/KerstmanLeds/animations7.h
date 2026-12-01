// Animaties 94..97. Opties en uitleg: web/opts7.js, OPTIES.md.
#pragma once

// Gemiddelde afstand tussen buurleds (steekproef van 48 leds, hele getallen tot de wortel)
static float a7Spacing() {
  if (NUM_LEDS < 2) return 8;
  uint16_t n = min<uint16_t>(48, NUM_LEDS); float sum = 0;
  for (uint16_t k = 0; k < n; k++) {
    uint16_t i = (uint32_t)k * NUM_LEDS / n; int32_t best = 0x7fffffff;
    for (uint16_t j = 0; j < NUM_LEDS; j++) {
      int32_t d = a5D2(i, j);
      if (d > 0 && d < best) best = d;
    }
    sum += best == 0x7fffffff ? 8 : sqrtf((float)best);
  }
  return max(2.0f, sum / n);
}
static inline float a7Smooth(float s) { s = clamp01(s); return s * s * (3 - 2 * s); }

// ---------------------------------------------------------------- 94 sneeuwbol
// Om de zoveel tijd wordt de bol geschud: alles wervelt rond, daarna dwarrelt het neer.
// Een vlok blijft liggen op een rand (geen led vlak onder hem) of op een andere liggende vlok.

struct A7Flake { float x, y, vx, vy; uint16_t led; uint8_t hue, ph; };
#define A7_FLY 0xFFFF
#define A7_GONE 0xFFFE
static A7Flake (*a7FlP)[140] = nullptr;   // op aanvraag (animscratch.h)
static uint8_t a7Lie[MAX_LEDS];

static void a7SnowCol(uint8_t mode, const A7Flake &f, float t, float &r, float &g, float &b) {
  switch (mode) {
    case 1: r = 255; g = 175 + (f.ph & 31); b = 60; break;                       // goud
    case 2: r = 150 + (f.ph & 63); g = 190 + (f.ph & 31); b = 255; break;        // zilverblauw
    case 3: {                                                                     // glitter regenboog
      hsvF(f.hue << 8, r, g, b, 170);
      float k = 0.55f + 0.45f * sinf(t * 7 + f.ph * 0.1f);
      r *= k; g *= k; b *= k; break;
    }
    default: r = 235; g = 240; b = 255; break;                                    // wit
  }
}

static void anim7SnowGlobe() {
  if (!scratch(a7FlP)) return;
  A7Flake (&a7Fl)[140] = *a7FlP;
  static float shakeIn = 0, shakeLeft = 0, sp = 6;
  static uint8_t nFl = 0;
  uint8_t want = min<uint16_t>(20 + (uint8_t)(Ps(0, 60) * 120), max<uint16_t>(8, NUM_LEDS / 2));
  if (animFresh || want != nFl) {
    a5Bounds(); sp = a7Spacing(); nFl = want; shakeIn = 0; shakeLeft = 0;
    memset(a7Lie, 0, sizeof(a7Lie));
    for (uint8_t k = 0; k < 140; k++) { a7Fl[k].led = A7_GONE; a7Fl[k].hue = esp_random(); a7Fl[k].ph = esp_random(); }
  }
  float period = Pr(1, 22, 4, 40), force = Ps(2, 60), fall = Pr(3, 40, 8, 50), bg = Ps(5, 15) * 0.5f;
  uint8_t colK = P(4, 0); bool stay = Pb(6, true);
  float x0 = a5X0, x1 = a5X1, y0 = a5Y0, y1 = a5Y1, cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
  float Rb = 0.5f * sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)) + 1;
  float t = tsec();
  if ((shakeIn -= animDt) <= 0) {                                 // schudden: alles los en de lucht in
    shakeLeft = 0.8f + 1.6f * force; shakeIn = period + shakeLeft;
    memset(a7Lie, 0, sizeof(a7Lie));
    for (uint8_t k = 0; k < nFl; k++) {
      A7Flake &f = a7Fl[k];
      if (f.led == A7_GONE) { f.x = frand(x0, x1); f.y = frand(y0, y1); }
      f.led = A7_FLY;
      float a = frand(0, TWO_PI), v = frand(20, 60 + 140 * force);
      f.vx = cosf(a) * v; f.vy = sinf(a) * v - 30 * force;
    }
  }
  bool shaking = shakeLeft > 0;
  if (shaking) shakeLeft -= animDt;
  fbClear();
  if (bg > 0.003f) fbBase(bg);
  float R = max(3.0f, min(sp * 1.5f, sp * 0.7f + 5)), w = sp * 1.2f + 1, near2 = (sp * 0.9f + 1) * (sp * 0.9f + 1);
  float belowMax = sp * 2.5f + 4, stackMax = sp * 1.6f + 2;
  int irx = (int)max(R, w) + 1, iry = (int)max(R, belowMax) + 1;
  float relax = min(1.0f, animDt * 1.2f);
  for (uint8_t k = 0; k < nFl; k++) {
    A7Flake &f = a7Fl[k];
    float r, g, b; a7SnowCol(colK, f, t, r, g, b);
    if (f.led < NUM_LEDS) { fbAdd(f.led, r * 0.85f, g * 0.85f, b * 0.85f); continue; }   // ligt al
    if (f.led != A7_FLY) continue;
    if (shaking) {                                                // draaikolk + willekeur
      float dx = f.x - cx, dy = f.y - cy, d = sqrtf(dx * dx + dy * dy) + 1;
      float vt = (40 + 160 * force) * min(1.0f, d / (Rb * 0.5f)), pull = d > Rb * 0.8f ? 60.0f : 0;
      float ax = (-dy / d * vt - dx / d * pull - f.vx) * 3 + frand(-1, 1) * force * 500;
      float ay = (dx / d * vt - dy / d * pull - f.vy) * 3 + frand(-1, 1) * force * 500;
      f.vx += ax * animDt; f.vy += ay * animDt;
    } else {                                                      // tot rust komen en neerdwarrelen
      float tvy = fall * (0.7f + 0.6f * f.ph / 255.0f);
      float tvx = sinf(t * (0.6f + f.ph / 300.0f) + f.hue) * fall * 0.45f;
      f.vx += (tvx - f.vx) * relax; f.vy += (tvy - f.vy) * relax;
    }
    f.x += f.vx * animDt; f.y += f.vy * animDt;
    if (f.x < x0 - 4) { f.x = x0 - 4; f.vx = fabsf(f.vx); }
    if (f.x > x1 + 4) { f.x = x1 + 4; f.vx = -fabsf(f.vx); }
    if (shaking) {
      if (f.y < y0 - 4) { f.y = y0 - 4; f.vy = fabsf(f.vy); }
      if (f.y > y1 + 4) { f.y = y1 + 4; f.vy = -fabsf(f.vy); }
    } else {
      if (f.y > y1 + R) { f.led = A7_GONE; continue; }            // onderuit: wacht op de volgende schud
      if (f.y < y0 - 40) f.vy = fabsf(f.vy);
    }
    // tekenen en kijken of hij kan blijven liggen
    int ix = (int)f.x, iy = (int)f.y; int32_t bestD = 0x7fffffff; uint16_t best = 0;
    bool below = false, onSnow = false;
    float R2 = R * R;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int ddx = (int)posX(i) - ix, ddy = (int)posY(i) - iy;
      if (ddx > irx || ddx < -irx || ddy > iry || ddy < -iry) continue;
      float dx = posX(i) - f.x, dy = posY(i) - f.y, d2 = dx * dx + dy * dy;
      if (d2 < R2) { float v = 1 - sqrtf(d2) / R; fbAdd(i, r * v, g * v, b * v); }
      if (d2 < bestD) { bestD = (int32_t)d2; best = i; }
      if (fabsf(dx) <= w && dy > 1) {
        if (dy <= belowMax) below = true;
        if (dy <= stackMax && a7Lie[i]) onSnow = true;
      }
    }
    if (stay && !shaking && f.vy > 0 && bestD < near2 && !a7Lie[best] && (!below || onSnow)) {
      f.led = best; a7Lie[best] = 1; f.x = posX(best); f.y = posY(best);
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 95 kerstlampen
// Grote ouderwetse gloeilampen: traag aan, nagloeien bij uit, amber bij weinig stroom.
// Elke led hoort bij de dichtstbijzijnde lamp (vooraf uitgerekend), dus per beeld licht werk.

struct A7Lamp { uint16_t led; float T, timer; uint8_t on, col; };
static A7Lamp (*a7LpP)[64] = nullptr;   // op aanvraag (animscratch.h)
static uint8_t a7LampOf[MAX_LEDS], a7LampQ[MAX_LEDS];

static void a7LampCol(uint8_t set, uint8_t c, float &r, float &g, float &b) {
  static const uint8_t SETS[3][5][3] = {
    {{255, 12, 0}, {0, 210, 25}, {15, 45, 255}, {255, 105, 0}, {255, 70, 130}},          // klassiek
    {{255, 170, 80}, {255, 150, 60}, {255, 190, 110}, {255, 160, 70}, {255, 180, 95}},    // warm wit
    {{255, 120, 140}, {140, 255, 160}, {130, 170, 255}, {255, 210, 120}, {220, 140, 255}}, // pastel
  };
  if (set >= 3) {                                                 // accent: varianten op de accentkleur
    static const int16_t dh[5] = {0, 2500, -2500, 0, 5000};
    static const uint8_t ds[5] = {255, 230, 230, 150, 200};
    hsvF(accentHue + dh[c % 5], r, g, b, ds[c % 5]); return;
  }
  r = SETS[set][c % 5][0]; g = SETS[set][c % 5][1]; b = SETS[set][c % 5][2];
}

static void anim7OldBulbs() {
  if (!scratch(a7LpP)) return;
  A7Lamp (&a7Lp)[64] = *a7LpP;
  static uint8_t nL = 0, lGap = 0, lPlace = 255, lSize = 0, flick = 255;
  static float sp = 6, flickLeft = 0, flickWait = 5;
  uint8_t gapB = P(0, 102), place = P(6, 0), sizeB = P(1, 128);
  if (animFresh || gapB != lGap || place != lPlace || sizeB != lSize) {
    if (animFresh) { a5Bounds(); sp = a7Spacing(); }
    lGap = gapB; lPlace = place; lSize = sizeB;
    uint16_t gap = 4 + (uint16_t)(gapB / 255.0f * 36);
    nL = constrain(NUM_LEDS / gap, 1, 64);
    float R = sp * (1.5f + sizeB / 255.0f * 6);
    if (place == 0) {                                             // langs de strip, om de zoveel leds
      for (uint8_t j = 0; j < nL; j++) { a7Lp[j].led = ((uint32_t)j * NUM_LEDS + NUM_LEDS / 2) / nL; a7Lp[j].col = j % 5; }
    } else {                                                      // over het vlak: zo goed mogelijk gespreid
      for (uint8_t j = 0; j < nL; j++) {
        uint16_t bestI = a5RandLed(); int32_t bestD = -1;
        for (uint8_t tr = 0; tr < 24; tr++) {
          uint16_t i = a5RandLed(); int32_t md = 0x7fffffff;
          for (uint8_t q = 0; q < j; q++) md = min(md, (int32_t)a5D2(i, a7Lp[q].led));
          if (md > bestD) { bestD = md; bestI = i; }
        }
        a7Lp[j].led = bestI; a7Lp[j].col = esp_random() % 5;
      }
    }
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int32_t bd = 0x7fffffff; uint8_t bl = 0;
      for (uint8_t j = 0; j < nL; j++) { int32_t d = a5D2(i, a7Lp[j].led); if (d < bd) { bd = d; bl = j; } }
      a7LampOf[i] = bl; a7LampQ[i] = (uint8_t)min(255.0f, sqrtf((float)bd) / R * 255);
    }
    for (uint8_t j = 0; j < nL; j++) {
      a7Lp[j].on = esp_random() & 1; a7Lp[j].T = a7Lp[j].on ? 1 : 0; a7Lp[j].timer = frand(0, 3);
    }
    flick = 255; flickWait = frand(3, 8);
  }
  float period = Pr(2, 40, 8, 0.8f), frac = Ps(3, 60), cool = Pr(5, 50, 0.12f, 2.0f);
  uint8_t set = min<uint8_t>(P(4, 0), 3); bool flickOn = Pb(7, true);
  // haperende lamp: af en toe hapert er één een paar seconden
  if (flickOn) {
    if (flick == 255) { if ((flickWait -= animDt) <= 0) { flick = esp_random() % nL; flickLeft = frand(1.5f, 3.5f); } }
    else if ((flickLeft -= animDt) <= 0) { a7Lp[flick].on = 1; flick = 255; flickWait = frand(6, 14); }
  } else flick = 255;
  for (uint8_t j = 0; j < nL; j++) {
    A7Lamp &L = a7Lp[j];
    if (j == flick) { if (frand(0, 1) < animDt * 14) L.on ^= 1; }
    else if ((L.timer -= animDt) <= 0) {
      L.on = frand(0, 1) < frac;
      L.timer = -logf(frand(0.02f, 1)) * period + 0.3f;
    }
    if (L.on) L.T += (1 - L.T) * min(1.0f, animDt / (j == flick ? 0.08f : 0.45f));   // gloeidraad warmt op
    else L.T -= L.T * min(1.0f, animDt / cool);                                       // en gloeit na
  }
  // kleur per lamp één keer uitrekenen
  static float lr[64], lg[64], lb[64], lw[64];
  for (uint8_t j = 0; j < nL; j++) {
    float T = a7Lp[j].T, r, g, b; a7LampCol(set, a7Lp[j].col, r, g, b);
    float br = powf(T, 1.6f), m = powf(T, 0.6f);                  // weinig stroom: amber
    lr[j] = (255 * (1 - m) + r * m) * br; lg[j] = (95 * (1 - m) + g * m) * br; lb[j] = (15 * (1 - m) + b * m) * br;
    lw[j] = br;
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t q8 = a7LampQ[i];
    if (q8 >= 255) { fbSet(i, 0, 0, 0); continue; }
    uint8_t j = a7LampOf[i]; float q = q8 / 255.0f, p = (1 - q) * (1 - 0.5f * q);
    float r = lr[j] * p, g = lg[j] * p, b = lb[j] * p;
    if (q < 0.3f) {                                               // hete kern + glas dat ook uit nog net te zien is
      float c = 1 - q / 0.3f, wk = lw[j] * 70 * c; float cr, cg, cb; a7LampCol(set, a7Lp[j].col, cr, cg, cb);
      r += wk + cr * 0.05f * c; g += wk + cg * 0.05f * c; b += wk * 0.6f + cb * 0.05f * c;
    }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 96 oplossen
// Leds vullen zich in willekeurige volgorde, blijven even vol en lossen weer op.
// Elke led krijgt per ronde een volgnummer (0..255); losse leds of klontjes.

static uint8_t a7Rank[MAX_LEDS];

static void a7Ranks(bool clumps, float sp) {
  uint32_t seed = esp_random();
  float cell = max(10.0f, sp * 3);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    if (!clumps) { a7Rank[i] = esp_random(); continue; }
    uint32_t c = ((uint32_t)(posX(i) / cell) * 73856093u) ^ ((uint32_t)(posY(i) / cell) * 19349663u) ^ seed;
    a7Rank[i] = (uint8_t)min<uint32_t>(255u, (a4Hash(c) & 255) * 220 / 255 + esp_random() % 36);
  }
}

static void a7DisCol(uint8_t mode, uint16_t i, uint16_t round, float &r, float &g, float &b) {
  static const uint8_t XM[4][3] = {{255, 0, 0}, {0, 200, 30}, {255, 240, 220}, {255, 160, 0}};
  switch (mode) {
    case 1: hsvF(a4Hash(i * 2654435761u ^ (round * 97531u + 7)) & 0xFFFF, r, g, b); break;   // willekeurig per led
    case 2: hsvF(accentHue, r, g, b, round & 1 ? 110 : 255); break;                            // accent / licht accent
    case 3: { uint8_t k = a4Hash(i * 40503u ^ (round * 7919u + 3)) & 3;                         // kerst
              r = XM[k][0]; g = XM[k][1]; b = XM[k][2]; break; }
    case 4: if (round & 1) { r = 255; g = 190; b = 120; }                                       // ontwerp / warm wit
            else { r = baseCol[i][0]; g = baseCol[i][1]; b = baseCol[i][2]; } break;
    default: hsvF((uint16_t)(round * 10923u + 3000), r, g, b); break;                         // regenboog per ronde
  }
}

static void anim7Dissolve() {
  static uint8_t phase = 0; static float p = 0, sp = 6; static uint16_t round = 0; static bool fromBlack = true;
  bool clumps = P(4, 0) == 1, smooth = Pb(5, true), toNext = P(6, 0) == 1;
  if (animFresh) { a5Bounds(); sp = a7Spacing(); phase = 0; p = 0; round = esp_random() % 6; fromBlack = true; a7Ranks(clumps, sp); }
  float dur = Pr(0, 50, 8, 1.0f), holdFull = Pr(2, 30, 0, 6), holdEmpty = Pr(3, 20, 0, 6);
  uint8_t mode = P(1, 0);
  p += animDt / (phase == 0 || phase == 2 ? dur : phase == 1 ? max(0.01f, holdFull) : max(0.01f, holdEmpty));
  if (p >= 1) {
    p = 0;
    if (phase == 0) phase = 1;
    else if (phase == 1) {
      if (toNext) { round++; fromBlack = false; phase = 0; } else phase = 2;   // meteen naar de volgende kleur
      a7Ranks(clumps, sp);
    } else if (phase == 2) phase = 3;
    else { phase = 0; round++; fromBlack = true; a7Ranks(clumps, sp); }
  }
  float soft = smooth ? 40 : 1, sweep = p * (256 + soft);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float lv;
    if (phase == 1) lv = 1; else if (phase == 3) lv = 0;
    else lv = clamp01((sweep - a7Rank[i]) / soft);
    float r, g, b;
    if (phase == 0 && !fromBlack) {                               // van vorige kleur naar deze
      float r0, g0, b0; a7DisCol(mode, i, round - 1, r0, g0, b0); a7DisCol(mode, i, round, r, g, b);
      fbSet(i, r0 + (r - r0) * lv, g0 + (g - g0) * lv, b0 + (b - b0) * lv); continue;
    }
    if (phase == 3) { fbSet(i, 0, 0, 0); continue; }
    a7DisCol(mode, i, round, r, g, b);
    float k = phase == 2 ? 1 - lv : lv;
    fbSet(i, r * k, g * k, b * k);
  }
  fbPush();
}

// ---------------------------------------------------------------- 97 ogen in het donker
// Paren ogen gaan open op willekeurige plekken, knipperen, kijken opzij en sluiten weer.

struct A7Eyes { float x, y, t, openT, hold, closeT, b1, b2, la, ld, wait; int8_t dir; uint8_t col; bool on; };
static A7Eyes a7Ey[8];

static void anim7Eyes() {
  static float sp = 6;
  uint8_t n = constrain(P(0, 4), 1, 8), colK = P(4, 0);
  float mean = Pr(1, 50, 8, 0.5f), size = Pr(2, 40, 1.5f, 5), bg = Ps(5, 5) * 0.4f, holdB = Pr(6, 50, 1.5f, 7);
  bool blink = Pb(3, true);
  if (animFresh) {
    a5Bounds(); sp = a7Spacing();
    for (uint8_t k = 0; k < 8; k++) { a7Ey[k].on = false; a7Ey[k].wait = 0.3f + frand(0, mean) * k * 0.6f; }
  }
  float rx = max(4.0f, sp * size), gap = min(rx * 3.2f, (a5X1 - a5X0) * 0.45f);
  rx = min(rx, max(3.0f, gap / 2.6f)); float ry = rx * 0.6f;
  fbClear();
  if (bg > 0.003f) fbBase(bg);
  for (uint8_t k = 0; k < n; k++) {
    A7Eyes &e = a7Ey[k];
    if (!e.on) {
      if ((e.wait -= animDt) > 0) continue;
      bool ok = false;                                            // plek zoeken: beide ogen bij een led, niet te dicht bij een ander paar
      for (uint8_t tr = 0; tr < 16 && !ok; tr++) {
        uint16_t i = a5RandLed(); float side = (esp_random() & 1) ? 0.5f : -0.5f;
        float x = posX(i) + side * gap, y = posY(i), ox = posX(i) + 2 * side * gap;
        if (ox < a5X0 - 2 || ox > a5X1 + 2) continue;
        bool hit = false; float lim = max(rx * 0.7f, sp * 0.9f); lim *= lim;
        for (uint16_t j = 0; j < NUM_LEDS && !hit; j++) {
          float dx = posX(j) - ox, dy = posY(j) - y; if (dx * dx + dy * dy < lim) hit = true;
        }
        if (!hit) continue;
        ok = true;
        for (uint8_t q = 0; q < 8; q++)
          if (q != k && a7Ey[q].on && fabsf(a7Ey[q].x - x) < gap * 2 && fabsf(a7Ey[q].y - y) < ry * 4) ok = false;
        if (ok) { e.x = x; e.y = y; }
      }
      if (!ok) { e.wait = 0.3f; continue; }
      e.on = true; e.t = 0;
      e.openT = frand(0.6f, 1.4f); e.hold = holdB * frand(0.7f, 1.3f); e.closeT = frand(0.4f, 0.9f);
      e.b1 = e.b2 = -10;
      if (blink) {
        e.b1 = e.openT + frand(0.3f, max(0.4f, e.hold - 0.3f));
        if (esp_random() & 1) e.b2 = (esp_random() & 1) ? e.b1 + 0.32f : e.openT + frand(0.3f, max(0.4f, e.hold - 0.3f));
      }
      e.la = e.openT + frand(0, e.hold * 0.5f); e.ld = frand(0.8f, max(0.9f, e.hold * 0.6f));
      e.dir = (esp_random() & 1) ? 1 : -1;
      e.col = colK == 0 ? (esp_random() & 1) : 0;
    }
    e.t += animDt;
    float t = e.t, o;
    if (t < e.openT) o = a7Smooth(t / e.openT);                   // gaat langzaam open
    else if (t < e.openT + e.hold) o = 1;
    else o = 1 - a7Smooth((t - e.openT - e.hold) / e.closeT);
    if (t >= e.openT + e.hold + e.closeT) { e.on = false; e.wait = -logf(frand(0.05f, 1)) * mean + 0.5f; continue; }
    float d1 = fabsf(t - e.b1), d2 = fabsf(t - e.b2);             // knipperen
    if (d1 < 0.13f) o *= d1 / 0.13f;
    if (d2 < 0.13f) o *= d2 / 0.13f;
    float lx = 0;                                                 // opzij kijken
    if (t > e.la && t < e.la + e.ld) lx = e.dir * min(1.0f, sinf((t - e.la) / e.ld * PI) * 1.8f);
    float cr, cg, cb;
    switch (colK) {
      case 1: cr = 255; cg = 15; cb = 0; break;
      case 2: cr = 220; cg = 235; cb = 255; break;
      case 3: hsvF(accentHue, cr, cg, cb); break;
      default: if (e.col) { cr = 140; cg = 255; cb = 10; } else { cr = 255; cg = 215; cb = 0; } break;
    }
    float br = powf(o, 0.7f), ryE = max(ry * o, sp * 0.5f);
    bool pupil = rx > sp * 2.5f;
    int irx = (int)(rx * 1.5f) + 2, iry = (int)(ry * 1.5f) + 2;
    for (int8_t s = -1; s <= 1; s += 2) {
      float ex = e.x + s * gap * 0.5f + lx * rx * 0.3f, ey = e.y;
      int ix = (int)ex, iy = (int)ey;
      for (uint16_t i = 0; i < NUM_LEDS; i++) {
        int ddx = (int)posX(i) - ix, ddy = (int)posY(i) - iy;
        if (ddx > irx || ddx < -irx || ddy > iry || ddy < -iry) continue;
        float dx = posX(i) - ex, dy = posY(i) - ey;
        float q = (dx * dx) / (rx * rx) + (dy * dy) / (ryE * ryE);
        float v = q < 1 ? 1 - q * 0.6f : q < 2.2f ? (2.2f - q) / 1.2f * 0.25f : 0;   // oog + zwakke gloed
        if (v <= 0) continue;
        if (pupil && q < 1 && fabsf(dx - lx * rx * 0.35f) < rx * 0.18f) v *= 0.25f;  // spleetpupil
        v *= br;
        fbAdd(i, cr * v, cg * v, cb * v);
      }
    }
  }
  fbPush();
}
