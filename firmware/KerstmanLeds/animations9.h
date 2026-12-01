// Animaties 104..109. Opties en uitleg: web/opts9.js, OPTIES.md.
// Gebruikt a6Pal (animations6.h), a4Hash/a4Dot/a4Reach (animations4.h) en a5Bounds (animations5.h).
#pragma once

static inline float a9Clamp(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

// ---------------------------------------------------------------- 104 julia
// Julia-verzameling z -> z² + c over het omhullende vak; c draait langzaam rond.
// Per beeld wordt maar een derde van de leds herberekend (geen FPU); de getoonde
// waarde schuift zacht naar de nieuwe uitkomst.

static const uint8_t A9_JULIA_PAL[2][5][3] = {
  {{90, 0, 0}, {255, 40, 0}, {255, 160, 0}, {255, 240, 170}, {255, 90, 0}},   // vuur
  {{0, 10, 90}, {0, 90, 255}, {120, 220, 255}, {240, 250, 255}, {0, 50, 200}}};  // ijs

static void anim9Julia() {
  static uint8_t (*jvP)[MAX_LEDS] = nullptr, (*jdP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(jvP) || !scratch(jdP)) return;
  uint8_t (&jv)[MAX_LEDS] = *jvP, (&jd)[MAX_LEDS] = *jdP;   // berekend / getoond (0 = binnen de verzameling)
  static uint16_t next = 0;
  static float ang = 0, rot = 0, cyc = 0;
  bool fresh = animFresh;
  if (fresh) { a5Bounds(); next = 0; ang = frand(0, TWO_PI); rot = frand(0, TWO_PI); cyc = frand(0, 1); }
  ang += animDt * Pr(0, 30, 0.02f, 0.4f);
  if (Pb(4, true)) rot += animDt * 0.12f;
  cyc += animDt * Pr(5, 30, 0, 0.5f);
  if (cyc > 1) cyc -= 1;
  float scale = Pr(1, 40, 2.3f, 0.8f);
  int maxIt = (int)Pr(2, 60, 8, 24);
  uint8_t pal = min<uint8_t>(P(3, 0), 3);
  // Iteratie in vaste komma Q13 (int32): geen FPU nodig. Zolang |re|,|im| <= 4 passen de kwadraten in 31 bits.
  const int32_t ONE = 8192, LIM = 4 * ONE, ESC = 16 * ONE;
  int32_t cr = (int32_t)(0.7885f * cosf(ang) * ONE), ci = (int32_t)(0.7885f * sinf(ang) * ONE);
  int sx = a5X0 + a5X1, sy = a5Y0 + a5Y1;                          // 2 x middelpunt
  float half = max(a5X1 - a5X0, a5Y1 - a5Y0) * 0.5f + 2;
  float k = scale / half;
  int32_t caQ = (int32_t)(cosf(rot) * k * 1048576.0f), saQ = (int32_t)(sinf(rot) * k * 1048576.0f);   // Q20
  uint16_t n = fresh ? NUM_LEDS : NUM_LEDS / 3 + 1;
  while (n--) {
    uint16_t i = next; if (++next >= NUM_LEDS) next = 0;
    int32_t u2 = 2 * posX(i) - sx, v2 = 2 * posY(i) - sy;           // 2 x afstand tot het midden
    int32_t zr = (u2 * caQ - v2 * saQ) >> 8, zi = (u2 * saQ + v2 * caQ) >> 8;   // Q13
    int it = 0; int32_t m = 0; bool out = false;
    for (; it < maxIt; it++) {
      if (zr > LIM || zr < -LIM || zi > LIM || zi < -LIM) { out = true; break; }   // dan is |z|² zeker > 16
      int32_t r2 = (zr * zr) >> 13, i2 = (zi * zi) >> 13;
      m = r2 + i2;
      if (m > ESC) { out = true; break; }
      zi = ((zr * zi) >> 12) + ci; zr = r2 - i2 + cr;
    }
    if (!out) jv[i] = 0;
    else {
      float fr = zr * (1.0f / ONE), fi = zi * (1.0f / ONE);
      float mf = fr * fr + fi * fi;
      float s = it + 1 - fastLog2(0.5f * fastLog2(mf));            // gladde ontsnappingstijd
      float f = a9Clamp(s / maxIt);
      jv[i] = 1 + (uint8_t)(254 * fastSqrt(f));
    }
    if (fresh) jd[i] = jv[i];
  }
  // Kleur hangt alleen af van de getoonde waarde: tabel per 4 stappen, daartussen lineair.
  uint8_t tab[66][3], in[3];
  float pr, pg, pb;
  for (uint8_t j = 0; j <= 65; j++) {
    bool inside = j == 65;
    float f = j * 4 / 255.0f;
    float pos = f * 1.2f + cyc, lum = 0.12f + 0.88f * a9Clamp(f * 1.8f);
    if (inside) { f = 0; pos = cyc + 0.5f; lum = 0.10f; }           // binnenkant: zwak gloeiend
    if (pal < 2) a6Pal(A9_JULIA_PAL[pal], 5, pos, false, pr, pg, pb);
    else if (pal == 2) hsvF((uint16_t)(pos * 65535), pr, pg, pb);
    else { pos -= floorf(pos); hsvF(accentHue + (int)(fastSin(pos * TWO_PI) * 5000), pr, pg, pb, 255 - (uint8_t)(130 * f * f)); }
    uint8_t *t = inside ? in : tab[j];
    pr *= lum; pg *= lum; pb *= lum;
    t[0] = pr > 255 ? 255 : (uint8_t)pr; t[1] = pg > 255 ? 255 : (uint8_t)pg; t[2] = pb > 255 ? 255 : (uint8_t)pb;
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int d = (int)jv[i] - jd[i];                                     // zacht naar de nieuwe waarde
    jd[i] += d > 6 ? 6 : (d < -6 ? -6 : d);
    uint8_t v = jd[i];
    if (v == 0) { fb[i][0] = in[0]; fb[i][1] = in[1]; fb[i][2] = in[2]; continue; }
    const uint8_t *a = tab[v >> 2], *b = tab[(v >> 2) + 1];
    uint8_t t = v & 3, w = 4 - t;
    fb[i][0] = (a[0] * w + b[0] * t) >> 2; fb[i][1] = (a[1] * w + b[1] * t) >> 2; fb[i][2] = (a[2] * w + b[2] * t) >> 2;
  }
  fbPush();
}

// ---------------------------------------------------------------- 105 lissajous
// Lichtpunten op een Lissajous-baan met nagloeiend spoor. Elke as heeft een eigen
// fase-teller, zodat een andere verhouding zonder sprong verder loopt.

static void anim9Lissajous() {
  static const uint8_t RAT[4][2] = {{1, 2}, {2, 3}, {3, 4}, {3, 5}};
  static float fx[3], fy[3], px[3], py[3], hue = 0, swT = 0;
  static uint8_t ri = 0;
  float w = 0, h = 0, cx = 0, cy = 0;
  uint8_t num = constrain(P(5, 2), 1, 3), rsel = min<uint8_t>(P(2, 4), 4);
  if (animFresh) {
    fbClear(); a5Bounds(); ri = esp_random() % 4; swT = frand(15, 25); hue = frand(0, 65535);
    float base = frand(0, TWO_PI);
    for (uint8_t k = 0; k < 3; k++) { fx[k] = base + k * TWO_PI / 3 * RAT[ri][0] + 0.6f; fy[k] = base + k * TWO_PI / 3 * RAT[ri][1]; px[k] = -1; }
  }
  w = (a5X1 - a5X0) * 0.5f - 3; h = (a5Y1 - a5Y0) * 0.5f - 3;
  cx = (a5X0 + a5X1) * 0.5f; cy = (a5Y0 + a5Y1) * 0.5f;
  if (rsel < 4) ri = rsel;
  else if ((swT -= animDt) <= 0) { ri = (ri + 1 + esp_random() % 3) % 4; swT = frand(15, 25); }   // wisselend
  float om = Pr(0, 40, 0.2f, 1.8f), R = Pr(3, 40, 7, 22);
  fbFade(Pr(1, 60, 0.2f, 0.95f));
  hue += animDt * 9000;
  uint8_t col = min<uint8_t>(P(4, 0), 2);
  for (uint8_t k = 0; k < num; k++) {
    fx[k] += RAT[ri][0] * om * animDt + 0.04f * animDt;            // kleine extra drift: de figuur kantelt langzaam
    fy[k] += RAT[ri][1] * om * animDt;
    float nx = cx + w * sinf(fx[k]), ny = cy + h * sinf(fy[k]);
    if (px[k] < 0) { px[k] = nx; py[k] = ny; }
    float r, g, b;
    if (col == 0) hsvF((uint16_t)hue + k * 21845, r, g, b);
    else if (col == 1) hsvF(accentHue + k * 4000, r, g, b);
    else { r = 255; g = 235; b = 210; }
    float dx = nx - px[k], dy = ny - py[k];
    int steps = constrain((int)(fastSqrt(dx * dx + dy * dy) / (R * 0.4f)) + 1, 1, 8);
    for (int s = 1; s <= steps; s++) {
      float t = (float)s / steps;
      a4Dot(px[k] + dx * t, py[k] + dy * t, R, r, g, b, 0.9f / steps + 0.25f);
    }
    px[k] = nx; py[k] = ny;
  }
  fbPush();
}

// ---------------------------------------------------------------- 106 dna
// Dubbele helix: twee strengen met diepte (achterste donkerder) en sporten ertussen.

static void anim9Dna() {
  static float rot = 0;
  // Alles wat alleen van de plek langs de as afhangt (0..255) eenmaal per beeld; per led daarna alleen hele getallen.
  static int16_t tX1[256];                                          // per positie langs de as: uitwijking x1, Q3
  static uint16_t tIT[256];                                         // 1 / dikte, Q19
  static uint8_t tD1[256];                                          // diepte streng 1, 255 = 1
  if (animFresh) { a5Bounds(); rot = frand(0, TWO_PI); }
  rot += animDt * Pr(0, 40, 0.4f, 5);
  bool lying = P(6, 0) == 1, rungs = Pb(5, true);
  float turns = Pr(1, 40, 0.4f, 3);
  int a0 = lying ? a5X0 : a5Y0, aLenI = max(1, lying ? a5X1 - a5X0 : a5Y1 - a5Y0);
  float aLen = aLenI;
  int cSum = lying ? a5Y0 + a5Y1 : a5X0 + a5X1;                     // 2 x midden dwars
  float cHalf = (lying ? a5Y1 - a5Y0 : a5X1 - a5X0) * 0.5f;
  float A = cHalf * Pr(2, 75, 0.25f, 1.0f), T = 9 + cHalf * 0.12f, slope = A * turns * TWO_PI / aLen;
  float c1f[3], c2f[3];
  hsvF(P(3, 0) * 256, c1f[0], c1f[1], c1f[2]);
  hsvF(P(4, 150) * 256, c2f[0], c2f[1], c2f[2]);
  int32_t c1[3], c2[3], rc1[3], rc2[3];
  for (uint8_t j = 0; j < 3; j++) {
    c1[j] = (int32_t)c1f[j]; c2[j] = (int32_t)c2f[j];
    rc1[j] = (int32_t)(c1f[j] * 0.6f + 100); rc2[j] = (int32_t)(c2f[j] * 0.6f + 100);
  }
  const float RPT = 5;                                              // sporten per winding
  float rungGap = aLen / (turns * RPT), rungW = min(5.0f, rungGap * 0.3f);
  uint32_t gapInv = (uint32_t)(65536.0f / rungGap);                 // sporten per eenheid, Q16
  uint32_t gapK = (uint32_t)(rungGap / rungW * 256);               // Q8
  float step = turns * TWO_PI / aLen;
  int pLo = 255, pHi = 0;                                           // gebruikt bereik langs de as (een laag kan verschoven zijn)
  for (uint16_t i = 0; i < NUM_LEDS; i++) { int p = lying ? posX(i) : posY(i); if (p < pLo) pLo = p; if (p > pHi) pHi = p; }
  for (int p = pLo; p <= pHi; p++) {                                // tabel per positie langs de as
    float th = (p - a0) * step + rot;
    float sn = sinf(th), z = cosf(th);
    float sl = slope * z, Te = T * fastSqrt(1 + sl * sl);           // dikte loodrecht op de schuine streng
    tX1[p] = (int16_t)(A * sn * 8 + (sn >= 0 ? 0.5f : -0.5f));
    tIT[p] = (uint16_t)(524288.0f / Te);
    tD1[p] = (uint8_t)(255 * (0.35f + 0.65f * (0.5f + 0.5f * z)) + 0.5f);
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int p = lying ? posX(i) : posY(i), al = p - a0;
    int32_t c = ((lying ? posY(i) : posX(i)) * 2 - cSum) * 4;      // Q3
    int32_t x1 = tX1[p], it = tIT[p];
    int32_t e1 = c - x1, e2 = c + x1;
    if (e1 < 0) e1 = -e1; if (e2 < 0) e2 = -e2;
    int32_t i1 = 32768 - ((e1 * it) >> 7), i2 = 32768 - ((e2 * it) >> 7);   // Q15
    int32_t ac = c < 0 ? -c : c, ax = x1 < 0 ? -x1 : x1;
    bool rungHere = rungs && ac < ax;
    if (i1 <= 0 && i2 <= 0 && !rungHere) { fb[i][0] = fb[i][1] = fb[i][2] = 0; continue; }
    if (i1 < 0) i1 = 0; if (i2 < 0) i2 = 0;
    i1 = (int32_t)(((uint32_t)((i1 * i1) >> 15) * (uint32_t)(98304 - 2 * i1)) >> 15);   // zachte rand
    i2 = (int32_t)(((uint32_t)((i2 * i2) >> 15) * (uint32_t)(98304 - 2 * i2)) >> 15);
    int32_t d1 = tD1[p], d2 = 344 - d1;
    uint32_t r = 0, g = 0, b = 0;                                   // Q8
    if (rungHere) {                                                 // sporten op vaste plekken in het molecuul
      uint32_t q = (uint32_t)(al * (int32_t)gapInv + 32768) & 0xFFFF;
      int32_t aq = (int32_t)q - 32768; if (aq < 0) aq = -aq;
      int32_t ra = 32768 - (int32_t)(((uint32_t)aq * gapK) >> 9);
      if (ra > 0) {
        bool side1 = (c > 0) == (x1 > 0);
        const int32_t *cc = side1 ? rc1 : rc2;
        int32_t k = ((((ra * (side1 ? d1 : d2)) >> 8) * 115) >> 8); // ra * 0.45 * diepte, Q15
        r = (cc[0] * k) >> 7; g = (cc[1] * k) >> 7; b = (cc[2] * k) >> 7;
      }
    }
    // achterste streng eerst, dan de voorste eroverheen
    bool zf = d1 >= d2;
    const int32_t *cb = zf ? c2 : c1, *cf = zf ? c1 : c2;
    int32_t ib = (int32_t)(((uint32_t)((zf ? i2 : i1) * (zf ? d2 : d1)) * 257) >> 16), iff = zf ? i1 : i2, df = zf ? d1 : d2;
    r = (r * (32768 - ib) + cb[0] * 256 * ib) >> 15; g = (g * (32768 - ib) + cb[1] * 256 * ib) >> 15; b = (b * (32768 - ib) + cb[2] * 256 * ib) >> 15;
    int32_t fr = cf[0] * df, fg = cf[1] * df, fbb = cf[2] * df;     // Q8 (255 = 1)
    r = (r * (32768 - iff) + fr * iff) >> 15; g = (g * (32768 - iff) + fg * iff) >> 15; b = (b * (32768 - iff) + fbb * iff) >> 15;
    fb[i][0] = r > 65535 ? 255 : r >> 8; fb[i][1] = g > 65535 ? 255 : g >> 8; fb[i][2] = b > 65535 ? 255 : b >> 8;
  }
  fbPush();
}

// ---------------------------------------------------------------- 107 tartan
// Geweven ruit: banden langs x (schering) en y (inslag) met hetzelfde streeppatroon;
// waar ze kruisen mengen de kleuren, met een keperbinding als weefstructuur aan staat.

struct A9Stripe { uint8_t c, w; };
static const A9Stripe A9_SETT[4][7] = {
  {{0, 18}, {1, 10}, {2, 3}, {1, 10}, {0, 18}, {3, 2}, {0, 0}},     // kerst
  {{0, 16}, {2, 4}, {1, 14}, {2, 4}, {0, 16}, {3, 2}, {0, 0}},      // blauw-groen
  {{0, 22}, {1, 22}, {0, 0}},                                       // rood-zwart (houthakkersruit)
  {{0, 16}, {1, 8}, {2, 3}, {1, 8}, {0, 16}, {3, 2}, {0, 0}}};      // tinten accent
static const uint8_t A9_TART_COL[3][4][3] = {
  {{220, 0, 0}, {0, 170, 40}, {0, 60, 20}, {255, 200, 40}},
  {{0, 50, 200}, {0, 160, 60}, {4, 12, 40}, {230, 200, 60}},
  {{230, 0, 0}, {14, 8, 8}, {0, 0, 0}, {0, 0, 0}}};

static void a9SettCol(const A9Stripe *st, uint16_t len, float u, float sc, uint8_t &ci) {
  float p = fmodf(u / sc, (float)len); if (p < 0) p += len;
  for (uint8_t k = 0; st[k].w; k++) { if (p < st[k].w) { ci = st[k].c; return; } p -= st[k].w; }
  ci = st[0].c;
}

static void anim9Tartan() {
  static float off = 0;
  if (animFresh) { a5Bounds(); off = frand(0, 200); }
  uint8_t pal = min<uint8_t>(P(0, 0), 3), dir = min<uint8_t>(P(3, 0), 2);
  float sc = Pr(1, 50, 0.45f, 2.2f) * max(a5X1 - a5X0, a5Y1 - a5Y0) / 230.0f;
  if (dir < 2) off += animDt * Pr(2, 30, 1, 40);
  bool weave = Pb(4, true);
  const A9Stripe *st = A9_SETT[pal];
  uint16_t len = 0; for (uint8_t k = 0; st[k].w; k++) len += st[k].w;
  float col[4][3];
  for (uint8_t c = 0; c < 4; c++) {
    if (pal < 3) for (uint8_t j = 0; j < 3; j++) col[c][j] = A9_TART_COL[pal][c][j];
    else {
      static const uint8_t SAT[4] = {255, 255, 255, 90}; static const float VAL[4] = {1, 0.45f, 0.12f, 1};
      hsvF(accentHue + (c == 1 ? 3000 : 0), col[c][0], col[c][1], col[c][2], SAT[c]);
      for (uint8_t j = 0; j < 3; j++) col[c][j] *= VAL[c];
    }
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = posX(i) - a5X0, y = posY(i) - a5Y0;
    float u = x + off, v = y + (dir == 0 ? off : 0);
    uint8_t ca, cb;
    a9SettCol(st, len, u, sc, ca);
    a9SettCol(st, len, v, sc, cb);
    float m = 0.5f;
    if (weave) m = (((int)(x / 5) + (int)(y / 5)) & 3) < 2 ? 0.72f : 0.28f;   // keper: diagonale ribbels
    const float *A = col[ca], *B = col[cb];
    fbSet(i, A[0] * m + B[0] * (1 - m), A[1] * m + B[1] * (1 - m), A[2] * m + B[2] * (1 - m));
  }
  fbPush();
}

// ---------------------------------------------------------------- 108 zonnestralen
// Draaiende stralen vanuit een middelpunt; elke straal pulseert in lengte; gloeiende kern.

// Goedkope vingerafdruk van de ledposities: verandert als een laag verschuift of de map wisselt.
static uint32_t a9PosHash() {
  uint32_t h = NUM_LEDS * 2654435761u;
  for (uint16_t i = 0; i < NUM_LEDS; i++) h = (h ^ (posX(i) | (posY(i) << 8))) * 16777619u + i;
  return h;
}

static void anim9SunRays() {
  static float rot = 0, reach = 200, seed = 0;
  static uint8_t lastC = 255;
  static uint16_t (*sAngP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(sAngP)) return;
  uint16_t (&sAng)[MAX_LEDS] = *sAngP;   // hoek per led t.o.v. het middelpunt, 65536 = rond
  static float sCx = -1e9f, sCy = -1e9f;
  static uint32_t sHash = 0;
  uint8_t cSel = min<uint8_t>(P(0, 1), 2);
  float cx, cy;
  if (cSel == 0) { cx = faceX; cy = faceY; }
  else if (cSel == 1) { cx = bellyX; cy = bellyY; }
  else { a5Bounds(); cx = (a5X0 + a5X1) * 0.5f; cy = (a5Y0 + a5Y1) * 0.5f; }
  if (animFresh || cSel != lastC) { reach = a4Reach(cx, cy); lastC = cSel; if (animFresh) { rot = frand(0, 1); seed = frand(0, 100); } }
  uint32_t h = a9PosHash();
  if (animFresh || h != sHash || cx != sCx || cy != sCy) {         // hoektabel alleen opnieuw als er iets verschoof
    sHash = h; sCx = cx; sCy = cy;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float a = (atan2f(posY(i) - cy, posX(i) - cx) + PI) * (65536.0f / TWO_PI);
      sAng[i] = (uint16_t)((uint32_t)(int32_t)a & 0xFFFF);
    }
  }
  uint8_t N = constrain(P(1, 12), 3, 24), col = min<uint8_t>(P(4, 0), 3);
  rot += animDt * Pr(2, 30, -0.4f, 0.4f) * 0.5f;
  float wf = Pr(3, 45, 0.15f, 0.9f), pulse = Ps(5, 50), fill = Pr(6, 100, 0.2f, 1.0f);
  float t = tsec() + seed, coreR = 6 + reach * 0.12f;
  float rc[24][3], Lk[24], La[24], Ld[24];
  for (uint8_t k = 0; k < N; k++) {                                // per straal: kleur en lengte
    Lk[k] = reach * fill * (1 - pulse * 0.55f * (0.5f + 0.5f * sinf(t * (1.1f + 0.13f * (k % 5)) + k * 2.39f)));
    La[k] = 1 / (Lk[k] * 0.3f + 1); Ld[k] = Lk[k] > 0 ? 0.55f / Lk[k] : 0;
    float r, g, b;
    switch (col) {
      case 0: hsvF((uint16_t)(k * 65536UL / N + (uint32_t)(t * 3000)), r, g, b); break;
      case 1: hsvF((k & 1) ? 1500 : 7000, r, g, b, (k % 3) == 2 ? 200 : 255); break;
      case 2: if (k & 1) { r = 0; g = 170; b = 30; } else { r = 230; g = 0; b = 0; } break;
      default: hsvF(accentHue + ((k & 1) ? 2500 : 0), r, g, b, (k & 1) ? 170 : 255); break;
    }
    rc[k][0] = r; rc[k][1] = g; rc[k][2] = b;
  }
  float kr = 255, kg = 215, kb = 140;                              // kern
  if (col == 3) { hsvF(accentHue, kr, kg, kb, 90); }
  // straalpositie in 1/65536 straal: hoek * N + draaiing
  float rf = rot - floorf(rot);
  uint32_t rotOff = (uint32_t)(rf * N * 65536.0f);
  int32_t wf16 = (int32_t)(wf * 65536);
  float rayK = 1.0f / ((wf * 0.6f + 0.05f) * 65536), coreR2 = coreR * coreR, coreInv = 1 / coreR;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint32_t F = (uint32_t)sAng[i] * N + rotOff;
    uint8_t k = (F >> 16) % N;
    int32_t off = ((int32_t)(F & 0xFFFF) - 32768) * 2; if (off < 0) off = -off;   // 0 = midden straal, 65536 = ertussen
    float dx = posX(i) - cx, dy = posY(i) - cy, d2 = dx * dx + dy * dy;
    float ray = 0;
    if (off < wf16) { ray = (wf16 - off) * rayK; if (ray > 1) ray = 1; }
    bool inCore = d2 < coreR2;
    if (ray == 0 && !inCore) { fb[i][0] = fb[i][1] = fb[i][2] = 0; continue; }
    float d = fastSqrt(d2), v = 0, cv = 0;
    float L = Lk[k];
    if (ray > 0 && d < L) {
      float a = (L - d) * La[k]; if (a > 1) a = 1;
      v = ray * a * (1 - d * Ld[k]);
    }
    if (inCore) { cv = 1 - d * coreInv; cv *= cv; }
    fbSet(i, rc[k][0] * v + kr * cv, rc[k][1] * v + kg * cv, rc[k][2] * v + kb * cv);
  }
  fbPush();
}

// ---------------------------------------------------------------- 109 tvlicht
// Flakkerend tv-licht in een donkere kamer: scènewissels (rustig of druk), vooral koel
// blauwig wit, soms huidtinten of een felle flits; zachte gradiënt vanaf één kant.

static void a9TvPick(uint8_t tint, float *c) {
  uint8_t roll = esp_random() % 100;
  uint16_t h; uint8_t s;
  if (tint == 2) { h = esp_random(); s = 140 + esp_random() % 100; if (roll < 20) s = 40; }
  else if (roll < (tint == 0 ? 62 : 30)) { h = 37000 + esp_random() % 6000; s = 40 + esp_random() % 110; }   // blauwig wit
  else if (roll < (tint == 0 ? 85 : 80)) { h = 1500 + esp_random() % 4000; s = 80 + esp_random() % 90; }    // warm / huid
  else if (roll < 93) { h = esp_random(); s = 150 + esp_random() % 80; }                                    // gekleurd shot
  else { h = 0; s = 0; }                                                                                     // wit
  float r, g, b; hsvF(h, r, g, b, s);
  c[0] = r; c[1] = g; c[2] = b;
}

static void anim9Tv() {
  static float cur[3], tgt[3], br = 0.6f, brT = 0.6f, sceneT = 0, cutT = 0, flk = 1, flkT = 0, flash = 0;
  static bool busy = false;
  uint8_t tint = min<uint8_t>(P(2, 0), 2), from = min<uint8_t>(P(3, 0), 3);
  float flick = Ps(1, 50), maxBr = Pr(4, 80, 0.4f, 1.3f);
  if (animFresh) { a5Bounds(); a9TvPick(tint, tgt); memcpy(cur, tgt, sizeof(cur)); sceneT = 0; cutT = 0; flash = 0; }
  if ((sceneT -= animDt) <= 0) {                                    // nieuwe scène
    busy = (esp_random() % 100) < 35;
    sceneT = Pr(0, 50, 12, 1.2f) * frand(0.4f, 1.6f);
    cutT = 0;
  }
  if ((cutT -= animDt) <= 0) {                                      // nieuw shot binnen de scène
    a9TvPick(tint, tgt);
    brT = busy ? frand(0.4f, 1) : frand(0.65f, 1);
    bool hard = busy || (esp_random() % 100) < 60;
    if (hard) { memcpy(cur, tgt, sizeof(cur)); br = brT; }
    if (busy && (esp_random() % 100) < 15) flash = 1;               // felle explosie / flits
    cutT = busy ? frand(0.15f, 0.9f) : frand(1.5f, 6);
    if (cutT > sceneT) cutT = sceneT + 0.01f;
  }
  float a = 1 - powf(0.05f, animDt);                               // zachte overgang voor niet-harde wissels
  for (uint8_t j = 0; j < 3; j++) cur[j] += (tgt[j] - cur[j]) * a;
  br += (brT - br) * a;
  if ((flkT -= animDt) <= 0) {                                      // beeldflakkering
    flkT = frand(0.04f, 0.12f);
    float amt = flick * (busy ? 0.4f : 0.15f);
    flk = 1 - amt * frand(0, 1);
  }
  flash *= powf(0.002f, animDt);
  float L = (0.35f + 0.65f * br) * flk * maxBr;
  float r = cur[0] * L + 255 * flash * maxBr, g = cur[1] * L + 250 * flash * maxBr, b = cur[2] * L + 245 * flash * maxBr;
  float w = max(1, a5X1 - a5X0), h = max(1, a5Y1 - a5Y0);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float u;
    switch (from) {
      case 0: u = (posX(i) - a5X0) / w; break;
      case 1: u = (a5X1 - posX(i)) / w; break;
      case 2: u = (a5Y1 - posY(i)) / h; break;
      default: u = 0.15f; break;
    }
    float gk = 0.35f + 0.65f * (1 - u);               // licht neemt af met de afstand tot het scherm
    fbSet(i, r * gk, g * gk, b * gk);
  }
  fbPush();
}
