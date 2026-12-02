// Demo's in de firmware: opslag (profielregels "prog="), afspelen (modus MODE_PROG, als
// onderdeel van een show, in een tijdvak), de hooks van programs.h en het tekenen van de
// bovenlagen (kleur / effect / uit) en de helderheid bovenop het beeld.
//
// Ingevoegd na runAnim/setMode en vóór profiles.h (die gebruikt progsReset, progProfileLine,
// progsProfileText). De webaanroepen staan in prog_web.h.
//
// Basis: wat het laatste play/scene/show-statement zette, getekend met de bestaande code
// (runAnim, animScene, de show). "play M S g=G" wordt een scène met één animatielaag
// (progScene). Daarna komen in doShow() de bovenlagen (progPost) en de helderheid.
#pragma once

struct ProgDef {
  char name[17];
  String code;              // opgeslagen vorm: newlines zijn ';'
  bool ok;                  // vorm klopt (niet-strenge controle bij het laden)
  bool endless;             // speelt nooit vanzelf af (forever / alleen ontap)
};
static ProgDef progs[MAX_PROGS];
static uint8_t numProgs = 0;

static Program progCur;                  // de demo die nu speelt
static PVm progVm;
// progRun en progFadeMul staan bovenin KerstmanLeds.ino (nodig in doShow)
static int8_t  progIdx = -1;             // spelende demo: nummer, -2 = niet-opgeslagen test, -1 = geen
static char    progName[17] = "";
static int8_t  progLastIdx = -1;         // voor setMode(MODE_PROG) zonder iets klaar (opstarten, tijdvak)
static bool    progPending = false;      // progCur is net klaargezet door progPlay()
static int8_t  progPendIdx = -1;
static char    progPendName[17] = "";
static bool    progInShow = false;       // demo speelt als onderdeel van een show
static bool    progFromSlot = false;     // gestart door een tijdvak: begint opnieuw als hij klaar is
static uint8_t progPrevMode = 6;         // na "stop" terug naar ...

// basis
static uint8_t progBKind = PB_NONE, progBIdx = 0, progBGroup = 255;
// overgang "via zwart": eerst uitdoven, dan wisselen, dan opkomen
static uint8_t  progFadeState = 0;       // 0 geen, 1 uit, 2 in
static uint32_t progFadeT0 = 0, progFadeMs = 1000;
static ProgBase progFadeNext;
// bovenlagen: per vak de starttijd (animMs) en een eigen buffer voor de rijder (staartjes)
static uint32_t progOvlT0[PROG_MAX_OVL];
static uint8_t *progRiderBuf[PROG_MAX_OVL];

// ---------------------------------------------------------------- tekst
// Editor-tekst -> opgeslagen vorm: \r weg, tab = spatie, ';' in commentaar wordt ',', newline = ';'
static String progStoreForm(const String &t) {
  String o; o.reserve(t.length());
  bool com = false;
  for (size_t k = 0; k < t.length(); k++) {
    char c = t[k];
    if (c == '\r') continue;
    if (c == '\n') { com = false; o += ';'; continue; }
    if (c == '\t') c = ' ';
    if ((uint8_t)c < 32) continue;
    if (c == '#') com = true;
    if (com && c == ';') c = ',';
    o += c;
  }
  while (o.endsWith(";") || o.endsWith(" ")) o.remove(o.length() - 1);
  return o;
}
// Opgeslagen vorm -> editor-tekst
static String progEditForm(const String &s) { String t = s; t.replace(';', '\n'); return t; }

// JSON-tekst (zonder aanhalingstekens eromheen); nl: ';' wordt \n
static String progJson(const String &s, bool nl) {
  String o; o.reserve(s.length() + 16);
  for (size_t k = 0; k < s.length(); k++) {
    char c = s[k];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (nl && c == ';') o += "\\n";
    else if (c == '\n') o += "\\n";
    else if ((uint8_t)c >= 32) o += c;
  }
  return o;
}

// Controleren (strikt: met de groepen/scènes/... van dit ontwerp). Geeft "" of de foutmelding.
static String progCheck(const String &src, bool strict, bool *endless = nullptr) {
  Program *p = (Program *)malloc(sizeof(Program));
  if (!p) return "te weinig geheugen om de demo te controleren";
  char err[PROG_ERR_LEN];
  bool ok = progCompile(src.c_str(), src.length(), *p, err, strict);
  if (ok && endless) *endless = p->endless;
  free(p);
  return ok ? String() : String(err);
}

// ---------------------------------------------------------------- profiel
static void progAbort();
static void progsReset() { progAbort(); numProgs = 0; progLastIdx = -1; for (auto &p : progs) p.code = String(); }

// "prog=<naam>|<tekst>" (true = verwerkt)
static bool progProfileLine(const String &line) {
  if (!line.startsWith("prog=")) return false;
  if (numProgs >= MAX_PROGS) return true;
  int bar = line.indexOf('|', 5);
  ProgDef &P = progs[numProgs];
  cleanName(P.name, sizeof(P.name), bar < 0 ? String() : line.substring(5, bar), "Demo");
  P.code = bar < 0 ? String() : line.substring(bar + 1);
  bool endless = false;
  P.ok = progCheck(P.code, false, &endless).length() == 0;
  P.endless = endless;
  numProgs++;
  return true;
}
static String progsProfileText() {
  String s;
  for (uint8_t k = 0; k < numProgs; k++) { s += "prog="; s += progs[k].name; s += '|'; s += progs[k].code; s += '\n'; }
  return s;
}
// Voor GET /api/design
static String progsJson() {
  String j = "[";
  for (uint8_t k = 0; k < numProgs; k++) {
    if (k) j += ',';
    j += "{\"i\":" + String(k) + ",\"name\":\"" + progs[k].name + "\",\"code\":\"" + progJson(progs[k].code, true) +
         "\",\"ok\":" + (progs[k].ok ? "true" : "false") + ",\"endless\":" + (progs[k].endless ? "true" : "false") + "}";
  }
  return j + "]";
}

// ---------------------------------------------------------------- hooks voor programs.h
static bool progNameEq(const char *a, const char *b, uint8_t len) {      // hoofdletters tellen niet, '_' = spatie
  for (uint8_t k = 0; k < len; k++) {
    char x = b[k], y = a[k];
    if (!y) return false;
    if (x == '_') x = ' ';
    if (tolower((unsigned char)x) != tolower((unsigned char)y)) return false;
  }
  return a[len] == 0;
}
int progHostName(uint8_t kind, const char *name, uint8_t len) {
  switch (kind) {
    case PK_MODE: for (uint8_t m = 0; m < NUM_MODES; m++) if (progNameEq(MODE_NAMES[m], name, len)) return m; break;
    case PK_SCENE: for (uint8_t s = 0; s < numScenes; s++) if (progNameEq(scenes[s].name, name, len)) return s; break;
    case PK_SHOW: for (uint8_t s = 0; s < numShows; s++) if (progNameEq(shows[s].name, name, len)) return s; break;
    case PK_GROUP: for (uint8_t g = 0; g < numGroups; g++) if (progNameEq(groups[g].name, name, len)) return g; break;
  }
  return -1;
}
static bool progModeOk(uint8_t m) { return m < NUM_MODES && m != 1 && m != MODE_SHOW && m != MODE_SCENE && modeAvailable(m); }
bool progHostValid(uint8_t kind, int v) {
  switch (kind) {
    case PK_MODE: return progModeOk(v);
    case PK_SCENE: return v < numScenes;
    case PK_SHOW: return v < numShows;
    case PK_GROUP: return v < numGroups;
  }
  return false;
}
uint32_t progHostSceneMs(uint8_t s) {
  if (s >= numScenes) return 0;
  if (!scenes[s].cycle) return 10000;                 // scène zonder tijdlijn: 10 s
  return scenes[s].cycle * 100UL * 100 / max<uint16_t>(animSpeed, 1);   // scènes lopen op de animatiesnelheid
}
uint32_t progHostRandom() { return esp_random(); }
bool progHostClock(uint8_t &wday, uint8_t &month, uint16_t &minute) {
  struct tm t;
  if (!getLocalTime(&t, 0)) return false;
  wday = t.tm_wday; month = t.tm_mon + 1; minute = t.tm_hour * 60 + t.tm_min;
  return true;
}

// Basis meteen wisselen
static void progApplyBase(const ProgBase &b) {
  switch (b.kind) {
    case PB_ANIM: {
      if (!progModeOk(b.idx)) return;
      progBKind = PB_ANIM; progBIdx = b.idx;
      progBGroup = (b.group < numGroups && layerAnimOk(b.idx)) ? b.group : 255;
      if (b.opts) { memcpy(optVal, b.opts, NOPT); optMask = b.mask; optMode = b.idx; }
      else loadOpts(b.idx);
      if (progBGroup != 255) {                         // als scène met één laag op die groep
        memset(&progScene, 0, sizeof(progScene));
        strcpy(progScene.name, "Demo");
        progScene.nl = 1;
        Layer &L = progScene.l[0];
        L.kind = 1; L.src = b.idx; L.group = progBGroup; L.blend = BL_REPLACE; L.bright = 255;
        memcpy(L.val, optVal, NOPT); L.mask = optMask;
        sceneInvalidate();
      }
      playMode = b.idx;
      break;
    }
    case PB_SCENE:
      if (b.idx >= numScenes) return;
      progBKind = PB_SCENE; progBIdx = b.idx;
      sceneInvalidate();
      playMode = MODE_SCENE;
      break;
    case PB_SHOW:
      if (b.idx >= numShows || progInShow) return;     // geen show in een show
      progBKind = PB_SHOW; progBIdx = b.idx;
      showFadeMul = 255; showRestart = true;          // show in een demo begint altijd vooraan
      break;
    default: return;
  }
  animFresh = true;
  playSince = millis();
}

void progHostBase(const ProgBase &b) {
  if (b.trans == 1 && b.transMs) {                    // via zwart: eerst uitdoven
    progFadeNext = b;
    if (progFadeState != 1) { progFadeState = 1; progFadeT0 = millis(); }
    progFadeMs = b.transMs;
    return;
  }
  progFadeState = 0; progFadeMul = 255;
  if (b.trans == 2 && b.transMs) xfStart(b.transMs); // mengen: laatste beeld vloeit over
  progApplyBase(b);
}

// ---------------------------------------------------------------- starten / stoppen
static void progFreeRiders() { for (auto &p : progRiderBuf) { free(p); p = nullptr; } }

static void progStartVm() {
  progVmStart(progVm, &progCur, millis());
  progRun = true;
  progBKind = PB_NONE; progBGroup = 255;
  progFadeState = 0; progFadeMul = 255;
  progFreeRiders();
}

// Een lopende demo stoppen, zonder iets terug te zetten (iemand kiest iets anders)
static void progAbort() {
  if (!progRun) return;
  progRun = false; progInShow = false; progFromSlot = false;
  progFadeState = 0; progFadeMul = 255;
  progVm.done = 1;
  progIdx = -1; progName[0] = 0;
  progFreeRiders();
  if (curScene == PROG_SCENE) curScene = -1;
}

// Opgeslagen demo i in progCur zetten (niet streng: onbekende verwijzingen worden overgeslagen)
static bool progLoad(uint8_t i) {
  if (i >= numProgs) return false;
  return progCompile(progs[i].code.c_str(), progs[i].code.length(), progCur, nullptr, false);
}

// setMode(MODE_PROG): is er iets om te spelen? (anders kiest setMode modus 6)
static bool progPrepare() {
  if (progPending) { progPending = false; progIdx = progPendIdx; strcpy(progName, progPendName); return true; }
  if (progLastIdx >= 0 && progLastIdx < numProgs && progLoad(progLastIdx)) {
    progIdx = progLastIdx; strcpy(progName, progs[progLastIdx].name);
    return true;
  }
  return false;
}
static void progBegin() { int8_t i = progIdx; char nm[17]; strcpy(nm, progName); progStartVm(); progIdx = i; strcpy(progName, nm); }

// Demo afspelen als modus: opgeslagen (i >= 0) of de tekst code (test; i mag dan het nummer zijn dat bewerkt wordt)
static String progPlay(int i, const String *code, const String &name, bool save) {
  if (!code && (i < 0 || i >= numProgs)) return "die demo bestaat niet";
  const String &src = code ? *code : progs[i].code;
  Program *p = (Program *)malloc(sizeof(Program));
  if (!p) return "te weinig geheugen";
  char err[PROG_ERR_LEN];
  bool ok = progCompile(src.c_str(), src.length(), *p, err, true);
  if (!ok) { free(p); return err; }
  if (mode != MODE_PROG) {                             // waar we na "stop" naar terug gaan
    progPrevMode = mode;
    if (mode == 1 || (mode >= NUM_MODES && mode != MODE_TEST) || (mode == MODE_SCENE && curScene == PREVIEW_SCENE)) progPrevMode = 6;
  }
  memcpy(&progCur, p, sizeof(Program));
  free(p);
  bool stored = !code && i >= 0;
  progPendIdx = (i >= 0 && i < numProgs) ? i : -2;
  if (code && name.length()) cleanName(progPendName, sizeof(progPendName), name, "Test");
  else if (progPendIdx >= 0) strcpy(progPendName, progs[progPendIdx].name);
  else strcpy(progPendName, "Test");
  progPending = true;
  progLastIdx = stored ? i : -1;
  setMode(MODE_PROG, save);
  if (save) prefs.putUChar("prog", stored ? i : 255);
  LOG("demo: %s\n", progName);
  return "";
}

// Klaar of "stop": terug naar wat er ervoor speelde (in een tijdvak: opnieuw beginnen)
static void progStopRestore() {
  if (peekOn) { peekRestore("demo klaar"); return; }   // demo speelde "even": terug naar wat er was
  uint8_t m = progPrevMode;
  if (m == MODE_PROG || !(m < NUM_MODES || m == MODE_TEST)) m = 6;   // testpatroon: daar terug
  setMode(m, false);                                   // stopt de demo
  LOG("demo klaar: terug naar modus %u\n", m);
}

// Als showonderdeel (show-sleutel PROG_KEY + i)
static bool progKeyPlayable(uint8_t i) { return i < numProgs && progs[i].ok && !(progRun && !progInShow); }
static bool progEndlessIdx(uint8_t i) { return i >= numProgs || progs[i].endless; }
static bool progInShowActive() { return progRun && progInShow; }
static bool progInShowDone() { return progRun && progInShow && progVmDone(progVm); }
static bool progStartInShow(uint8_t i) {
  progAbort();
  if (!progLoad(i)) return false;
  progStartVm();
  progInShow = true; progIdx = i; strcpy(progName, progs[i].name);
  return true;
}

// Tijdvak "p<i>"
static void progStartFromSlot(uint8_t i) {
  progLastIdx = i;
  if (mode != MODE_PROG) progPrevMode = mode;
  setMode(MODE_PROG, false);
  progFromSlot = progRun;
}

// /api/tap
static void progTap() {
  if (progRun && progVmTap(progVm, millis())) LOG("demo: tik\n");
}

// Statusbalk: d = 1 volgende, -1 vorige onderdeel; to >= 0: naar blok to. Geeft false als er geen demo loopt.
static bool progNav(int d, int to) {
  if (!progRun || progVmDone(progVm) || to > 254) return false;
  uint32_t now = millis();
  if (to >= 0) progVmGoto(progVm, now, (uint8_t)to);
  else if (d < 0) progVmPrev(progVm, now);
  else progVmNext(progVm, now);
  LOG("demo: %s\n", to >= 0 ? "naar blok" : d < 0 ? "vorige" : "volgende");
  return true;
}
// Onderdelen van de lopende demo voor "Ga naar": [[blok, soort, nummer, tienden s], ...]
static String progPartsJson() {
  if (!progRun) return "{\"parts\":[]}";
  uint8_t id[64], op[64], a[64]; int16_t v[64];
  uint8_t n = progVmParts(progVm, id, op, a, v, 64);
  String j = "{\"prog\":" + String(progIdx) + ",\"name\":\"" + progName + "\",\"parts\":[";
  for (uint8_t k = 0; k < n; k++) {
    if (k) j += ',';
    const char *kind = op[k] == PO_PLAY ? "anim" : op[k] == PO_SCENE ? "scene" : "show";
    j += "[" + String(id[k]) + ",\"" + kind + "\"," + String(a[k]) + "," + String(v[k]) + "]";
  }
  return j + "]}";
}

// ---------------------------------------------------------------- tekenen
// runAnim(MODE_PROG): VM een stap, overgang, en dan de basis tekenen (bovenlagen: progPost in doShow)
static void progFrame() {
  if (!progRun) { runAnim(6); return; }
  progVmTick(progVm, millis());
  if (progFadeState == 1) {
    uint32_t e = millis() - progFadeT0;
    if (e >= progFadeMs) { progFadeState = 2; progFadeT0 = millis(); progFadeMul = 0; progApplyBase(progFadeNext); }
    else progFadeMul = 255 - e * 255 / progFadeMs;
  } else if (progFadeState == 2) {
    uint32_t e = millis() - progFadeT0;
    if (e >= progFadeMs) { progFadeState = 0; progFadeMul = 255; } else progFadeMul = e * 255 / progFadeMs;
  }
  if (progVmDone(progVm) && !progInShow && mode == MODE_PROG) {
    if (progFromSlot) { int8_t i = progIdx; char nm[17]; strcpy(nm, progName); progStartVm(); progIdx = i; strcpy(progName, nm); progFromSlot = true; }
    else { progStopRestore(); if (mode != MODE_PROG) runAnim(mode); return; }   // meteen het eerste beeld (animFresh)
  }
  switch (progBKind) {
    case PB_ANIM:
      if (progBGroup == 255) runAnim(progBIdx);
      else { int8_t keep = curScene; curScene = PROG_SCENE; animScene(); curScene = keep; }
      break;
    case PB_SCENE: { int8_t keep = curScene; curScene = progBIdx; animScene(); curScene = keep; break; }
    case PB_SHOW: { int8_t keep = curShow; curShow = progBIdx; runAnim(MODE_SHOW); curShow = keep; break; }
    default: runAnim(6);
  }
}

// rrggbb -> tint/verzadiging (0..255) en sterkte (0..255) voor de effectcode
static void progRgbToHsv(uint32_t rgb, uint8_t &h, uint8_t &s, uint8_t &v) {
  int r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255;
  int mx = max(r, max(g, b)), mn = min(r, min(g, b)), d = mx - mn;
  v = mx; s = mx ? d * 255 / mx : 0;
  float hh = 0;
  if (d) {
    if (mx == r) hh = (float)(g - b) / d; else if (mx == g) hh = 2 + (float)(b - r) / d; else hh = 4 + (float)(r - g) / d;
    hh /= 6; if (hh < 0) hh += 1;
  }
  h = (uint8_t)(hh * 256) ;
}

// In doShow(), vóór het versturen: bovenlagen in volgorde, dan de helderheid. Werkt op de
// pixelbuffer (gamma en helderheid zitten er al in): via setPixelColor met gamma8.
static void progPost() {
  if (!progRun || (mode != MODE_PROG && mode != MODE_SHOW)) return;
  uint8_t order[PROG_MAX_OVL], n = 0;
  for (uint8_t k = 0; k < PROG_MAX_OVL; k++) {
    if (!progVm.ovl[k].kind) { if (progRiderBuf[k]) { free(progRiderBuf[k]); progRiderBuf[k] = nullptr; } continue; }
    uint8_t j = n++;
    while (j && progVm.ovl[order[j - 1]].seq > progVm.ovl[k].seq) { order[j] = order[j - 1]; j--; }
    order[j] = k;
  }
  for (uint8_t q = 0; q < n; q++) {
    uint8_t k = order[q];
    ProgOvl &o = progVm.ovl[k];
    if (o.g != 255 && o.g >= numGroups) continue;      // groep bestaat niet (meer)
    bool all = o.g == 255;
    bool fresh = o.fresh;
    o.fresh = 0;
    if (o.kind != OV_FX) {
      uint8_t r = o.kind == OV_OFF ? 0 : strip.gamma8((o.rgb >> 16) & 255), g = o.kind == OV_OFF ? 0 : strip.gamma8((o.rgb >> 8) & 255),
              b = o.kind == OV_OFF ? 0 : strip.gamma8(o.rgb & 255);
      for (uint16_t i = 0; i < NUM_LEDS; i++) if (all || inGroup(o.g, i)) strip.setPixelColor(i, r, g, b);
      continue;
    }
    Layer L; memset(&L, 0, sizeof(L));
    L.kind = 0; L.src = o.fx < NUM_FX ? o.fx : FX_SOLID; L.group = o.g; L.blend = BL_REPLACE; L.bright = 255;
    uint8_t h, s, v; progRgbToHsv(o.rgb, h, s, v);
    L.val[0] = h; L.val[1] = s; L.val[2] = o.speed * 255 / 100; L.val[3] = o.size * 255 / 100;
    L.val[4] = o.dir; L.val[5] = o.src;
    uint8_t *buf = (uint8_t *)scOut;                   // scOut is vrij: de scène is al klaar met mengen
    if (L.src == FX_RIDER) {
      if (!progRiderBuf[k]) { progRiderBuf[k] = (uint8_t *)malloc((size_t)NUM_LEDS * 3); fresh = true; }
      if (!progRiderBuf[k]) continue;
      buf = progRiderBuf[k];
    } else if (progRiderBuf[k]) { free(progRiderBuf[k]); progRiderBuf[k] = nullptr; }
    if (fresh) progOvlT0[k] = animMs;
    renderEffect(L, MAX_LAYERS + k, buf, (animMs - progOvlT0[k]) / 1000.0f, fresh);
    uint16_t sc = o.src == 0 ? v + 1 : 256;            // eigen kleur: ook de sterkte van rrggbb
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      if (!all && !inGroup(o.g, i)) continue;
      const uint8_t *p = buf + i * 3;
      strip.setPixelColor(i, strip.gamma8((p[0] * sc) >> 8), strip.gamma8((p[1] * sc) >> 8), strip.gamma8((p[2] * sc) >> 8));
    }
  }
  if (progVm.bright < 100) {
    uint8_t *px = strip.getPixels();
    uint32_t n3 = (uint32_t)NUM_LEDS * 3, f = progVm.bright * 256 / 100;
    if (px) for (uint32_t k = 0; k < n3; k++) px[k] = (px[k] * f) >> 8;
  }
}

// ---------------------------------------------------------------- status
static String progStatusJson() {
  bool on = progRun;
  String j = ",\"prog\":" + String(on ? progIdx : -1) + ",\"prog_name\":\"" + (on ? progName : "") + "\",\"prog_at\":[";
  if (on) {
    uint8_t ids[2 * PROG_MAX_THREADS];
    uint8_t n = progVmAt(progVm, ids, sizeof(ids));
    for (uint8_t k = 0; k < n; k++) { if (k) j += ','; j += ids[k]; }
  }
  char info[64] = "";
  if (on) progVmInfo(progVm, info, sizeof(info));
  return j + "],\"prog_info\":\"" + progJson(info, false) + "\"";
}

// ---------------------------------------------------------------- groepen verschoven
// Groepen zijn verwijderd of verplaatst: map[oud] = nieuw nummer (255 = verwijderd), nOld = aantal
// groepen ervoor. Groepnummers in de opgeslagen demo's gaan mee; namen werken toch al. Een nummer van
// een verwijderde groep wordt de oude naam (die bestaat niet meer: "controleren" meldt het duidelijk
// en afspelen slaat hem over, net als een naam die niet meer bestaat). Gaat dat niet (naam is een
// getal of bestaat nog bij een andere groep), dan "alle". De lopende demo gaat ook mee.
static void progsGroupMap(const uint8_t *map, uint8_t nOld, const char *goneName) {
  char rbuf[MAX_GROUPS][18];
  const char *repl[MAX_GROUPS];
  if (nOld > MAX_GROUPS) nOld = MAX_GROUPS;
  bool any = false;
  for (uint8_t g = 0; g < nOld; g++) {
    repl[g] = nullptr;
    if (map[g] == g) continue;
    any = true;
    if (map[g] != 255) { snprintf(rbuf[g], sizeof(rbuf[g]), "%u", map[g]); repl[g] = rbuf[g]; continue; }
    const char *nm = goneName ? goneName : "";
    size_t L = strlen(nm); bool digits = L > 0;
    for (size_t k = 0; k < L && k < 17; k++) { rbuf[g][k] = nm[k] == ' ' ? '_' : nm[k]; if (!isdigit((unsigned char)nm[k])) digits = false; }
    rbuf[g][L < 17 ? L : 17] = 0;
    bool clash = !L || digits || progHostName(PK_GROUP, rbuf[g], strlen(rbuf[g])) >= 0;
    repl[g] = clash ? "alle" : rbuf[g];
  }
  if (!any) return;
  for (uint8_t k = 0; k < numProgs; k++) {
    ProgDef &P = progs[k];
    int n = progRemapGroupText(P.code.c_str(), P.code.length(), repl, nOld, nullptr, 0);
    char *buf = (char *)malloc(n + 1);
    if (!buf) continue;
    progRemapGroupText(P.code.c_str(), P.code.length(), repl, nOld, buf, n + 1);
    P.code = String(buf);
    free(buf);
    bool endless = false;
    P.ok = progCheck(P.code, false, &endless).length() == 0;
    P.endless = endless;
  }
  progRemapGroupNodes(progCur, progVm, map, nOld);
  if (progBGroup < nOld) progBGroup = map[progBGroup];
  if (progFadeNext.group < nOld) progFadeNext.group = map[progFadeNext.group];
  for (uint8_t k = 0; k < progScene.nl; k++) {
    uint8_t &g = progScene.l[k].group;
    if (g < nOld) g = map[g];
  }
}

// ---------------------------------------------------------------- verwijderen
// Demo i is weg: show-onderdelen en tijdvakken bijwerken
static void progRemoved(uint8_t i) {
  for (uint8_t s = 0; s < numShows; s++) {
    ShowDef &sh = shows[s]; uint8_t n = 0;
    for (uint8_t k = 0; k < sh.n; k++) {
      ShowItem it = sh.it[k];
      if (it.key == PROG_KEY + i) continue;
      if (it.key > PROG_KEY + i && it.key < PROG_KEY + MAX_PROGS) it.key--;
      sh.it[n++] = it;
    }
    sh.n = n;
  }
  uint8_t n = 0;
  for (uint8_t k = 0; k < numSlots; k++) {
    Slot s = slots[k];
    if (s.show & SLOT_PROG) {
      uint8_t p = s.show & ~SLOT_PROG;
      if (p == i) continue;
      if (p > i) s.show = SLOT_PROG | (p - 1);
    }
    slots[n++] = s;
  }
  numSlots = n;
  startupItemRemoved(PROG_KEY, MAX_PROGS, i);          // "bij opstarten" (shows.h)
  if (progLastIdx == i) progLastIdx = -1; else if (progLastIdx > i) progLastIdx--;
  if (progRun && progIdx > i) progIdx--;
}
