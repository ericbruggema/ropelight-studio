// Vierde reeks animaties (modus 52..68). Ingevoegd na animations3.h; gebruikt
// dezelfde beeldbuffer (fb), hulpjes en onderdelen. Werkt ook als laag in een scène
// (alleen fb + fbPush). Tijd via tsec()/animDt, dus de snelheidsinstelling werkt.
// Zware rekensommen per led worden vermeden: eerst een snelle voorselectie met hele
// getallen (vierkant om het object), pas daarna een wortel.
#pragma once

// ---------------------------------------------------------------- hulpjes voor deze reeks

static inline uint32_t a4Hash(uint32_t h) { h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU; return h ^ (h >> 16); }

// Middelpunt-keuze: 0 = middelpunt (rol "midden", anders midden van de leds), 1 = midden van de kaart, 2 = focus
static void a4Centre(uint8_t c, float &cx, float &cy) {
  if (c == 1) { cx = 128; cy = 128; }
  else if (c == 2) { cx = faceX; cy = faceY; }
  else { cx = bellyX; cy = bellyY; }
}

// Afstand van (cx, cy) tot de verste led (met hele getallen, één wortel)
static float a4Reach(float cx, float cy) {
  int icx = (int)cx, icy = (int)cy; int32_t best = 400;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int dx = (int)posX(i) - icx, dy = (int)posY(i) - icy; int32_t d2 = dx * dx + dy * dy;
    if (d2 > best) best = d2;
  }
  return sqrtf((float)best) + 4;
}

// Zacht rondje op (x, y) met straal R erbij optellen, sterkte k
static void a4Dot(float x, float y, float R, float r, float g, float b, float k = 1) {
  if (k <= 0.005f) return;
  int ix = (int)x, iy = (int)y, ir = (int)R + 1;
  if (ix < -ir || ix > 255 + ir || iy < -ir || iy > 255 + ir) return;
  float R2 = R * R;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int ddx = (int)posX(i) - ix, ddy = (int)posY(i) - iy;
    if (ddx > ir || ddx < -ir || ddy > ir || ddy < -ir) continue;
    float dx = posX(i) - x, dy = posY(i) - y, d2 = dx * dx + dy * dy;
    if (d2 >= R2) continue;
    float v = (1 - sqrtf(d2) / R) * k;
    fbAdd(i, r * v, g * v, b * v);
  }
}

// ---------------------------------------------------------------- 52 vuurvliegjes

struct Firefly { float x, y, vx, vy, ph, per; };
static Firefly flies[40];

static void newFly(Firefly &f) {
  f.x = frand(10, 245); f.y = frand(10, 245); f.vx = frand(-8, 8); f.vy = frand(-8, 8);
  f.ph = frand(0, 1); f.per = frand(2.5f, 6);
}

static void animFireflies() {
  uint8_t n = 4 + Ps(0, 50) * 36;
  float R = max(Pr(1, 40, 5, 18), ledStep * 1.4f), tempo = Pr(2, 50, 0.4f, 2.0f), bg = Ps(4, 5);
  float cr, cg, cb; hsvF(P(3, 62) * 256, cr, cg, cb);         // standaard geelgroen
  if (animFresh) for (auto &f : flies) newFly(f);
  fbBase(bg);
  for (uint8_t k = 0; k < n; k++) {
    Firefly &f = flies[k];
    f.vx = constrain(f.vx + frand(-1, 1) * 30 * animDt, -14.0f, 14.0f);   // langzaam zwerven
    f.vy = constrain(f.vy + frand(-1, 1) * 30 * animDt, -14.0f, 14.0f);
    f.x += f.vx * animDt; f.y += f.vy * animDt;
    if (f.x < 5 || f.x > 250) { f.vx = -f.vx; f.x = constrain(f.x, 5.0f, 250.0f); }
    if (f.y < 5 || f.y > 250) { f.vy = -f.vy; f.y = constrain(f.y, 5.0f, 250.0f); }
    f.ph += animDt * tempo / f.per;                         // elk zijn eigen ritme
    if (f.ph >= 1) { f.ph -= 1; f.per = frand(2.5f, 6); }
    if (f.ph >= 0.45f) continue;                             // bijna de helft van de tijd aan
    float v = sinf(f.ph / 0.45f * PI);
    a4Dot(f.x, f.y, R, cr, cg, cb, v * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 53 golven aan zee

static void animSeaWaves() {
  static float ph = 0, wet = 0;
  if (animFresh) { ph = 0; wet = 0; }
  float period = Pr(0, 50, 9, 3), foamW = Pr(3, 50, 4, 30);
  float reach = Pr(1, 100, 0.3f, 1.0f) * 270, low = Ps(5, 25) * 270;   // vullen tot / vullen van (270: golfrand tot over de rand)
  if (low > reach) low = reach;
  uint8_t dir = P(2, 0);
  float wr, wg, wb; hsvF(P(4, 165) * 256, wr, wg, wb);
  ph += animDt / period;
  if (ph >= 1) ph -= 1;
  const float IN = 0.55f;                                    // deel van de tijd dat de golf aanrolt
  float front, foamI;
  if (ph < IN) { float x = ph / IN; x = 1 - (1 - x) * (1 - x); front = low + (reach - low) * x; foamI = 1; }
  else { float x = (ph - IN) / (1 - IN); x = x * x * (3 - 2 * x); front = reach - (reach - low) * x; foamI = 1 - 0.85f * x; }
  wet = max(front, wet - animDt * reach * 0.12f);           // nat zand droogt langzaam op
  float t = tsec();
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float px = posX(i), py = posY(i);
    float u = dir == 0 ? px : dir == 1 ? 255 - px : dir == 2 ? 255 - py : py;   // 0 = kant van de zee
    float v = dir < 2 ? py : px;                                                  // langs de kustlijn
    float f = front + 6 * sinf(v * 0.04f + t * 0.8f);        // golfrand niet kaarsrecht
    float d = f - u;
    if (d < 0) {
      if (u < wet) { float s = 0.10f * (1 - (u - f) / (wet - f + 1)); fbSet(i, 200 * s, 150 * s, 80 * s); }
      else fbSet(i, 0, 0, 0);
      continue;
    }
    float ripple = 0.5f + 0.5f * sinf(u * 0.09f + v * 0.05f - t * 1.6f);
    float lvl = (0.55f - 0.3f * clamp01(d / 60)) * (0.6f + 0.4f * ripple);   // dieper = donkerder
    float r = wr * lvl, g = wg * lvl, b = wb * lvl;
    if (d < foamW) {                                         // witte schuimkop
      float fv = (1 - d / foamW) * foamI * (0.75f + 0.25f * sinf(v * 0.3f + t * 9));
      r += (255 - r) * fv; g += (255 - g) * fv; b += (255 - b) * fv;
    }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 54 zonsopkomst

// Kleurverloop: donkerblauw -> paars -> oranje -> geel (L 0..1)
static void a4SunGrad(float L, float &r, float &g, float &b) {
  static const float st[5][3] = {{0, 0, 28}, {40, 10, 70}, {220, 60, 10}, {255, 140, 0}, {255, 220, 60}};
  L = clamp01(L) * 4;
  int k = min(3, (int)L); float f = L - k;
  r = st[k][0] + (st[k + 1][0] - st[k][0]) * f;
  g = st[k][1] + (st[k + 1][1] - st[k][1]) * f;
  b = st[k][2] + (st[k + 1][2] - st[k][2]) * f;
}

static void animSunrise() {
  static float T = 0;
  if (animFresh) T = 0;
  float dur = Pr(0, 20, 10, 180), hold = Pr(1, 30, 0, 60), bright = Ps(4, 100);
  uint8_t after = P(2, 0);                                   // 0 opnieuw, 1 blijven staan, 2 zonsondergang
  bool sun = Pb(3, true);
  T += animDt;
  float s = 1, m = 1;                                        // s = zonnestand 0..1, m = uitdoven
  if (T < dur) s = T / dur;
  else if (after == 1 || T < dur + hold) s = 1;
  else if (after == 2) {
    float x = (T - dur - hold) / dur;
    if (x >= 1) { T = 0; x = 1; }
    s = 1 - x;
  } else {
    float x = (T - dur - hold) / 2.0f;                       // in 2 s naar donker, dan opnieuw
    if (x >= 1) { T = 0; x = 1; }
    m = 1 - x;
  }
  float k = bright * m;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float h = (255 - posY(i)) / 255.0f;                      // 0 = onder, 1 = boven
    float r, g, b; a4SunGrad(s * 1.5f - h * 0.5f, r, g, b);  // onderkant licht eerst op
    fbSet(i, r * k, g * k, b * k);
  }
  if (sun) {
    float sy = 280 - s * 190;
    a4Dot(128, sy, 60, 255, 150, 40, 0.35f * k * s);         // gloed
    a4Dot(128, sy, 28, 255, 235, 160, k);                    // zon
  }
  fbPush();
}

// ---------------------------------------------------------------- 55 herfstbladeren

struct Leaf { float x, y, v, amp, w, ph; uint8_t c; };
static Leaf leaves[30];

static void newLeaf(Leaf &l, bool top) {
  l.x = frand(-20, 275); l.y = top ? frand(-40, -8) : frand(0, 255);
  l.v = frand(18, 35); l.amp = frand(8, 22); l.w = frand(1.2f, 2.5f); l.ph = frand(0, TWO_PI);
  l.c = esp_random() % 5;
}

static void animLeaves() {
  static const uint8_t pal[5][3] = {{255, 90, 0}, {200, 20, 0}, {120, 50, 10}, {255, 170, 0}, {160, 30, 0}};
  uint8_t n = 4 + Ps(0, 50) * 26;
  float R = Pr(1, 40, 4, 12), sp = Pr(2, 50, 0.4f, 1.8f), wind = Pr(3, 50, -40, 40);
  if (animFresh) for (auto &l : leaves) newLeaf(l, false);
  fbBase(Ps(4, 10));
  for (uint8_t k = 0; k < n; k++) {
    Leaf &l = leaves[k];
    l.ph += animDt * l.w;
    float c = cosf(l.ph);
    l.y += l.v * sp * animDt * (0.35f + 0.65f * fabsf(c));   // zigzag: trager op de keerpunten
    l.x += wind * animDt;
    if (l.y > 255 + R + 2 || l.x < -60 || l.x > 315) newLeaf(l, true);
    float x = l.x + l.amp * sinf(l.ph);
    a4Dot(x, l.y, R, pal[l.c][0], pal[l.c][1], pal[l.c][2], 0.6f + 0.4f * fabsf(c));   // blad draait om
  }
  fbPush();
}

// ---------------------------------------------------------------- 56 onweer op afstand

struct StormFlash { bool on; float x, y, R, age, amp, t1, t2; uint8_t n; };
static StormFlash sflash[3];

static inline float a4Pulse(float a) { return a < 0 ? 0 : (a < 0.05f ? a / 0.05f : expf(-(a - 0.05f) * 7)); }

static void animDistantStorm() {
  static float next = 0;
  if (animFresh) { for (auto &f : sflash) f.on = false; next = 1; }
  float every = Pr(0, 40, 6, 0.8f), Rb = Pr(1, 50, 40, 120), bright = Ps(3, 70), bgc = Ps(4, 35);
  static const uint8_t fc[4][3] = {{255, 255, 255}, {170, 200, 255}, {200, 150, 255}, {255, 180, 110}};
  const uint8_t *col = fc[min<uint8_t>(P(2, 0), 3)];
  if ((next -= animDt) <= 0) {                               // willekeurige tijden, soms vlak na elkaar
    next = every * frand(0.2f, 1.8f);
    if (esp_random() % 4 == 0) next *= 0.25f;
    for (auto &f : sflash)
      if (!f.on) {
        f.on = true; f.x = frand(20, 236); f.y = frand(15, 170); f.R = Rb * frand(0.7f, 1.3f);
        f.age = 0; f.amp = frand(0.5f, 1); f.n = 1 + esp_random() % 3;
        f.t1 = frand(0.08f, 0.25f); f.t2 = f.t1 + frand(0.08f, 0.3f);
        break;
      }
  }
  float I[3];
  for (uint8_t k = 0; k < 3; k++) {
    StormFlash &f = sflash[k];
    I[k] = 0;
    if (!f.on) continue;
    f.age += animDt;
    if (f.age > f.t2 + 1.0f) { f.on = false; continue; }
    I[k] = (a4Pulse(f.age) + (f.n > 1 ? 0.8f * a4Pulse(f.age - f.t1) : 0) + (f.n > 2 ? 0.6f * a4Pulse(f.age - f.t2) : 0)) * f.amp * bright;
  }
  float t = tsec();
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float px = posX(i), py = posY(i);
    float cloud = 0.5f + 0.5f * sinf(px * 0.03f + t * 0.15f) * sinf(py * 0.045f - t * 0.1f);   // langzame wolken
    float r = 110 * bgc * cloud, g = 120 * bgc * cloud, b = 200 * bgc * cloud;   // na gamma nog net zichtbaar
    for (uint8_t k = 0; k < 3; k++) {
      if (I[k] < 0.01f) continue;
      StormFlash &f = sflash[k];
      int ir = (int)f.R + 1, ddx = (int)px - (int)f.x, ddy = (int)py - (int)f.y;
      if (ddx > ir || ddx < -ir || ddy > ir || ddy < -ir) continue;
      float dx = px - f.x, dy = py - f.y, d2 = dx * dx + dy * dy;
      if (d2 >= f.R * f.R) continue;
      float s = 1 - sqrtf(d2) / f.R, v = s * s * I[k] * (0.55f + 0.45f * cloud);   // zacht, van binnenuit
      r += col[0] * v; g += col[1] * v; b += col[2] * v;
    }
    fbSet(i, r, g, b);
  }
  fbPush();
}

// ---------------------------------------------------------------- 57 warp-snelheid

struct WarpStar { float r, v, ux, uy; uint16_t hue; };
static WarpStar wstars[48];

static void newWarp(WarpStar &s, bool anywhere, float reach) {
  float a = frand(0, TWO_PI);
  s.ux = cosf(a); s.uy = sinf(a);
  s.r = anywhere ? frand(0, reach) : frand(0, 10);
  s.v = frand(0.6f, 1.4f); s.hue = esp_random();
}

static void animWarp() {
  uint8_t n = 8 + Ps(0, 50) * 40, colK = P(3, 0);
  float sp = Pr(1, 50, 0.4f, 2.0f), streak = Pr(2, 50, 0.05f, 0.6f);
  float cx, cy; a4Centre(P(4, 0), cx, cy);
  float reach = a4Reach(cx, cy);
  if (animFresh) for (auto &s : wstars) newWarp(s, true, reach);
  float ar, ag, ab; hsvF(accentHue, ar, ag, ab);
  fbClear();
  for (uint8_t k = 0; k < n; k++) {
    WarpStar &s = wstars[k];
    s.r += animDt * sp * s.v * (15 + s.r * 1.6f);             // versnelt naar buiten
    float len = 2 + s.r * streak, tail = max(0.0f, s.r - len), head = s.r;
    if (tail > reach) { newWarp(s, false, reach); continue; }
    float W = 3 + s.r * 0.02f, bI = clamp01(s.r / 40);       // vlak bij het midden nog zwak
    float cr = 255, cg = 255, cb = 255;
    if (colK == 1) { cr = 170; cg = 200; cb = 255; } else if (colK == 2) hsvF(s.hue, cr, cg, cb);
    else if (colK == 3) { cr = ar; cg = ag; cb = ab; }
    float x0 = cx + s.ux * tail, y0 = cy + s.uy * tail, x1 = cx + s.ux * head, y1 = cy + s.uy * head;
    int minx = (int)(min(x0, x1) - W) - 1, maxx = (int)(max(x0, x1) + W) + 1;
    int miny = (int)(min(y0, y1) - W) - 1, maxy = (int)(max(y0, y1) + W) + 1;
    if (maxx < 0 || minx > 255 || maxy < 0 || miny > 255) continue;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int px = posX(i), py = posY(i);
      if (px < minx || px > maxx || py < miny || py > maxy) continue;
      float dx = px - cx, dy = py - cy;
      float along = dx * s.ux + dy * s.uy;
      if (along < tail - W || along > head + W) continue;
      float side = fabsf(dx * s.uy - dy * s.ux);
      if (side >= W) continue;
      float f = clamp01((along - tail) / len);
      float v = (0.15f + 0.85f * f) * (1 - side / W) * bI; // kop het felst
      fbAdd(i, cr * v, cg * v, cb * v);
    }
  }
  fbPush();
}

// ---------------------------------------------------------------- 58 zwart gat

struct HoleDust { float r, a; };
static HoleDust hdust[24];

static void animBlackHole() {
  static float rot = 0;
  float spin = Pr(0, 50, 0.1f, 1.2f), Rh = Pr(2, 40, 4, 40);
  uint8_t arms = constrain(P(1, 2), 1, 5), pal = P(3, 0);
  float cx, cy; a4Centre(P(4, 0), cx, cy);
  float reach = a4Reach(cx, cy);
  if (animFresh) { rot = 0; for (auto &d : hdust) { d.r = frand(Rh, reach); d.a = frand(0, TWO_PI); } }
  rot = fmodf(rot + animDt * TWO_PI * spin, TWO_PI);
  float ar, ag, ab; hsvF(accentHue, ar, ag, ab);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float dx = posX(i) - cx, dy = posY(i) - cy, d = sqrtf(dx * dx + dy * dy);
    if (d < Rh) { fbSet(i, 0, 0, 0); continue; }             // waarnemingshorizon: zwart
    float a = atan2f(dy, dx);
    float armV = 0.5f + 0.5f * cosf(arms * a + d * 0.07f + rot);   // spiraalarmen die naar binnen draaien
    armV *= armV;
    float env = clamp01(1 - (d - Rh) / (reach - Rh + 1));
    float v = armV * (0.15f + 0.85f * env * env);
    float r, g, b;
    if (pal == 1) hsvF((uint16_t)(env * 8000), r, g, b);
    else if (pal == 2) hsvF(hueOf((a + PI) / TWO_PI * 65535 + d * 200), r, g, b);
    else if (pal == 3) { r = ar; g = ag; b = ab; }
    else hsvF((uint16_t)(43690 + env * 8000), r, g, b);    // paars-blauw
    float ring = clamp01(1 - fabsf(d - Rh * 1.25f - 3) / 5); // gloeiende rand om het gat
    fbSet(i, r * v + 255 * ring, g * v + 170 * ring, b * v + 80 * ring);
  }
  for (auto &p : hdust) {                                    // stofjes die naar binnen spiraliseren
    p.r -= animDt * spin * (20 + 900 / (p.r + 10));
    p.a += animDt * spin * TWO_PI * (0.3f + 30 / (p.r + 10));
    if (p.r < Rh * 0.8f) { p.r = reach * frand(0.8f, 1.0f); p.a = frand(0, TWO_PI); }
    a4Dot(cx + p.r * cosf(p.a), cy + p.r * sinf(p.a), 5, 255, 220, 180, clamp01((p.r - Rh) / 30));
  }
  fbPush();
}

// ---------------------------------------------------------------- 59 pulsar

static void animPulsar() {
  static float rot = 0;
  static uint16_t passHue = 0;
  if (animFresh) { rot = 0; passHue = esp_random(); fbClear(); }
  float rps = Pr(0, 50, 0.3f, 3), width = Pr(1, 30, 0.06f, 0.5f), keep = powf(10, -4 + 3.5f * Ps(2, 40));
  uint8_t colK = P(3, 0);
  float cx, cy; a4Centre(P(4, 0), cx, cy);
  float swept = animDt * TWO_PI * rps;                       // zo ver draaide de bundel sinds het vorige beeld
  rot += swept;
  if (rot >= TWO_PI) { rot -= TWO_PI; passHue = esp_random(); }   // nieuwe ronde: nieuwe kleur
  fbFade(keep);
  float cr = 255, cg = 255, cb = 255;
  if (colK == 1) hsvF(accentHue, cr, cg, cb); else if (colK == 2) hsvF(passHue, cr, cg, cb);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float a = atan2f(posY(i) - cy, posX(i) - cx), best = 0;
    for (uint8_t k = 0; k < 2; k++) {                        // twee bundels, tegenover elkaar
      float behind = fmodf(rot + k * PI - a + 4 * TWO_PI, TWO_PI);   // hoe ver de bundel voorbij is
      float v = 0;
      if (behind <= swept) v = 1;                            // dit beeld gepasseerd: flits
      else if (behind < swept + width) v = 1 - (behind - swept) / width;
      else if (behind > TWO_PI - width) v = 1 - (TWO_PI - behind) / width;
      best = max(best, v);
    }
    if (best <= 0) continue;
    if (colK == 3) hsvF((uint16_t)((a + PI) / TWO_PI * 65535), cr, cg, cb);
    fb[i][0] = max<uint8_t>(fb[i][0], cr * best); fb[i][1] = max<uint8_t>(fb[i][1], cg * best);
    fb[i][2] = max<uint8_t>(fb[i][2], cb * best);
  }
  a4Dot(cx, cy, 10, cr, cg, cb, 0.5f);                       // de ster zelf
  fbPush();
}

// ---------------------------------------------------------------- 60 caleidoscoop

static void animKaleido() {
  float t = tsec() * Pr(0, 50, 0.3f, 2.0f), sc = Pr(1, 50, 2.0f, 0.5f);
  bool eight = P(2, 0) == 1;
  uint8_t pal = P(3, 0);
  float cx, cy; a4Centre(P(4, 0), cx, cy);
  float bx[3], by[3], r2 = 22 * 22;
  for (uint8_t k = 0; k < 3; k++) {                          // klodders die in één kwadrant bewegen
    bx[k] = 64 + 50 * sinf(t * 0.71f + k * 2.1f);
    by[k] = 64 + 50 * sinf(t * 0.53f + k * 1.7f + 1);
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float qx = fabsf(posX(i) - cx) * sc, qy = fabsf(posY(i) - cy) * sc;   // spiegelen naar één kwadrant
    if (eight && qy > qx) { float s = qx; qx = qy; qy = s; }             // en nog eens langs de schuine lijn
    float u = (sinf(qx / 15 + t) + sinf(qy / 11 - t * 1.3f) + sinf((qx + qy) / 19 + t * 0.6f)) / 6 + 0.5f;
    float bf = 0;
    for (uint8_t k = 0; k < 3; k++) { float dx = qx - bx[k], dy = qy - by[k]; bf += r2 / (dx * dx + dy * dy + r2); }
    bf = clamp01(bf);
    float hv = u + bf * 0.35f, v = 0.3f + 0.7f * bf, r, g, b;
    switch (pal) {
      case 1: hsvF((uint16_t)(fmodf(hv, 1.0f) * 9000), r, g, b); break;                       // vuur
      case 2: hsvF((uint16_t)(30000 + fmodf(hv, 1.0f) * 14000), r, g, b, 140 + bf * 115); break;   // ijs
      case 3: hsvF(fmodf(hv, 1.0f) < 0.5f ? 0 : 21845, r, g, b); break;                         // kerst
      default: hsvF(hueOf(hv * 65535 + t * 2500), r, g, b);
    }
    fbSet(i, r * v, g * v, b * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 61 mieren

static uint16_t (*antTrailP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h); animAnts vraagt hem op   // hoe vaak er (kort geleden) gelopen is
#define antTrail (*antTrailP)

// Zoals walkStep, maar op een kruispunt vaker de weg met het sterkste spoor
static void antStep(Walker &w, uint8_t follow) {
  uint8_t n = nbCount[w.cur];
  if (!n) { w.prev = w.cur; w.cur = esp_random() % NUM_LEDS; return; }
  float hx = GX(w.cur) - GX(w.prev), hy = GY(w.cur) - GY(w.prev);
  float hl = sqrtf(hx * hx + hy * hy) + 0.01f; hx /= hl; hy /= hl;
  uint16_t best = 0xFFFF, other = 0xFFFF; float bestDot = -2, bestAng = 0;
  for (uint8_t k = 0; k < n; k++) {
    uint16_t c = nb[w.cur][k];
    if (c == w.prev) continue;
    float dx = GX(c) - GX(w.cur), dy = GY(c) - GY(w.cur), l = sqrtf(dx * dx + dy * dy) + 0.01f;
    float dot = (dx * hx + dy * hy) / l;
    if (dot > bestDot) { bestDot = dot; best = c; bestAng = atan2f(dy, dx); }
  }
  for (uint8_t k = 0; k < n; k++) {
    uint16_t c = nb[w.cur][k];
    if (c == w.prev || c == best) continue;
    float dx = GX(c) - GX(w.cur), dy = GY(c) - GY(w.cur), l = sqrtf(dx * dx + dy * dy) + 0.01f;
    if ((dx * hx + dy * hy) / l > -0.2f && fabsf(wrapPi(atan2f(dy, dx) - bestAng)) > 0.7f) { other = c; break; }
  }
  uint16_t next = best;
  if (next == 0xFFFF || bestDot < -0.5f) next = w.prev;      // doodlopend: omkeren
  else if (other != 0xFFFF) {
    uint8_t pOther = 25;                                     // zonder spoor: 1 op 4 afslaan
    if (antTrail[other] > antTrail[best] + 1500) pOther = 25 + 75 * follow / 100;
    else if (antTrail[best] > antTrail[other] + 1500) pOther = 25 * (100 - follow) / 100;
    if (esp_random() % 100 < pOther) next = other;
  }
  w.prev = w.cur; w.cur = next;
}

static void animAnts() {
  if (!scratch(antTrailP)) return;
  const uint8_t MAXA = 24;
  static Walker ants[MAXA];
  uint8_t n = constrain(P(0, 8), 1, MAXA), follow = Ps(3, 60) * 100;
  float rate = Pr(1, 40, 3, 25), keep = Pr(2, 50, 0.6f, 0.995f);
  float tr, tg, tb; hsvF(P(4, 28) * 256, tr, tg, tb);
  if (animFresh) {
    memset(antTrail, 0, sizeof(antTrail));
    for (auto &a : ants) walkerStart(a, esp_random() % NUM_LEDS);
  }
  uint32_t k = (uint32_t)(65536.0f * powf(keep, animDt));   // spoor dooft langzaam
  for (uint16_t i = 0; i < NUM_LEDS; i++) antTrail[i] = (antTrail[i] * k) >> 16;
  for (uint8_t m = 0; m < n; m++) {
    Walker &a = ants[m];
    a.acc += animDt * rate * (0.85f + 0.06f * (m % 5));
    while (a.acc >= 1) {
      a.acc -= 1;
      antStep(a, follow);
      antTrail[a.cur] = min<uint32_t>(65535, antTrail[a.cur] + 5000);
    }
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float v = clamp01(antTrail[i] / 30000.0f) * 0.7f;       // vaak belopen = fel
    fbSet(i, tr * v, tg * v, tb * v);
  }
  for (uint8_t m = 0; m < n; m++) { fbSet(ants[m].prev, 120, 120, 100); fbSet(ants[m].cur, 255, 255, 230); }
  fbPush(0.03f);
}

// ---------------------------------------------------------------- 62 botsautootjes

struct BumpCar { float pos, vel; Walker w; uint16_t hist[12]; uint8_t h; float cool; };
static BumpCar bcars[8];

static void animBumperCars() {
  static uint8_t lastTrack = 255;
  static float flashT[4]; static uint16_t flashAt[4];
  uint8_t n = constrain(P(0, 4), 2, 8), L = constrain(P(2, 4), 1, 12), track = P(3, 0);
  float sp = Pr(1, 50, 8, 60), bg = Ps(4, 5);
  if (animFresh || track != lastTrack) {
    lastTrack = track;
    for (uint8_t k = 0; k < 8; k++) {
      BumpCar &c = bcars[k];
      c.pos = (k + 0.5f) * NUM_LEDS / n; c.vel = frand(0.6f, 1.4f) * (esp_random() % 2 ? 1 : -1);
      walkerStart(c.w, esp_random() % NUM_LEDS);
      for (auto &x : c.hist) x = c.w.cur;
      c.h = 0; c.cool = 0;
    }
    for (auto &f : flashT) f = 0;
  }
  auto flash = [&](uint16_t at) {
    for (uint8_t f = 0; f < 4; f++) if (flashT[f] <= 0) { flashT[f] = 0.25f; flashAt[f] = at; return; }
  };
  if (track == 0) {                                          // langs de strip
    float hiPos = (float)(NUM_LEDS - L);
    for (uint8_t k = 0; k < n; k++) {
      BumpCar &c = bcars[k];
      c.pos += c.vel * sp * animDt;
      if (c.pos < 0) { c.pos = 0; c.vel = fabsf(c.vel); }
      if (c.pos > hiPos) { c.pos = hiPos; c.vel = -fabsf(c.vel); }
    }
    for (uint8_t a = 0; a < n; a++)
      for (uint8_t b = a + 1; b < n; b++) {
        BumpCar &A = bcars[a], &B = bcars[b];
        float gap = B.pos - A.pos;
        if (fabsf(gap) >= L) continue;
        if (gap * (B.vel - A.vel) < 0) {                     // naar elkaar toe: botsen
          float t = A.vel; A.vel = B.vel; B.vel = t;
          flash((uint16_t)constrain((A.pos + B.pos) / 2 + L / 2.0f, 0.0f, (float)(NUM_LEDS - 1)));
        }
        float mid = (A.pos + B.pos) / 2, s = gap >= 0 ? 1 : -1;   // uit elkaar duwen
        A.pos = constrain(mid - s * L / 2.0f, 0.0f, hiPos); B.pos = constrain(mid + s * L / 2.0f, 0.0f, hiPos);
      }
  } else {                                                   // over het buren-netwerk
    for (uint8_t k = 0; k < n; k++) {
      BumpCar &c = bcars[k];
      c.cool -= animDt;
      c.w.acc += animDt * sp * fabsf(c.vel);
      while (c.w.acc >= 1) { c.w.acc -= 1; walkStep(c.w, 30); c.h = (c.h + 1) % 12; c.hist[c.h] = c.w.cur; }
    }
    auto reverse = [&](BumpCar &c) {                         // auto keert om: staart wordt kop
      if (L < 2) { uint16_t t = c.w.cur; c.w.cur = c.w.prev; c.w.prev = t; return; }
      uint16_t p[12];
      for (uint8_t j = 0; j < L; j++) p[j] = c.hist[(c.h + 12 - j) % 12];   // p[0] = kop
      for (uint8_t j = 0; j < L; j++) c.hist[(c.h + 12 - j) % 12] = p[L - 1 - j];
      c.w.cur = p[L - 1]; c.w.prev = p[L - 2]; c.cool = 0.4f;
    };
    for (uint8_t a = 0; a < n; a++)
      for (uint8_t b = a + 1; b < n; b++) {
        BumpCar &A = bcars[a], &B = bcars[b];
        if (A.cool > 0 || B.cool > 0) continue;
        int dx = (int)posX(A.w.cur) - posX(B.w.cur), dy = (int)posY(A.w.cur) - posY(B.w.cur);
        int px = (int)posX(A.w.prev) - posX(B.w.prev), py = (int)posY(A.w.prev) - posY(B.w.prev);
        int d2 = dx * dx + dy * dy;
        if (d2 < 196 && d2 < px * px + py * py) { reverse(A); reverse(B); A.cool = B.cool = 0.4f; flash(A.w.cur); }
      }
  }
  fbBase(bg);
  for (uint8_t k = 0; k < n; k++) {
    BumpCar &c = bcars[k];
    float cr, cg, cb; hsvF(k * 65536UL / n, cr, cg, cb);
    for (uint8_t j = 0; j < L; j++) {
      float f = L > 1 ? (float)j / (L - 1) : 1;              // kop (rijrichting) het felst
      uint16_t i;
      float v;
      if (track == 0) { i = min<uint16_t>(NUM_LEDS - 1, (uint16_t)c.pos + j); v = 0.4f + 0.6f * (c.vel > 0 ? f : 1 - f); }
      else { i = c.hist[(c.h + 12 - j) % 12]; v = 1 - 0.6f * f; }
      fbSet(i, cr * v, cg * v, cb * v);
    }
  }
  for (uint8_t f = 0; f < 4; f++) {                          // vonk bij een botsing
    if (flashT[f] <= 0) continue;
    flashT[f] -= animDt;
    float v = clamp01(flashT[f] / 0.25f) * 255;
    uint16_t i = flashAt[f];
    fbAdd(i, v, v, v);
    for (uint8_t m = 0; m < nbCount[i]; m++) fbAdd(nb[i][m], v * 0.6f, v * 0.6f, v * 0.6f);
  }
  fbPush();
}

// ---------------------------------------------------------------- 63 vuurtoren

static void animLighthouse() {
  static float rot = 0;
  if (animFresh) rot = 0;
  float rps = Pr(0, 30, 0.05f, 0.8f), width = Pr(1, 50, 0.25f, 1.4f), glow = Ps(2, 15);
  uint8_t pivot = P(3, 0), colK = P(4, 0);
  float cx = pivot == 1 ? hatTopX : (pivot == 2 ? 128 : bellyX), cy = pivot == 1 ? hatTopY : (pivot == 2 ? 128 : bellyY);
  rot = fmodf(rot + animDt * TWO_PI * rps, TWO_PI);
  float lr = 255, lg = 200, lb = 120;                        // warm wit
  if (colK == 1) { lr = lg = lb = 255; } else if (colK == 2) hsvF(accentHue, lr, lg, lb);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float dx = posX(i) - cx, dy = posY(i) - cy;
    float diff = fabsf(wrapPi(atan2f(dy, dx) - rot));
    float v = diff < width ? 0.5f + 0.5f * cosf(diff / width * PI) : 0;
    float tot = glow + (1 - glow) * v;
    float lamp = 0;                                          // de lamp zelf
    if (fabsf(dx) < 18 && fabsf(dy) < 18) lamp = clamp01(1 - sqrtf(dx * dx + dy * dy) / 18) * 0.8f;
    float r = lr, g = lg, b = lb;
    if (colK == 3) { r = baseCol[i][0]; g = baseCol[i][1]; b = baseCol[i][2]; }
    fbSet(i, r * tot + 255 * lamp, g * tot + 240 * lamp, b * tot + 200 * lamp);
  }
  fbPush();
}

// ---------------------------------------------------------------- 64 stadionwave

static void animStadiumWave() {
  static float T = 0;
  if (animFresh) T = 0;
  float speed = Pr(0, 50, 40, 250), W = Pr(1, 40, 15, 90);
  uint8_t dir = P(2, 0), colK = P(3, 0);
  bool height = Pb(4, true);
  T += animDt;
  float travel = (255 + 2 * W + 20) / speed, cycle = travel + 0.8f;   // 0,8 s pauze tussen twee golven
  if (T >= 2 * cycle) T -= 2 * cycle;
  bool second = T >= cycle;
  float c = second ? T - cycle : T;
  float front = c < travel ? -W - 10 + c * speed : -9999;
  bool rev = dir == 1 || (dir == 2 && second);
  int minY = 255, maxY = 0;
  if (height) for (uint16_t i = 0; i < NUM_LEDS; i++) { minY = min<int>(minY, posY(i)); maxY = max<int>(maxY, posY(i)); }
  float spanY = max(1, maxY - minY);
  float ar, ag, ab; hsvF(accentHue, ar, ag, ab);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float x = rev ? 255 - posX(i) : posX(i);
    float delay = (a4Hash(i * 7919u + 1) >> 24) / 255.0f * 10;   // iedereen reageert net iets anders
    float s = clamp01(1 - fabsf(front - delay - x) / W);
    s = s * s * (3 - 2 * s);
    float v;
    if (height) {                                            // opstaan: het licht komt omhoog
      float hf = (maxY - posY(i)) / spanY;                   // 0 = onder, 1 = boven
      float level = 0.12f + 0.88f * s;
      v = 0.08f + 0.92f * clamp01((level - hf) * 6 + 0.5f) * (0.3f + 0.7f * s);
    } else v = 0.1f + 0.9f * s;
    float r = 255, g = 255, b = 255;
    if (colK == 0) { r = baseCol[i][0]; g = baseCol[i][1]; b = baseCol[i][2]; }
    else if (colK == 1) hsvF(hueOf(x * 256 + tsec() * 3000), r, g, b);
    else if (colK == 2) { r = ar; g = ag; b = ab; }
    fbSet(i, r * v, g * v, b * v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 65 domino

static float (*domTP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)   // wanneer de led viel of werd opgezet
static uint8_t domDown[MAX_LEDS];

static void animDomino() {
  if (!scratch(domTP)) return;
  float (&domT)[MAX_LEDS] = *domTP;
  static uint8_t phase = 0;
  static float T = 0, pt = 0, f = 0, rate = 0;
  float baseRate = Pr(0, 50, 10, 150), lying = Ps(3, 8);
  uint8_t setup = P(1, 0), colK = P(2, 0);
  bool accel = Pb(4, true);
  if (animFresh) {
    phase = 0; T = 0; pt = 0; f = 0; rate = baseRate * (accel ? 0.4f : 1);
    for (uint16_t i = 0; i < NUM_LEDS; i++) { domT[i] = -10; domDown[i] = 0; }
  }
  T += animDt; pt += animDt;
  auto mark = [&](int from, int to, uint8_t down) {          // leds from..to (in volgorde) omzetten
    int step = from <= to ? 1 : -1;
    for (int i = from; ; i += step) {
      if (i >= 0 && i < NUM_LEDS && domDown[i] != down) { domDown[i] = down; domT[i] = T; }
      if (i == to) break;
    }
  };
  if (phase == 0) {                                          // vallen
    rate = accel ? min(baseRate * 2.5f, rate + baseRate * 0.6f * animDt) : baseRate;
    float pf = f; f += rate * animDt;
    mark((int)pf, min((int)f, NUM_LEDS - 1), 1);
    if (f >= NUM_LEDS + 5) { phase = 1; pt = 0; }
  } else if (phase == 1) {                                   // even blijven liggen
    if (pt > 1.0f) { phase = 2; pt = 0; f = setup == 0 ? NUM_LEDS - 1 : 0; if (setup == 2) mark(0, NUM_LEDS - 1, 0); }
  } else if (phase == 2) {                                   // weer opzetten
    if (setup == 2) { if (pt > 0.8f) { phase = 3; pt = 0; } }
    else {
      float pf = f; f += (setup == 0 ? -1 : 1) * baseRate * 1.5f * animDt;
      mark(constrain((int)pf, 0, NUM_LEDS - 1), constrain((int)f, 0, NUM_LEDS - 1), 0);
      if (f < -2 || f > NUM_LEDS + 2) { phase = 3; pt = 0; }
    }
  } else if (pt > 1.2f) { phase = 0; pt = 0; f = 0; rate = baseRate * (accel ? 0.4f : 1); }
  float ar, ag, ab; hsvF(accentHue, ar, ag, ab);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float age = T - domT[i], v, w = 0;
    if (domDown[i]) {
      if (age < 0.08f) { v = 1; w = 1 - age / 0.08f; }       // klap: even wit
      else v = lying + (1 - lying) * max(0.0f, 1 - (age - 0.08f) / 0.25f);
    } else v = age < 0.3f ? lying + (1 - lying) * age / 0.3f : 1;
    float r = 255, g = 255, b = 255;
    if (colK == 0) { r = baseCol[i][0]; g = baseCol[i][1]; b = baseCol[i][2]; }
    else if (colK == 1) { r = ar; g = ag; b = ab; }
    else if (colK == 2) hsvF((uint16_t)(i * 131072UL / max(1, (int)NUM_LEDS)), r, g, b);
    fbSet(i, r * v + 180 * w, g * v + 180 * w, b * v + 180 * w);
  }
  fbPush();
}

// ---------------------------------------------------------------- 66 confetti-kanon

struct Confetti { bool on; float x, y, vx, vy, ph; uint16_t hue; bool white; };
static Confetti (*confP)[60] = nullptr;   // op aanvraag (animscratch.h)

static void animConfettiCannon() {
  if (!scratch(confP)) return;
  Confetti (&conf)[60] = *confP;
  static float wait = 0, burstAge = 9, ox = 128, oy = 250;
  uint8_t n = 15 + Ps(0, 50) * 45, src = P(3, 0);
  float power = Pr(1, 50, 0.6f, 1.5f), spread = Pr(2, 50, 0.25f, 1.3f), pause = Pr(4, 30, 0.3f, 5);
  float lo = Ps(5, 60), hi = Ps(6, 100);                       // vullen van/tot: hoe hoog de papiertjes komen
  if (lo > hi) { float t = lo; lo = hi; hi = t; }
  if (animFresh) { for (auto &c : conf) c.on = false; wait = pause; burstAge = 9; fbClear(); }
  bool any = false;
  for (auto &c : conf) any |= c.on;
  if (!any && (wait += animDt) > pause) {                    // knal!
    wait = 0; burstAge = 0;
    float aim = -HALF_PI, k = 1;
    if (src == 1) { ox = bellyX; oy = bellyY; k = 0.7f; }
    else if (src == 3) { ox = frand(30, 226); oy = 250; aim += frand(-0.4f, 0.4f); }
    else { ox = 128; oy = 250; }
    for (uint8_t m = 0; m < n && m < 60; m++) {
      Confetti &c = conf[m];
      float x = ox, y = oy, a = aim;
      if (src == 2) { bool left = m % 2; x = left ? 10 : 245; y = 250; a = -HALF_PI + (left ? 0.6f : -0.6f); }
      a += frand(-spread, spread);
      // opwaartse snelheid zo dat de top op de gekozen hoogte ligt (zwaartekracht 260); kracht duwt zijwaarts
      float top = (1 - frand(lo, hi)) * 250 - 5, rise = max(10.0f, y - top);
      float up = sqrtf(2 * 260 * rise), sn = max(0.35f, -sinf(a));
      c = {true, x, y, cosf(a) / sn * up * power * 0.8f, -up, frand(0, TWO_PI), (uint16_t)esp_random(), esp_random() % 6 == 0};
    }
  }
  burstAge += animDt;
  fbFade(0.03f);
  float kx = powf(0.3f, animDt), kf = powf(0.02f, animDt);
  for (auto &c : conf) {
    if (!c.on) continue;
    c.vy += 260 * animDt;                                    // zwaartekracht
    if (c.vy > 45) c.vy = 45 + (c.vy - 45) * kf;             // papiertjes vallen langzaam
    c.vx *= kx;
    c.ph += animDt * 5;
    c.x += (c.vx + (c.vy > 0 ? sinf(c.ph) * 15 : 0)) * animDt; c.y += c.vy * animDt;
    if (c.y > 270 || c.x < -30 || c.x > 285) { c.on = false; continue; }
    float r = 255, g = 255, b = 255;
    if (!c.white) hsvF(c.hue, r, g, b);
    a4Dot(c.x, c.y, 5, r, g, b, 0.6f + 0.4f * fabsf(sinf(c.ph)));   // draaiend papiertje
  }
  if (burstAge < 0.15f) {                                    // flits bij de loop
    float v = 1 - burstAge / 0.15f;
    if (src == 2) { a4Dot(10, 250, 25, 255, 240, 200, v); a4Dot(245, 250, 25, 255, 240, 200, v); }
    else a4Dot(ox, oy, 25, 255, 240, 200, v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 67 glitterbal

static void animGlitterBall() {
  static uint8_t (*glP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(glP)) return;
  uint8_t (&gl)[MAX_LEDS] = *glP;
  if (animFresh) memset(gl, 0, sizeof(gl));
  float rate = Pr(0, 50, 10, 400), baseV = Ps(3, 35), dur = Pr(4, 30, 0.05f, 0.6f);
  uint8_t baseK = P(1, 0);
  float cr, cg, cb; hsvF(baseK == 2 ? accentHue : P(2, 213) * 256, cr, cg, cb);
  uint16_t k = (uint16_t)(256.0f * powf(0.05f, animDt / dur));   // na `dur` seconden nog 5%
  for (uint16_t i = 0; i < NUM_LEDS; i++) gl[i] = (gl[i] * k) >> 8;
  int spawn = (int)(animDt * rate + frand(0, 1));
  while (spawn-- > 0) gl[esp_random() % NUM_LEDS] = 255;
  float t = tsec();
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float r = cr, g = cg, b = cb;
    if (baseK == 0) { r = baseCol[i][0]; g = baseCol[i][1]; b = baseCol[i][2]; }
    float m = baseV * (0.85f + 0.15f * sinf(t * 0.8f + i * 0.37f));   // rustig glooien
    float v = gl[i] / 255.0f; v *= v * 255;                  // scherp: snel weer weg
    fbSet(i, r * m + v, g * m + v, b * m + v);
  }
  fbPush();
}

// ---------------------------------------------------------------- 68 neonbord

// Haperen: af en toe (met lange rustige stukken ertussen) doet één deel iets kapots:
// 1x knipperen, een paar keer snel, even lang uit, of onrustig flakkeren.
static float neonGlitch(float t, uint8_t kind, float len, uint8_t blinks, uint32_t seed) {
  if (t < 0 || t >= len) return 1;
  switch (kind) {
    case 0: return 0.03f;                                    // één keer kort uit
    case 1: { float per = len / blinks; return fmodf(t, per) < per * 0.5f ? 0.03f : 1; }   // paar keer knipperen
    case 2: { if (t < len - 0.35f) return 0.03f;             // lang uit, dan haperend weer aan
              return (a4Hash(seed + (uint32_t)(t * 25)) & 255) < 150 ? 1 : 0.1f; }
    default: return (a4Hash(seed + (uint32_t)(t * 18)) & 255) < 110 ? 0.15f : 0.9f;   // onrustig flakkeren
  }
}

static void animNeonSign() {
  static float T = 0, gNext = 3, gT = 99, gLen = 0;
  static uint8_t gSeg = 0, gKind = 0, gBlinks = 2;
  static uint32_t gSeed = 0;
  float every = Pr(5, 50, 30, 4);                            // haperen: gemiddeld om de zoveel seconden (0% = nooit)
  bool glitchOn = Ps(5, 50) > 0.01f;
  if (animFresh) { T = 0; gNext = every * frand(0.4f, 1.0f); gT = 99; }
  float gap = Pr(0, 40, 0.15f, 2.0f), fd = Pr(1, 50, 0.3f, 2.5f), hold = Pr(2, 40, 1, 20);
  uint8_t colK = P(3, 0), nseg = constrain(P(4, 6), 2, 16);
  uint8_t unitG[MAX_GROUPS], nu = 0;                         // delen: de (niet-lege) groepen in volgorde
  for (uint8_t g = 0; g < numGroups; g++) if (!groupIsParent(g) && groupSize(g)) unitG[nu++] = g;   // oudergroepen niet: hun onderdelen tellen
  bool useGroups = nu > 0;
  if (!useGroups) nu = nseg;                                 // geen groepen: gelijke stukken strip
  const float offDur = 0.5f, dark = 1.2f;
  float offStart = (nu - 1) * gap + fd + hold, total = offStart + offDur + dark;
  T += animDt;
  if (T >= total) T = fmodf(T, total);
  gT += animDt;
  if (glitchOn && (gNext -= animDt) <= 0) {                  // volgende hapering: tijd en soort willekeurig
    gNext = every * frand(0.4f, 1.8f);
    gT = 0; gSeg = esp_random() % nu; gSeed = esp_random();
    uint32_t r = esp_random() % 100;
    gKind = r < 35 ? 0 : r < 65 ? 1 : r < 85 ? 2 : 3;
    gBlinks = 2 + esp_random() % 4;
    gLen = gKind == 0 ? frand(0.05f, 0.15f) : gKind == 1 ? gBlinks * frand(0.08f, 0.2f) : gKind == 2 ? frand(0.6f, 2.5f) : frand(0.4f, 1.4f);
  }
  float lvl[MAX_GROUPS > 16 ? MAX_GROUPS : 16];
  for (uint8_t u = 0; u < nu; u++) {
    float local = T - u * gap, L = 0;
    if (T >= offStart) {                                     // alles gaat uit (met een laatste flikker)
      float o = T - offStart;
      if (o < offDur && (a4Hash(u * 131u + (uint32_t)(T * 30) * 7u) & 255) < 255 * (1 - o / offDur) * 0.8f) L = 0.7f;
    } else if (local >= 0 && local < fd) {                   // starten: zoemen en flikkeren
      float p = local / fd;
      uint32_t h = a4Hash(u * 7919u + (uint32_t)(local * 22) * 104729u) & 255;
      L = h < (0.15f + 0.8f * p * p) * 255 ? 0.5f + 0.5f * p : 0.03f;
    } else if (local >= fd) {
      L = 0.94f + 0.06f * ((a4Hash(u * 31u + (uint32_t)(T * 50)) & 255) / 255.0f);   // stabiel, licht zoemend
      if (u == gSeg) L *= neonGlitch(gT, gKind, gLen, gBlinks, gSeed);
    }
    lvl[u] = L;
  }
  static const uint8_t neon[2][3] = {{255, 20, 150}, {20, 120, 255}};
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float v = 0; uint8_t who = 0;
    if (useGroups) { for (uint8_t u = 0; u < nu; u++) if (lvl[u] > v && inGroup(unitG[u], i)) { v = lvl[u]; who = u; } }
    else { who = (uint32_t)i * nu / NUM_LEDS; v = lvl[who]; }
    float r, g, b;
    if (colK == 1 || colK == 2) { r = neon[colK - 1][0]; g = neon[colK - 1][1]; b = neon[colK - 1][2]; }
    else if (colK == 3) hsvF((uint16_t)(who * 65536UL / nu), r, g, b);
    else { r = baseCol[i][0]; g = baseCol[i][1]; b = baseCol[i][2]; }
    float m = 0.03f + 0.97f * v;                             // uit = heel zwak gloeiende buis
    fbSet(i, r * m, g * m, b * m);
  }
  fbPush();
}
