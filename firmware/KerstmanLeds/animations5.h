// Vijfde reeks animaties (modus 69..88). Ingevoegd na animations3.h (en animations4.h);
// gebruikt dezelfde beeldbuffer (fb), hulpjes, buren-netwerk (nb/nbCount) en onderdelen.
// Alles tekent alleen in fb en eindigt met fbPush(): werkt dus ook als laag in een scène.
// Werkt op elke vorm (ook roosters en tekst): afmetingen komen uit het omhullende vak van de leds.
#pragma once

// ---------------------------------------------------------------- hulpjes

// Omhullend vak van de leds. Elk beeld opnieuw: in een scène kan een laag verschoven zijn.
static int a5X0 = 0, a5Y0 = 0, a5X1 = 255, a5Y1 = 255;
static void a5Bounds() {
  int x0 = 255, y0 = 255, x1 = 0, y1 = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int x = posX(i), y = posY(i);
    if (x < x0) x0 = x; if (x > x1) x1 = x;
    if (y < y0) y0 = y; if (y > y1) y1 = y;
  }
  if (x1 < x0) { x0 = 0; x1 = 255; }
  if (y1 < y0) { y0 = 0; y1 = 255; }
  if (x1 == x0) x1 = x0 + 1;
  if (y1 == y0) y1 = y0 + 1;
  a5X0 = x0; a5Y0 = y0; a5X1 = x1; a5Y1 = y1;
}

// Buren van led i: uit het netwerk, anders (geen netwerk) de buren in de strip
static uint8_t a5Nbs(uint16_t i, uint16_t *out) {
  uint8_t n = 0;
  for (uint8_t k = 0; k < nbCount[i]; k++) if (nb[i][k] < NUM_LEDS) out[n++] = nb[i][k];
  if (n) return n;
  if (i > 0) out[n++] = i - 1;
  if (i + 1 < NUM_LEDS) out[n++] = i + 1;
  return n;
}
static inline int a5D2(uint16_t a, uint16_t b) {
  int dx = (int)posX(a) - posX(b), dy = (int)posY(a) - posY(b);
  return dx * dx + dy * dy;
}
static inline uint16_t a5RandLed() { return NUM_LEDS ? esp_random() % NUM_LEDS : 0; }
static inline float a5Lerp(float a, float b, float f) { return a + (b - a) * f; }
// Alleen feller maken (sporen blijven netjes zonder te verzadigen naar wit)
static inline void a5Max(uint16_t i, float r, float g, float b) {
  if (r > fb[i][0]) fb[i][0] = r > 255 ? 255 : r;
  if (g > fb[i][1]) fb[i][1] = g > 255 ? 255 : g;
  if (b > fb[i][2]) fb[i][2] = b > 255 ? 255 : b;
}
// Mengen naar een kleur met dekking a (0..1)
static inline void a5Mix(uint16_t i, float r, float g, float b, float a) {
  if (a <= 0) return;
  if (a > 1) a = 1;
  fbSet(i, a5Lerp(fb[i][0], r, a), a5Lerp(fb[i][1], g, a), a5Lerp(fb[i][2], b, a));
}

// ---------------------------------------------------------------- 69 waterval

static void anim5Waterfall() {
  const uint8_t NC = 44;                                  // kolommen van 6 eenheden breed
  static float colOff[NC], colSpd[NC], colAmp[NC], colTgt[NC];
  float amount = Ps(0, 50), speed = Pr(1, 50, 0.4f, 2.5f), foamH = Pr(3, 50, 0, 40), bg = Ps(4, 20) * 0.5f;
  if (animFresh)
    for (uint8_t k = 0; k < NC; k++) {
      colOff[k] = frand(0, 1); colSpd[k] = frand(0.7f, 1.3f);
      colTgt[k] = frand(0, 1) < amount ? frand(0.6f, 1) : 0; colAmp[k] = colTgt[k];
    }
  uint8_t ck = P(2, 0);
  float cr, cg, cb;
  if (ck == 0) { cr = 30; cg = 110; cb = 255; }
  else if (ck == 1) { cr = 0; cg = 200; cb = 190; }
  else hsvF(accentHue, cr, cg, cb);
  for (uint8_t k = 0; k < NC; k++) {                      // stromen gaan af en toe aan of uit
    if (frand(0, 1) < animDt * 0.5f) colTgt[k] = frand(0, 1) < amount ? frand(0.6f, 1) : 0;
    colAmp[k] += (colTgt[k] - colAmp[k]) * min(1.0f, animDt * 1.5f);
  }
  a5Bounds();
  float t = tsec();
  const float L = 45;                                     // lengte van een "straal"
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i), y = posY(i);
    uint8_t c = min<int>(NC - 1, posX(i) / 6);
    float a = colAmp[c];
    float r = cr * bg, g = cg * bg, b = cb * bg;
    if (a > 0.02f) {
      float u = y / L - t * speed * colSpd[c] + colOff[c], f = u - floorf(u);   // patroon schuift omlaag
      float v = f * f * f * a;
      r += cr * v; g += cg * v; b += cb * v;
      if (f > 0.92f) { float w = (f - 0.92f) / 0.08f * a * 170; r += w; g += w; b += w; }   // witte kop
    }
    float dy = a5Y1 - y;
    if (foamH > 0 && dy < foamH) {                        // schuim onderaan
      float fv = 1 - dy / foamH;
      float n = 0.5f + 0.5f * sinf(t * 7 + x * 0.9f) * sinf(t * 5.3f + y * 1.1f + i);
      float w = fv * (0.3f + 0.7f * n) * (0.35f + 0.65f * a) * 220;
      if ((esp_random() & 63) == 0) w += 120 * fv;        // spetters
      r += w; g += w; b += w;
    }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 70 bloei

struct Bloom5 { bool on; float x, y, age, size, rot; uint16_t hue; };
static Bloom5 blooms5[12];

static void anim5Bloom() {
  static float next = 0;
  uint8_t maxN = 2 + Ps(0, 50) * 10;
  float grow = Pr(1, 50, 0.3f, 2.0f), size = Pr(2, 50, 10, 40), bg = Ps(4, 15);
  uint8_t ck = P(3, 0);
  if (animFresh) { for (auto &b : blooms5) b.on = false; next = 0; }
  uint8_t cnt = 0;
  for (auto &b : blooms5) cnt += b.on;
  if ((next -= animDt) <= 0 && cnt < maxN && NUM_LEDS) {
    static const uint16_t hues[4] = {60500, 0, 10000, 49000};   // roze, rood, geel, paars
    for (auto &b : blooms5)
      if (!b.on) {
        uint16_t j = a5RandLed();
        b = {true, (float)posX(j), (float)posY(j), 0, size * frand(0.7f, 1.3f), frand(0, TWO_PI),
             ck < 4 ? hues[ck] : (uint16_t)(esp_random() & 0xFFFF)};
        break;
      }
    next = frand(0.3f, 1.5f) * 6.0f / maxN / grow;
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) fbSet(i, 20 * bg, 90 * bg, 10 * bg);   // zacht groen veld
  for (auto &b : blooms5) {
    if (!b.on) continue;
    b.age += animDt * grow;
    if (b.age >= 4) { b.on = false; continue; }
    float pr, pg, pb; hsvF(b.hue, pr, pg, pb, 175);        // kleur van de bloemblaadjes
    const float GR = 40, GG = 200, GB = 40, WR = 255, WG = 240, WB = 245;
    float R, open, cr, cg, cb, I = 1;
    if (b.age < 1) {                                       // knop
      R = b.size * 0.25f * (0.4f + 0.6f * b.age); open = 0; I = 0.3f + 0.7f * b.age;
      cr = GR; cg = GG; cb = GB;
    } else if (b.age < 2) {                                // opengaan: groen -> roze
      float o = b.age - 1;
      R = b.size * (0.25f + 0.75f * o); open = o;
      cr = a5Lerp(GR, pr, o); cg = a5Lerp(GG, pg, o); cb = a5Lerp(GB, pb, o);
    } else {                                               // roze -> wit, daarna uitdoven
      float w = clamp01(b.age - 2) * 0.85f;
      R = b.size; open = 1;
      cr = a5Lerp(pr, WR, w); cg = a5Lerp(pg, WG, w); cb = a5Lerp(pb, WB, w);
      if (b.age > 3) I = 4 - b.age;
    }
    int ir = (int)R + 2, bx = (int)b.x, by = (int)b.y;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int ddx = (int)posX(i) - bx, ddy = (int)posY(i) - by;
      if (ddx > ir || ddx < -ir || ddy > ir || ddy < -ir) continue;
      float dx = ddx, dy = ddy, d = sqrtf(dx * dx + dy * dy);
      float edge = R;
      if (open > 0) edge = R * (1 - open * 0.4f * (0.5f - 0.5f * cosf(5 * (atan2f(dy, dx) + b.rot))));   // 5 blaadjes
      float v = clamp01((edge - d) / (R * 0.35f + 2)) * I;
      if (v <= 0) continue;
      float r = cr, g = cg, bl = cb;
      if (b.age > 1.3f && d < R * 0.2f) { float h = min(1.0f, (b.age - 1.3f) * 2); r = a5Lerp(r, 255, h); g = a5Lerp(g, 200, h); bl = a5Lerp(bl, 40, h); }   // geel hartje
      a5Mix(i, r, g, bl, v);
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 71 zandloper

static void anim5Hourglass() {
  static float p = 0, flip = -1;                          // flip >= 0: bezig met omdraaien (0..1)
  if (animFresh) { p = 0; flip = -1; }
  float dur = Pr(0, 40, 5, 60);
  bool glass = Pb(2, true), turn = Pb(3, true);
  float sr, sg, sb; hsvF(P(1, 28) * 256, sr, sg, sb, 200);
  if (flip < 0) { p += animDt / dur; if (p >= 1) { p = 1; flip = 0; } }
  else { flip += animDt / (turn ? 1.2f : 0.6f); if (flip >= 1) { flip = -1; p = 0; } }
  a5Bounds();
  float mid = (a5Y0 + a5Y1) * 0.5f, cx = (a5X0 + a5X1) * 0.5f, t = tsec();
  float c = 1, scale = 1, pp = p;
  if (flip >= 0) {
    if (turn) c = cosf(flip * PI);                         // kantelen: beeld klapt om het midden
    else { scale = fabsf(1 - 2 * flip); pp = flip < 0.5f ? 1 : 0; }   // zonder draaien: uit en weer aan
  }
  float topH = mid - a5Y0, botH = a5Y1 - mid;
  float topLevel = a5Y0 + pp * topH, botLevel = a5Y1 - pp * botH;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i), y = posY(i);
    if (flip >= 0 && turn) {
      if (fabsf(c) < 0.08f) { fbSet(i, 0, 0, 0); continue; }
      y = mid + (y - mid) / c;
      if (y < a5Y0 - 1 || y > a5Y1 + 1) { fbSet(i, 0, 0, 0); continue; }
    }
    float ax = fabsf(x - cx);
    float dip = pp < 1 ? max(0.0f, 10 * (1 - ax / 30)) * min(1.0f, pp * 4) : 0;    // trechter in het bovenste zand
    float cone = pp > 0 && pp < 1 ? max(0.0f, 10 * (1 - ax / 40)) * min(1.0f, pp * 4) : 0;   // bergje onderin
    bool sand = (y >= topLevel + dip && y < mid) || (y >= botLevel - cone && y <= a5Y1 + 1);
    float v = 0;
    if (sand) v = 0.75f + 0.25f * sinf(x * 1.7f + y * 2.3f);   // korrelig
    else if (flip < 0 && pp < 1 && ax < 3.5f && y >= mid - 2 && y < botLevel - cone)
      v = 0.45f + 0.45f * sinf(y * 0.6f - t * 25);          // vallend straaltje
    if (v > 0) fbSet(i, sr * v * scale, sg * v * scale, sb * v * scale);
    else { float gl = glass ? 14 * scale : 0; fbSet(i, gl, gl, gl * 1.3f); }
  }
  fbPush();
}

// ---------------------------------------------------------------- 72 getijden

static void anim5Tides() {
  float period = Pr(0, 40, 6, 60), wave = Pr(1, 40, 0, 14), hi = Ps(2, 75), lo = Ps(3, 20);
  uint8_t ck = P(4, 0);
  float tr, tg, tb, dr, dg, db;                           // kleur bovenin en diep
  if (ck == 0) { tr = 0; tg = 110; tb = 210; dr = 0; dg = 15; db = 80; }
  else if (ck == 1) { tr = 0; tg = 220; tb = 180; dr = 0; dg = 60; db = 80; }
  else { hsvF(accentHue, tr, tg, tb); dr = tr * 0.2f; dg = tg * 0.2f; db = tb * 0.2f; }
  a5Bounds();
  float t = tsec(), H = a5Y1 - a5Y0;
  float lvl = lo + (hi - lo) * (0.5f - 0.5f * cosf(t * TWO_PI / period));
  float base = a5Y1 - H * lvl, depthScale = max(20.0f, H * 0.6f);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i), y = posY(i);
    float s = base + wave * (0.6f * sinf(x * 0.06f + t * 1.7f) + 0.4f * sinf(x * 0.13f - t * 2.3f));
    float d = y - s;                                       // > 0: onder water
    float r = 2, g = 3, b = 8;                             // lucht
    if (d > 0) {
      float f = clamp01(d / depthScale), sh = 0.85f + 0.15f * sinf(x * 0.3f + y * 0.2f + t * 3);
      r = a5Lerp(tr, dr, f) * sh; g = a5Lerp(tg, dg, f) * sh; b = a5Lerp(tb, db, f) * sh;
    }
    float crest = clamp01(1 - fabsf(d) / 2.5f);            // witte schuimkop
    if (crest > 0) { r += 190 * crest; g += 200 * crest; b += 210 * crest; }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 73 radar met echo's

struct RTgt5 { float x, y, vx, vy; };
static uint8_t radarEcho5[MAX_LEDS];

static void anim5RadarEcho() {
  static float rot = 0;
  static RTgt5 tg[8];
  float spin = Pr(0, 40, 0.1f, 1.0f), beam = Pr(1, 40, 0.3f, 2.5f), keep = Pr(3, 50, 0.03f, 0.8f);
  uint8_t n = constrain(P(2, 5), 1, 8), cm = P(4, 0);
  a5Bounds();
  auto reset = [&](RTgt5 &g) {
    uint16_t j = a5RandLed();
    g.x = posX(j); g.y = posY(j); g.vx = frand(-6, 6); g.vy = frand(-6, 6);
  };
  if (animFresh) { rot = 0; memset(radarEcho5, 0, sizeof(radarEcho5)); for (auto &g : tg) reset(g); }
  float cx = cm == 1 ? bellyX : (cm == 2 ? faceX : (a5X0 + a5X1) * 0.5f);
  float cy = cm == 1 ? bellyY : (cm == 2 ? faceY : (a5Y0 + a5Y1) * 0.5f);
  float step = animDt * TWO_PI * spin;
  rot += step;
  if (rot > TWO_PI) rot -= TWO_PI;
  uint16_t k8 = (uint16_t)(256.0f * powf(keep, animDt));
  for (uint16_t i = 0; i < NUM_LEDS; i++) radarEcho5[i] = (radarEcho5[i] * k8) >> 8;
  for (uint8_t k = 0; k < n; k++) {                        // doelen drijven langzaam; bundel erover = echo
    RTgt5 &g = tg[k];
    g.x += g.vx * animDt; g.y += g.vy * animDt;
    if (g.x < a5X0 || g.x > a5X1 || g.y < a5Y0 || g.y > a5Y1 || frand(0, 1) < animDt * 0.05f) reset(g);
    float ta = atan2f(g.y - cy, g.x - cx);
    float behind = fmodf(rot - ta + 4 * TWO_PI, TWO_PI);
    if (behind <= step + 0.002f) {
      int bx = g.x, by = g.y;
      for (uint16_t i = 0; i < NUM_LEDS; i++) {
        int dx = (int)posX(i) - bx, dy = (int)posY(i) - by;
        if (dx > 9 || dx < -9 || dy > 9 || dy < -9) continue;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < 9) radarEcho5[i] = max<int>(radarEcho5[i], 255 * (1 - d / 9));
      }
    }
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float a = atan2f(posY(i) - cy, posX(i) - cx);
    float behind = fmodf(rot - a + 4 * TWO_PI, TWO_PI);
    float v = behind < beam ? (1 - behind / beam) * (1 - behind / beam) : 0;
    v = 0.04f + 0.96f * v;
    float e = radarEcho5[i];
    fbSet(i, e * 0.55f, 255 * v + e, 60 * v + e * 0.55f);
  }
  fbPush();
}

// ---------------------------------------------------------------- 74 hartmonitor

static int8_t ecgTab5[256];
static bool ecgBuilt5 = false;
static void buildEcg5() {
  auto gs = [](float x, float c, float s, float a) { float u = (x - c) / s; return a * expf(-u * u); };
  for (int k = 0; k < 256; k++) {
    float x = k / 256.0f;
    float w = gs(x, 0.12f, 0.035f, 0.15f) - gs(x, 0.22f, 0.012f, 0.12f) + gs(x, 0.25f, 0.012f, 1.0f)
            - gs(x, 0.28f, 0.014f, 0.25f) + gs(x, 0.48f, 0.05f, 0.3f);
    ecgTab5[k] = (int8_t)constrain((int)(w * 120), -127, 127);
  }
  ecgBuilt5 = true;
}
static inline float ecgAt5(float stamp, float T) {        // golfvorm op tijdstip stamp (s)
  float ph = fmodf(stamp + 1000 * T, T) / T;
  return ecgTab5[(int)(ph * 256) & 255] / 120.0f;
}

static void anim5HeartMonitor() {
  static float flash = 0, lastPh = 0;
  if (!ecgBuilt5) buildEcg5();
  if (animFresh) { flash = 0; lastPh = 0; }
  float T = 60.0f / constrain(P(0, 70), 40, 160), sp = Ps(1, 50);
  uint8_t view = P(2, 0);                                  // 0 = lijn met pulsen over de figuur, 1 = langs de strip
  bool flashOn = Pb(3, true);
  float cr, cg, cb; hsvF(P(4, 85) * 256, cr, cg, cb);
  float t = tsec(), ph = fmodf(t, T) / T;
  if ((lastPh < 0.25f && ph >= 0.25f) || (ph < lastPh && ph >= 0.25f)) flash = 1;   // piek
  lastPh = ph;
  flash *= powf(0.004f, animDt);
  float fl = flashOn ? flash : 0;
  if (view == 1) {                                         // langs de strip-volgorde
    float v = 20 + sp * 180, N = max(1, (int)NUM_LEDS), h = fmodf(t * v, N), tr = N * 0.35f;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float d = h - i; if (d < 0) d += N;
      float w = ecgAt5(t - d / v, T), glow = expf(-d / tr);
      float b = (w >= 0 ? 0.08f + 0.92f * w : 0.02f) * glow, white = w > 0.6f ? (w - 0.6f) * 2.5f * glow * 200 : 0;
      if (d < 2) white += 200 * (1 - d / 2);
      fbSet(i, cr * b + white + 90 * fl, cg * b + white + 20 * fl, cb * b + white + 20 * fl);
    }
  } else {                                                 // als lijn over de figuur
    a5Bounds();
    float W = a5X1 - a5X0 + 1, H = a5Y1 - a5Y0, vx = 20 + sp * 180;
    float hx = a5X0 + fmodf(t * vx, W), amp = H * 0.42f, midY = (a5Y0 + a5Y1) * 0.5f + amp * 0.25f;
    float thick = max(max(2.5f, H / 30), 0.8f * ledStep * stYs), ds = 1.5f / vx;   // uitgerekt: minstens een halve rij
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float x = posX(i), y = posY(i), d = hx - x;
      if (d < 0) d += W;
      float st = t - d / vx;
      float w0 = ecgAt5(st - ds, T), w1 = ecgAt5(st, T), w2 = ecgAt5(st + ds, T);
      float yl = midY - amp * max(w0, max(w1, w2)), yh = midY - amp * min(w0, min(w1, w2));
      float dist = y < yl ? yl - y : (y > yh ? y - yh : 0);
      float v = clamp01(1 - dist / thick) * expf(-d / (W * 0.5f)), white = d < 3 ? v * 200 * (1 - d / 3) : 0;
      float bg = 0.03f;
      fbSet(i, cr * (v + bg) + white + 90 * fl, cg * (v + bg) + white + 20 * fl, cb * (v + bg) + white + 20 * fl);
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 75 laserscan

static void anim5LaserScan() {
  float speed = Pr(0, 50, 20, 200), thick = Pr(1, 30, 1.5f, 10), keep = Pr(3, 50, 0.005f, 0.6f);
  uint8_t ck = P(2, 0), lines = P(4, 0);
  if (animFresh) fbClear();
  a5Bounds();
  float t = tsec(), W = a5X1 - a5X0, H = a5Y1 - a5Y0;
  auto tri = [](float u) { float f = fmodf(u, 2.0f); return fabsf(f - 1); };   // 1..0..1
  float hy = a5Y0 - thick + (H + 2 * thick) * tri(t * speed / (H + 2 * thick) * 0.5f);
  float vx = a5X0 - thick + (W + 2 * thick) * tri(t * speed / (W + 2 * thick) * 0.5f * 0.73f + 0.5f);
  float r1, g1, b1, r2, g2, b2;
  switch (ck) {
    case 1: r1 = 0; g1 = 255; b1 = 30; break;
    case 2: r1 = 20; g1 = 60; b1 = 255; break;
    case 3: hsvF(accentHue, r1, g1, b1); break;
    case 4: hsvF((uint16_t)(animMs * 12), r1, g1, b1); break;
    default: r1 = 255; g1 = 0; b1 = 0;
  }
  if (ck == 4) hsvF((uint16_t)(animMs * 12 + 32768), r2, g2, b2); else { r2 = r1; g2 = g1; b2 = b1; }
  fbFade(keep);                                           // nagloeien van de gescande vorm
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float ah = lines != 2 ? clamp01(1 - fabsf(posY(i) - hy) / thick) : 0;
    float av = lines != 1 ? clamp01(1 - fabsf(posX(i) - vx) / thick) : 0;
    if (ah > 0 && av > 0) { float v = 255 * max(ah, av); a5Max(i, v, v, v); }   // kruispunt: wit
    else if (ah > av) a5Max(i, r1 * ah, g1 * ah, b1 * ah);
    else if (av > 0) a5Max(i, r2 * av, g2 * av, b2 * av);
  }
  fbPush();
}

// ---------------------------------------------------------------- 76 glitch

struct Glitch5 { float left; uint8_t kind; bool rect; int a, b, c, d, off; };
static Glitch5 glitch5[5];

static void glitchBase5(uint16_t j, uint8_t k, float &r, float &g, float &b) {
  if (k == 1) hsvF(accentHue, r, g, b);
  else if (k == 2) hsvF((uint16_t)(posX(j) * 200 + animMs * 5), r, g, b);
  else { r = baseCol[j][0]; g = baseCol[j][1]; b = baseCol[j][2]; }
}

static void anim5Glitch() {
  static float splitT = 0; static int splitOff = 0;
  float amount = Pr(0, 40, 0.3f, 8), sev = Ps(1, 50);
  uint8_t bk = P(2, 0);
  bool noise = Pb(3, true), split = Pb(4, true);
  if (animFresh) { for (auto &g : glitch5) g.left = 0; splitT = 0; }
  int N = NUM_LEDS;
  if (N && frand(0, 1) < amount * animDt)
    for (auto &g : glitch5)
      if (g.left <= 0) {
        g.kind = esp_random() % 5; g.rect = esp_random() & 1;
        g.left = frand(0.04f, 0.12f + 0.3f * sev);
        uint16_t j = a5RandLed();
        if (g.rect) {                                       // rechthoek (liefst een liggende band)
          int w = 10 + sev * 80 * frand(0.3f, 1), h = 3 + sev * 30 * frand(0.2f, 1);
          g.a = posX(j) - w / 2; g.c = posX(j) + w / 2; g.b = posY(j) - h / 2; g.d = posY(j) + h / 2;
        } else { g.a = j; g.b = j + 3 + (int)(sev * N * 0.25f * frand(0, 1)); }   // stuk van de strip
        g.off = (int)(2 + frand(0, 5 + sev * 40)) * (esp_random() & 1 ? 1 : -1);
        break;
      }
  if (split && frand(0, 1) < amount * 0.15f * animDt) { splitT = 0.15f; splitOff = 1 + (int)(sev * 4); }
  for (uint16_t i = 0; i < N; i++) {
    float r, g, b;
    glitchBase5(i, bk, r, g, b);
    if (splitT > 0) {                                       // kleuren schuiven uit elkaar
      float r2, g2, b2;
      glitchBase5(constrain((int)i - splitOff, 0, N - 1), bk, r, g2, b2);
      glitchBase5(constrain((int)i + splitOff, 0, N - 1), bk, r2, g2, b);
    }
    for (auto &gl : glitch5) {
      if (gl.left <= 0) continue;
      bool in = gl.rect ? (posX(i) >= gl.a && posX(i) <= gl.c && posY(i) >= gl.b && posY(i) <= gl.d)
                        : ((int)i >= gl.a && (int)i <= gl.b);
      if (!in) continue;
      bool flick = ((int)(gl.left * 60)) & 1;
      switch (gl.kind) {
        case 0: glitchBase5(((int)i + gl.off + 10 * N) % N, bk, r, g, b); break;   // verschoven stuk
        case 1: r = 255 - r; g = 255 - g; b = 255 - b; break;                     // negatief
        case 2: { float t0 = r; r = g; g = b; b = t0; } break;                    // kanalen gewisseld
        case 3: if (noise) { float v = esp_random() & 255; r = g = b = v; } else r = g = b = 0; break;
        default: if (flick) r = g = b = 0; else r = g = b = 255;                  // knipperend blok
      }
    }
    fbSet(i, r, g, b);
  }
  for (auto &gl : glitch5) if (gl.left > 0) gl.left -= animDt;   // daarna: meteen terug
  if (splitT > 0) splitT -= animDt;
  fbPush();
}

// ---------------------------------------------------------------- 77 laadbalk

static void anim5ChargeBar() {
  static float p = 0, full = -1;
  if (animFresh) { p = 0; full = -1; }
  float dur = Pr(0, 40, 2, 30);
  uint8_t dir = P(1, 1), ck = P(2, 0);
  bool flashOn = Pb(3, true), steps = Pb(4, false);
  if (full < 0) { p += animDt / dur; if (p >= 1) { p = 1; full = 0; } }
  else { full += animDt; if (full > 2.2f) { full = -1; p = 0; } }
  float shown = steps ? floorf(p * 10 + 0.0001f) / 10 : p;
  a5Bounds();
  float W = a5X1 - a5X0, H = a5Y1 - a5Y0, N1 = max(1, (int)NUM_LEDS - 1), t = tsec();
  float edge = steps ? 0.0001f : 0.015f;
  float ar, ag, ab; hsvF(accentHue, ar, ag, ab);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float u;
    switch (dir) {
      case 0: u = i / N1; break;
      case 2: u = (posX(i) - a5X0) / W; break;
      case 3: u = hypotf(posX(i) - bellyX, posY(i) - bellyY) / bellyReach; break;
      default: u = (a5Y1 - posY(i)) / H;
    }
    float r, g, b;
    if (ck == 0) hsvF((uint16_t)(clamp01(u) * 21845), r, g, b);   // rood -> geel -> groen
    else if (ck == 1) { r = ar; g = ag; b = ab; }
    else hsvF((uint16_t)(clamp01(u) * 65535), r, g, b);
    float v = clamp01((shown - u) / edge + 0.5f);
    if (v > 0 && shown - u < 0.03f && full < 0) {        // voorkant pulseert
      float pl = 0.5f + 0.5f * sinf(t * 10);
      r += 120 * pl; g += 120 * pl; b += 120 * pl;
    }
    float dim = 10;                                      // lege balk blijft zwak zichtbaar
    float R = dim + (r - dim) * v, G = dim + (g - dim) * v, B = dim + (b - dim) * v;
    if (full >= 0) {
      if (flashOn && full < 0.9f && fmodf(full, 0.3f) < 0.15f) { R = G = B = 255; }   // vol: drie flitsen
      else if (full > 1.8f) { float f = (2.2f - full) / 0.4f; R *= f; G *= f; B *= f; }
    }
    fbSet(i, R, G, B);
  }
  fbPush();
}

// ---------------------------------------------------------------- 78 hologram

static void anim5Hologram() {
  static float rowT[32]; static uint8_t rowK[32];
  static float flickV = 1, jy = 0, jyT = 0;
  float spacing = Pr(0, 40, 4, 20), speed = Pr(1, 50, 5, 60), flick = Ps(2, 40);
  uint8_t ck = P(3, 0);
  bool mixOwn = Pb(4, false);
  if (animFresh) { memset(rowT, 0, sizeof(rowT)); flickV = 1; jy = 0; jyT = 0; }
  float cr, cg, cb;
  if (ck == 0) { cr = 40; cg = 110; cb = 255; }
  else if (ck == 1) { cr = 0; cg = 220; cb = 255; }
  else if (ck == 2) { cr = 40; cg = 255; cb = 120; }
  else hsvF(accentHue, cr, cg, cb);
  if (frand(0, 1) < flick * animDt * 8) flickV = 1 - frand(0, 0.5f * flick);   // hele beeld flakkert
  else flickV += (1 - flickV) * min(1.0f, animDt * 10);
  if (jyT > 0) jyT -= animDt; else jy = 0;
  if (frand(0, 1) < flick * animDt * 4) { jy = frand(-4, 4); jyT = 0.08f; }      // beeld springt even
  for (uint8_t b = 0; b < 32; b++) {
    if (rowT[b] > 0) rowT[b] -= animDt;
    else if (frand(0, 1) < flick * animDt * 1.5f) { rowT[b] = frand(0.05f, 0.2f); rowK[b] = esp_random() & 1; }
  }
  a5Bounds();
  float t = tsec(), H = a5Y1 - a5Y0;
  float sy = a5Y0 - 20 + fmodf(t * (H + 40) / 2.5f, H + 40);   // heldere scanbalk omlaag
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i), y = posY(i) + jy;
    uint8_t row = posY(i) >> 3;
    float s = 0.5f + 0.5f * sinf((y + t * speed) * TWO_PI / spacing);
    float v = 0.3f + 0.7f * s * s;
    v *= 0.88f + 0.12f * sinf(x * 0.4f + t * 37 + row * 3);   // trilling
    float bar = clamp01(1 - fabsf(y - sy) / 6);
    v += bar * 0.8f;
    if (rowT[row] > 0) v = rowK[row] ? v + 0.8f : v * 0.15f;
    v *= flickV * 0.85f;
    float r = cr, g = cg, b = cb;
    if (mixOwn) { r = a5Lerp(r, baseCol[i][0], 0.35f); g = a5Lerp(g, baseCol[i][1], 0.35f); b = a5Lerp(b, baseCol[i][2], 0.35f); }
    float w = bar * 60;
    fbSet(i, r * v + w, g * v + w, b * v + w);
  }
  fbPush();
}

// ---------------------------------------------------------------- 79 tikkertje

struct Tagger5 { uint16_t cur, prev; float acc, freeze; };
static Tagger5 tag5[7];

static void anim5Tag() {
  static uint8_t itIdx = 0, lastN = 0;
  static float flash = 0, immune = 0; static uint16_t flashAt = 0;
  static uint8_t immuneIdx = 255;                          // wie net tikte mag even niet terug getikt worden
  float speed = Pr(0, 50, 4, 40), keep = Pr(2, 50, 0.002f, 0.5f);
  uint8_t n = constrain(P(1, 3), 1, 6) + 1;
  float ir, ig, ib, rr, rg, rb;
  hsvF(P(3, 0) * 256, ir, ig, ib); hsvF(P(4, 170) * 256, rr, rg, rb);
  if (!NUM_LEDS) { fbPush(); return; }
  bool bad = false;
  for (uint8_t k = 0; k < n; k++) bad |= tag5[k].cur >= NUM_LEDS;
  if (animFresh || n != lastN || bad) {
    for (uint8_t k = 0; k < n; k++) { uint16_t j = a5RandLed(); tag5[k] = {j, j, 0, 0}; }
    itIdx = 0; tag5[0].freeze = 0.6f; lastN = n; flash = 0; immune = 0; immuneIdx = 255; fbClear();
  }
  fbFade(keep);
  if (immune > 0) immune -= animDt;
  auto tagable = [&](uint8_t q) { return q != itIdx && !(immune > 0 && q == immuneIdx); };
  uint16_t ns[MAXNB + 2];
  for (uint8_t k = 0; k < n; k++) {
    Tagger5 &w = tag5[k];
    if (w.freeze > 0) { w.freeze -= animDt; continue; }
    w.acc += animDt * speed * (k == itIdx ? 1.12f : 1.0f);      // de tikker is iets sneller
    while (w.acc >= 1) {
      w.acc -= 1;
      uint8_t m = a5Nbs(w.cur, ns);
      if (!m) { w.prev = w.cur; w.cur = a5RandLed(); continue; }
      uint16_t best = ns[esp_random() % m];
      if (k == itIdx) {                                     // jagen: naar de dichtstbijzijnde loper
        int bestT = -1, bd = 0x7FFFFFFF;
        for (uint8_t q = 0; q < n; q++) if (tagable(q)) { int d = a5D2(w.cur, tag5[q].cur); if (d < bd) { bd = d; bestT = q; } }
        if (bestT >= 0 && esp_random() % 100 >= 15) {
          int bb = 0x7FFFFFFF;
          for (uint8_t c = 0; c < m; c++) { int d = a5D2(ns[c], tag5[bestT].cur); if (d < bb) { bb = d; best = ns[c]; } }
        }
      } else {                                              // vluchten: weg van de tikker, niet omkeren
        int dIt = a5D2(w.cur, tag5[itIdx].cur);
        if (dIt < 90 * 90) {
          float bs = -1e9;
          for (uint8_t c = 0; c < m; c++) {
            uint16_t tmp[MAXNB + 2];                        // liever niet de hoek in: plekken met veel buren tellen mee
            float s = a5D2(ns[c], tag5[itIdx].cur) + frand(0, 60) - (ns[c] == w.prev ? 400 : 0) + a5Nbs(ns[c], tmp) * ledStep * ledStep * 2;
            if (s > bs) { bs = s; best = ns[c]; }
          }
        } else {                                            // tikker ver weg: rustig rondlopen
          Walker tw = {w.cur, w.prev, 0}; walkStep(tw, 30); best = tw.cur;
        }
      }
      w.prev = w.cur; w.cur = best;
    }
  }
  // getikt? (zelfde led, buur of heel dichtbij)
  Tagger5 &it = tag5[itIdx];
  uint8_t m = a5Nbs(it.cur, ns);
  for (uint8_t q = 0; q < n; q++) {
    if (!tagable(q) || tag5[q].freeze > 0) continue;
    bool hit = a5D2(it.cur, tag5[q].cur) <= 16;
    for (uint8_t c = 0; c < m && !hit; c++) hit = ns[c] == tag5[q].cur;
    if (hit) { flash = 1; flashAt = tag5[q].cur; immuneIdx = itIdx; immune = 2.5f; itIdx = q; tag5[q].freeze = 0.8f; break; }
  }
  if (flash > 0) {
    float v = flash * 255; fbAdd(flashAt, v, v, v);
    uint8_t fm = a5Nbs(flashAt, ns);
    for (uint8_t c = 0; c < fm; c++) fbAdd(ns[c], v * 0.6f, v * 0.6f, v * 0.6f);
    flash -= animDt * 3;
  }
  for (uint8_t k = 0; k < n; k++) {                         // koppen tekenen (met kleine gloed)
    Tagger5 &w = tag5[k];
    float r = k == itIdx ? ir : rr, g = k == itIdx ? ig : rg, b = k == itIdx ? ib : rb;
    float pulse = k == itIdx && w.freeze > 0 ? 0.5f + 0.5f * sinf(tsec() * 30) : 1;
    uint8_t hm = a5Nbs(w.cur, ns);
    for (uint8_t c = 0; c < hm; c++) a5Max(ns[c], r * 0.35f, g * 0.35f, b * 0.35f);
    a5Max(w.prev, r * 0.6f, g * 0.6f, b * 0.6f);
    fbSet(w.cur, r * pulse, g * pulse, b * pulse);
  }
  fbPush();
}

// ---------------------------------------------------------------- 80 schilder

static uint8_t paintOf5[MAX_LEDS];                        // 0 = nooit geverfd, anders rondenummer 1..255

static void paintHue5(uint8_t r, uint8_t ck, uint16_t seed, float &cr, float &cg, float &cb) {
  if (ck == 1) hsvF((uint16_t)(r * 8192), cr, cg, cb);                       // regenboog op volgorde
  else if (ck == 2) { if (r & 1) hsvF(accentHue, cr, cg, cb); else cr = cg = cb = 230; }   // accent en wit
  else hsvF((uint16_t)(seed + r * 40503u), cr, cg, cb);                     // willekeurig verspreid
}

static void anim5Painter() {
  static Walker pw;
  static uint8_t round = 1;
  static uint16_t painted = 0, stuck = 0, target = 0, seed = 0;
  static float roundT = 0, flash = 0;
  float speed = Pr(0, 50, 5, 60), fill = Pr(3, 90, 0.5f, 1.0f);
  bool brush = P(1, 1);
  uint8_t ck = P(2, 0);
  if (!NUM_LEDS) { fbPush(); return; }
  if (animFresh || pw.cur >= NUM_LEDS) {
    memset(paintOf5, 0, sizeof(paintOf5)); round = 1; painted = 0; stuck = 0; roundT = 0; flash = 0;
    seed = esp_random(); walkerStart(pw, a5RandLed()); target = pw.cur;
  }
  auto paint = [&](uint16_t i) { if (paintOf5[i] != round) { paintOf5[i] = round; painted++; } };
  uint16_t ns[MAXNB + 2];
  pw.acc += animDt * speed;
  roundT += animDt;
  while (pw.acc >= 1) {
    pw.acc -= 1;
    uint8_t m = a5Nbs(pw.cur, ns);
    uint16_t next = 0xFFFF;
    float hx = posX(pw.cur) - posX(pw.prev), hy = posY(pw.cur) - posY(pw.prev), bd = -9;
    for (uint8_t c = 0; c < m; c++) {                       // ongeverfde buur, liefst rechtdoor
      if (paintOf5[ns[c]] == round) continue;
      float dx = posX(ns[c]) - posX(pw.cur), dy = posY(ns[c]) - posY(pw.cur);
      float dot = (dx * hx + dy * hy) / (sqrtf((dx * dx + dy * dy) * (hx * hx + hy * hy)) + 0.01f) + frand(0, 0.3f);
      if (dot > bd) { bd = dot; next = ns[c]; }
    }
    if (next != 0xFFFF) { pw.prev = pw.cur; pw.cur = next; stuck = 0; }
    else if (++stuck < 12) walkStep(pw, 30);
    else {                                                  // vast: op weg naar de dichtstbijzijnde lege plek
      if (paintOf5[target] == round) {
        int bt = 0x7FFFFFFF;
        for (uint16_t i = 0; i < NUM_LEDS; i++) if (paintOf5[i] != round) { int d = a5D2(i, pw.cur); if (d < bt) { bt = d; target = i; } }
      }
      if (stuck > 200) { pw.prev = pw.cur; pw.cur = target; stuck = 0; }
      else if (esp_random() % 100 < 20 || !m) walkStep(pw, 50);
      else {
        int bb = 0x7FFFFFFF; uint16_t bn = ns[0];
        for (uint8_t c = 0; c < m; c++) { int d = a5D2(ns[c], target); if (d < bb) { bb = d; bn = ns[c]; } }
        pw.prev = pw.cur; pw.cur = bn;
      }
    }
    paint(pw.cur);
    if (brush) { uint8_t bm = a5Nbs(pw.cur, ns); for (uint8_t c = 0; c < bm; c++) paint(ns[c]); }
    if (painted >= fill * NUM_LEDS || roundT > 120) {      // vol: nieuwe kleur
      round = round == 255 ? 1 : round + 1;
      for (uint16_t i = 0; i < NUM_LEDS; i++) if (paintOf5[i] == round) paintOf5[i] = round == 1 ? 255 : round - 1;
      painted = 0; roundT = 0; stuck = 0; flash = 0.3f;
    }
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t r = paintOf5[i];
    if (!r) { fbSet(i, 6, 6, 6); continue; }
    float cr, cg, cb; paintHue5(r, ck, seed, cr, cg, cb);
    float v = r == round ? 1.0f : 0.45f;                   // oude kleur gedimd
    fbSet(i, cr * v, cg * v, cb * v);
  }
  if (flash > 0) { for (uint16_t i = 0; i < NUM_LEDS; i++) fbAdd(i, 80 * flash / 0.3f, 80 * flash / 0.3f, 80 * flash / 0.3f); flash -= animDt; }
  uint8_t hm = a5Nbs(pw.cur, ns);
  for (uint8_t c = 0; c < hm; c++) fbAdd(ns[c], 90, 90, 90);
  fbSet(pw.cur, 255, 255, 255);                            // de kwast
  fbPush();
}

// ---------------------------------------------------------------- 81 doolhof-oplosser

static uint16_t (*dfsStack5P)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
static uint8_t dfsState5[MAX_LEDS];                       // 0 onbezocht, 1 doodlopend, 2.. op het pad (2 + diepte)

static void anim5Maze() {
  if (!scratch(dfsStack5P)) return;
  uint16_t (&dfsStack5)[MAX_LEDS] = *dfsStack5P;
  static uint16_t sp = 0;
  static float acc = 0, hold = -1;
  float speed = Pr(0, 50, 5, 80);
  uint16_t hue = P(1, 30) * 256;
  bool showDead = Pb(2, true), rainbow = Pb(3, false);
  if (!NUM_LEDS) { fbPush(); return; }
  auto restart = [&]() {
    memset(dfsState5, 0, sizeof(dfsState5));
    uint16_t s = a5RandLed();
    sp = 0; dfsStack5[sp++] = s; dfsState5[s] = 2; hold = -1; acc = 0;
  };
  if (animFresh || (sp && dfsStack5[sp - 1] >= NUM_LEDS)) restart();
  uint16_t ns[MAXNB + 2];
  if (hold >= 0) { hold += animDt; if (hold > 3) restart(); }
  else {
    acc += animDt * speed;
    while (acc >= 1 && hold < 0) {
      acc -= 1;
      if (!sp) {                                            // los stuk nog niet bezocht? daar verder
        uint16_t off = a5RandLed(), found = 0xFFFF;
        for (uint16_t k = 0; k < NUM_LEDS; k++) { uint16_t i = (off + k) % NUM_LEDS; if (!dfsState5[i]) { found = i; break; } }
        if (found == 0xFFFF) { hold = 0; break; }
        dfsStack5[sp++] = found; dfsState5[found] = 2; continue;
      }
      uint16_t cur = dfsStack5[sp - 1];
      uint8_t m = a5Nbs(cur, ns), nfree = 0;
      uint16_t cand[MAXNB + 2];
      for (uint8_t c = 0; c < m; c++) if (!dfsState5[ns[c]]) cand[nfree++] = ns[c];
      if (nfree) {                                           // dieper: willekeurige onbezochte buur
        uint16_t nx = cand[esp_random() % nfree];
        dfsState5[nx] = 2 + (sp % 254); dfsStack5[sp++] = nx;
      } else { dfsState5[cur] = 1; sp--; }                  // doodlopend: terug
    }
  }
  float hr, hg, hb; hsvF(hue, hr, hg, hb);
  float fade = hold < 0 ? 1 : (hold < 2 ? 1 : 3 - hold);
  float pulse = hold >= 0 && hold < 2 ? 0.6f + 0.4f * sinf(hold * 9) : 1;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t s = dfsState5[i];
    float r = 0, g = 0, b = 0;
    if (s >= 2) {
      if (rainbow) hsvF((uint16_t)(hue + (s - 2) * 1300), r, g, b); else { r = hr; g = hg; b = hb; }
    } else if (s == 1) {
      if (hold >= 0) { r = hr * 0.6f * pulse; g = hg * 0.6f * pulse; b = hb * 0.6f * pulse; }   // klaar: alles verkend
      else if (showDead) { r = 20; g = 25; b = 60; }
    }
    fbSet(i, r * fade, g * fade, b * fade);
  }
  if (sp && hold < 0) fbSet(dfsStack5[sp - 1], 255, 255, 255);   // de zoeker
  fbPush();
}

// ---------------------------------------------------------------- 82 kettingreactie

static uint8_t crLife5[MAX_LEDS], crFuse5[MAX_LEDS];      // lont: 0 niets, 1..254 (x10 ms), 255 = ontploft

static void anim5Chain() {
  static float pause = -1, acc10 = 0, lifeAcc = 0;
  static uint16_t hue = 0;
  float delay = Pr(0, 50, 0.30f, 0.03f), dur = Pr(2, 50, 0.25f, 1.5f), chance = Pr(3, 90, 0.4f, 1.0f);
  uint8_t ck = P(1, 0);
  if (!NUM_LEDS) { fbPush(); return; }
  uint16_t ns[MAXNB + 2];
  auto ignite = [&](uint16_t j) {
    crFuse5[j] = 255; crLife5[j] = 255;
    uint8_t m = a5Nbs(j, ns);
    for (uint8_t c = 0; c < m; c++)
      if (!crFuse5[ns[c]] && frand(0, 1) < chance) crFuse5[ns[c]] = constrain((int)(delay * frand(0.5f, 1.5f) * 100), 1, 254);
  };
  auto start = [&]() {
    memset(crLife5, 0, sizeof(crLife5)); memset(crFuse5, 0, sizeof(crFuse5));
    pause = -1; hue = esp_random(); ignite(a5RandLed());
  };
  if (animFresh) { acc10 = 0; lifeAcc = 0; start(); }
  acc10 += animDt * 100; int dec = (int)acc10; acc10 -= dec;
  lifeAcc += animDt * 255 / dur; int ldec = (int)lifeAcc; lifeAcc -= ldec;
  bool anyFuse = false, anyLife = false;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t f = crFuse5[i];
    if (f && f < 255) {
      anyFuse = true;
      if (f <= dec) ignite(i); else crFuse5[i] = f - dec;
    }
    if (crLife5[i]) { anyLife = true; crLife5[i] = crLife5[i] > ldec ? crLife5[i] - ldec : 0; }
  }
  if (!anyFuse) {                                           // alles op: even wachten, dan opnieuw
    if (pause < 0) pause = 0;
    pause += animDt;
    if (pause > 1.5f && !anyLife) start();
  }
  float ar, ag, ab, hr, hg, hb;
  hsvF(accentHue, ar, ag, ab); hsvF(hue, hr, hg, hb);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float v = crLife5[i] / 255.0f, r, g, b;
    if (ck == 0) { r = 255 * clamp01(v * 2); g = 255 * clamp01(v * 2 - 0.7f); b = 255 * clamp01(v * 3 - 2.2f); }   // vuur
    else {
      float cr = ar, cg = ag, cb = ab;
      if (ck == 2) { cr = hr; cg = hg; cb = hb; }
      else if (ck == 3) hsvF((uint16_t)(posX(i) * 256 + animMs * 10), cr, cg, cb);
      float w = clamp01(v * 4 - 3) * 255;                   // witte kern bij het ontploffen
      r = cr * v + w; g = cg * v + w; b = cb * v + w;
    }
    if (crFuse5[i] && crFuse5[i] < 255) { r += 30; g += 10; }   // lont brandt
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 83 memory

static uint8_t memUnit5[MAX_LEDS];                        // stuk van elke led (255 = geen)

static void anim5Memory() {
  static uint8_t nUnits = 0, nPairs = 0, colOf[MAX_GROUPS > 16 ? MAX_GROUPS : 16], phase = 0, step = 0;
  static float pt = 0;
  float showT = Pr(0, 40, 0.4f, 3);
  uint8_t segs = constrain(P(1, 8), 4, 16), pal = P(2, 0);
  float rest = Ps(3, 10) * 0.6f;
  const uint8_t MAXU = sizeof(colOf);
  auto setup = [&]() {
    memset(memUnit5, 255, sizeof(memUnit5));
    nUnits = 0;
    if (numGroups >= 2) {                                   // groepen als kaartjes (laatste groep wint)
      uint8_t gmap[MAX_GROUPS];
      for (uint8_t g = 0; g < numGroups; g++) {
        uint16_t sz = groupSize(g);
        gmap[g] = (sz && !groupIsParent(g) && sz <= NUM_LEDS * 0.7f && nUnits < MAXU) ? nUnits++ : 255;
      }
      for (uint16_t i = 0; i < NUM_LEDS; i++)
        for (uint8_t g = 0; g < numGroups; g++) if (gmap[g] != 255 && inGroup(g, i)) memUnit5[i] = gmap[g];
      uint16_t cnt[MAX_GROUPS > 16 ? MAX_GROUPS : 16] = {0};   // lege stukken (helemaal overschreven) weglaten
      for (uint16_t i = 0; i < NUM_LEDS; i++) if (memUnit5[i] != 255) cnt[memUnit5[i]]++;
      uint8_t remap[MAX_GROUPS > 16 ? MAX_GROUPS : 16], k = 0;
      for (uint8_t u = 0; u < nUnits; u++) remap[u] = cnt[u] ? k++ : 255;
      for (uint16_t i = 0; i < NUM_LEDS; i++) if (memUnit5[i] != 255) memUnit5[i] = remap[memUnit5[i]];
      nUnits = k;
    }
    if (nUnits < 2) {                                       // geen groepen: stukken van de strip
      nUnits = segs;
      for (uint16_t i = 0; i < NUM_LEDS; i++) memUnit5[i] = (uint32_t)i * segs / max(1, (int)NUM_LEDS);
    }
    uint8_t perm[sizeof(colOf)];
    for (uint8_t u = 0; u < nUnits; u++) perm[u] = u;
    for (uint8_t u = nUnits - 1; u > 0; u--) { uint8_t j = esp_random() % (u + 1), tmp = perm[u]; perm[u] = perm[j]; perm[j] = tmp; }
    for (uint8_t u = 0; u < nUnits; u++) colOf[perm[u]] = u / 2;   // twee aan twee dezelfde kleur
    nPairs = (nUnits + 1) / 2; phase = 0; step = 0; pt = 0;
  };
  if (animFresh) setup();
  pt += animDt;
  float cycle = showT + 0.3f;
  if (phase == 0 && pt >= cycle) { pt = 0; if (++step >= nPairs) { phase = 1; step = 0; } }
  else if (phase == 1 && pt >= 3) { phase = 2; pt = 0; }
  else if (phase == 2 && pt >= 1) setup();
  static const uint8_t xmas[5][3] = {{255, 0, 0}, {0, 200, 0}, {255, 170, 0}, {255, 255, 255}, {0, 60, 255}};
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float r = baseCol[i][0] * rest, g = baseCol[i][1] * rest, b = baseCol[i][2] * rest;
    uint8_t u = memUnit5[i];
    if (u < nUnits) {
      uint8_t k = colOf[u];
      float v = 0;
      if (phase == 0) v = k == step ? clamp01(min(pt / 0.15f, (showT - pt) / 0.15f)) : 0;
      else if (phase == 1) v = 0.75f + 0.25f * sinf(pt * 4);
      else v = 1 - pt;
      if (v > 0) {
        float cr, cg, cb;
        if (pal == 2) { cr = xmas[k % 5][0]; cg = xmas[k % 5][1]; cb = xmas[k % 5][2]; }
        else hsvF((uint16_t)(k * 65536UL / max<uint8_t>(1, nPairs)), cr, cg, cb, pal == 1 ? 110 : 255);
        r = a5Lerp(r, cr, v); g = a5Lerp(g, cg, v); b = a5Lerp(b, cb, v);
      }
    }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 84 lichtjesparade

static void anim5Parade() {
  float speed = Pr(0, 40, 2, 40);
  int L = constrain(P(1, 5), 1, 30), G = constrain(P(2, 3), 0, 30);
  uint8_t pal = P(3, 0), dir = P(4, 0);
  static const uint8_t xmas[4][3] = {{255, 0, 0}, {0, 200, 0}, {255, 170, 0}, {255, 255, 255}};
  static const uint8_t party[6][3] = {{255, 0, 120}, {255, 220, 0}, {0, 220, 255}, {255, 100, 0}, {150, 0, 255}, {120, 255, 0}};
  float t = tsec(), Per = L + G, shift = t * speed;
  float ar, ag, ab; hsvF(accentHue, ar, ag, ab);
  auto colOf = [&](long blk, float &r, float &g, float &b) {
    switch (pal) {
      case 1: { int k = ((blk % 4) + 4) % 4; r = xmas[k][0]; g = xmas[k][1]; b = xmas[k][2]; } break;
      case 2: { int k = ((blk % 6) + 6) % 6; r = party[k][0]; g = party[k][1]; b = party[k][2]; } break;
      case 3: if (blk & 1) { r = g = b = 230; } else { r = ar; g = ag; b = ab; } break;
      default: hsvF((uint16_t)(blk * 9000), r, g, b);
    }
    float bob = 0.8f + 0.2f * sinf(t * 6 + blk * 1.7f);   // elk wagentje deint een beetje
    r *= bob; g *= bob; b *= bob;
  };
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float u = dir ? i + shift : i - shift;
    long blk = (long)floorf(u / Per);
    float within = u - blk * Per;
    float a1 = within < L ? clamp01(min(within + 1, (float)L) - within) : 0;   // deel van deze led in het blok
    float a2 = clamp01(within + 1 - Per);                  // stukje van het volgende blok
    float r = 0, g = 0, b = 0, cr, cg, cb;
    if (a1 > 0) { colOf(blk, cr, cg, cb); r += cr * a1; g += cg * a1; b += cb * a1; }
    if (a2 > 0) { colOf(blk + 1, cr, cg, cb); r += cr * a2; g += cg * a2; b += cb * a2; }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 85 valentijn

static void anim5Valentine() {
  struct Sp { uint16_t led; float life; };
  static Sp sp[10];
  float period = 60.0f / constrain(P(0, 70), 40, 160), size = Pr(1, 50, 0.4f, 1.4f), spark = Ps(4, 30);
  uint8_t ck = P(2, 2), shape = P(3, 0);
  if (animFresh) for (auto &s : sp) s.life = 0;
  float ph = fmodf(tsec(), period), k = 5.5f / period;
  float p = clamp01(expf(-ph * k) + 0.7f * (ph > period * 0.23f ? expf(-(ph - period * 0.23f) * k) : 0));   // "ba-dum"
  float cx = bellyX, cy = bellyY, S = max(10.0f, bellyReach * 0.55f * size * (0.85f + 0.15f * p));
  const float RR = 255, RG = 0, RB = 30, PR = 255, PG = 70, PB = 150;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float nx = (posX(i) - cx) / S, ny = -(posY(i) - cy) / S + 0.1f;
    float rad = sqrtf(nx * nx + ny * ny), v;
    if (shape == 0) {                                      // hartvorm: (x²+y²-1)³ - x²y³ < 0
      float q = nx * nx + ny * ny - 1, f = q * q * q - nx * nx * ny * ny * ny;
      v = clamp01(0.5f - f * 3);
    } else v = clamp01((1.1f - rad) * 3);
    float halo = clamp01(1 - rad / 1.8f) * 0.25f;
    float br = (0.25f + 0.75f * p) * v + halo * p;
    float m = ck == 0 ? 0 : (ck == 1 ? 1 : clamp01(rad));
    fbSet(i, a5Lerp(RR, PR, m) * br, a5Lerp(RG, PG, m) * br, a5Lerp(RB, PB, m) * br);
  }
  for (auto &s : sp) {                                     // roze fonkeltjes
    if (s.life <= 0) {
      if (NUM_LEDS && frand(0, 1) < spark * animDt * 4) { s.led = a5RandLed(); s.life = 1; }
      continue;
    }
    if (s.led >= NUM_LEDS) { s.life = 0; continue; }
    float v = s.life * 255;
    fbAdd(s.led, v, v * 0.6f, v * 0.8f);
    s.life -= animDt * 1.5f;
  }
  fbPush();
}

// ---------------------------------------------------------------- 86 halloween

static void anim5Halloween() {
  static float gx = 0, gy = 0, gt = -1, blinkIn = 3, blinkT = -1;
  float speed = Pr(0, 40, 0.2f, 2), ghosts = Pr(1, 40, 0.03f, 0.6f), glow = Ps(4, 60);
  bool eye = Pb(2, true);
  uint8_t ec = P(3, 0);
  if (animFresh) { gt = -1; blinkIn = 3; blinkT = -1; }
  float tg = tsec() * speed;
  if (gt < 0 && NUM_LEDS && frand(0, 1) < ghosts * animDt) { uint16_t j = a5RandLed(); gx = posX(j); gy = posY(j); gt = 0; }
  float gI = 0;
  if (gt >= 0) {                                           // spookje: twee snelle flitsen, dan weg
    gI = gt < 0.08f ? 1 : gt < 0.16f ? 0.2f : gt < 0.24f ? 1 : max(0.0f, 1 - (gt - 0.24f) / 0.45f);
    gt += animDt;
    if (gt > 0.7f) gt = -1;
  }
  float open = 1;                                          // knipperend oog
  if (blinkT >= 0) { blinkT += animDt; open = fabsf(1 - blinkT / 0.09f); if (blinkT >= 0.18f) { blinkT = -1; blinkIn = frand(1.5f, 5); open = 1; } }
  else if ((blinkIn -= animDt) <= 0) blinkT = 0;
  static const uint8_t eyeC[3][3] = {{255, 200, 0}, {255, 0, 0}, {60, 255, 0}};
  const uint8_t *e = eyeC[min<uint8_t>(ec, 2)];
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i), y = posY(i);
    float n = clamp01(0.5f + 0.25f * sinf(x * 0.045f + tg * 1.3f) + 0.25f * sinf(y * 0.06f - tg * 0.9f + x * 0.02f));
    float m = n * n;
    float r = a5Lerp(110, 255, m) * glow, g = a5Lerp(0, 75, m) * glow, b = a5Lerp(190, 0, m) * glow;   // paars <-> oranje
    if (gI > 0) {
      float dx = (x - gx) / 22, dy = (y - gy) / 30;
      dy -= 0.12f * sinf(x * 0.4f + tsec() * 8) * (dy > 0.3f);   // golvende onderrand
      float d = dx * dx + dy * dy;
      float v = clamp01((1 - d) * 3) * gI;
      r = a5Lerp(r, 200, v); g = a5Lerp(g, 230, v); b = a5Lerp(b, 255, v);
      r += 30 * gI; g += 30 * gI; b += 40 * gI;
    }
    if (eye) {
      float ex = max(10.0f, ledStep * 1.6f), ey = max(6.0f, ledStep * 1.1f);   // nooit kleiner dan de afstand tussen leds
      float dx = (x - faceX) / ex, dy = (y - faceY) / (ey * max(open, 0.05f));
      float d = dx * dx + dy * dy;
      if (d < 1 && open > 0.1f) {
        float v = clamp01((1 - d) * 3) * (0.8f + 0.2f * sinf(tsec() * 3));
        if (fabsf(x - faceX) < max(1.8f, ledStep * 0.3f)) v *= 0.15f;   // spleetpupil
        r = a5Lerp(r, e[0], v); g = a5Lerp(g, e[1], v); b = a5Lerp(b, e[2], v);
      }
    }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 87 pasen

struct Egg5 { bool on; float x, y, age, life, size; uint16_t h1, h2; };
static Egg5 eggs5[10];

static void anim5Easter() {
  static float next = 0;
  uint8_t maxN = 1 + Ps(0, 50) * 9;
  float size = Pr(1, 50, 8, 30), life = Pr(2, 50, 1.5f, 8), bg = Ps(4, 10);
  bool stripes = Pb(3, true);
  if (animFresh) { for (auto &e : eggs5) e.on = false; next = 0; }
  uint8_t cnt = 0;
  for (auto &e : eggs5) cnt += e.on;
  if ((next -= animDt) <= 0 && cnt < maxN && NUM_LEDS) {
    for (auto &e : eggs5)
      if (!e.on) {
        uint16_t j = a5RandLed();
        uint16_t h = esp_random();
        e = {true, (float)posX(j), (float)posY(j), 0, life * frand(0.7f, 1.3f), size * frand(0.75f, 1.25f), h, (uint16_t)(h + 20000 + (esp_random() & 0x3FFF))};
        break;
      }
    next = frand(0.2f, 1.0f) * life / maxN;
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) fbSet(i, 100 * bg, 180 * bg, 120 * bg);   // pastel gras
  for (auto &e : eggs5) {
    if (!e.on) continue;
    e.age += animDt;
    if (e.age >= e.life) { e.on = false; continue; }
    float I = min(1.0f, min(e.age / 0.6f, (e.life - e.age) / 0.8f));
    float r1, g1, b1, r2, g2, b2;
    hsvF(e.h1, r1, g1, b1, 110); hsvF(e.h2, r2, g2, b2, 130);
    float rx = e.size * 0.75f, ry = e.size;
    int bx = (int)e.x, by = (int)e.y, irx = (int)(rx * 1.2f) + 2, iry = (int)ry + 2;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int ddx = (int)posX(i) - bx, ddy = (int)posY(i) - by;
      if (ddx > irx || ddx < -irx || ddy > iry || ddy < -iry) continue;
      float ny = ddy / ry, nx = ddx / rx / (1 + 0.15f * ny);   // onderkant iets breder: eivorm
      float d = nx * nx + ny * ny;
      if (d >= 1) continue;
      float v = clamp01((1 - d) * 4) * I;
      bool band = stripes && (fabsf(ny + 0.08f * sinf(nx * 9)) < 0.17f || fabsf(ny + 0.5f) < 0.08f);
      a5Mix(i, band ? r2 : r1, band ? g2 : g1, band ? b2 : b1, v);
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 88 koningsdag

static void anim5KingsDay() {
  float ws = Pr(0, 50, 0.5f, 4), every = Pr(1, 40, 4, 40), fsize = Pr(2, 60, 0.3f, 1.0f), wl = Pr(3, 50, 15, 90);
  a5Bounds();
  float t = tsec(), W = a5X1 - a5X0, H = a5Y1 - a5Y0;
  const float D = 4;                                       // zo lang duurt een vlag-doorkomst
  float cyc = fmodf(t, max(every, D + 0.5f));
  bool flag = cyc < D;
  float flagW = max(12.0f, W * 0.5f * fsize), flagH = max(6.0f, H * 0.8f * fsize);
  float fx = a5X0 - flagW - 3 + cyc / D * (W + flagW + 6), cyF = a5Y0 + H * 0.45f;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i), y = posY(i);
    float v = 0.5f + 0.5f * sinf((x + 0.4f * y) * TWO_PI / wl - t * ws * 2);
    float r = 255 * (0.3f + 0.7f * v), g = (60 + 40 * v) * (0.3f + 0.7f * v), b = 0;
    if (v > 0.9f) { float c = (v - 0.9f) * 10; g += 80 * c; b += 20 * c; }   // gouden kam
    if (flag) {
      float lx = x - fx;
      if (lx >= 0 && lx < flagW) {
        float flut = 1 - lx / flagW;                       // vrije kant wappert het meest
        float wy = flagH * 0.12f * sinf(lx * 0.12f - t * 6) * flut;
        float rel = (y - (cyF - flagH / 2 + wy)) / flagH;
        if (rel >= 0 && rel < 1) {
          float sh = 0.75f + 0.25f * sinf(lx * 0.12f - t * 6 + 1);
          if (rel < 1.0f / 3) { r = 230; g = 10; b = 30; }
          else if (rel < 2.0f / 3) { r = g = b = 255; }
          else { r = 0; g = 50; b = 210; }
          r *= sh; g *= sh; b *= sh;
        }
      } else if (lx >= flagW && lx < flagW + 2.5f && y > cyF - flagH / 2 - 3) { r = g = b = 200; }   // vlaggenstok
    }
    fbSet(i, r, g, b);
  }
  fbPush();
}
