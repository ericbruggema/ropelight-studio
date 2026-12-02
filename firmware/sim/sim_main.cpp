// Simulatie van de kerstman-firmware in de browser (WebAssembly, emscripten).
//
// De ECHTE firmware wordt meegecompileerd: tools/build_sim.py kopieert KerstmanLeds.ino naar de
// bouwmap (zodat een paar hardware-bestanden - leddriver.h, web_pages.h, web_sim.h - door de
// varianten in firmware/sim/override/ vervangen worden) en de Arduino/ESP-functies komen uit
// firmware/sim/shim/. Animaties, groepen, scènes, shows, demo's, het profielformaat en zelfs de
// web-endpoints (/api/group, /api/scene, ...) zijn dus precies die van de kerstman.
//
// JavaScript (web/sim.js) praat via deze functies:
//   sim_init(zaad)                       één keer
//   sim_open(tekst, n, backup, m)        ontwerp (profieltekst) openen; backup = /api/backup van de kerstman
//   sim_request(methode, url, body, n, formulier) -> HTTP-code; antwoord via sim_resp_*
//   sim_frame(ms)                        tijd vooruit + één ronde van loop(); geeft rgb (leds*3)
//   sim_profile_text()                   het (bewerkte) ontwerp als profieltekst (lengte: sim_text_len)
//   sim_boot()                           herstart: bij opstarten (startup.h) of het testpatroon
#include "KerstmanLeds.ino"

// ---------------------------------------------------------------- globale vervangers
uint64_t g_simUs = 1000000;          // virtuele tijd in microseconden (start op 1 s)
uint32_t g_simRand = 0x9E3779B9u;
SimSerial Serial;
SimESP ESP;
SimWiFi WiFi;
SimMDNS MDNS;
SimUpdate Update;
SimLittleFS LittleFS;
SimFileData g_simFiles[SIM_MAX_FILES];

#define SIM_EXPORT extern "C" __attribute__((used, visibility("default")))
#define SIM_IMPORT(name) extern "C" __attribute__((import_module("env"), import_name(#name)))

SIM_IMPORT(js_console) void js_console(const char *s, int n);
SIM_IMPORT(js_localtime) int js_localtime(int32_t *out);

static bool g_console = false;
void simConsole(const char *s, size_t n) { if (g_console && n) js_console(s, (int)n); }

bool getLocalTime(struct tm *t, uint32_t) {
  int32_t v[8];
  if (!js_localtime(v)) return false;
  memset(t, 0, sizeof(*t));
  t->tm_year = v[0]; t->tm_mon = v[1]; t->tm_mday = v[2]; t->tm_hour = v[3];
  t->tm_min = v[4]; t->tm_sec = v[5]; t->tm_wday = v[6]; t->tm_yday = v[7];
  return true;
}

// ---------------------------------------------------------------- export-hulpjes
static String g_text;                 // laatst opgevraagde tekst (profiel, fout)
static uint8_t g_rgb[MAX_LEDS * 3];

SIM_EXPORT void *sim_alloc(int n) { return malloc(n > 0 ? n : 1); }
SIM_EXPORT void sim_free(void *p) { free(p); }
SIM_EXPORT void sim_console(int on) { g_console = on; }
SIM_EXPORT int sim_leds() { return NUM_LEDS; }
SIM_EXPORT const char *sim_text() { return g_text.c_str(); }
SIM_EXPORT int sim_text_len() { return g_text.length(); }

SIM_EXPORT void sim_init(uint32_t seed) {
  static bool done = false;
  if (seed) g_simRand = seed;
  if (done) return;
  done = true;
  fastMathInit();
  prefs.begin("kerstman", false);
  strip.begin();
  ledInit(DATA_PIN, MAX_LEDS);
  strip.setBrightness(brightness);
  setupWeb();                          // alle handlers van de firmware registreren
}

// Ontwerp openen. backup: tekst van GET /api/backup van de echte kerstman (mag leeg zijn):
// opties per animatie, show-instellingen. Geeft 0 = gelukt, anders foutcode
// (de melding staat dan in sim_text()).
SIM_EXPORT int sim_open(const char *text, int n, const char *backup, int bn) {
  sim_init(0);
  prefs.clear();
  if (backup && bn > 0) restoreText(String(backup, bn));
  reloadSettings();                    // helderheid, snelheid, kleur, show-lijst (extras.h)
  powerMaxMa = 0;
  schedEnabled = false;                // de simulatie slaapt nooit en volgt geen tijdvakken
  activeSlot = -1;
  hlUntil = 0; previewOn = false; dbgFindLed = -1;
  xfStop(); showFadeMul = 255;
  LittleFS.clearAll();
  fsOk = true;
  File f = LittleFS.open("/p0.txt", "w");
  f.print(String(text, n));
  f.close();
  g_text = activateProfile(0);
  if (g_text.length()) return 1;
  if (!startupPlay()) setMode(6, false);   // "bij opstarten" van het ontwerp, anders de kleuren (geen testpatroon)
  g_text = "";
  return 0;
}

// "Herstart" van het geopende ontwerp: wat setup() aan het eind doet (startup.h). Niets gekozen of het
// onderdeel bestaat niet meer: het testpatroon. (De simulatie volgt geen tijdvakken.)
SIM_EXPORT void sim_boot() {
  sim_init(0);
  peekOn = false; activeSlot = -1; previewOn = false; dbgFindLed = -1;
  xfStop(); showFadeMul = 255;
  startupBoot();
}

// Antwoord van het laatste verzoek
static int g_code = 0;
SIM_EXPORT const char *sim_resp_body() { return server.respBody.c_str(); }
SIM_EXPORT int sim_resp_len() { return server.respBody.length(); }
SIM_EXPORT const char *sim_resp_type() { return server.respType.c_str(); }
SIM_EXPORT const char *sim_resp_headers() { return server.respHeaders.c_str(); }

static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; }
static String urlDecode(const char *s, int n) {
  String o; o.reserve(n);
  for (int i = 0; i < n; i++) {
    char c = s[i];
    if (c == '+') c = ' ';
    else if (c == '%' && i + 2 < n && hexv(s[i + 1]) >= 0 && hexv(s[i + 2]) >= 0) { c = hexv(s[i + 1]) * 16 + hexv(s[i + 2]); i += 2; }
    o.concat(c);
  }
  return o;
}
static void parseArgs(const char *s, int n) {
  int a = 0;
  while (a < n) {
    int e = a; while (e < n && s[e] != '&') e++;
    if (e > a && server.nArgs < WebServer::MAX_ARGS) {
      int eq = a; while (eq < e && s[eq] != '=') eq++;
      server.argNames[server.nArgs] = urlDecode(s + a, eq - a);
      server.argVals[server.nArgs] = eq < e ? urlDecode(s + eq + 1, e - eq - 1) : String();
      server.nArgs++;
    }
    a = e + 1;
  }
}

// Een verzoek uitvoeren alsof het over wifi binnenkwam. form = body is application/x-www-form-urlencoded.
SIM_EXPORT int sim_request(const char *method, const char *url, const char *body, int bn, int form) {
  sim_init(0);
  HTTPMethod m = HTTP_GET;
  if (!strcmp(method, "POST")) m = HTTP_POST;
  else if (!strcmp(method, "DELETE")) m = HTTP_DELETE;
  else if (!strcmp(method, "PUT")) m = HTTP_PUT;
  else if (!strcmp(method, "PATCH")) m = HTTP_PATCH;
  const char *q = strchr(url, '?');
  int pl = q ? (int)(q - url) : (int)strlen(url);
  server.curMethod = m;
  server.curUri = String(url, pl);
  server.nArgs = 0;
  if (q) parseArgs(q + 1, strlen(q + 1));
  if (body && bn > 0) {
    if (form) parseArgs(body, bn);
    else if (server.nArgs < WebServer::MAX_ARGS) { server.argNames[server.nArgs] = "plain"; server.argVals[server.nArgs++] = String(body, bn); }
  }
  server.respCode = 0; server.respType = ""; server.respBody = ""; server.respHeaders = "";
  WebServer::THandlerFunction *fn = nullptr;
  for (int k = 0; k < server.nRoutes && !fn; k++)
    if (server.routes[k].path == server.curUri && (server.routes[k].method == m || server.routes[k].method == HTTP_ANY)) fn = &server.routes[k].fn;
  auto run = [&]() -> bool {
    if (fn) (*fn)();
    else server.send(404, "text/plain", "niet gevonden (simulatie)");
    return true;
  };
  if (server.middleware) server.middleware(server, run); else run();
  g_code = server.respCode ? server.respCode : 500;
  return g_code;
}

// Tijd ms vooruit en één ronde van loop(). Geeft de kleuren zoals /api/pixels ze zou geven
// (dus na rol "uit", show-faden en tikrimpels), plus het mengen van een show-overgang.
SIM_EXPORT uint8_t *sim_frame(int ms) {
  sim_init(0);
  if (ms < 0) ms = 0;
  if (ms > 1000) ms = 1000;
  g_simUs += (uint64_t)ms * 1000;
  loop();
  uint16_t n = NUM_LEDS;
  for (uint16_t i = 0; i < n; i++) {
    uint32_t c = strip.getPixelColor(i);
    g_rgb[3 * i] = c >> 16; g_rgb[3 * i + 1] = c >> 8; g_rgb[3 * i + 2] = c;
  }
  if (xfOn && xfLeds == n) {                          // mengen: zoals doShow() het naar de leds stuurt
    uint32_t e = millis() - xfT0;
    if (e < xfMs) {
      uint32_t f = e * 255 / xfMs, g = 255 - f;
      uint8_t br = strip.getBrightness() + 1;           // xfBuf staat in GRB, met helderheid
      for (uint16_t i = 0; i < n; i++) {
        const uint8_t *p = xfBuf + 3 * i;
        uint32_t old[3] = {p[1], p[0], p[2]};
        for (uint8_t k = 0; k < 3; k++) {
          uint32_t o = br ? (old[k] << 8) / br : old[k];
          if (o > 255) o = 255;
          g_rgb[3 * i + k] = (o * g + g_rgb[3 * i + k] * f) >> 8;
        }
      }
    }
  }
  return g_rgb;
}

SIM_EXPORT int sim_profile_text() {
  g_text = profileText();
  return g_text.length();
}

// Opties voor de animatie die nu speelt (niet bewaard)
SIM_EXPORT void sim_apply_opts(int mask, const uint8_t *v) {
  memcpy(optVal, v, NOPT); optMask = mask; optMode = mode;
  animFresh = true;
}

// Huidige virtuele tijd in ms (voor de statusbalk)
SIM_EXPORT uint32_t sim_millis() { return millis(); }
