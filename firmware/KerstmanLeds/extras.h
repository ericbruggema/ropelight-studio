// Extra's: volledige back-up, scènes/shows delen, kaart aanpassen en het webwachtwoord.
// Zie ONTWERP.md. Ingevoegd na debug.h en profiles.h (gebruikt backupText/restoreText,
// profileText, writeFileSafe, activateProfile, designJson, fieldN, layersFromText, ...).
//
// Aansluiten in KerstmanLeds.ino:
//   setupWeb():    setupExtrasWeb() als ALLEREERSTE regel (zet ook de wachtwoord-middleware)
//   loop():        extrasTick()
//   handleSerial(): else if (extrasSerialCommand(line)) {}
//   sendJsonStatus(): + extrasStatusJson() vlak voor de afsluitende "}"
//   /api/update upload-lambda: if (!extrasAuthOk()) return;  als eerste regel
#pragma once

// Regels van een tekst doorlopen (lege regels overslaan)
template <typename F> static void forLines(const String &t, F fn) {
  int pos = 0;
  while (pos < (int)t.length()) {
    int e = t.indexOf('\n', pos); if (e < 0) e = t.length();
    String line = t.substring(pos, e); line.trim(); pos = e + 1;
    if (line.length()) fn(line);
  }
}

// ================================================================ wachtwoord
#define WEB_USER "ropelight"
#define WEBPASS_MAX 32

static String webPass;                    // leeg = geen wachtwoord

// Mag dit verzoek erdoor? Zonder wachtwoord altijd; in de eigen setup-hotspot ook (wifi-wizard),
// maar alleen voor wie via die hotspot binnenkomt (de hotspot blijft soms aan naast het thuisnetwerk).
static bool extrasAuthOk() {
  if (!webPass.length()) return true;
  if (apStarted && server.client().localIP() == WiFi.softAPIP()) return true;
  return server.authenticate(WEB_USER, webPass.c_str());
}

static bool webPassValid(const String &p) {
  if (p.length() > WEBPASS_MAX) return false;
  for (char c : p) if ((uint8_t)c < 32 || (uint8_t)c > 126) return false;   // alleen gewone tekens
  return true;
}

String extrasStatusJson() { return String(",\"auth\":") + (webPass.length() ? "true" : "false"); }

bool extrasSerialCommand(const String &cmd) {
  if (cmd == "wachtwoord wissen") {
    prefs.remove("webpass");
    webPass = "";
    LOG("webwachtwoord gewist: de pagina is weer open\n");
    return true;
  }
  return false;
}

// ================================================================ kaart: één led verplaatsen (uitgesteld herberekenen)
// rebuildGeometry() is traag (buren zoeken = O(n²)): bij slepen hooguit eens per ~1,5 s.
#define MAP_DIRTY_MS 1500
static bool mapDirty = false;
static uint32_t mapDirtySince = 0;

static void mapFlush() {
  if (!mapDirty) return;
  mapDirty = false;
  rebuildGeometry(); sceneInvalidate(); animFresh = true;
  saveActiveProfile();
}

void extrasTick() {
  if (mapDirty && millis() - mapDirtySince >= MAP_DIRTY_MS) mapFlush();
}

// ================================================================ kaart: spiegelen / draaien
// Spiegelen: binnen het eigen kader (min..max). Draaien: rond het midden, daarna passend
// in 0..255 met dezelfde verhouding (gecentreerd).
static String mapTransform(const String &op) {
  if (!haveMap) return "geen kaart";
  uint16_t n = NUM_LEDS;
  if (!n) return "geen leds";
  uint8_t x0 = 255, x1 = 0, y0 = 255, y1 = 0;
  for (uint16_t i = 0; i < n; i++) { x0 = min(x0, mapX[i]); x1 = max(x1, mapX[i]); y0 = min(y0, mapY[i]); y1 = max(y1, mapY[i]); }
  if (op == "flipx") { for (uint16_t i = 0; i < n; i++) mapX[i] = x0 + x1 - mapX[i]; return ""; }
  if (op == "flipy") { for (uint16_t i = 0; i < n; i++) mapY[i] = y0 + y1 - mapY[i]; return ""; }
  bool cw = op == "rot90";
  if (!cw && op != "rot270") return "onbekende bewerking (flipx, flipy, rot90 of rot270)";
  int w = x1 - x0, h = y1 - y0;            // na draaien: breedte h, hoogte w
  int nw = h, nh = w, big = max(nw, nh);
  float s = big ? 255.0f / big : 0;
  float ox = (255 - nw * s) / 2, oy = (255 - nh * s) / 2;
  for (uint16_t i = 0; i < n; i++) {
    int dx = mapX[i] - x0, dy = mapY[i] - y0, nx, ny;
    if (cw) { nx = h - dy; ny = dx; }       // rechtsom (y wijst omlaag)
    else    { nx = dy; ny = w - dx; }       // linksom
    mapX[i] = constrain(lroundf(ox + nx * s), 0, 255);
    mapY[i] = constrain(lroundf(oy + ny * s), 0, 255);
  }
  return "";
}

// ================================================================ volledige back-up
#define FULL_BACKUP_HDR "# Kerstman volledige back-up"
#define PROF_SECTION    "### profiel "

static void sendFullBackup() {
  mapFlush();                               // nog niet opgeslagen led-verplaatsing eerst bewaren
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Content-Disposition", "attachment; filename=\"kerstman-volledig.txt\"");
  server.send(200, "text/plain", "");
  String s = String(FULL_BACKUP_HDR) + " " + FW_VERSION + "\n" + backupText();
  if (s.indexOf("\nu8 prof ") < 0)          // welk profiel actief is (staat niet in de gewone back-up)
    s += "u8 prof " + String(prefs.getUChar("prof", profIdx < MAX_PROFILES ? profIdx : 0)) + "\n";
  server.sendContent(s);
  static char buf[1024];
  for (uint8_t i = 0; i < MAX_PROFILES; i++) {
    if (!profileExists(i)) continue;
    server.sendContent(PROF_SECTION + String(i) + "\n");
    char last = '\n';
    if (i == profIdx) {                      // actief profiel: zoals het nu in het geheugen staat
      String t = profileText();
      if (t.length()) last = t[t.length() - 1];
      server.sendContent(t);
    } else {
      File f = LittleFS.open(profPath(i), "r");
      while (f && f.available()) {
        size_t r = f.readBytes(buf, sizeof(buf));
        if (!r) break;
        last = buf[r - 1];
        server.sendContent(buf, r);
      }
      if (f) f.close();
    }
    if (last != '\n') server.sendContent("\n");
  }
  server.sendContent("");                   // einde (chunked)
}

// Een profielblok uit de back-up ("### profiel N\n<bestand>"). Geeft "" of een foutmelding.
static String checkProfileSection(const String &sec, int &idx, String &text) {
  int e = sec.indexOf('\n');
  String head = sec.substring(0, e < 0 ? sec.length() : e); head.trim();
  idx = head.substring(strlen(PROF_SECTION)).toInt();
  String num = head.substring(strlen(PROF_SECTION)); num.trim();
  if (!num.length() || idx < 0 || idx >= MAX_PROFILES || String(idx) != num) return "ongeldig profielnummer '" + num + "'";
  text = e < 0 ? String("") : sec.substring(e + 1);
  String name; uint16_t leds; uint8_t pin;
  if (!profileHeader(text, name, leds, pin)) return "profiel " + String(idx) + " is geen geldig profiel";
  if (!pinOk(pin)) return "profiel " + String(idx) + ": " PIN_RULE;
  return "";
}

// Instellingen uit NVS opnieuw inlezen (zoals bij opstarten), zonder herstart
static void reloadSettings() {
  setBrightness(prefs.getUChar("bright", 50));
  animSpeed = prefs.getUShort("speed", 100);
  accentHue = prefs.getUShort("hue", 0);
  showSeconds = prefs.getUShort("show_s", 60);
  showRandom = prefs.getBool("showrand", false);
  showOrderLen = prefs.getBytes("showorder", showOrder, sizeof(showOrder));
  showMask = prefs.getULong64("showmask", defaultShowMask());
  refreshCountdownOpts();
  schedEnabled = prefs.getBool("sched", false);
  newYearAuto = prefs.getBool("newyear", true);
  schedOn = prefs.getUShort("sched_on", 17 * 60);
  schedOff = prefs.getUShort("sched_off", 23 * 60);
}

static void restoreFullBackup() {
  const String &body = server.arg("plain");
  if (!body.startsWith(FULL_BACKUP_HDR)) { server.send(400, "text/plain", "geen volledige back-up (kopregel '" FULL_BACKUP_HDR "' ontbreekt)"); return; }
  if (!fsOk) { server.send(500, "text/plain", "flashgeheugen (LittleFS) werkt niet"); return; }
  const String mark = String("\n") + PROF_SECTION;
  int first = body.indexOf(mark);
  // ronde 1: alles controleren, nog niets schrijven
  int count = 0;
  for (int p = first; p >= 0;) {
    int q = body.indexOf(mark, p + 1);
    int idx; String text;
    String err = checkProfileSection(body.substring(p + 1, q < 0 ? body.length() : q), idx, text);
    if (err.length()) { server.send(400, "text/plain", err + ", er is niets veranderd"); return; }
    count++;
    p = q;
  }
  // ronde 2: profielen schrijven (profielen die niet in de back-up staan blijven bestaan)
  mapDirty = false;
  for (int p = first; p >= 0;) {
    int q = body.indexOf(mark, p + 1);
    int idx; String text;
    checkProfileSection(body.substring(p + 1, q < 0 ? body.length() : q), idx, text);
    if (!writeFileSafe(profPath(idx), text)) { server.send(500, "text/plain", "profiel " + String(idx) + " opslaan mislukt"); return; }
    p = q;
  }
  // instellingen (wifi en webwachtwoord blijven zoals ze zijn)
  String set;                               // regels met de sleutel webpass niet doorgeven
  forLines(first < 0 ? body : body.substring(0, first), [&](const String &l) {
    if (l.indexOf(" webpass ") < 0) { set += l; set += '\n'; }
  });
  int n = restoreText(set);
  reloadSettings();
  uint8_t want = prefs.getUChar("prof", 0), keep = profIdx;
  String err = profileExists(want) ? activateProfile(want) : String("profiel " + String(want) + " bestaat niet");
  if (err.length()) {                       // lukt niet: het profiel van daarnet (opnieuw ingelezen) of 0
    if (keep < MAX_PROFILES && profileExists(keep)) activateProfile(keep);
    else if (profileExists(0)) activateProfile(0);
  }
  uint8_t m = prefs.getUChar("mode", 6);
  setMode(modeAvailable(m) ? m : 6, false);
  LOG("volledige back-up teruggezet: %d instellingen, %d profielen, actief %u\n", n, count, profIdx);
  if (err.length()) { server.send(500, "text/plain", "teruggezet, maar profiel activeren mislukte: " + err); return; }
  server.send(200, "text/plain", "ok");
}

// ================================================================ scènes en shows delen
// Groepsnamen meesturen: "groupnames=<idx>:<naam>,..." (namen bevatten geen : of , door cleanName)
static String groupNamesLine(const bool *used) {
  String s = "groupnames=";
  bool firstG = true;
  for (uint8_t g = 0; g < numGroups; g++) {
    if (!used[g]) continue;
    if (!firstG) s += ',';
    firstG = false;
    s += g; s += ':'; s += groups[g].name;
  }
  return s + "\n";
}
static void markSceneGroups(const Scene &sc, bool *used) {
  for (uint8_t k = 0; k < sc.nl; k++) if (sc.l[k].group < numGroups) used[sc.l[k].group] = true;
}
static String sceneLine(const Scene &sc) {
  String s = "scene="; s += sc.name; s += '|'; s += sc.cycle; s += '|'; s += sc.show ? '1' : '0'; s += '|';
  s += layersText(sc); s += '\n';
  return s;
}

// groupnames-regel -> tabel: groepnummer in het bestand -> groep hier (255 = alle leds)
static void parseGroupMap(const String &line, uint8_t *gmap) {
  for (int k = 0; k < 256; k++) gmap[k] = 255;
  int pos = 0;
  while (pos < (int)line.length()) {
    int c = line.indexOf(',', pos); if (c < 0) c = line.length();
    String part = line.substring(pos, c); pos = c + 1;
    int d = part.indexOf(':');
    if (d < 0) continue;
    int src = part.substring(0, d).toInt();
    if (src < 0 || src > 254) continue;
    char nm[17]; cleanName(nm, sizeof(nm), part.substring(d + 1), "");
    if (!nm[0]) continue;
    for (uint8_t g = 0; g < numGroups; g++) if (String(groups[g].name).equalsIgnoreCase(nm)) { gmap[src] = g; break; }
  }
}

// Eén "scene="-regel (zonder "scene=") inlezen met de groepstabel
static void parseSceneLine(const String &l, const uint8_t *gmap, Scene &sc) {
  sc = Scene{};
  cleanName(sc.name, sizeof(sc.name), fieldN(l, 0), "Scene");
  sc.cycle = constrain(fieldN(l, 1).toInt(), 0, 36000);
  sc.show = fieldN(l, 2).toInt() != 0;
  layersFromText(sc, fieldN(l, 3));
  for (uint8_t k = 0; k < sc.nl; k++) sc.l[k].group = gmap[sc.l[k].group];
}

static void sendSceneExport() {
  int i = server.arg("i").toInt();
  if (!server.hasArg("i") || i < 0 || i >= numScenes) { server.send(404, "text/plain", "bestaat niet"); return; }
  bool used[MAX_GROUPS] = {};
  markSceneGroups(scenes[i], used);
  String t = "# KerstmanLeds scene v1\n" + groupNamesLine(used) + sceneLine(scenes[i]);
  server.sendHeader("Content-Disposition", String("attachment; filename=\"scene-") + scenes[i].name + ".txt\"");
  server.send(200, "text/plain", t);
}

static void importScenes() {
  const String &body = server.arg("plain");
  uint8_t gmap[256];
  String gl;
  int nIn = 0;
  forLines(body, [&](const String &l) {
    if (l.startsWith("groupnames=")) gl = l.substring(11);
    else if (l.startsWith("scene=")) nIn++;
  });
  if (!nIn) { server.send(400, "text/plain", "geen scene= gevonden"); return; }
  if (numScenes + nIn > MAX_SCENES) { server.send(400, "text/plain", "maximaal " + String(MAX_SCENES) + " scènes: verwijder er eerst " + String(numScenes + nIn - MAX_SCENES)); return; }
  parseGroupMap(gl, gmap);
  forLines(body, [&](const String &l) {
    if (l.startsWith("scene=") && numScenes < MAX_SCENES) parseSceneLine(l.substring(6), gmap, scenes[numScenes++]);
  });
  sceneInvalidate();
  LOG("%d scène(s) geïmporteerd\n", nIn);
  designSaved();
}

// Demotekst voor export: groepen, scènes en shows die met een NUMMER genoemd worden, krijgen hun
// naam (spatie = '_'), zodat de demo in een ander ontwerp naar hetzelfde wijst. Volgt pLex in
// programs.h: woorden tussen spatie/;/{/}/newline, '#' aan het begin van een woord = commentaar.
// Naam alleen als die veilig terug te lezen is (niet leeg, geen cijfers, geen '_', niet "all").
static String progRefName(const char *nm) {
  String s(nm);
  bool digits = true;
  for (size_t k = 0; k < s.length(); k++) { char c = s[k]; if (c == '_') return ""; if (c < '0' || c > '9') digits = false; }
  if (!s.length() || digits || s.equalsIgnoreCase("all") || s.equalsIgnoreCase("alles") || s.equalsIgnoreCase("alle")) return "";
  s.replace(' ', '_');
  return s;
}
static String progRefByName(char kind, const String &w) {       // kind: 'g' groep, 'c' scène, 's' show
  if (!w.length() || w.length() > 3) return w;
  for (size_t k = 0; k < w.length(); k++) if (w[k] < '0' || w[k] > '9') return w;
  int v = w.toInt();
  String n;
  if (kind == 'g' && v < numGroups) n = progRefName(groups[v].name);
  else if (kind == 'c' && v < numScenes) n = progRefName(scenes[v].name);
  else if (kind == 's' && v < numShows) n = progRefName(shows[v].name);
  return n.length() ? n : w;
}
static String progCodeByName(const String &c) {
  String o; o.reserve(c.length() + 32);
  size_t i = 0, n = c.length();
  bool atStart = true;
  char kw = 0; int arg = 0;           // kw: p(lay) c(olor) u(ncolor) f(x) s(cene) h (show), 0 = anders
  auto delim = [](char ch) { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == ';' || ch == '{' || ch == '}'; };
  while (i < n) {
    char ch = c[i];
    if (ch == '#') { while (i < n && c[i] != '\n' && c[i] != ';') o += c[i++]; continue; }
    if (ch == ' ' || ch == '\t' || ch == '\r') { o += ch; i++; continue; }
    if (ch == '\n' || ch == ';' || ch == '{' || ch == '}') { o += ch; i++; atStart = true; continue; }
    size_t a = i;
    while (i < n && !delim(c[i])) i++;
    String w = c.substring(a, i);
    if (atStart) {
      atStart = false; arg = 0; kw = 0;
      if (w.equalsIgnoreCase("play")) kw = 'p';
      else if (w.equalsIgnoreCase("color")) kw = 'c';
      else if (w.equalsIgnoreCase("uncolor")) kw = 'u';
      else if (w.equalsIgnoreCase("fx")) kw = 'f';
      else if (w.equalsIgnoreCase("scene")) kw = 's';
      else if (w.equalsIgnoreCase("show")) kw = 'h';
      o += w; continue;
    }
    if (kw == 'p' && w.length() > 2 && (w[0] == 'g' || w[0] == 'G') && w[1] == '=') w = "g=" + progRefByName('g', w.substring(2));
    else if ((kw == 'c' || kw == 'u') && arg == 0) w = progRefByName('g', w);
    else if (kw == 'f' && arg == 1) w = progRefByName('g', w);
    else if (kw == 's' && arg == 0) w = progRefByName('c', w);
    else if (kw == 'h' && arg == 0) w = progRefByName('s', w);
    arg++;
    o += w;
  }
  return o;
}

// Show delen: "# KerstmanLeds show v1", groupnames=, scene=... (scène k = sleutel SCENE_KEY+k),
// prog=<naam>|<tekst> (demo k = sleutel PROG_KEY+k, tekst in opgeslagen vorm met namen i.p.v.
// nummers) en als laatste show=. Oudere firmware kent prog= hier niet en laat die regels en de
// demo-sleutels weg. Gestreamd: de demoteksten kunnen samen groot zijn.
static void sendShowExport() {
  int i = server.arg("i").toInt();
  if (!server.hasArg("i") || i < 0 || i >= numShows) { server.send(404, "text/plain", "bestaat niet"); return; }
  const ShowDef &sh = shows[i];
  int8_t newIdx[MAX_SCENES]; memset(newIdx, -1, sizeof(newIdx));
  int8_t newProg[MAX_PROGS]; memset(newProg, -1, sizeof(newProg));
  uint8_t order[MAX_SCENES], nSc = 0, porder[MAX_PROGS], nPr = 0;
  bool used[MAX_GROUPS] = {};
  String items;
  for (uint8_t k = 0; k < sh.n; k++) {
    uint8_t key = sh.it[k].key;
    if (key >= SCENE_KEY && key < SCENE_KEY + MAX_SCENES) {
      uint8_t s = key - SCENE_KEY;
      if (s >= numScenes) continue;
      if (newIdx[s] < 0) { newIdx[s] = nSc; order[nSc++] = s; markSceneGroups(scenes[s], used); }
      key = SCENE_KEY + newIdx[s];
    } else if (key >= PROG_KEY && key < PROG_KEY + MAX_PROGS) {
      uint8_t p = key - PROG_KEY;
      if (p >= numProgs) continue;
      if (newProg[p] < 0) { newProg[p] = nPr; porder[nPr++] = p; }
      key = PROG_KEY + newProg[p];
    } else if (key >= NUM_MODES) continue;  // NUM_MODES..139 (vrij) en onbekende sleutels vallen weg
    if (items.length()) items += ',';
    items += key; items += ':'; items += sh.it[k].secs;
  }
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Content-Disposition", String("attachment; filename=\"show-") + sh.name + ".txt\"");
  server.send(200, "text/plain", "");
  server.sendContent(String("# KerstmanLeds show v1\n") + groupNamesLine(used));
  for (uint8_t k = 0; k < nSc; k++) server.sendContent(sceneLine(scenes[order[k]]));
  for (uint8_t k = 0; k < nPr; k++) {
    const ProgDef &P = progs[porder[k]];
    server.sendContent(String("prog=") + P.name + '|');
    server.sendContent(progCodeByName(P.code));
    server.sendContent("\n");
  }
  String t = "show="; t += sh.name; t += '|'; t += sh.secs; t += '|'; t += sh.rand ? '1' : '0'; t += '|';
  t += sh.trans; t += '|'; t += sh.fade; t += '|'; t += items; t += '\n';
  server.sendContent(t);
  server.sendContent("");                   // einde (chunked)
}

// prog=-regel uit een showbestand: bestaande demo met dezelfde naam en dezelfde tekst (ook als die
// hier nog nummers gebruikt) -> dat nummer, anders 255 (moet aangemaakt worden)
static uint8_t progFindSame(const String &name, const String &code) {
  char nm[17]; cleanName(nm, sizeof(nm), name, "Demo");
  for (uint8_t k = 0; k < numProgs; k++) {
    if (strcasecmp(progs[k].name, nm)) continue;
    if (progs[k].code == code || progCodeByName(progs[k].code) == code) return k;
  }
  return 255;
}

static void importShow() {
  const String &body = server.arg("plain");
  String gl, showLine;
  int nSc = 0, nPr = 0, nNew = 0;
  uint8_t pmap[MAX_PROGS];                  // demo k uit het bestand -> demo hier (255 = nieuw)
  forLines(body, [&](const String &l) {
    if (l.startsWith("groupnames=")) gl = l.substring(11);
    else if (l.startsWith("scene=")) nSc++;
    else if (l.startsWith("prog=")) {       // meer dan MAX_PROGS kan een show niet noemen: de rest weg
      if (nPr >= MAX_PROGS) return;
      int bar = l.indexOf('|', 5);
      pmap[nPr] = progFindSame(bar < 0 ? String() : l.substring(5, bar), bar < 0 ? String() : l.substring(bar + 1));
      if (pmap[nPr] == 255) nNew++;
      nPr++;
    }
    else if (l.startsWith("show=") && !showLine.length()) showLine = l.substring(5);
  });
  if (!showLine.length()) { server.send(400, "text/plain", "geen show= gevonden"); return; }
  if (numShows >= MAX_SHOWS) { server.send(400, "text/plain", "maximaal " + String(MAX_SHOWS) + " shows: verwijder er eerst een"); return; }
  if (numScenes + nSc > MAX_SCENES) { server.send(400, "text/plain", "deze show heeft " + String(nSc) + " scènes, er passen er nog " + String(MAX_SCENES - numScenes) + " (maximaal " + String(MAX_SCENES) + ")"); return; }
  if (numProgs + nNew > MAX_PROGS) { server.send(400, "text/plain", "deze show heeft " + String(nNew) + " nieuwe demo's, er passen er nog " + String(MAX_PROGS - numProgs) + " (maximaal " + String(MAX_PROGS) + ")"); return; }
  uint8_t gmap[256];
  parseGroupMap(gl, gmap);
  uint8_t base = numScenes;                 // scène k uit het bestand wordt scène base + k
  int pk = 0;
  forLines(body, [&](const String &l) {
    if (l.startsWith("scene=") && numScenes < MAX_SCENES) parseSceneLine(l.substring(6), gmap, scenes[numScenes++]);
  });
  forLines(body, [&](const String &l) {     // na de scènes: demo's die een scène bij naam noemen
    if (!l.startsWith("prog=") || pk >= nPr) return;
    if (pmap[pk] == 255 && numProgs < MAX_PROGS) { pmap[pk] = numProgs; progProfileLine(l); }
    pk++;
  });
  ShowDef &sh = shows[numShows];
  sh = ShowDef{};
  cleanName(sh.name, sizeof(sh.name), fieldN(showLine, 0), "Show");
  sh.secs = constrain(fieldN(showLine, 1).toInt(), 5, 3600);
  sh.rand = fieldN(showLine, 2).toInt() != 0;
  sh.trans = constrain(fieldN(showLine, 3).toInt(), 0, 2);
  sh.fade = constrain(fieldN(showLine, 4).toInt(), 1, SHOW_FADE_MAX);
  showItemsFromText(sh, fieldN(showLine, 5));
  uint8_t n = 0;                            // sleutels opnieuw nummeren; 100..139 (oude favorieten) en onbekende weg
  for (uint8_t k = 0; k < sh.n; k++) {
    ShowItem it = sh.it[k];
    if (it.key >= SCENE_KEY && it.key < SCENE_KEY + MAX_SCENES) {
      int s = it.key - SCENE_KEY;
      if (s >= nSc) continue;
      it.key = SCENE_KEY + base + s;
    } else if (it.key >= PROG_KEY && it.key < PROG_KEY + MAX_PROGS) {
      int p = it.key - PROG_KEY;            // oude export zonder prog=-regels: nPr = 0, valt weg
      if (p >= nPr || pmap[p] >= numProgs) continue;
      it.key = PROG_KEY + pmap[p];
    } else if (it.key >= NUM_MODES || !modeShowable(it.key)) continue;
    sh.it[n++] = it;
  }
  sh.n = n;
  numShows++;
  sceneInvalidate();
  LOG("show '%s' geïmporteerd (%d scènes, %d demo's waarvan %d nieuw, %u onderdelen)\n", sh.name, nSc, nPr, nNew, sh.n);
  designSaved();
}

// ================================================================ web
void setupExtrasWeb() {
  webPass = prefs.getString("webpass", "");
  if (webPass.length() > WEBPASS_MAX) webPass = webPass.substring(0, WEBPASS_MAX);

  // Wachtwoord: geldt voor ELK verzoek (ook onbekende adressen), via de server-middleware
  server.addMiddleware([](WebServer &s, Middleware::Callback next) -> bool {
    if (extrasAuthOk()) return next();
    s.requestAuthentication(BASIC_AUTH, "Kerstman", "inloggen nodig");
    return true;
  });

  server.on("/api/backup/full", HTTP_GET, sendFullBackup);
  server.on("/api/backup/full", HTTP_POST, restoreFullBackup);

  server.on("/api/scene/export", HTTP_GET, sendSceneExport);
  server.on("/api/scene/import", HTTP_POST, importScenes);
  server.on("/api/showdef/export", HTTP_GET, sendShowExport);
  server.on("/api/showdef/import", HTTP_POST, importShow);

  server.on("/api/map/transform", HTTP_POST, [] {
    String err = mapTransform(server.arg("op"));
    if (err.length()) { server.send(400, "text/plain", err); return; }
    mapDirty = false;
    rebuildGeometry(); sceneInvalidate(); animFresh = true;
    LOG("kaart: %s\n", server.arg("op").c_str());
    designSaved();
  });
  server.on("/api/map/led", HTTP_POST, [] {
    if (!haveMap) { server.send(400, "text/plain", "geen kaart"); return; }
    if (!server.hasArg("i") || !server.hasArg("x") || !server.hasArg("y")) { server.send(400, "text/plain", "i, x en y nodig"); return; }
    String si = server.arg("i"), sx = server.arg("x"), sy = server.arg("y");
    long i = si.toInt(), x = sx.toInt(), y = sy.toInt();
    if (String(i) != si || String(x) != sx || String(y) != sy) { server.send(400, "text/plain", "i, x en y moeten hele getallen zijn"); return; }
    if (i < 0 || i >= NUM_LEDS) { server.send(400, "text/plain", "led 0.." + String(NUM_LEDS - 1)); return; }
    if (x < 0 || x > 255 || y < 0 || y > 255) { server.send(400, "text/plain", "x en y 0..255"); return; }
    mapX[i] = x; mapY[i] = y;
    if (!mapDirty) { mapDirty = true; mapDirtySince = millis(); }
    server.send(200, "text/plain", "ok");
  });

  server.on("/api/password", HTTP_POST, [] {
    String p = server.arg("new");
    if (!webPassValid(p)) { server.send(400, "text/plain", "wachtwoord: maximaal " + String(WEBPASS_MAX) + " gewone tekens (geen é, emoji of enters)"); return; }
    if (p.length()) prefs.putString("webpass", p); else prefs.remove("webpass");
    webPass = p;
    LOG("webwachtwoord %s\n", p.length() ? "ingesteld (gebruiker " WEB_USER ")" : "uitgezet");
    server.send(200, "text/plain", "ok");
  });
}
