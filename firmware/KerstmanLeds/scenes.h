// Scènes: zelf samengestelde animaties uit lagen.
//
// Een laag = een groep (of alle leds) + een bron + een mengwijze + een tijdvak.
//   bron: een bestaande animatie met eigen opties, of een eenvoudig effect
//         (vaste kleur, pulseren, looplicht langs de slang, golf, twinkelen, ...).
//   tijdlijn: een scène met een cyclusduur speelt lagen alleen in hun tijdvak
//         (bv. 0-3 s hoofd pulseren, 3-5 s looplicht door de wielen, opnieuw).
//
// Elke laag tekent in een eigen buffer: animaties met sporen (uitdoven) blijven werken.
// Daarna worden de lagen op volgorde gemengd en gaat het resultaat naar de strip.
// Ingevoegd na de animaties (gebruikt fb, fbPush, runAnim en de groepen).
#pragma once

#define MAX_SCENES 16
#define MAX_LAYERS 6
#define MODE_SCENE 51
#define SCENE_KEY  140            // show-sleutel van scène s = SCENE_KEY + s
#define PREVIEW_SCENE -2          // curScene == PREVIEW_SCENE: het live voorbeeld (preview.h) speelt
#define PROG_SCENE -3             // curScene == PROG_SCENE: "play M S g=G" van een demo (prog_host.h), één laag

enum : uint8_t { BL_REPLACE = 0, BL_ADD = 1, BL_MAX = 2, BL_MULT = 3 };
enum : uint8_t { FX_SOLID, FX_PULSE, FX_CHASE, FX_WAVE, FX_TWINKLE, FX_FLICKER, FX_BLINK, FX_OFF, FX_RAINBOW,
                 FX_FILL, FX_GRADIENT, FX_SPARKS, FX_DROPS, FX_RIDER, FX_STROBE, FX_BREATHE2, NUM_FX };
// Effect-instellingen (val[]): 0 kleur (tint 0..255), 1 verzadiging, 2 snelheid, 3 grootte,
// 4 richting (0 rechts, 1 links, 2 omlaag, 3 omhoog, 4 naar buiten, 5 naar binnen; looplicht/
// vullen/vonken: oneven = andersom; verloop: ook 6 langs de slang, 7 langs de slang andersom;
// stroboscoop: 0 kleur 1, 1 om en om kleur 1/2, 2 willekeurige helft, 3 willekeurige helft om en om;
// rijder: aantal rijders - 1 (0..3)),
// 5 kleurbron (0 eigen kleur, 1 kleur van de groep, 2 regenboog, 3 palet), 6 paletnummer (0..11),
// 7 tint kleur 2, 8 verzadiging kleur 2 (0/0 = wit)

struct Layer {
  uint8_t kind;               // 0 = effect, 1 = animatie
  uint8_t src;                // effect- of modusnummer
  uint8_t group;              // groepnummer, 255 = alle leds
  uint8_t blend;              // BL_*
  uint8_t bright;             // 0..255
  uint8_t stretch;            // 1 = coördinaten van de groep uitrekken naar 0..255
  uint16_t start, len;        // tijdvak in tienden van seconden (len 0 = altijd)
  uint8_t fade;               // in- en uitfaden, tienden van seconden
  uint16_t mask;              // animatie: welke opties aangepast zijn
  uint8_t val[NOPT];
};
struct Scene {
  char name[17];
  uint16_t cycle;             // tienden van seconden, 0 = geen tijdlijn
  bool show;                  // in de show?
  uint8_t nl;
  Layer l[MAX_LAYERS];
};
static Scene scenes[MAX_SCENES];
static uint8_t numScenes = 0;
static int8_t curScene = -1;

// Live voorbeeld (preview.h): een niet-opgeslagen scène
static Scene previewScene;
static bool previewOn = false;
// Demo: animatie op één groep (wordt alleen tijdens het tekenen even curScene)
static Scene progScene;

// De scène die nu speelt (of zou spelen): een opgeslagen scène, het voorbeeld, of nullptr
static const Scene *activeScene() {
  if (curScene == PREVIEW_SCENE) return previewOn ? &previewScene : nullptr;
  if (curScene == PROG_SCENE) return &progScene;
  if (curScene < 0 || curScene >= numScenes) return nullptr;
  return &scenes[curScene];
}
static const char *activeSceneName() { const Scene *s = activeScene(); return s ? s->name : ""; }
// Speelt het voorbeeld nu echt? (anders heeft iemand intussen iets anders gekozen)
static bool previewActive() { return previewOn && curScene == PREVIEW_SCENE && mode == MODE_SCENE; }
// Voor de status-JSON: ,"preview":true/false
static String previewStatusJson() { return String(",\"preview\":") + (previewActive() ? "true" : "false"); }

static void runAnim(uint8_t m);

// ---------------------------------------------------------------- paletten
// 0..7 ingebouwd, 8..11 eigen paletten van het ontwerp (profielregels "palette=naam|rrggbb,...")
#define PAL_BUILTIN 8
#define PAL_CUSTOM  4
#define NUM_PAL     (PAL_BUILTIN + PAL_CUSTOM)
#define PAL_MAXC    8
struct Palette { char name[17]; uint8_t n; uint8_t c[PAL_MAXC][3]; };
static const Palette PAL_BUILT[PAL_BUILTIN] = {
  {"Kerst", 3, {{255, 0, 0}, {0, 160, 0}, {255, 255, 255}}},
  {"IJs", 4, {{255, 255, 255}, {160, 224, 255}, {48, 128, 255}, {0, 48, 160}}},
  {"Vuur", 4, {{96, 0, 0}, {255, 32, 0}, {255, 128, 0}, {255, 208, 64}}},
  {"Goud", 4, {{255, 176, 0}, {255, 128, 0}, {255, 240, 160}, {192, 96, 0}}},
  {"Pastel", 5, {{255, 176, 192}, {176, 208, 255}, {192, 255, 176}, {255, 240, 160}, {224, 176, 255}}},
  {"Regenboog", 6, {{255, 0, 0}, {255, 128, 0}, {255, 255, 0}, {0, 255, 0}, {0, 128, 255}, {128, 0, 255}}},
  {"Oceaan", 5, {{0, 32, 128}, {0, 64, 255}, {0, 160, 192}, {0, 255, 176}, {0, 96, 160}}},
  {"Snoepstok", 2, {{255, 0, 0}, {255, 255, 255}}},
};
static Palette palCustom[PAL_CUSTOM];
static uint8_t palNext = 0;                 // volgende slot bij het lezen van het profiel

static const Palette &palGet(uint8_t p) {
  if (p < PAL_BUILTIN) return PAL_BUILT[p];
  if (p < NUM_PAL && palCustom[p - PAL_BUILTIN].n >= 2) return palCustom[p - PAL_BUILTIN];
  return PAL_BUILT[0];                      // leeg of onbekend: Kerst
}
static uint8_t palCount(uint8_t p) { return palGet(p).n; }

// Kleur op plek pos (0..1, loopt rond: 1 = weer de eerste kleur), vloeiend tussen de kleuren
static void paletteColor(uint8_t pal, float pos, float &r, float &g, float &b) {
  const Palette &P = palGet(pal);
  float x = pos - (int32_t)pos;
  if (x < 0) x += 1;
  x *= P.n;
  uint8_t i = (uint8_t)x; if (i >= P.n) i = P.n - 1;
  float f = x - i;
  const uint8_t *a = P.c[i], *c = P.c[i + 1 < P.n ? i + 1 : 0];
  r = a[0] + (c[0] - a[0]) * f; g = a[1] + (c[1] - a[1]) * f; b = a[2] + (c[2] - a[2]) * f;
}

static void palettesReset() { memset(palCustom, 0, sizeof(palCustom)); palNext = 0; }

// "rrggbb,#rrggbb,..." -> kleuren; geeft het aantal, of -1 bij een fout (meer dan 8, geen hex)
static int palParseColors(const String &s, Palette &P) {
  P.n = 0;
  int pos = 0, len = s.length();
  while (pos < len) {
    int c = s.indexOf(',', pos); if (c < 0) c = len;
    String part = s.substring(pos, c); part.trim(); part.replace("#", "");
    pos = c + 1;
    if (!part.length()) continue;
    if (part.length() != 6 || P.n >= PAL_MAXC) return -1;
    for (uint8_t k = 0; k < 6; k++) if (!isxdigit((unsigned char)part[k])) return -1;
    long v = strtol(part.c_str(), nullptr, 16);
    P.c[P.n][0] = v >> 16; P.c[P.n][1] = (v >> 8) & 255; P.c[P.n][2] = v & 255;
    P.n++;
  }
  return P.n;
}
static String palColorsText(const Palette &P) {
  String s; char h[8];
  for (uint8_t k = 0; k < P.n; k++) {
    snprintf(h, sizeof(h), "%02x%02x%02x", P.c[k][0], P.c[k][1], P.c[k][2]);
    if (k) s += ','; s += h;
  }
  return s;
}

// Profielregel "palette=naam|rrggbb,..." (op volgorde: eerste = 8). true = verwerkt.
static bool paletteProfileLine(const String &line) {
  if (!line.startsWith("palette=")) return false;
  if (palNext >= PAL_CUSTOM) return true;
  uint8_t slot = palNext++;
  Palette &P = palCustom[slot];
  memset(&P, 0, sizeof(P));
  int bar = line.indexOf('|', 8);
  if (bar < 0) return true;
  Palette np; memset(&np, 0, sizeof(np));
  if (palParseColors(line.substring(bar + 1), np) < 2) return true;   // te weinig of fout: leeg slot
  char fbName[10]; snprintf(fbName, sizeof(fbName), "Palet %u", slot + PAL_BUILTIN);
  cleanName(np.name, sizeof(np.name), line.substring(8, bar), fbName);
  P = np;
  return true;
}
// Altijd 4 regels (leeg slot: "palette=|")
static String paletteProfileText() {
  String s;
  for (uint8_t k = 0; k < PAL_CUSTOM; k++) {
    const Palette &P = palCustom[k];
    s += "palette=";
    if (P.n >= 2) { s += P.name; s += '|'; s += palColorsText(P); } else s += '|';
    s += '\n';
  }
  return s;
}
// Voor GET /api/design: [{"i":0,"name":"Kerst","colors":"ff0000,...","builtin":true}, ...]
static String palettesJson() {
  String j = "[";
  for (uint8_t p = 0; p < NUM_PAL; p++) {
    bool bi = p < PAL_BUILTIN;
    const Palette &P = bi ? PAL_BUILT[p] : palCustom[p - PAL_BUILTIN];
    bool used = bi || P.n >= 2;
    if (p) j += ',';
    j += "{\"i\":" + String(p) + ",\"name\":\"" + (used ? P.name : "") + "\",\"colors\":\"" +
         (used ? palColorsText(P) : String()) + "\",\"builtin\":" + (bi ? "true" : "false") + "}";
  }
  return j + "]";
}

// Animaties die niet als laag kunnen: tekenen niet in de beeldbuffer, of zijn zelf een keuzelijst
static bool layerAnimOk(uint8_t m) { return m < NUM_MODES && m != 1 && m != 22 && m != 25 && m != MODE_SCENE; }

// ---- lagen omzetten van/naar tekst: "kind,src,group,blend,bright,stretch,start,len,fade,mask,v0..v11"
static String layerText(const Layer &L) {
  String s = String(L.kind) + ',' + L.src + ',' + L.group + ',' + L.blend + ',' + L.bright + ',' + L.stretch + ',' +
             L.start + ',' + L.len + ',' + L.fade + ',' + L.mask;
  for (uint8_t k = 0; k < NOPT; k++) { s += ','; s += L.val[k]; }
  return s;
}
static bool layerFromText(Layer &L, const String &t) {
  long v[10 + NOPT]; uint8_t n = 0; int pos = 0;
  while (n < 10 + NOPT && pos <= (int)t.length()) {
    int c = t.indexOf(',', pos); if (c < 0) c = t.length();
    v[n++] = t.substring(pos, c).toInt();
    pos = c + 1;
  }
  if (n < 10) return false;
  for (uint8_t k = n; k < 10 + NOPT; k++) v[k] = 0;
  L.kind = v[0] ? 1 : 0;
  L.src = v[1];
  if (L.kind == 0 && L.src >= NUM_FX) L.src = FX_SOLID;
  if (L.kind == 1 && !layerAnimOk(L.src)) return false;
  L.group = (v[2] < 0 || v[2] > 255) ? 255 : v[2];
  L.blend = constrain(v[3], 0, 3); L.bright = constrain(v[4], 0, 255); L.stretch = v[5] ? 1 : 0;
  L.start = constrain(v[6], 0, 36000); L.len = constrain(v[7], 0, 36000); L.fade = constrain(v[8], 0, 255);
  L.mask = v[9];
  for (uint8_t k = 0; k < NOPT; k++) L.val[k] = constrain(v[10 + k], 0, 255);
  return true;
}
// "laag;laag;..." -> scène (geeft aantal goede lagen)
static uint8_t layersFromText(Scene &sc, const String &t) {
  sc.nl = 0; int pos = 0;
  while (pos < (int)t.length() && sc.nl < MAX_LAYERS) {
    int c = t.indexOf(';', pos); if (c < 0) c = t.length();
    if (layerFromText(sc.l[sc.nl], t.substring(pos, c))) sc.nl++;
    pos = c + 1;
  }
  return sc.nl;
}
static String layersText(const Scene &sc) {
  String s;
  for (uint8_t k = 0; k < sc.nl; k++) { if (k) s += ';'; s += layerText(sc.l[k]); }
  return s;
}

// Groep g is verwijderd: lagen die ernaar wezen gaan naar "alle leds", hogere nummers schuiven op
static void sceneGroupRemoved(Scene &sc, uint8_t g) {
  for (uint8_t k = 0; k < sc.nl; k++) {
    uint8_t &lg = sc.l[k].group;
    if (lg == g) lg = 255; else if (lg != 255 && lg > g) lg--;
  }
}
static void scenesGroupRemoved(uint8_t g) {
  for (uint8_t s = 0; s < numScenes; s++) sceneGroupRemoved(scenes[s], g);
  sceneGroupRemoved(previewScene, g);
}

// ---- afspelen
static uint8_t *scBuf = nullptr;          // per laag een beeld (3 bytes/led); uitgerekte lagen ook eigen x en y (2 bytes/led)
static uint8_t *scLX[MAX_LAYERS], *scLY[MAX_LAYERS];   // coördinaten per laag (anders animX/animY zelf)
static size_t scBufSize = 0;
static int8_t scBufFor = -1;              // voor welke scène de buffers klaarstaan (PREVIEW_SCENE = voorbeeld)
static uint32_t scStart = 0, lStart[MAX_LAYERS];
static bool lActive[MAX_LAYERS];
static uint8_t scOut[MAX_LEDS][3];
static uint8_t scLayersUsed = 0;          // voor de statusbalk: zoveel lagen speelden het laatste beeld
static bool scKeepClock = false;          // voorbeeld aangepast: buffers opnieuw, maar de klok loopt door

static bool scFailed = false;             // geen geheugen: niet elk beeld opnieuw proberen
static void sceneInvalidate() { scBufFor = -1; scFailed = false; }

static bool prepareScene(int8_t s) {
  const Scene *scp = s == PREVIEW_SCENE ? &previewScene : s == PROG_SCENE ? &progScene : (s >= 0 && s < numScenes ? &scenes[s] : nullptr);
  if (!scp) return false;
  const Scene &sc = *scp;
  auto stretched = [&](const Layer &L) { return L.stretch && L.group < numGroups; };
  uint8_t ns = 0;
  for (uint8_t k = 0; k < sc.nl; k++) if (stretched(sc.l[k])) ns++;
  size_t need = ((size_t)max<uint8_t>(sc.nl, 1) * 3 + (size_t)ns * 2) * NUM_LEDS;
  if (need > scBufSize) {
    free(scBuf); scBuf = (uint8_t *)malloc(need);
    scBufSize = scBuf ? need : 0;
    if (!scBuf) { LOG("scène: geen geheugen voor %u lagen\n", sc.nl); scFailed = true; return false; }
  }
  memset(scBuf, 0, need);
  uint8_t *coords = scBuf + (size_t)max<uint8_t>(sc.nl, 1) * NUM_LEDS * 3;
  for (uint8_t k = 0; k < sc.nl; k++) {
    const Layer &L = sc.l[k];
    scLX[k] = animX; scLY[k] = animY;
    if (!stretched(L)) continue;
    uint8_t *cx = coords, *cy = coords + NUM_LEDS;
    coords += (size_t)NUM_LEDS * 2;
    memcpy(cx, animX, NUM_LEDS); memcpy(cy, animY, NUM_LEDS);
    scLX[k] = cx; scLY[k] = cy;
    uint8_t x0 = 255, x1 = 0, y0 = 255, y1 = 0;            // groep uitrekken naar 0..255
    for (uint16_t i = 0; i < NUM_LEDS; i++)
      if (inGroup(L.group, i)) { x0 = min(x0, mapX[i]); x1 = max(x1, mapX[i]); y0 = min(y0, mapY[i]); y1 = max(y1, mapY[i]); }
    if (x0 > x1) continue;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      cx[i] = x1 > x0 ? constrain(((int)mapX[i] - x0) * 255 / (x1 - x0), 0, 255) : 128;
      cy[i] = y1 > y0 ? constrain(((int)mapY[i] - y0) * 255 / (y1 - y0), 0, 255) : 128;
    }
  }
  scBufFor = s;
  return true;
}

static void freeSceneBuffers() { free(scBuf); scBuf = nullptr; scBufSize = 0; scBufFor = -1; }

static inline uint32_t ledHash(uint16_t i) { uint32_t h = i * 2654435761u; h ^= h >> 15; h *= 2246822519u; return h ^ (h >> 13); }
static inline uint32_t hash32(uint32_t h) { h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU; return h ^ (h >> 16); }
static inline float hashF(uint32_t h) { return (h & 0xFFFF) / 65535.0f; }    // 0..1

// ---- nieuwe effecten (10..15)

// Leds van de laag op volgorde (langs de slang), opnieuw per beeld: goedkoop
static uint16_t fxOrd[MAX_LEDS];
static uint16_t fxOrder(const Layer &L) {
  bool all = L.group >= numGroups;
  uint16_t n = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) if (all || inGroup(L.group, i)) fxOrd[n++] = i;
  return n;
}

struct FxCol { float c1[3], c2[3]; uint8_t src, pal; };
// Kleur volgens de kleurbron. pos (0..1): plek voor regenboog/palet. m (0..1): naar kleur 2.
static inline void fxColor(const FxCol &C, uint16_t i, float pos, float m, float &r, float &g, float &b) {
  switch (C.src) {
    case 1: r = baseCol[i][0] + (C.c2[0] - baseCol[i][0]) * m; g = baseCol[i][1] + (C.c2[1] - baseCol[i][1]) * m;
            b = baseCol[i][2] + (C.c2[2] - baseCol[i][2]) * m; break;
    case 2: { float x = pos - (int32_t)pos; if (x < 0) x += 1; hsvF((uint16_t)(x * 65535), r, g, b); break; }
    case 3: paletteColor(C.pal, pos, r, g, b); break;
    default: r = C.c1[0] + (C.c2[0] - C.c1[0]) * m; g = C.c1[1] + (C.c2[1] - C.c1[1]) * m; b = C.c1[2] + (C.c2[2] - C.c1[2]) * m;
  }
}
static inline void bufAdd(uint8_t *p, float r, float g, float b) {
  int v;
  v = p[0] + (int)r; p[0] = v > 255 ? 255 : v;
  v = p[1] + (int)g; p[1] = v > 255 ? 255 : v;
  v = p[2] + (int)b; p[2] = v > 255 ? 255 : v;
}
static inline void bufMax(uint8_t *p, float r, float g, float b) {
  if (r > p[0]) p[0] = r > 255 ? 255 : r;
  if (g > p[1]) p[1] = g > 255 ? 255 : g;
  if (b > p[2]) p[2] = b > 255 ? 255 : b;
}
static inline float tri01(float u) {      // driehoek 0..1..0 met periode 2 (tri01(u) = u op 0..1)
  float x = u * 0.5f; x -= (int32_t)x; if (x < 0) x += 1; x *= 2;
  return x < 1 ? x : 2 - x;
}

// Rijders (effect 13): eigen toestand per laag (na de scènelagen: de bovenlagen van een demo)
#define MAX_RIDERS 4
static Walker riders[MAX_LAYERS + PROG_MAX_OVL][MAX_RIDERS];

// Een stap over het buren-netwerk, binnen groep g (255 = overal)
static void riderStep(Walker &w, uint8_t g, uint16_t n) {
  if (g >= numGroups) { walkStep(w, 30); return; }
  Walker t = w; walkStep(t, 30);
  if (inGroup(g, t.cur)) { w = t; return; }
  float hx = posX(w.cur) - posX(w.prev), hy = posY(w.cur) - posY(w.prev);   // anders: rechtste buur in de groep
  uint16_t best = 0xFFFF; float bestDot = -1e9f;
  for (uint8_t k = 0; k < nbCount[w.cur]; k++) {
    uint16_t c = nb[w.cur][k];
    if (c == w.prev || !inGroup(g, c)) continue;
    float d = (posX(c) - posX(w.cur)) * hx + (posY(c) - posY(w.cur)) * hy;
    if (d > bestDot) { bestDot = d; best = c; }
  }
  if (best == 0xFFFF) best = inGroup(g, w.prev) && w.prev != w.cur ? w.prev : fxOrd[esp_random() % n];   // omkeren of verspringen
  w.prev = w.cur; w.cur = best;
}

static void renderEffectNew(const Layer &L, uint8_t li, uint8_t *buf, float te, bool fresh) {
  uint16_t n = fxOrder(L);
  if (L.src != FX_RIDER) memset(buf, 0, NUM_LEDS * 3);
  if (!n) return;
  float sp = 0.05f + L.val[2] / 255.0f * 2.95f;           // ~0,05 .. 3 keer per seconde
  float size = L.val[3] / 255.0f;
  uint8_t dir = L.val[4];
  bool rev = dir & 1;
  FxCol C; C.src = L.val[5]; C.pal = L.val[6] < NUM_PAL ? L.val[6] : 0;
  hsvF(L.val[0] * 256, C.c1[0], C.c1[1], C.c1[2], L.val[1]);
  hsvF(L.val[7] * 256, C.c2[0], C.c2[1], C.c2[2], L.val[8]);   // tint 0 + verzadiging 0 = wit
  uint8_t pn = palCount(C.pal);
  float palSpan = pn > 1 ? (pn - 1) / (float)pn : 1;      // 0..palSpan = eerste .. laatste kleur, zonder terug te lopen
  float r, g, b;
  switch (L.src) {
    case FX_GRADIENT: {                                     // kleur 1 -> kleur 2, stil of schuivend (snelheid > 0)
      bool scroll = L.val[2] > 0;
      float reps = 1 + size * 3, ph = scroll ? te * sp * 0.25f : 0;
      for (uint16_t k = 0; k < n; k++) {
        uint16_t i = fxOrd[k];
        float rk = n > 1 ? (float)k / (n - 1) : 0, c;
        float x = posX(i) / 255.0f, y = posY(i) / 255.0f;
        switch (dir) {
          case 1: c = 1 - x; break;
          case 2: c = y; break;
          case 3: c = 1 - y; break;
          case 4: c = hypotf(x - 0.5f, y - 0.5f) * 1.41f; break;
          case 5: c = 1 - hypotf(x - 0.5f, y - 0.5f) * 1.41f; break;
          case 6: c = rk; break;
          case 7: c = 1 - rk; break;
          default: c = x;
        }
        float u = c * reps - ph, m = tri01(u);
        fxColor(C, i, (C.src == 3 && !scroll) ? m * palSpan : u, m, r, g, b);
        uint8_t *p = buf + i * 3; p[0] = r; p[1] = g; p[2] = b;
      }
      break;
    }
    case FX_SPARKS: {                                       // korte vonken die langs de slang schieten en uitdoven
      uint8_t K = 2 + (uint8_t)(size * 14);
      float vel = 8 + sp * 25;                              // leds per seconde
      const uint8_t T = 5;                                  // staartlengte in leds
      for (uint8_t j = 0; j < K; j++) {
        uint32_t hj = hash32(j * 7919u + li * 104729u + 1);
        float life = 0.5f + hashF(hj) * 0.9f;               // seconden
        float t = te / life + hashF(hj >> 16);
        uint32_t cyc = (uint32_t)t; float age = t - cyc;
        uint32_t hc = hash32(hj ^ (cyc * 2654435761u));
        float head = (hc % n) + vel * life * age;
        float env = age < 0.1f ? age * 10 : 1 - (age - 0.1f) / 0.9f;
        float pos = hashF(hc >> 12);
        int32_t hi = (int32_t)head; float fr = head - hi;
        for (int8_t m = -1; m <= T; m++) {
          float d = fr + m, v = d < 0 ? 1 + d : 1 - d / (T + 1);
          if (v <= 0) continue;
          v *= env; v *= v;
          int32_t idx = (hi - m) % (int32_t)n; if (idx < 0) idx += n;
          if (rev) idx = n - 1 - idx;
          uint16_t i = fxOrd[idx];
          fxColor(C, i, pos, v, r, g, b);
          bufAdd(buf + i * 3, r * v, g * v, b * v);
        }
      }
      break;
    }
    case FX_DROPS: {                                        // druppels vallen omlaag (posY), met een staartje
      uint8_t y0 = 255, y1 = 0;
      for (uint16_t k = 0; k < n; k++) { uint8_t y = posY(fxOrd[k]); if (y < y0) y0 = y; if (y > y1) y1 = y; }
      float span = y1 - y0, tail = max(8.0f, span * 0.2f);
      const int w = 6;                                      // halve breedte (kaarteenheden)
      uint8_t K = 1 + (uint8_t)(size * 11);
      for (uint8_t j = 0; j < K; j++) {
        uint32_t hj = hash32(j * 7919u + li * 104729u + 7);
        float life = (0.7f + 0.6f * hashF(hj)) / (0.25f + sp * 0.5f);
        float t = te / life + hashF(hj >> 16);
        uint32_t cyc = (uint32_t)t; float age = t - cyc;
        uint32_t hc = hash32(hj ^ (cyc * 2654435761u));
        int xi = posX(fxOrd[hc % n]);
        float a = age * (0.4f + 0.6f * age);                // versnellen
        float headY = y0 - 2 + (span + tail + 4) * a;
        float pos = hashF(hc >> 12);
        for (uint16_t k = 0; k < n; k++) {
          uint16_t i = fxOrd[k];
          int dx = (int)posX(i) - xi; if (dx < 0) dx = -dx;
          if (dx > w) continue;
          float dy = headY - posY(i);
          if (dy < -2 || dy > tail) continue;
          float v = dy < 0 ? 1 + dy * 0.5f : 1 - dy / tail;
          v *= 1 - dx / (float)(w + 1); v *= v;
          fxColor(C, i, pos, v, r, g, b);
          bufAdd(buf + i * 3, r * v, g * v, b * v);
        }
      }
      break;
    }
    case FX_RIDER: {                                        // lichtjes rijden over het netwerk, ook over kruisingen
      uint8_t nr = min<uint8_t>(dir, MAX_RIDERS - 1) + 1;
      float vel = 4 + sp * 20;                              // leds per seconde
      float tail = 3 + size * 37;                           // staart in leds
      if (fresh) {
        memset(buf, 0, NUM_LEDS * 3);
        for (uint8_t q = 0; q < MAX_RIDERS; q++) {
          walkerStart(riders[li][q], fxOrd[esp_random() % n]);
          if (L.group < numGroups && !inGroup(L.group, riders[li][q].prev)) riders[li][q].prev = riders[li][q].cur;
        }
      }
      uint16_t kf = (uint16_t)(256.0f * powf(0.03f, animDt * vel / tail));   // staart uitdoven
      for (uint32_t c = 0; c < (uint32_t)NUM_LEDS * 3; c++) buf[c] = (buf[c] * kf) >> 8;
      for (uint8_t q = 0; q < nr; q++) {
        Walker &w = riders[li][q];
        if (w.cur >= NUM_LEDS || (L.group < numGroups && !inGroup(L.group, w.cur))) walkerStart(w, fxOrd[esp_random() % n]);
        float pos = te * sp * 0.05f + (float)q / nr;
        bool odd = q & 1;
        w.acc += animDt * vel;
        uint8_t steps = 0;
        do {
          uint16_t i = w.cur;
          fxColor(C, i, pos, odd ? 1 : 0, r, g, b);
          bufMax(buf + i * 3, r, g, b);
          if (w.acc < 1 || steps >= 8) break;
          w.acc -= 1; steps++;
          riderStep(w, L.group, n);
        } while (true);
        if (w.acc > 1) w.acc = 1;
      }
      break;
    }
    case FX_STROBE: {                                       // flitsen, 1..12 per seconde
      float freq = 1 + L.val[2] / 255.0f * 11, duty = 0.08f + size * 0.5f;
      float t = te * freq; uint32_t f = (uint32_t)t;
      if (t - f >= duty) break;
      bool alt = (dir & 1) && (f & 1), half = dir >= 2;
      float pos = f * 0.618034f;
      for (uint16_t k = 0; k < n; k++) {
        uint16_t i = fxOrd[k];
        if (half && (hash32(i * 2654435761u ^ (f * 0x9E3779B9u)) >> 31)) continue;
        fxColor(C, i, pos, alt ? 1 : 0, r, g, b);
        uint8_t *p = buf + i * 3; p[0] = r; p[1] = g; p[2] = b;
      }
      break;
    }
    case FX_BREATHE2: {                                     // rustig heen en weer tussen kleur 1 en kleur 2
      float base = te * sp * 0.5f;
      for (uint16_t k = 0; k < n; k++) {
        uint16_t i = fxOrd[k];
        float rk = n > 1 ? (float)k / (n - 1) : 0;
        float m = 0.5f - 0.5f * cosf(TWO_PI * (base - (rev ? 1 - rk : rk) * size));
        m = m * m * (3 - 2 * m);                            // langer bij de kleuren zelf
        fxColor(C, i, C.src == 3 ? m * palSpan : (C.src == 2 ? te * sp * 0.05f + m * 0.33f : 0), m, r, g, b);
        uint8_t *p = buf + i * 3; p[0] = r; p[1] = g; p[2] = b;
      }
      break;
    }
  }
}

// Een effect tekenen in buf (alleen de leds van de groep, de rest zwart)
// li = laagnummer (voor effecten met toestand), fresh = laag begint opnieuw
static void renderEffect(const Layer &L, uint8_t li, uint8_t *buf, float te, bool fresh) {
  if (L.src >= FX_GRADIENT) { renderEffectNew(L, li, buf, te, fresh); return; }
  bool all = L.group >= numGroups;
  uint16_t n = all ? NUM_LEDS : groupSize(L.group);
  float sp = 0.05f + L.val[2] / 255.0f * 2.95f;           // ~0,05 .. 3 keer per seconde
  float size = L.val[3] / 255.0f;
  uint8_t dir = L.val[4];
  bool rev = dir & 1;
  uint8_t pal = L.val[6] < NUM_PAL ? L.val[6] : 0;
  float cr, cg, cb; hsvF(L.val[0] * 256, cr, cg, cb, L.val[1]);
  uint16_t k = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t *p = buf + i * 3;
    if (!all && !inGroup(L.group, i)) { p[0] = p[1] = p[2] = 0; continue; }
    float rk = n > 1 ? (float)k / (n - 1) : 0; k++;      // plek in de groep, langs de slang (0..1)
    float rr = rev ? 1 - rk : rk;
    float r = cr, g = cg, b = cb, v = 1;
    if (L.val[5] == 1) { r = baseCol[i][0]; g = baseCol[i][1]; b = baseCol[i][2]; }
    else if (L.val[5] == 2) hsvF(hueOf(rk * 65535 + fmodf(te * sp * 20000, 65536.0f)), r, g, b);
    else if (L.val[5] == 3) paletteColor(pal, rk + te * sp * 0.1f, r, g, b);
    uint32_t h = ledHash(i);
    float ph = (h & 1023) / 1023.0f;
    switch (L.src) {
      case FX_SOLID: break;
      case FX_PULSE: v = 0.08f + 0.92f * (0.5f + 0.5f * sinf(te * sp * TWO_PI)); break;
      case FX_CHASE: {                                  // kop loopt langs de slang, staart dooft uit
        float head = fmodf(te * sp * 0.5f, 1.0f), d = head - rr;
        if (d < 0) d += 1;
        float tail = 0.02f + size * 0.5f;
        v = d < tail ? 1 - d / tail : 0;
        break;
      }
      case FX_WAVE: {
        float x = posX(i) / 255.0f, y = posY(i) / 255.0f, c;
        switch (dir) {
          case 1: c = 1 - x; break;
          case 2: c = y; break;
          case 3: c = 1 - y; break;
          case 4: c = hypotf(x - 0.5f, y - 0.5f) * 1.41f; break;
          case 5: c = 1 - hypotf(x - 0.5f, y - 0.5f) * 1.41f; break;
          default: c = x;
        }
        float wl = 0.1f + size * 0.9f;
        v = 0.5f + 0.5f * sinf(TWO_PI * (c / wl - te * sp));
        break;
      }
      case FX_TWINKLE: {
        if ((h >> 24) > 30 + size * 225) { v = 0; break; }   // grootte = hoeveel leds meedoen
        float s = sinf(TWO_PI * (te * sp * (0.5f + ((h >> 12) & 255) / 255.0f) + ph));
        v = s > 0 ? s * s * s * s : 0;
        break;
      }
      case FX_FLICKER:
        v = clamp01(0.55f + 0.25f * sinf(te * sp * 7 + ph * 6.28f) + 0.2f * sinf(te * sp * 13.3f + ph * 17));
        break;
      case FX_BLINK: v = fmodf(te * sp, 1.0f) < 0.1f + size * 0.8f ? 1 : 0; break;
      case FX_OFF: v = 0; break;
      case FX_RAINBOW: hsvF(hueOf(rk * 65535 * (0.3f + size * 3) + fmodf(te * sp * 20000, 65536.0f)), r, g, b); break;
      case FX_FILL: {                                   // vullen langs de slang, daarna leeglopen
        float f = fmodf(te * sp * 0.5f, 2.0f);
        v = f < 1 ? (rr <= f ? 1 : 0) : (rr > f - 1 ? 1 : 0);
        break;
      }
    }
    p[0] = r * v; p[1] = g * v; p[2] = b * v;
  }
}

static void compositeLayer(const Layer &L, const uint8_t *buf, float f) {
  bool all = L.group >= numGroups;
  int a = L.bright + (L.bright > 127), ff = (int)(f * 256);  // 0..256: rekenen met hele getallen
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    if (!all && !inGroup(L.group, i)) continue;
    for (uint8_t c = 0; c < 3; c++) {
      int s = (buf[i * 3 + c] * a) >> 8, o = scOut[i][c];
      switch (L.blend) {
        case BL_ADD: o += (s * ff) >> 8; break;
        case BL_MAX: { int v = (s * ff) >> 8; if (v > o) o = v; break; }
        case BL_MULT: o = (o * (256 - ff + ((ff * s) >> 8))) >> 8; break;
        default: o += ((s - o) * ff) >> 8;              // vervangen (met faden)
      }
      scOut[i][c] = o > 255 ? 255 : (o < 0 ? 0 : o);
    }
  }
}

static void animScene() {
  const Scene *scp = activeScene();
  if (!scp || !scp->nl) { fbBase(1.0f); fbPush(); return; }
  const Scene &sc = *scp;
  if (scFailed) { fbBase(1.0f); fbPush(); return; }
  if (animFresh || scBufFor != curScene) {
    if (!prepareScene(curScene)) { fbBase(1.0f); fbPush(); return; }
    if (animFresh || !scKeepClock) { scStart = animMs; memset(lActive, 0, sizeof(lActive)); }
    scKeepClock = false;
  }
  uint32_t el = animMs - scStart, t = sc.cycle ? el % (sc.cycle * 100UL) : el;
  memset(scOut, 0, NUM_LEDS * 3);
  uint8_t keepVal[NOPT]; memcpy(keepVal, optVal, NOPT);
  uint16_t keepMask = optMask; uint8_t keepMode = optMode;
  bool keepFresh = animFresh;
  scLayersUsed = 0;
  for (uint8_t k = 0; k < sc.nl; k++) {
    const Layer &L = sc.l[k];
    float f = 1;
    if (L.len) {
      uint32_t a = L.start * 100UL, b = a + L.len * 100UL;
      if (t < a || t >= b) { lActive[k] = false; continue; }
      if (L.fade) f = min(1.0f, min((t - a) / (L.fade * 100.0f), (b - t) / (L.fade * 100.0f)));
    } else if (L.fade && el < L.fade * 100UL) f = el / (L.fade * 100.0f);
    bool fresh = keepFresh || !lActive[k];
    if (fresh) lStart[k] = animMs;
    lActive[k] = true;
    uint8_t *buf = scBuf + (size_t)k * NUM_LEDS * 3;
    curX = scLX[k]; curY = scLY[k];
    if (L.kind == 1) {
      if (!layerAnimOk(L.src)) continue;
      memcpy(fb, buf, NUM_LEDS * 3);                    // eigen beeld terug (sporen, deeltjes)
      memcpy(optVal, L.val, NOPT); optMask = L.mask; optMode = L.src;
      animFresh = fresh; layerMode = true; layerPushed = false;
      runAnim(L.src);
      layerMode = false;
      memcpy(buf, fb, NUM_LEDS * 3);
      if (!layerPushed) continue;
    } else renderEffect(L, k, buf, (animMs - lStart[k]) / 1000.0f, fresh);
    compositeLayer(L, buf, f);
    scLayersUsed++;
  }
  curX = animX; curY = animY;
  memcpy(optVal, keepVal, NOPT); optMask = keepMask; optMode = keepMode;
  animFresh = keepFresh;
  memcpy(fb, scOut, NUM_LEDS * 3);
  fbPush();
}
