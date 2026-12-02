// Profielen: een lichtontwerp (aantal leds, datapin, kaart, groepen, scènes) als tekstbestand
// in het flashgeheugen (LittleFS, /p0.txt .. /p7.txt). Wisselen kan zonder herstart.
//
// Bestandsformaat (ook voor exporteren/importeren):
//   # KerstmanLeds profiel v1
//   name=Kerstman
//   leds=516
//   pin=5
//   map=<per led 4 hex-tekens: x en y>
//   group=<naam>|<rollen, bv. wiel+puls>|<rrggbb of ->|<leds, bv. 0-104,120-135>[|<valt onder: groepnr.>]
//         (het 5e veld alleen als de groep onder een andere valt; oudere firmware slaat het over)
//   scene=<naam>|<cyclus in 0,1 s>|<show 0/1>|<laag>;<laag>...   (zie scenes.h)
//
// Animatie-opties en show-instellingen blijven algemeen (NVS), want de
// animaties werken op elke vorm.
#pragma once
#include <LittleFS.h>

#define MAX_PROFILES 8

static uint8_t profIdx = 0;
static bool fsOk = false;
static uint16_t maxLedsShown = 516;        // zoveel leds heeft show() al eens gekund

static String profPath(uint8_t i) { return "/p" + String(i) + ".txt"; }

static const char HEXC[] = "0123456789abcdef";
static int hexVal(char c) { return c >= '0' && c <= '9' ? c - '0' : (c >= 'a' && c <= 'f' ? c - 'a' + 10 : (c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1)); }

static String profileText() {
  String s;
  size_t progLen = 0;
  for (uint8_t k = 0; k < numProgs; k++) progLen += progs[k].code.length() + 24;
  s.reserve(NUM_LEDS * 4 + 1600 + numGroups * 60 + numScenes * 300 + progLen);
  s += "# KerstmanLeds profiel v1\nname="; s += profName;
  s += "\nleds="; s += NUM_LEDS;
  s += "\npin="; s += DATA_PIN; s += '\n';
  if (simMode) s += "sim=1\n";
  if (haveMap) {
    s += "map=";
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      s += HEXC[mapX[i] >> 4]; s += HEXC[mapX[i] & 15]; s += HEXC[mapY[i] >> 4]; s += HEXC[mapY[i] & 15];
    }
    s += '\n';
  }
  for (uint8_t g = 0; g < numGroups; g++) {
    const Group &G = groups[g];
    s += "group="; s += G.name; s += '|'; s += rolesText(G.roles); s += '|';
    if (G.hasColor) { char c[8]; snprintf(c, sizeof(c), "%02x%02x%02x", G.r, G.g, G.b); s += c; } else s += '-';
    s += '|'; s += groupToRanges(g);
    if (G.parent != GROUP_NONE) { s += '|'; s += G.parent; }
    s += '\n';
  }
  for (uint8_t k = 0; k < numScenes; k++) {
    const Scene &sc = scenes[k];
    s += "scene="; s += sc.name; s += '|'; s += sc.cycle; s += '|'; s += sc.show ? '1' : '0'; s += '|';
    s += layersText(sc); s += '\n';
  }
  for (uint8_t k = 0; k < numShows; k++) {
    const ShowDef &sh = shows[k];
    s += "show="; s += sh.name; s += '|'; s += sh.secs; s += '|'; s += sh.rand ? '1' : '0'; s += '|';
    s += sh.trans; s += '|'; s += sh.fade; s += '|'; s += showItemsText(sh); s += '\n';
  }
  if (numSlots) { s += "slots="; s += slotsText(); s += '\n'; }
  if (startKey >= 0) { s += "startup="; s += startKey; s += '\n'; }   // bij opstarten (startup.h)
  s += paletteProfileText();
  s += progsProfileText();                               // demo's (prog_host.h)
  s += textsProfileText();                               // teksten voor de tekstscroller (text.h)
  return s;
}

static String fieldN(const String &line, uint8_t n) {     // n-de veld, gescheiden door |
  int a = 0;
  for (uint8_t k = 0; k < n; k++) { a = line.indexOf('|', a); if (a < 0) return ""; a++; }
  int b = line.indexOf('|', a);
  return line.substring(a, b < 0 ? line.length() : b);
}

// Past zoveel leds? De zendbuffer (leddriver.h) is al voor MAX_LEDS gereserveerd; alleen de
// pixelbuffer van Adafruit (3 bytes per led) wordt opnieuw gemaakt. Die geeft eerst de oude
// buffer vrij, dus die telt mee. Ruwe voorcontrole; stripReconfigure() kijkt daarna echt.
static bool profileFits(uint16_t leds) {
  if (leds < 1 || leds > MAX_LEDS) return false;
  if (leds <= NUM_LEDS) return true;
  uint32_t need = (uint32_t)leds * 3 + 4000, have = ESP.getMaxAllocHeap() + (uint32_t)NUM_LEDS * 3;
  return have > need;
}

// Kopregels lezen (naam, leds, pin) zonder iets te veranderen
static bool profileHeader(const String &text, String &name, uint16_t &leds, uint8_t &pin) {
  name = ""; leds = 0; pin = 5;
  int pos = 0;
  while (pos < (int)text.length()) {
    int e = text.indexOf('\n', pos); if (e < 0) e = text.length();
    String line = text.substring(pos, e); line.trim(); pos = e + 1;
    if (line.startsWith("name=")) name = line.substring(5);
    else if (line.startsWith("leds=")) leds = line.substring(5).toInt();
    else if (line.startsWith("pin=")) { int v = line.substring(4).toInt(); pin = (v >= 0 && v <= 254) ? v : 255; }
    else if (line.startsWith("map=") || line.startsWith("group=")) break;
  }
  return leds >= 1 && leds <= MAX_LEDS;
}

// Veilige datapinnen op de ESP32-C3: 11..17 zijn van het flashgeheugen (vastlopen!), 18/19 van USB
static bool pinOk(int pin) { return (pin >= 0 && pin <= 10) || pin == 20 || pin == 21; }
#define PIN_RULE "pin 0..10, 20 of 21 (11-17 = flashgeheugen, 18/19 = USB)"

// Strip omzetten naar een ander aantal leds / andere pin (zonder herstart)
// Lukt het niet (geen geheugen voor de pixelbuffer, RMT-kanaal op de pin start niet, of het
// versturen mislukt), dan terug naar de oude instelling.
static bool stripReconfigure(uint16_t leds, uint8_t pin) {
  if (leds == NUM_LEDS && pin == DATA_PIN && ledChan) return true;
  uint16_t oldLeds = NUM_LEDS; uint8_t oldPin = DATA_PIN;
  xfStop();
  strip.clear(); ledShow(strip.getPixels(), NUM_LEDS); ledWait();   // oude leds uit
  freeSceneBuffers();
  for (int attempt = 0; attempt < 2; attempt++) {
    uint16_t l = attempt ? oldLeds : leds; uint8_t p = attempt ? oldPin : pin;
    strip.updateLength(l);                               // geen geheugen: 0 leds en geen buffer
    numLeds = strip.numPixels();
    bool ok = numLeds == l && strip.getPixels();
    if (ok) ok = ledReconfigure(p);                      // andere pin: kanaal opnieuw op de nieuwe GPIO
    dataPin = p;
    if (ok) {
      strip.setBrightness(brightness);
      strip.clear();
      ok = ledShow(strip.getPixels(), NUM_LEDS) && ledWait();   // echt verstuurd?
    }
    if (ok) {
      if (attempt) { LOG("strip: %u leds op GPIO%u lukt niet, terug naar %u op GPIO%u\n", leds, pin, oldLeds, oldPin); return false; }
      if (l > maxLedsShown) maxLedsShown = l;
      LOG("strip: %u leds op GPIO%u (versturen %lu us)\n", l, p, ledFrameUs());
      return true;
    }
  }
  LOG("strip: ook terugzetten mislukt!\n");
  if (!numLeds) { numLeds = 1; strip.updateLength(1); }  // NUM_LEDS 0 nooit laten staan
  return false;
}

// Een heel profiel actief maken. Geeft "" of een foutmelding (dan verandert er niets).
static String applyProfileText(const String &text) {
  String name; uint16_t leds; uint8_t pin;
  if (!profileHeader(text, name, leds, pin)) return "geen geldig profiel (leds= ontbreekt of buiten 1.." + String(MAX_LEDS) + ")";
  if (!pinOk(pin)) return "pin " + String(pin) + " kan niet: " PIN_RULE;
  if (!profileFits(leds) || !stripReconfigure(leds, pin)) return "te weinig geheugen voor " + String(leds) + " leds";
  cleanName(profName, sizeof(profName), name, "Profiel");
  haveMap = false; mapSource = "geen";
  numGroups = 0; numScenes = 0; curScene = -1; numShows = 0; numSlots = 0; activeSlot = -1;
  startKey = -1;                                         // oude profielen zonder "startup=": testpatroon
  simMode = false;
  palettesReset();
  progsReset();
  textsReset();
  int pos = 0;
  while (pos < (int)text.length()) {
    int e = text.indexOf('\n', pos); if (e < 0) e = text.length();
    String line = text.substring(pos, e); line.trim(); pos = e + 1;
    if (line.startsWith("sim=")) simMode = line.substring(4).toInt() != 0;
    else if (line.startsWith("map=")) {
      String h = line.substring(4);
      if (h.length() == (size_t)NUM_LEDS * 4) {
        bool ok = true;
        for (uint16_t i = 0; i < NUM_LEDS && ok; i++) {
          int a = hexVal(h[4 * i]), b = hexVal(h[4 * i + 1]), c = hexVal(h[4 * i + 2]), d = hexVal(h[4 * i + 3]);
          if (a < 0 || b < 0 || c < 0 || d < 0) ok = false;
          else { mapX[i] = a * 16 + b; mapY[i] = c * 16 + d; }
        }
        haveMap = ok; mapSource = ok ? "profiel" : "geen";
      }
    } else if (line.startsWith("group=") && numGroups < MAX_GROUPS) {
      String l = line.substring(6);
      Group &G = groups[numGroups];
      cleanName(G.name, sizeof(G.name), fieldN(l, 0), "Groep");
      G.roles = rolesFromText(fieldN(l, 1));
      String c = fieldN(l, 2);
      G.hasColor = c.length() == 6;
      if (G.hasColor) { long v = strtol(c.c_str(), nullptr, 16); G.r = v >> 16; G.g = (v >> 8) & 255; G.b = v & 255; }
      rangesToGroup(numGroups, fieldN(l, 3));
      String par = fieldN(l, 4);                       // ontbreekt in oude bestanden
      G.parent = par.length() ? (uint8_t)constrain(par.toInt(), 0, (long)GROUP_NONE) : GROUP_NONE;
      numGroups++;
    } else if (line.startsWith("scene=") && numScenes < MAX_SCENES) {
      String l = line.substring(6);
      Scene &sc = scenes[numScenes];
      cleanName(sc.name, sizeof(sc.name), fieldN(l, 0), "Scene");
      sc.cycle = constrain(fieldN(l, 1).toInt(), 0, 36000);
      sc.show = fieldN(l, 2).toInt() != 0;
      layersFromText(sc, fieldN(l, 3));
      numScenes++;
    } else if (line.startsWith("show=") && numShows < MAX_SHOWS) {
      String l = line.substring(5);
      ShowDef &sh = shows[numShows];
      cleanName(sh.name, sizeof(sh.name), fieldN(l, 0), "Show");
      sh.secs = constrain(fieldN(l, 1).toInt(), 5, 3600);
      sh.rand = fieldN(l, 2).toInt() != 0;
      sh.trans = constrain(fieldN(l, 3).toInt(), 0, 2);
      sh.fade = constrain(fieldN(l, 4).toInt(), 1, SHOW_FADE_MAX);
      showItemsFromText(sh, fieldN(l, 5));
      numShows++;
    } else if (line.startsWith("slots=")) slotsFromText(line.substring(6));
    else if (line.startsWith("startup=")) { int v = line.substring(8).toInt(); startKey = startKeyValid(v) ? v : -1; }
    else if (progProfileLine(line)) {}
    else if (textProfileLine(line)) {}
    else paletteProfileLine(line);
  }
  groupsFixParents();
  rebuildGeometry();
  sceneInvalidate();
  animFresh = true;
  return "";
}

static bool writeFileSafe(const String &path, const String &t) {
  String tmp = path + ".tmp";
  File f = LittleFS.open(tmp, "w");
  if (!f) return false;
  bool ok = f.print(t) == t.length();
  f.close();
  if (!ok) { LittleFS.remove(tmp); return false; }
  LittleFS.remove(path);
  return LittleFS.rename(tmp, path);
}
static bool saveActiveProfile();
// Ontwerp zonder shows: de oude show (vinkjes, volgorde, scènes "in de show") wordt "Alles"
static bool ensureDefaultShow() {
  if (numShows) return false;
  ShowDef &sh = shows[0];
  sh = ShowDef{};
  strcpy(sh.name, "Alles");
  sh.secs = constrain(showSeconds, 5, 3600); sh.rand = showRandom; sh.trans = 0; sh.fade = 10;
  uint8_t seq[SHOW_SEQ_MAX];
  uint8_t n = buildOldShowSeq(seq);
  for (uint8_t k = 0; k < n && sh.n < MAX_SHOW_ITEMS; k++) sh.it[sh.n++] = {seq[k], 0};
  numShows = 1;
  LOG("show 'Alles' gemaakt uit de oude show (%u onderdelen)\n", sh.n);
  return true;
}

static bool saveActiveProfile() {
  if (!fsOk || profIdx >= MAX_PROFILES) return false;     // nood-modus: niets overschrijven
  bool ok = writeFileSafe(profPath(profIdx), profileText());
  if (!ok) LOG("profiel opslaan mislukt\n");
  return ok;
}

static String readProfileFile(uint8_t i) {
  if (!fsOk || i >= MAX_PROFILES) return "";
  File f = LittleFS.open(profPath(i), "r");
  if (!f) return "";
  String t = f.readString();
  f.close();
  return t;
}
static bool profileExists(uint8_t i) { return fsOk && i < MAX_PROFILES && LittleFS.exists(profPath(i)); }

static String activateProfile(uint8_t i) {
  String t = readProfileFile(i);
  if (!t.length()) return "profiel " + String(i) + " bestaat niet";
  uint8_t keep = profIdx;
  profIdx = i;
  String err = applyProfileText(t);
  if (err.length()) { profIdx = keep; return err; }
  prefs.putUChar("prof", i);
  if (ensureDefaultShow()) saveActiveProfile();
  curShow = numShows ? 0 : -1;
  // scènes horen bij het profiel: eigen volgorde van de show zonder scène-sleutels, scène 0 kiezen
  uint8_t n = 0;
  for (uint8_t k = 0; k < showOrderLen; k++) if (showOrder[k] < SCENE_KEY) showOrder[n++] = showOrder[k];
  if (n != showOrderLen) { showOrderLen = n; if (n) prefs.putBytes("showorder", showOrder, n); else prefs.remove("showorder"); }
  curScene = numScenes ? 0 : -1;
  LOG("profiel %u actief: %s (%u leds, %u groepen, %u scenes)\n", i, profName, NUM_LEDS, numGroups, numScenes);
  return "";
}

// ---- eerste keer: de kerstman (oude vaste indeling) omzetten naar profiel 0
struct SantaPart { const char *name; uint8_t roles; uint32_t rgb; const char *leds; };
static const SantaPart SANTA[] = {
  {"Voorwiel", ROLE_WHEEL, 0xFFFFFF, "0-104"},
  {"Pak onder", ROLE_PULSE, 0xFF0000, "105-119"},
  {"Schoen links", ROLE_PEDAL, 0x00FF00, "120-135"},
  {"Buik", ROLE_CENTER | ROLE_PULSE, 0xFF0000, "136-221"},
  {"Schoen rechts", ROLE_PEDAL, 0x00FF00, "222-234"},
  {"Pak boven", ROLE_PULSE, 0xFF0000, "235-250"},
  {"Mouw", 0, 0xFFFFFF, "251-252"},
  {"Hand stuur", 0, 0x00FF00, "253-258"},
  {"Frame", 0, 0xFFFFFF, "259-419"},
  {"Achterwiel", ROLE_WHEEL, 0xFFFFFF, ""},             // wordt hieronder uit het frame gezocht
  {"Hand", 0, 0x00FF00, "420-422"},
  {"Arm", 0, 0xFF0000, "423-430"},
  {"Manchet", 0, 0xFFFFFF, "431-433"},
  {"Zwaaihand", ROLE_WAVE, 0x00FF00, "434-444"},
  {"Manchet 2", 0, 0xFFFFFF, "445-446"},
  {"Arm 2", 0, 0xFF0000, "447-451"},
  {"Gezicht", ROLE_FOCUS, 0xFFFFFF, "452-494"},
  {"Muts", ROLE_TOP, 0xFF0000, "495-506"},
  {"Bolletje", ROLE_TOP, 0xFFFFFF, "507-515"},
};

// save = false: alleen in het geheugen (nood-modus; bestaand profiel 0 blijft onaangeroerd)
static void migrateSanta(bool save) {
  LOG(save ? "eerste keer: kerstman omzetten naar profiel 0\n" : "nood-modus: kerstman alleen in het geheugen\n");
  stripReconfigure(516, 5);
  strcpy(profName, "Kerstman");
  haveMap = false; mapSource = "geen";
  size_t n = prefs.getBytesLength("map");
  if (n == 2 * 516) {
    static uint8_t buf[2 * 516];
    prefs.getBytes("map", buf, n);
    for (uint16_t i = 0; i < 516; i++) { mapX[i] = buf[2 * i]; mapY[i] = buf[2 * i + 1]; }
    haveMap = true;
  } else if (LEDMAP_COUNT == 516) {
    for (uint16_t i = 0; i < 516; i++) { mapX[i] = LEDMAP_X[i]; mapY[i] = LEDMAP_Y[i]; }
    haveMap = true;
  }
  mapSource = haveMap ? "profiel" : "geen";
  buildAnimMap();
  numGroups = 0; numScenes = 0; palettesReset();
  uint8_t rear = 255;
  for (auto &p : SANTA) {
    Group &G = groups[numGroups];
    strncpy(G.name, p.name, sizeof(G.name) - 1); G.name[sizeof(G.name) - 1] = 0;
    G.roles = p.roles; G.hasColor = true; G.r = p.rgb >> 16; G.g = (p.rgb >> 8) & 255; G.b = p.rgb & 255; G.parent = GROUP_NONE;
    rangesToGroup(numGroups, p.leds);
    if (!p.leds[0]) {                                   // achterwiel: kandidaten linksonder in het frame
      rear = numGroups;
      for (uint16_t i = 259; i <= 419; i++) if (posX(i) < 120 && posY(i) > 140) groupSet(numGroups, i, true);
    }
    numGroups++;
  }
  groupsFixParents();
  rebuildGeometry();                                    // zoekt de cirkels
  if (rear != 255)                                      // alleen de leds op/binnen de gevonden velg houden
    for (uint16_t i = 0; i < NUM_LEDS; i++) if (inGroup(rear, i) && wheelOf[i] != 2) groupSet(rear, i, false);
  rebuildGeometry();
  ensureDefaultShow();
  if (!save) { profIdx = 255; strcpy(profName, "Kerstman (nood)"); return; }
  profIdx = 0;
  saveActiveProfile();
  prefs.putUChar("prof", 0);
}

// Telt opstarts die op een crash volgden (overleeft een herstart, niet stroom eraf).
// Twee keer achter elkaar vastgelopen = profiel niet laden, zodat wifi en updaten blijven werken.
RTC_NOINIT_ATTR static uint32_t bootCrashMagic, bootCrashCount;
static void bootHealthy() { bootCrashMagic = 0xC0FFEE; bootCrashCount = 0; }   // na 30 s goed draaien

static void setupProfiles() {
  esp_reset_reason_t why = esp_reset_reason();
  bool crash = why == ESP_RST_PANIC || why == ESP_RST_INT_WDT || why == ESP_RST_TASK_WDT || why == ESP_RST_WDT;
  if (bootCrashMagic != 0xC0FFEE) { bootCrashMagic = 0xC0FFEE; bootCrashCount = 0; }
  bootCrashCount = crash ? bootCrashCount + 1 : 0;

  fsOk = LittleFS.begin(false);
  if (!fsOk && !prefs.getBool("fsinit", false)) fsOk = LittleFS.begin(true);   // alleen de allereerste keer formatteren
  if (fsOk) prefs.putBool("fsinit", true);
  else LOG("LittleFS werkt niet: profielen alleen in het geheugen\n");
  for (uint8_t i = 0; fsOk && i < MAX_PROFILES; i++)                // half opgeslagen? tijdelijk bestand terugzetten
    if (!LittleFS.exists(profPath(i)) && LittleFS.exists(profPath(i) + ".tmp")) LittleFS.rename(profPath(i) + ".tmp", profPath(i));

  if (bootCrashCount >= 2) { LOG("%lu keer vastgelopen na opstarten: profiel NIET geladen\n", bootCrashCount); migrateSanta(false); return; }
  uint8_t want = prefs.getUChar("prof", 0);
  String err = profileExists(want) ? activateProfile(want) : String("geen profiel");
  if (err.length() && want != 0 && profileExists(0)) err = activateProfile(0);
  if (err.length()) {
    if (profileExists(0)) { LOG("profiel laden mislukt (%s)\n", err.c_str()); migrateSanta(false); }
    else migrateSanta(true);
  }
}

// ---- JSON voor de webpagina
static String designJson() {
  String j = "{\"profile\":" + String(profIdx) + ",\"name\":\"" + profName + "\",\"leds\":" + NUM_LEDS +
             ",\"pin\":" + DATA_PIN + ",\"sim\":" + (simMode ? "true" : "false") + ",\"have_map\":" + (haveMap ? "true" : "false") +
             ",\"roles_present\":" + rolesPresent + ",\"wheels\":" + numWheels + ",\"groups\":[";
  for (uint8_t g = 0; g < numGroups; g++) {
    const Group &G = groups[g];
    if (g) j += ',';
    char c[8] = "";
    if (G.hasColor) snprintf(c, sizeof(c), "%02x%02x%02x", G.r, G.g, G.b);
    j += "{\"name\":\"" + String(G.name) + "\",\"roles\":\"" + rolesText(G.roles) + "\",\"color\":\"" + c +
         "\",\"leds\":\"" + groupToRanges(g) + "\",\"n\":" + groupSize(g) +
         ",\"parent\":" + (G.parent == GROUP_NONE ? -1 : (int)G.parent) + "}";
  }
  j += "],\"scenes\":[";
  for (uint8_t s = 0; s < numScenes; s++) {
    const Scene &sc = scenes[s];
    if (s) j += ',';
    j += "{\"name\":\"" + String(sc.name) + "\",\"cycle\":" + sc.cycle + ",\"show\":" + (sc.show ? "true" : "false") +
         ",\"layers\":\"" + layersText(sc) + "\"}";
  }
  j += "],\"shows\":[";
  for (uint8_t k = 0; k < numShows; k++) {
    const ShowDef &sh = shows[k];
    if (k) j += ',';
    j += "{\"name\":\"" + String(sh.name) + "\",\"secs\":" + sh.secs + ",\"rand\":" + (sh.rand ? "true" : "false") +
         ",\"trans\":" + sh.trans + ",\"fade\":" + sh.fade + ",\"items\":\"" + showItemsText(sh) + "\"}";
  }
  j += "],\"slots\":[";
  for (uint8_t k = 0; k < numSlots; k++) {
    if (k) j += ',';
    bool pr = slots[k].show & SLOT_PROG;                 // demo: "show":-1,"prog":nr
    j += "{\"from\":\"" + hhmmText(slots[k].from) + "\",\"to\":\"" + hhmmText(slots[k].to) + "\",\"show\":" +
         (pr ? String(-1) + ",\"prog\":" + String(slots[k].show & ~SLOT_PROG) : String(slots[k].show)) + "}";
  }
  j += "],\"startup\":" + String(startKey);               // bij opstarten (startup.h)
  j += ",\"palettes\":" + palettesJson();
  j += ",\"progs\":" + progsJson();
  j += ",\"modes_off\":[";
  bool first = true;
  for (uint8_t m = 0; m < NUM_MODES; m++)
    if (!modeAvailable(m)) { if (!first) j += ','; j += m; first = false; }
  j += "],\"heap_block\":" + String(ESP.getMaxAllocHeap()) + ",\"max_leds\":" + MAX_LEDS + "}";
  return j;
}

static String profilesJson() {
  String j = "{\"active\":" + String(profIdx) + ",\"fs\":" + (fsOk ? "true" : "false") + ",\"list\":[";
  bool first = true;
  for (uint8_t i = 0; i < MAX_PROFILES; i++) {
    if (!profileExists(i)) continue;
    String name; uint16_t leds; uint8_t pin;
    File f = LittleFS.open(profPath(i), "r");
    String head;
    while (f && f.available() && head.length() < 200) { String l = f.readStringUntil('\n'); if (l.startsWith("map=") || l.startsWith("group=")) break; head += l + "\n"; }
    if (f) f.close();
    profileHeader(head, name, leds, pin);
    char clean[25]; cleanName(clean, sizeof(clean), name, "Profiel");
    if (!first) j += ',';
    first = false;
    j += "{\"i\":" + String(i) + ",\"name\":\"" + clean + "\",\"leds\":" + leds + ",\"pin\":" + pin + "}";
  }
  if (fsOk) j += "],\"fs_used\":" + String(LittleFS.usedBytes()) + ",\"fs_total\":" + String(LittleFS.totalBytes()) + "}";
  else j += "]}";
  return j;
}

// ---- groepen laten oplichten op de echte leds (editor): selectie knippert, rest gedimd
static uint8_t hlBits[GBYTES];
static uint32_t hlUntil = 0;
static bool drawHighlight() {
  if (!hlUntil) return false;
  if ((int32_t)(millis() - hlUntil) > 0) { hlUntil = 0; animFresh = true; return false; }
  bool on = (millis() / 300) & 1;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    bool sel = (hlBits[i >> 3] >> (i & 7)) & 1;
    if (sel) strip.setPixelColor(i, on ? strip.Color(255, 255, 255) : strip.Color(baseCol[i][0] / 2, baseCol[i][1] / 2, baseCol[i][2] / 2));
    else strip.setPixelColor(i, baseCol[i][0] / 14, baseCol[i][1] / 14, baseCol[i][2] / 14);
  }
  doShow();
  return true;
}

static int freeProfileSlot() {
  for (uint8_t i = 0; i < MAX_PROFILES; i++) if (!profileExists(i)) return i;
  return -1;
}

// ---- web
static void sendDesign() { server.send(200, "application/json", designJson()); }
static void designSaved() {
  if (!saveActiveProfile()) { server.send(500, "text/plain", "opslaan mislukt"); return; }
  sendDesign();
}

static void setupProfileWeb() {
  server.on("/api/design", HTTP_GET, sendDesign);
  server.on("/api/profiles", HTTP_GET, [] { server.send(200, "application/json", profilesJson()); });

  // Nieuw profiel: ?name=&leds=&pin=  (&copy=i: kaart+groepen+scènes van profiel i, alleen bij gelijk aantal leds)
  server.on("/api/profile/new", HTTP_POST, [] {
    int slot = freeProfileSlot();
    if (slot < 0) { server.send(400, "text/plain", "maximaal " + String(MAX_PROFILES) + " profielen"); return; }
    int leds = server.arg("leds").toInt(), pin = server.hasArg("pin") ? server.arg("pin").toInt() : DATA_PIN;
    if (leds < 1 || leds > MAX_LEDS) { server.send(400, "text/plain", "aantal leds 1.." + String(MAX_LEDS)); return; }
    if (!pinOk(pin)) { server.send(400, "text/plain", PIN_RULE); return; }
    char name[25]; cleanName(name, sizeof(name), server.arg("name"), "Nieuw ontwerp");
    String t = "# KerstmanLeds profiel v1\nname=" + String(name) + "\nleds=" + leds + "\npin=" + pin + "\n";
    if (server.arg("sim") == "1") t += "sim=1\n";
    if (server.hasArg("copy")) {
      int ci = server.arg("copy").toInt();
      String src = (ci >= 0 && ci < MAX_PROFILES) ? readProfileFile(ci) : String("");
      String sn; uint16_t sl; uint8_t sp;
      if (src.length() && profileHeader(src, sn, sl, sp) && sl == leds) {
        int p = src.indexOf("\nmap="); if (p < 0) p = src.indexOf("\ngroup=");
        if (p >= 0) t += src.substring(p + 1);
      }
    }
    if (!writeFileSafe(profPath(slot), t)) { server.send(500, "text/plain", "opslaan mislukt"); return; }
    LOG("profiel %d gemaakt: %s (%d leds, GPIO%d)\n", slot, name, leds, pin);
    if (server.hasArg("activate")) {
      String err = activateProfile(slot);
      if (err.length()) { server.send(400, "text/plain", err); return; }
      setMode(mode);
    }
    server.send(200, "application/json", profilesJson());
  });
  server.on("/api/profile/activate", HTTP_POST, [] {
    int i = server.arg("i").toInt();
    if (i < 0 || i >= MAX_PROFILES) { server.send(404, "text/plain", "bestaat niet"); return; }
    String err = activateProfile(i);
    if (err.length()) { server.send(400, "text/plain", err); return; }
    setMode(modeAvailable(mode) ? mode : 6);
    server.send(200, "application/json", profilesJson());
  });
  // Actief profiel aanpassen: ?name= &leds= &pin=  (ander aantal leds: kaart vervalt, groepen worden ingekort)
  server.on("/api/profile/edit", HTTP_POST, [] {
    int leds = server.hasArg("leds") ? server.arg("leds").toInt() : NUM_LEDS;
    int pin = server.hasArg("pin") ? server.arg("pin").toInt() : DATA_PIN;
    if (leds < 1 || leds > MAX_LEDS) { server.send(400, "text/plain", "aantal leds 1.." + String(MAX_LEDS)); return; }
    if (!pinOk(pin)) { server.send(400, "text/plain", PIN_RULE); return; }
    if (!profileFits(leds)) { server.send(400, "text/plain", "te weinig geheugen voor " + String(leds) + " leds"); return; }
    if (server.hasArg("sim")) { simMode = server.arg("sim").toInt() != 0; if (simMode) ledClearOnce(); }
    if (server.hasArg("name")) { char keep[25]; strcpy(keep, profName); cleanName(profName, sizeof(profName), server.arg("name"), keep); }
    if (leds != NUM_LEDS || pin != DATA_PIN) {
      bool sameCount = leds == NUM_LEDS;
      if (!stripReconfigure(leds, pin)) { server.send(400, "text/plain", "te weinig geheugen voor " + String(leds) + " leds"); return; }
      if (!sameCount) {
        haveMap = false; mapSource = "geen";
        for (uint8_t g = 0; g < numGroups; g++)                // leds voorbij het einde vallen weg
          for (uint16_t i = leds; i < MAX_LEDS; i++) groupSet(g, i, false);
      }
      rebuildGeometry(); sceneInvalidate(); animFresh = true;
    }
    designSaved();
  });
  server.on("/api/profile", HTTP_DELETE, [] {
    int i = server.arg("i").toInt();
    if (i < 0 || i >= MAX_PROFILES) { server.send(404, "text/plain", "bestaat niet"); return; }
    if (i == profIdx) { server.send(400, "text/plain", "het actieve profiel kan niet weg"); return; }
    if (!profileExists(i)) { server.send(404, "text/plain", "bestaat niet"); return; }
    LittleFS.remove(profPath(i));
    if (LittleFS.exists(imgPath(i))) LittleFS.remove(imgPath(i));   // afbeelding van dit ontwerp (image.h)
    server.send(200, "application/json", profilesJson());
  });
  server.on("/api/profile/export", HTTP_GET, [] {
    int i = server.hasArg("i") ? server.arg("i").toInt() : profIdx;
    String t = i == profIdx ? profileText() : ((i >= 0 && i < MAX_PROFILES) ? readProfileFile(i) : String(""));
    if (!t.length()) { server.send(404, "text/plain", "bestaat niet"); return; }
    String name; uint16_t l; uint8_t p; profileHeader(t, name, l, p);
    char clean[25]; cleanName(clean, sizeof(clean), name, "profiel");
    server.sendHeader("Content-Disposition", String("attachment; filename=\"profiel-") + clean + ".txt\"");
    server.send(200, "text/plain", t);
  });
  server.on("/api/profile/import", HTTP_POST, [] {
    String t = server.arg("plain");
    String name; uint16_t leds; uint8_t pin;
    if (!profileHeader(t, name, leds, pin)) { server.send(400, "text/plain", "geen geldig profiel"); return; }
    int slot = freeProfileSlot();
    if (slot < 0) { server.send(400, "text/plain", "maximaal " + String(MAX_PROFILES) + " profielen"); return; }
    if (!pinOk(pin)) { server.send(400, "text/plain", PIN_RULE); return; }
    if (!writeFileSafe(profPath(slot), t)) { server.send(500, "text/plain", "opslaan mislukt"); return; }
    LOG("profiel %d geïmporteerd: %s\n", slot, name.c_str());
    server.send(200, "application/json", profilesJson());
  });

  // Groep opslaan: ?i=nr (of -1 = nieuw) &name= &roles=wiel+puls &color=rrggbb (leeg = geen) &leds=0-10,20
  // &parent=nr: valt onder die groep (-1 of leeg = nergens onder). Eén niveau: zie groupsFixParents.
  server.on("/api/group", HTTP_POST, [] {
    int i = server.hasArg("i") ? server.arg("i").toInt() : -1;
    int par = -2;                                      // -2 = niet meegegeven
    if (server.hasArg("parent")) {
      String a = server.arg("parent"); a.trim();
      par = a.length() ? a.toInt() : -1;
      if (par < 0 || par >= GROUP_NONE) par = -1;
      bool isNew = i < 0 || i >= numGroups;
      if (par >= 0) {
        if (par >= numGroups || (!isNew && par == i)) { server.send(400, "text/plain", "die groep bestaat niet"); return; }
        if (groups[par].parent != GROUP_NONE) { server.send(400, "text/plain", "die groep valt zelf al onder een andere groep"); return; }
        if (!isNew && groupIsParent(i)) { server.send(400, "text/plain", "deze groep heeft zelf onderdelen en kan nergens onder vallen"); return; }
      }
    }
    if (i < 0 || i >= numGroups) {
      if (numGroups >= MAX_GROUPS) { server.send(400, "text/plain", "maximaal " + String(MAX_GROUPS) + " groepen"); return; }
      i = numGroups++;
      groups[i] = Group{}; memset(gBits[i], 0, GBYTES);
      strcpy(groups[i].name, "Groep");
      groups[i].parent = GROUP_NONE;
    }
    Group &G = groups[i];
    if (server.hasArg("name")) cleanName(G.name, sizeof(G.name), server.arg("name"), "Groep");
    if (server.hasArg("roles")) G.roles = rolesFromText(server.arg("roles"));
    if (server.hasArg("color")) {
      String c = server.arg("color"); c.replace("#", "");
      G.hasColor = c.length() == 6;
      if (G.hasColor) { long v = strtol(c.c_str(), nullptr, 16); G.r = v >> 16; G.g = (v >> 8) & 255; G.b = v & 255; }
    }
    if (server.hasArg("leds") && !groupIsParent(i)) rangesToGroup(i, server.arg("leds"));   // oudergroep: leds = onderdelen
    if (par != -2) G.parent = par < 0 ? GROUP_NONE : par;
    groupsFixParents();                                // leds van oudergroepen = onderdelen samen
    rebuildGeometry(); sceneInvalidate(); animFresh = true;
    designSaved();
  });
  server.on("/api/group", HTTP_DELETE, [] {
    int i = server.arg("i").toInt();
    if (i < 0 || i >= numGroups) { server.send(404, "text/plain", "bestaat niet"); return; }
    char gone[17]; strcpy(gone, groups[i].name);
    uint8_t nOld = numGroups, map[MAX_GROUPS];
    for (uint8_t k = 0; k < nOld; k++) map[k] = k < i ? k : k == i ? GROUP_NONE : k - 1;
    for (int k = i; k + 1 < numGroups; k++) { groups[k] = groups[k + 1]; memcpy(gBits[k], gBits[k + 1], GBYTES); }
    numGroups--;
    groupsRemapParents(map, nOld);                     // onderdelen van een verwijderde ouder: weer los
    scenesGroupRemoved(i);
    progsGroupMap(map, nOld, gone);                    // groepnummers in demo's
    groupsFixParents();
    rebuildGeometry(); sceneInvalidate(); animFresh = true;
    designSaved();
  });
  // Groep i verwisselen met groep i+d (?i=&d=-1|1, of verder): de volgorde bepaalt welke kleur wint
  server.on("/api/group/move", HTTP_POST, [] {
    int i = server.arg("i").toInt(), j = i + server.arg("d").toInt();
    if (i < 0 || j < 0 || i >= numGroups || j >= numGroups) { sendDesign(); return; }
    Group t = groups[i]; groups[i] = groups[j]; groups[j] = t;
    uint8_t tb[GBYTES]; memcpy(tb, gBits[i], GBYTES); memcpy(gBits[i], gBits[j], GBYTES); memcpy(gBits[j], tb, GBYTES);
    for (uint8_t s = 0; s < numScenes; s++)
      for (uint8_t k = 0; k < scenes[s].nl; k++) {
        uint8_t &g = scenes[s].l[k].group;
        if (g == i) g = j; else if (g == j) g = i;
      }
    uint8_t map[MAX_GROUPS];
    for (uint8_t k = 0; k < numGroups; k++) map[k] = k == i ? j : k == j ? i : k;
    groupsRemapParents(map, numGroups);
    progsGroupMap(map, numGroups, nullptr);            // groepnummers in demo's
    groupsFixParents();
    rebuildGeometry(); sceneInvalidate();
    designSaved();
  });
  // Leds laten oplichten op de kerstman: ?leds=0-10,20 (&s=seconden) of ?stop=1
  server.on("/api/highlight", HTTP_POST, [] {
    if (server.hasArg("stop")) { hlUntil = 0; animFresh = true; server.send(200, "text/plain", "ok"); return; }
    memset(hlBits, 0, sizeof(hlBits));
    String s = server.arg("leds");
    int pos = 0;
    while (pos < (int)s.length()) {
      int c = s.indexOf(',', pos); if (c < 0) c = s.length();
      String part = s.substring(pos, c); pos = c + 1;
      int d = part.indexOf('-');
      int a = part.substring(0, d < 0 ? part.length() : d).toInt(), b = d < 0 ? a : part.substring(d + 1).toInt();
      for (int i = max(0, min(a, b)); i <= max(a, b) && i < NUM_LEDS; i++) hlBits[i >> 3] |= 1 << (i & 7);
    }
    hlUntil = (millis() + 1000UL * constrain(server.hasArg("s") ? server.arg("s").toInt() : 20, 1, 300)) | 1;
    server.send(200, "text/plain", "ok");
  });

  // Scène opslaan: ?i=nr (-1 = nieuw) &name= &cycle=tienden s &show=0/1 &layers=laag;laag
  server.on("/api/scene", HTTP_POST, [] {
    int i = server.hasArg("i") ? server.arg("i").toInt() : -1;
    if (i < 0 || i >= numScenes) {
      if (numScenes >= MAX_SCENES) { server.send(400, "text/plain", "maximaal " + String(MAX_SCENES) + " scenes"); return; }
      i = numScenes++;
      scenes[i] = Scene{};
      strcpy(scenes[i].name, "Scene");
    }
    Scene &sc = scenes[i];
    if (server.hasArg("name")) cleanName(sc.name, sizeof(sc.name), server.arg("name"), "Scene");
    if (server.hasArg("cycle")) sc.cycle = constrain(server.arg("cycle").toInt(), 0, 36000);
    if (server.hasArg("show")) sc.show = server.arg("show").toInt() != 0;
    if (server.hasArg("layers")) layersFromText(sc, server.arg("layers"));
    if (curScene == i) { sceneInvalidate(); animFresh = true; }
    designSaved();
  });
  server.on("/api/scene", HTTP_DELETE, [] {
    int i = server.arg("i").toInt();
    if (i < 0 || i >= numScenes) { server.send(404, "text/plain", "bestaat niet"); return; }
    for (int k = i; k + 1 < numScenes; k++) scenes[k] = scenes[k + 1];
    numScenes--;
    if (curScene == i) { curScene = -1; if (mode == MODE_SCENE) setMode(6); }
    else if (curScene > i) curScene--;
    uint8_t n = 0;                                       // eigen showvolgorde: sleutel weg, hogere schuiven op
    for (uint8_t k = 0; k < showOrderLen; k++) {
      uint8_t key = showOrder[k];
      if (key == SCENE_KEY + i) continue;
      showOrder[n++] = key > SCENE_KEY + i && key < SCENE_KEY + MAX_SCENES ? key - 1 : key;
    }
    showOrderLen = n;
    if (n) prefs.putBytes("showorder", showOrder, n); else prefs.remove("showorder");
    showsSceneRemoved(i);
    if (mode == MODE_SHOW) animFresh = true;
    sceneInvalidate();
    designSaved();
  });
  // Show opslaan: ?i=nr (-1 = nieuw) &name= &secs= &rand=0/1 &trans=0/1/2 &fade=tienden s &items=sleutel:sec,...
  server.on("/api/showdef", HTTP_POST, [] {
    int i = server.hasArg("i") ? server.arg("i").toInt() : -1;
    if (i < 0 || i >= numShows) {
      if (numShows >= MAX_SHOWS) { server.send(400, "text/plain", "maximaal " + String(MAX_SHOWS) + " shows"); return; }
      i = numShows++;
      shows[i] = ShowDef{}; strcpy(shows[i].name, "Show"); shows[i].secs = 60; shows[i].fade = 10;
    }
    ShowDef &sh = shows[i];
    if (server.hasArg("name")) cleanName(sh.name, sizeof(sh.name), server.arg("name"), "Show");
    if (server.hasArg("secs")) sh.secs = constrain(server.arg("secs").toInt(), 5, 3600);
    if (server.hasArg("rand")) sh.rand = server.arg("rand").toInt() != 0;
    if (server.hasArg("trans")) sh.trans = constrain(server.arg("trans").toInt(), 0, 2);
    if (server.hasArg("fade")) sh.fade = constrain(server.arg("fade").toInt(), 1, SHOW_FADE_MAX);
    if (server.hasArg("items")) {
      showItemsFromText(sh, server.arg("items"));
      uint8_t n = 0;                                     // alleen wat in een show mag
      for (uint8_t k = 0; k < sh.n; k++) {
        uint8_t key = sh.it[k].key;
        bool ok = key < NUM_MODES ? modeShowable(key) : key >= PROG_KEY ? key < PROG_KEY + MAX_PROGS
                : key >= SCENE_KEY && key < SCENE_KEY + MAX_SCENES;   // NUM_MODES..139 niet
        if (ok) sh.it[n++] = sh.it[k];
      }
      sh.n = n;
    }
    if (mode == MODE_SHOW && curShow == i) animFresh = true;
    designSaved();
  });
  server.on("/api/showdef", HTTP_DELETE, [] {
    int i = server.arg("i").toInt();
    if (i < 0 || i >= numShows) { server.send(404, "text/plain", "bestaat niet"); return; }
    for (int k = i; k + 1 < numShows; k++) shows[k] = shows[k + 1];
    numShows--;
    showsShowRemoved(i);
    if (mode == MODE_SHOW) animFresh = true;
    designSaved();
  });
  server.on("/api/showdef/play", HTTP_POST, [] {
    int i = server.arg("i").toInt();
    if (i < 0 || i >= numShows) { server.send(404, "text/plain", "bestaat niet"); return; }
    int32_t pk = peekArg();                            // &peek=sec: even tonen, daarna terug (peek.h)
    if (pk >= 0) peekBegin();
    curShow = i;
    if (pk < 0) prefs.putUChar("showidx", i);
    setMode(MODE_SHOW, pk < 0);
    if (pk >= 0) peekStarted(pk);
    sendJsonStatus();
  });
  // Tijdvakken: ?slots=17:00-20:00-0;20:00-23:00-1  (leeg = geen)
  server.on("/api/slots", HTTP_POST, [] {
    slotsFromText(server.arg("slots"));
    for (uint8_t k = 0; k < numSlots; k++) {
      bool pr = slots[k].show & SLOT_PROG;
      if (pr ? (slots[k].show & ~SLOT_PROG) >= numProgs : slots[k].show >= numShows) {
        server.send(400, "text/plain", "tijdvak " + String(k + 1) + (pr ? ": die demo bestaat niet" : ": die show bestaat niet")); return;
      }
    }
    designSaved();
  });

  // Scène afspelen: ?i=nr
  server.on("/api/scene/play", HTTP_POST, [] {
    int i = server.arg("i").toInt();
    if (i < 0 || i >= numScenes) { server.send(404, "text/plain", "bestaat niet"); return; }
    int32_t pk = peekArg();                            // &peek=sec: even tonen (peek.h)
    if (pk >= 0) peekBegin();
    curScene = i;
    if (pk < 0) prefs.putUChar("scene", i);
    sceneInvalidate();
    setMode(MODE_SCENE, pk < 0);
    if (pk >= 0) peekStarted(pk);
    sendJsonStatus();
  });
}
