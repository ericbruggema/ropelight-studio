// Animaties 90..93: kerstslinger, stroboscoop, praten, mozaïek.
// Gebruikt de hulpjes uit animations.h (fb*, hsvF, frand, P/Ps/Pr/Pb), animations4.h (a4Hash)
// en animations5.h (a5Bounds). Opties: web/opts2.js en OPTIES.md.
#pragma once

// Kleur uit een klein palet (n kleuren, rond), f = 0..1, vloeiend of in blokken.
static void a6Pal(const uint8_t (*pal)[3], uint8_t n, float f, bool blocks, float &r, float &g, float &b) {
  f -= floorf(f);
  float x = f * n; int k = (int)x % n; float t = blocks ? 0 : x - (int)x;
  t = t * t * (3 - 2 * t);
  const uint8_t *a = pal[k], *c = pal[(k + 1) % n];
  r = a[0] + (c[0] - a[0]) * t; g = a[1] + (c[1] - a[1]) * t; b = a[2] + (c[2] - a[2]) * t;
}

// ---------------------------------------------------------------- 90 kerstslinger

static const uint8_t A6_XMAS[4][4][3] = {
  {{230, 0, 0}, {0, 150, 20}, {255, 170, 40}, {255, 220, 170}},   // kerst: rood, groen, goud, warm wit
  {{230, 0, 0}, {255, 235, 215}, {230, 0, 0}, {255, 235, 215}},   // rood-wit
  {{230, 0, 0}, {0, 150, 20}, {230, 0, 0}, {0, 150, 20}},         // rood-groen
  {{255, 160, 30}, {255, 235, 200}, {255, 120, 10}, {255, 245, 230}}};  // goud-wit

static void anim6Garland() {
  static float ph = 0;
  static uint8_t (*twP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(twP)) return;
  uint8_t (&tw)[MAX_LEDS] = *twP;
  if (animFresh) { ph = 0; memset(tw, 0, sizeof(tw)); a5Bounds(); }
  ph += animDt * Pr(0, 40, 0.02f, 0.5f);
  uint8_t dir = P(1, 1), pal = min<uint8_t>(P(4, 0), 3);
  float reps = Pr(2, 40, 0.5f, 5), twRate = Pr(3, 30, 0, 60);
  bool blocks = P(5, 0) == 1;
  uint16_t k = (uint16_t)(256.0f * powf(0.02f, animDt));       // twinkels doven snel uit
  for (uint16_t i = 0; i < NUM_LEDS; i++) tw[i] = (tw[i] * k) >> 8;
  int spawn = (int)(animDt * twRate + frand(0, 1));
  while (spawn-- > 0) tw[esp_random() % NUM_LEDS] = 255;
  float w = max(1, a5X1 - a5X0), h = max(1, a5Y1 - a5Y0), cx = (a5X0 + a5X1) * 0.5f, cy = (a5Y0 + a5Y1) * 0.5f;
  float rad = sqrtf(w * w + h * h) * 0.5f;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float u;
    switch (dir) {
      case 0: u = (float)i / NUM_LEDS; break;                         // langs de strip
      case 1: u = (posY(i) - a5Y0) / h; break;                        // omlaag
      case 2: u = 1 - (posY(i) - a5Y0) / h; break;                    // omhoog
      case 3: u = (posX(i) - a5X0) / w; break;                        // links-rechts
      default: u = hypotf(posX(i) - cx, posY(i) - cy) / rad; break;   // vanuit midden
    }
    float r, g, b;
    a6Pal(A6_XMAS[pal], 4, u * reps - ph, blocks, r, g, b);
    float t = tw[i] / 255.0f;
    fbSet(i, r + (255 - r) * t, g + (255 - g) * t, b + (255 - b) * t);
  }
  fbPush();
}

// ---------------------------------------------------------------- 91 stroboscoop
// Reeksen korte flitsen met een pauze ertussen. Niet sneller dan ~8 flitsen per seconde.

static void anim6Strobe() {
  static float wait = 0.5f, t = 0;
  static uint8_t left = 0, part = 0;
  static bool on = false, shown = false;
  static uint16_t hue = 0;
  if (animFresh) { wait = 0.5f; left = 0; on = false; fbClear(); a5Bounds(); }
  float gap = Pr(0, 50, 0.25f, 0.12f), flash = Pr(6, 30, 0.02f, 0.09f), pause = Pr(2, 40, 0.3f, 5);
  uint8_t per = constrain(P(1, 3), 1, 8), col = P(3, 0), where = P(4, 0);
  bool jitter = Pb(5, true);
  if (left == 0) {
    if ((wait -= animDt) <= 0) {                               // nieuwe reeks
      left = per; on = true; shown = false; t = 0; hue = esp_random();
      part = esp_random() % 4;
    }
  } else {
    t += animDt;
    if (on && shown && t >= flash) { on = false; t = 0; if (--left == 0) wait = pause * (jitter ? frand(0.4f, 1.6f) : 1); }
    else if (!on && t >= gap) { on = true; shown = false; t = 0; if (col == 2) hue += 9000; if (where == 2) part ^= 1; }
  }
  float ar, ag, ab;
  if (col == 1) hsvF(accentHue, ar, ag, ab); else if (col == 2) hsvF(hue, ar, ag, ab); else { ar = ag = ab = 255; }
  float cx = (a5X0 + a5X1) * 0.5f, cy = (a5Y0 + a5Y1) * 0.5f;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    bool lit = on;
    if (lit && where == 1) {                                   // willekeurig kwart
      bool right = posX(i) >= cx, low = posY(i) >= cy;
      lit = (part & 1) == right && ((part >> 1) & 1) == low;
    } else if (lit && where == 2) lit = (posX(i) >= cx) == (part & 1);   // om en om links/rechts
    if (!lit) { fbSet(i, 0, 0, 0); continue; }
    if (col == 3) fbSet(i, baseCol[i][0], baseCol[i][1], baseCol[i][2]);
    else fbSet(i, ar, ag, ab);
  }
  if (on) shown = true;                                        // elke flits staat minstens één beeld aan
  fbPush();
}

// ---------------------------------------------------------------- 92 praten
// Licht dat vanuit een middelpunt "praat": lettergrepen met willekeurige uitslag, woorden en zinnen.

static void anim6Talk() {
  static float sylT = 0, sylLen = 0.15f, peak = 0, silence = 0.5f, amp = 0;
  static uint8_t sylLeft = 0, wordsLeft = 0;
  if (animFresh) { sylT = 0; sylLeft = 0; wordsLeft = 0; silence = 0.4f; amp = 0; a5Bounds(); }
  float tempo = Pr(2, 50, 0.6f, 1.8f), pauses = Pr(3, 50, 0.3f, 2.2f);
  uint8_t cm = P(4, 0), shape = P(5, 0);
  float cx = cm == 1 ? bellyX : cm == 2 ? (a5X0 + a5X1) * 0.5f : faceX;
  float cy = cm == 1 ? bellyY : cm == 2 ? (a5Y0 + a5Y1) * 0.5f : faceY;
  float target = 0;
  if (silence > 0) silence -= animDt;
  else {
    if (sylLeft == 0) {                                        // nieuw woord (of nieuwe zin)
      if (wordsLeft == 0) wordsLeft = 2 + esp_random() % 6;
      sylLeft = 1 + esp_random() % 4; sylT = 0;
      sylLen = frand(0.08f, 0.24f) / tempo; peak = frand(0.35f, 1);
    }
    sylT += animDt;
    target = peak * sinf(PI * min(1.0f, sylT / sylLen));
    if (sylT >= sylLen) {
      sylT = 0; sylLen = frand(0.08f, 0.24f) / tempo; peak = frand(0.3f, 1);
      if (--sylLeft == 0) {
        if (--wordsLeft == 0) silence = frand(1.0f, 3.0f) * pauses;     // einde zin
        else silence = frand(0.1f, 0.45f) * pauses;                      // tussen woorden
      }
    }
  }
  amp += (target - amp) * clamp01(animDt * 30);
  // afstand langs (d) en dwars (off) per led: alleen opnieuw als middelpunt of vorm verandert
  static uint8_t (*dTabP)[MAX_LEDS] = nullptr, (*offTabP)[MAX_LEDS] = nullptr;   // op aanvraag (animscratch.h)
  if (!scratch(dTabP) || !scratch(offTabP)) return;
  uint8_t (&dTab)[MAX_LEDS] = *dTabP, (&offTab)[MAX_LEDS] = *offTabP;   // d in halve eenheden
  static int keyX = -1, keyY = -1, keyS = -1; static float far = 1;
  if ((int)cx != keyX || (int)cy != keyY || shape != keyS || animFresh) {
    keyX = (int)cx; keyY = (int)cy; keyS = shape; far = 1;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      float dx = posX(i) - cx, dy = posY(i) - cy, d, off;
      if (shape == 1) { d = fabsf(dx); off = fabsf(dy); }
      else if (shape == 2) { d = fabsf(dy); off = fabsf(dx); }
      else { d = hypotf(dx, dy); off = 0; }
      dTab[i] = (uint8_t)min(255.0f, d * 0.5f); offTab[i] = (uint8_t)min(255.0f, off);
      if (d > far) far = d;
    }
  }
  float R = 6 + amp * far * Pr(1, 70, 0.2f, 1.0f), band = Pr(6, 30, 6, 60);
  float r, g, b; hsvF(P(0, 0) * 256, r, g, b);
  float core = 0.35f + 0.65f * amp, invR = 1.0f / R, invB = 1.0f / band;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float v = 0, off = offTab[i];
    if (off <= band) {
      float d = dTab[i] * 2;
      if (d < 5) v = core;                                     // het midden gloeit altijd een beetje
      if (d < R) { float t = 1 - d * invR; v = max(v, sqrtf(t)); }
      if (shape) v *= clamp01(1.2f - off * invB);              // zachte rand van de balk
    }
    fbSet(i, r * v, g * v, b * v);
  }
  fbPush(Pb(7, false) ? 0.06f : 0);
}

// ---------------------------------------------------------------- 93 mozaïek
// Vlakken (of groepen, of losse leds) die om de beurt naar een nieuwe willekeurige kleur gaan.

static uint8_t a6Cell[MAX_LEDS];                                 // welk vak hoort bij een led
static uint8_t a6From[MAX_LEDS], a6To[MAX_LEDS], a6Prog[MAX_LEDS]; // kleur per vak (of per led)

static void a6MosaicCol(uint8_t c, uint8_t kind, float &r, float &g, float &b) {
  static const uint8_t xm[5][3] = {{230, 0, 0}, {0, 150, 20}, {255, 170, 40}, {255, 230, 190}, {120, 0, 10}};
  switch (kind) {
    case 1: r = xm[c % 5][0]; g = xm[c % 5][1]; b = xm[c % 5][2]; break;     // kerst
    case 2: hsvF(c << 8, r, g, b, 110); break;                                 // pastel
    case 3: hsvF(accentHue + ((int)c - 128) * 60, r, g, b); break;             // tinten rond de accentkleur
    default: hsvF(c << 8, r, g, b); break;                                     // willekeurig
  }
}

// Vak (laagste 7 bits) en voeg (bit 7) van led i bij de huidige middelpunten
static uint8_t a6Nearest(uint16_t i, const float *sx, const float *sy, uint8_t n, bool edges) {
  float best = 1e9f, second = 1e9f; uint8_t bs = 0, px = posX(i), py = posY(i);
  for (uint8_t s = 0; s < n; s++) {
    float dx = px - sx[s], dy = py - sy[s], d = dx * dx + dy * dy;
    if (d < best) { second = best; best = d; bs = s; } else if (d < second) second = d;
  }
  return bs | (edges && sqrtf(second) - sqrtf(best) < 5 ? 0x80 : 0);
}

static void anim6Mosaic() {
  static float sx[40], sy[40], vx[40], vy[40];
  static uint8_t lastUnits = 0, lastKind = 255, nSeeds = 0;
  static bool lastEdges = false;
  static uint16_t sweep = 0;                                   // schuivende vlakken: elk beeld een deel van de leds opnieuw toewijzen
  uint8_t unitK = P(4, 0), kind = P(3, 0);
  bool smooth = P(2, 0) == 0, edges = Pb(5, false), drift = Pb(6, false);
  uint8_t want = constrain(P(0, 14), 3, 40);
  float every = Pr(1, 40, 0.5f, 10);                           // gemiddeld per vak om de zoveel seconden
  bool groups = unitK == 1 && numGroups;
  uint16_t nUnits = unitK == 2 ? NUM_LEDS : groups ? numGroups + 1 : want;
  bool reset = animFresh || unitK != lastUnits || kind != lastKind || (unitK == 0 && want != nSeeds);
  if (reset) {
    lastUnits = unitK; lastKind = kind; nSeeds = want;
    for (uint8_t s = 0; s < 40; s++) {                          // middelpunten op willekeurige leds: altijd binnen de figuur
      uint16_t i = esp_random() % NUM_LEDS;
      sx[s] = posX(i); sy[s] = posY(i); float a = frand(0, TWO_PI); vx[s] = cosf(a) * 8; vy[s] = sinf(a) * 8;
    }
    for (uint16_t u = 0; u < MAX_LEDS; u++) { a6From[u] = a6To[u] = esp_random(); a6Prog[u] = 255; }
    if (groups)
      for (uint16_t i = 0; i < NUM_LEDS; i++) {
        a6Cell[i] = numGroups;                                  // niet in een groep: eigen vak
        for (uint8_t g = 0; g < numGroups; g++) if (!groupIsParent(g) && inGroup(g, i)) { a6Cell[i] = g; break; }
      }
    fbClear();
  }
  if (unitK == 0) {
    if (reset || edges != lastEdges) for (uint16_t i = 0; i < NUM_LEDS; i++) a6Cell[i] = a6Nearest(i, sx, sy, nSeeds, edges);
    else if (drift) {
      for (uint8_t s = 0; s < nSeeds; s++) {
        sx[s] += vx[s] * animDt; sy[s] += vy[s] * animDt;
        if (sx[s] < 0 || sx[s] > 255) vx[s] = -vx[s];
        if (sy[s] < 0 || sy[s] > 255) vy[s] = -vy[s];
      }
      uint16_t part = NUM_LEDS / 6 + 1;                         // ~6 beelden voor alle leds: schuift nog vloeiend
      for (uint16_t k = 0; k < part; k++) { if (sweep >= NUM_LEDS) sweep = 0; a6Cell[sweep] = a6Nearest(sweep, sx, sy, nSeeds, edges); sweep++; }
    }
  }
  lastEdges = edges;
  // nieuwe kleuren: per seconde gemiddeld nUnits/every vakken
  float chance = animDt / every * nUnits;
  int start = (int)chance + (frand(0, 1) < chance - (int)chance ? 1 : 0);
  while (start-- > 0) {
    uint16_t u = esp_random() % nUnits;
    if (a6Prog[u] < 255) continue;
    a6From[u] = a6To[u]; a6To[u] = esp_random(); a6Prog[u] = smooth ? 0 : 255;
  }
  uint8_t step = (uint8_t)constrain(animDt * 255 / 1.2f + 1, 1, 255);   // vloeiend in ~1,2 s
  for (uint16_t u = 0; u < nUnits; u++) if (a6Prog[u] < 255) a6Prog[u] = min(255, a6Prog[u] + step);
  auto unitCol = [&](uint16_t u, float &r, float &g, float &b) {
    a6MosaicCol(a6To[u], kind, r, g, b);
    if (a6Prog[u] < 255) {
      float r1, g1, b1, t = a6Prog[u] / 255.0f;
      a6MosaicCol(a6From[u], kind, r1, g1, b1);
      r = r1 + (r - r1) * t; g = g1 + (g - g1) * t; b = b1 + (b - b1) * t;
    }
  };
  if (unitK == 2) {                                            // losse leds: elke led zijn eigen kleur
    for (uint16_t i = 0; i < NUM_LEDS; i++) { float r, g, b; unitCol(i, r, g, b); fbSet(i, r, g, b); }
  } else {                                                     // vlakken/groepen: kleur één keer per vak
    static uint8_t ur[64][3];
    for (uint16_t u = 0; u < nUnits && u < 64; u++) { float r, g, b; unitCol(u, r, g, b); ur[u][0] = r; ur[u][1] = g; ur[u][2] = b; }
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      uint8_t c = a6Cell[i], u = c & 0x7F;
      if (u >= 64) u = 63;
      if (c & 0x80) fbSet(i, ur[u][0] * 0.15f, ur[u][1] * 0.15f, ur[u][2] * 0.15f);   // donkere voeg
      else fbSet(i, ur[u][0], ur[u][1], ur[u][2]);
    }
  }
  fbPush();
}
