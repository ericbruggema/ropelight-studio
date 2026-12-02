// Kerstman-op-fiets LED controller
// ESP32-C3 Super Mini, WS2812B data op GPIO5, 516 leds.
//
// Modi:
//   0 chase   - één led loopt langs, nummer verschijnt op serial (tellen/volgorde)
//   1 map     - aan/uit-patroon voor camera-mapping (zie mapper/decode.py)
//   2 rainbow - regenboog over led-nummers
//   3 sweepx  - veeg links -> rechts   (heeft een map nodig)
//   4 sweepy  - veeg boven -> onder    (heeft een map nodig)
//   5 center  - ringen vanuit het midden (heeft een map nodig)
//   6 kleuren - originele kleuren per blok (wit/rood/groen)
//
// Bediening
//   Serial (115200): mode N | map | off | led N | test | bright B
//                    wifi (stap voor stap instellen) | wifi status | ip | wifi forget
//   Wifi: http://ropelight-studio.local (of het IP-adres uit de log).
//   Zonder wifi-gegevens, of als verbinden mislukt, start de ESP een eigen
//   netwerk "RopeLight-Setup" (wachtwoord ropelight123, adres http://192.168.4.1).
//
// Web-API (voor de pc-decoder en later de Android-app)
//   GET  /api/status            -> JSON met modus, helderheid, map, wifi
//   POST /api/mode?m=N          -> modus kiezen (wordt onthouden)
//   POST /api/bright?b=B        -> helderheid 1..255 (wordt onthouden)
//   POST /api/map/start         -> map-patroon starten vanaf slot 0 nu
//   GET  /api/map               -> huidige map, regels "x y" (0..255)
//   POST /api/map               -> nieuwe map opslaan (zelfde formaat, 516 regels)
//   DELETE /api/map             -> opgeslagen map wissen
//   POST /api/wifi?ssid=..&pass=.. -> wifi-gegevens opslaan en herstarten

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <Update.h>
#include "ledmap.h"
#include "web_pages.h"

// Aantal leds en datapin komen uit het actieve profiel (profiles.h) en kunnen zonder
// herstart wisselen. Arrays zijn gemaakt voor maximaal MAX_LEDS (mapping-code: 10 bits).
// De NeoPixel-bibliotheek is alleen nog de pixelbuffer (3 bytes per led); versturen doet
// leddriver.h (RMT op de achtergrond), strip.show() wordt nergens gebruikt.
#define MAX_LEDS   1000
uint16_t numLeds = 516;       // precies het aantal: een te grote buffer = niets op de strip
uint8_t  dataPin = 5;
#define NUM_LEDS numLeds
#define DATA_PIN dataPin
#define HOSTNAME   "ropelight-studio"
#define AP_SSID    "RopeLight-Setup"
#define AP_PASS    "ropelight123"

// Alles wat via LOG gaat komt op de seriële poort én in het logboek van het Debug-tabblad
// (laatste 120 regels, met tijd sinds opstarten).
#define LOG(...) logPrintf(__VA_ARGS__)
#define LOG_LINES 40      // 40 x 100 tekens = 4 KB werkgeheugen (was 80: geheugen is krap, zie webpool.h)
#define LOG_LEN   100
static char logLines[LOG_LINES][LOG_LEN];
static uint32_t logSeq = 0;
static char logPart[LOG_LEN];
static uint8_t logPartLen = 0;

#ifndef __EMSCRIPTEN__
static portMUX_TYPE logMux = portMUX_INITIALIZER_UNLOCKED;   // LOG komt ook uit de wifi-taak (onWifiEvent)
#endif
static void logPrintf(const char *fmt, ...) {
  char buf[256];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  Serial.print(buf);
  char stamp[16];
  snprintf(stamp, sizeof stamp, "[%7.1f] ", millis() / 1000.0f);
  uint8_t sl = strlen(stamp);
#ifndef __EMSCRIPTEN__
  portENTER_CRITICAL(&logMux);
#endif
  for (char *c = buf; *c; c++) {
    if (logPartLen == 0) { memcpy(logPart, stamp, sl); logPartLen = sl; }
    if (*c == '\n' || logPartLen >= LOG_LEN - 1) {
      logPart[logPartLen] = 0;
      memcpy(logLines[logSeq % LOG_LINES], logPart, LOG_LEN);
      logSeq++; logPartLen = 0;
      if (*c == '\n') continue;
      memcpy(logPart, stamp, sl); logPartLen = sl;
    }
    logPart[logPartLen++] = *c;
  }
#ifndef __EMSCRIPTEN__
  portEXIT_CRITICAL(&logMux);
#endif
}


// Debug-metingen die al vroeg nodig zijn (wifi-gebeurtenissen, modus kiezen)
static uint16_t dbgWifiConnects = 0;     // hoe vaak (opnieuw) verbonden
static uint8_t  dbgLastDiscReason = 0;   // laatste reden van verbreken
static int16_t  dbgFindLed = -1;         // led zoeken: deze led licht op (-1 = uit)
static uint8_t  dbgModeBeforeFind = 6;

// ---- Mapping-patroon: MOET gelijk zijn aan mapper/decode.py ----
#define SLOT_MS       200     // 5 "beelden" per seconde
#define SYNC_SLOTS    2       // wit = start van een cyclus
#define DATA_BITS     10      // led-nummer, max 1024 leds
#define CHECK_BITS    2       // pariteit even bits, pariteit oneven bits
#define CODE_SLOTS    (2 * (DATA_BITS + CHECK_BITS))
// cyclus: [wit x2][zwart][24 code-slots][zwart x2] = 29 slots = 5,8 s
// Elk bit = 2 slots: 1 = rood-uit, 0 = uit-rood. De camera hoeft alleen te zien
// welke helft feller is, dus overbelichting en auto-belichting maken niet uit.
#define CYCLE_SLOTS   (SYNC_SLOTS + 1 + CODE_SLOTS + 2)
#define MAP_BRIGHT    40      // laag: minder overstraling op camera en minder stroom

Adafruit_NeoPixel strip(NUM_LEDS, DATA_PIN, NEO_GRB + NEO_KHZ800);
// Geheugenmeting (diagnose, /api/debug "heap_marks"): vrij geheugen na elke opstartstap
static const char *heapMarkName[10]; static uint32_t heapMarkVal[10]; static uint8_t heapMarkN = 0;
static void heapMark(const char *n) { if (heapMarkN < 10) { heapMarkName[heapMarkN] = n; heapMarkVal[heapMarkN++] = ESP.getFreeHeap(); } }
#include "webpool.h"                    // wachtrij: lege browserverbindingen houden de server niet vast
PoolWebServer server(80);
// GET /api/log: eerste regel = volgnummer voor de volgende keer, dan de regels na `since`.
// In stukjes van ~1 KB versturen (chunked) in plaats van één String van 8 KB: minder versnippering van het geheugen.
static void logSend(uint32_t since) {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/plain", "");
  char buf[1024];
  size_t n = snprintf(buf, sizeof buf, "%lu\n", (unsigned long)logSeq);
  uint32_t start = max<uint32_t>(since, logSeq > LOG_LINES ? logSeq - LOG_LINES : 0);
  for (uint32_t k = start; k < logSeq; k++) {
    const char *l = logLines[k % LOG_LINES];
    size_t len = strnlen(l, LOG_LEN);
    if (n + len + 1 > sizeof buf) { server.sendContent(buf, n); n = 0; }
    memcpy(buf + n, l, len); n += len; buf[n++] = '\n';
  }
  if (n) server.sendContent(buf, n);
}
DNSServer dns;                  // captive portal: elk domein -> de ESP (alleen in eigen netwerk)
Preferences prefs;

const uint8_t NUM_MODES = 111;
const char *MODE_NAMES[NUM_MODES] = {
  "chase", "map", "rainbow", "sweepx", "sweepy", "center", "kleuren",
  "zwaai", "wielen", "fietsen", "glans", "vuurwerkpijl", "vuurrad", "vuurwerkshow",
  "stuiterlijnen", "radar", "scanner", "stuiterbal", "sneeuw", "ademgolf", "twinkel", "kleurverf", "show",
  "hohoho", "vuur", "bliksem", "noorderlicht", "kaarsjes", "pacman",
  "meteoren", "ruitenwisser", "explosie", "aftellen", "klok",
  "hartslag", "snoepstok", "kerstboom", "rijp", "sterrenhemel", "cadeautjes", "lavalamp", "plasma",
  "kleurenwiel", "discobal", "spotlicht", "vijver", "snake", "tetris", "pingpong", "wind", "matrix", "scene",
  "vuurvliegjes", "zeegolven", "zonsopkomst", "herfstbladeren", "onweer", "warp", "zwartgat", "pulsar",
  "caleidoscoop", "mieren", "botsautos", "vuurtoren", "stadionwave", "domino", "confetti", "glitterbal", "neonbord",
  "waterval", "bloei", "zandloper", "getijden", "radarecho", "hartmonitor", "laserscan", "glitch", "laadbalk", "hologram",
  "tikkertje", "schilder", "doolhof", "kettingreactie", "memory", "parade", "valentijn", "halloween", "pasen", "koningsdag", "tekst",
  "kerstslinger", "stroboscoop", "praten", "mozaiek",
  "sneeuwbol", "kerstlampen", "oplossen", "ogen", "zeepbellen", "wolken", "schaduwen", "popcorn", "gameoflife", "verkeerslicht", "julia", "lissajous", "dna", "tartan", "zonnestralen", "tvlicht", "afbeelding"};
const uint8_t MODE_SHOW = 22;
const uint8_t MODE_OFF = 255;
const uint8_t MODE_TEST = 254;          // testpatroon (drawTestPattern): bij opstarten zonder keuze, /api/testpattern
// MODE_PROG (253, een demo) staat in programs.h

// Demo's (programs.h, prog_host.h): al nodig in doShow()
static bool    progRun = false;         // er speelt een demo (los of als showonderdeel)
static uint8_t progFadeMul = 255;       // overgang "via zwart" van een demo (bovenop showFadeMul)
static void progPost();                 // bovenlagen en helderheid van de demo over het beeld

uint8_t  mode = 6;
uint8_t  brightness = 50;
uint32_t mapStartMs = 0;        // map-patroon telt slots vanaf dit moment
uint32_t showCount = 0, lastShowUs = 0;   // lastShowUs: zo lang wachtte de laatste show (vorig beeld nog onderweg)

// Stroomlimiet (NVS "maxma", 0 = uit): het beeld wordt omlaag geschaald als de schatting erboven komt
uint16_t powerMaxMa = 0;
// Voeding (alleen voor de berekening op de pagina en de schatting): vermogen in W (0 = onbekend),
// spanning in V, en wat één led op vol wit trekt in mA (WS2812B ~60 mA). NVS "psuw", "volt", "ledma".
uint16_t psuWatt = 0;
uint8_t  psuVolt = 5, ledFullMa = 60;
uint32_t powerLastMa = 0;       // laatste schatting in mA, na begrenzing
bool     powerLimited = false;

#include "leddriver.h"

// Animatietijd: loopt sneller/langzamer met de snelheid (25..400 %)
uint32_t animMs = 0;
uint32_t animEpoch = 0;        // animMs bij het begin van de animatie: tsec() telt vanaf hier (float blijft nauwkeurig)
float    animDt = 0;            // seconden sinds het vorige beeld (geschaald)
uint16_t animSpeed = 100;
uint16_t accentHue = 0;         // kleur voor radar, bal, lijnen, kleurverf (0..65535)
uint16_t showSeconds = 60;      // show-modus: zo lang per animatie
bool     showRandom = false;    // show-modus: willekeurige volgorde

// Tijdschema (lokale tijd via internet): alleen aan tussen schedOn en schedOff
bool     schedEnabled = false;
uint16_t schedOn = 17 * 60, schedOff = 23 * 60;   // minuten na middernacht
bool     schedSleeping = false;
bool     newYearAuto = true;    // 31 dec 23:59: automatisch aftellen + vuurwerk

// Positie per led, 0..255 (x: links->rechts, y: boven->onder)
uint8_t  mapX[MAX_LEDS], mapY[MAX_LEDS];
// posX/posY lezen via deze wijzers: een laag in een scène kan zijn groep "uitrekken"
// naar 0..255 door tijdelijk andere tabellen te gebruiken.
uint8_t *curX = mapX, *curY = mapY;
// Kaart voor animaties. Is het ontwerp veel breder dan hoog (of andersom, bv. 100x10), dan wordt het
// uitgerekt naar 0..255 in beide richtingen; anders lopen boven->onder, stuiterbal enz. maar over een
// smal strookje en lijkt alles tegelijk aan te gaan. Ontwerpen die ongeveer vierkant zijn blijven gelijk.
uint8_t  animX[MAX_LEDS], animY[MAX_LEDS];
float    stX0 = 0, stXs = 1, stY0 = 0, stYs = 1;  // kaart -> animatie: (x - stX0) * stXs
static void buildAnimMap() {
  uint8_t x0 = 255, x1 = 0, y0 = 255, y1 = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    x0 = min(x0, mapX[i]); x1 = max(x1, mapX[i]); y0 = min(y0, mapY[i]); y1 = max(y1, mapY[i]);
  }
  float w = x1 > x0 ? x1 - x0 : 1, h = y1 > y0 ? y1 - y0 : 1;
  bool stretch = NUM_LEDS > 1 && (w > 2 * h || h > 2 * w);
  if (stretch) { stX0 = x0; stXs = 255.0f / w; stY0 = y0; stYs = 255.0f / h; }
  else { stX0 = 0; stXs = 1; stY0 = 0; stYs = 1; }
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    animX[i] = constrain(lroundf((mapX[i] - stX0) * stXs), 0, 255);
    animY[i] = constrain(lroundf((mapY[i] - stY0) * stYs), 0, 255);
  }
  curX = animX; curY = animY;
}
bool     haveMap = false;
const char *mapSource = "geen";

// ---------------------------------------------------------------- leds

// ---- Tik op het voorbeeld (webpagina): rimpeling over de huidige animatie heen
struct Tap { bool on; float x, y; uint32_t t0; uint16_t hue; };
static Tap taps[6];
bool tapsActive = false;
static inline uint8_t posX(uint16_t i);
static inline uint8_t posY(uint16_t i);
extern uint8_t mode;

static void addTap(float x, float y, uint16_t hue) {
  Tap *slot = &taps[0];
  for (auto &t : taps) { if (!t.on) { slot = &t; break; } if (t.t0 < slot->t0) slot = &t; }
  *slot = {true, (x - stX0) * stXs, (y - stY0) * stYs, millis(), hue};   // in animatie-coördinaten
}

static void applyTaps() {
  uint32_t now = millis();
  tapsActive = false;
  for (auto &t : taps) if (t.on && now - t.t0 > 2000) t.on = false; else if (t.on) tapsActive = true;
  if (!tapsActive || mode == 1) return;                 // niet tijdens het scanpatroon
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float add[3] = {0, 0, 0};
    for (auto &t : taps) {
      if (!t.on) continue;
      float age = (now - t.t0) / 1000.0f, d = hypotf(posX(i) - t.x, posY(i) - t.y);
      for (uint8_t k = 0; k < 2; k++) {
        float ring = fabsf(d - (age * 120 - k * 28));
        if (ring < 9) {
          float v = (1 - ring / 9) * (1 - age / 2) * (k ? 0.5f : 1);
          uint32_t c = strip.ColorHSV(t.hue);
          add[0] += ((c >> 16) & 255) * v; add[1] += ((c >> 8) & 255) * v; add[2] += (c & 255) * v;
        }
      }
    }
    if (add[0] + add[1] + add[2] < 1) continue;
    uint32_t c = strip.getPixelColor(i);
    strip.setPixelColor(i, min(255, (int)((c >> 16) & 255) + (int)add[0]),
                        min(255, (int)((c >> 8) & 255) + (int)add[1]), min(255, (int)(c & 255) + (int)add[2]));
  }
}

// ---- Show-overgang "mengen": het laatst verstuurde beeld van het oude onderdeel vloeit over
// in het nieuwe, dat al live speelt. Alleen in de zendbuffer: de pixelbuffer (strip) blijft
// het echte beeld van de animatie, want sommige animaties lezen hun vorige beeld terug.
static uint8_t  xfBuf[MAX_LEDS * 3];
static bool     xfOn = false;
static uint16_t xfLeds = 0;
static uint32_t xfT0 = 0, xfMs = 1000;
static bool     xfHand = false;                         // crossfader (live.h): xfMix bepaalt het mengen, niet de tijd
static uint8_t  xfMix = 0;

static void xfStart(uint32_t ms) {                      // momentopname van wat er nu op de leds staat
  if (xfHand) return;                                   // crossfader houdt het beeld van A vast
  if (!ledTx || !ledWait()) { xfOn = false; return; }
  xfLeds = NUM_LEDS;
  memcpy(xfBuf, ledTx, (size_t)xfLeds * 3);
  xfT0 = millis(); xfMs = max<uint32_t>(ms, 1); xfOn = true;
}
static void xfStop() { if (!xfHand) xfOn = false; }

// Geschatte stroom van het beeld in buf (al met helderheid): 0,6 mA rust per led +
// 15 mA per kleurkanaal op 255 (zelfde formule als vroeger estimateAmps()). Boven de
// limiet: alles evenredig omlaag schalen. Alles in gehele getallen (microampère).
static void powerLimit(uint8_t *buf, uint16_t n) {
  uint32_t n3 = (uint32_t)n * 3, sum = 0;
  for (uint32_t k = 0; k < n3; k++) sum += buf[k];
  uint32_t idleUa = (uint32_t)n * 600, chanUa = (uint64_t)sum * ledFullMa * 1000UL / 765;   // per kanaal 1/3 van vol wit, 765 = 3*255
  powerLimited = false;
  if (powerMaxMa && idleUa + chanUa > (uint32_t)powerMaxMa * 1000) {
    uint32_t maxUa = (uint32_t)powerMaxMa * 1000;
    uint32_t scale = maxUa > idleUa ? (uint32_t)(((uint64_t)(maxUa - idleUa) << 16) / chanUa) : 0;   // < 65536
    uint32_t sum2 = 0;
    for (uint32_t k = 0; k < n3; k++) { uint8_t v = (buf[k] * scale) >> 16; buf[k] = v; sum2 += v; }
    chanUa = (uint64_t)sum2 * ledFullMa * 1000UL / 765;
    powerLimited = true;
  }
  powerLastMa = (idleUa + chanUa + 500) / 1000;
}

static uint8_t showFadeMulRef();
// Simulatie-ontwerp: alles wordt berekend (voorbeeld op de telefoon), maar niets gaat naar de leds
bool simMode = false;
static void applyOffLeds(uint8_t *px, uint16_t n);
static void ledClearOnce() {                           // echte leds één keer uit (bij overschakelen op simulatie)
  uint8_t *out = ledBegin();
  if (!out) return;
  memset(out, 0, (uint32_t)min<uint16_t>(NUM_LEDS, ledMax) * 3);
  ledSend(min<uint16_t>(NUM_LEDS, ledMax));
}

uint8_t dimMul = 255;           // helderheid volgens de klok (clock.h): 255 = vol
static void liveLeds(uint8_t *out, uint32_t n3);        // live.h: flitsen / zwart
static void liveRgb(uint8_t *rgb, uint16_t i0, uint16_t n);
static void ledPush();
static void doShow() {
  if (progRun) progPost();
  applyTaps();
  uint8_t fm = showFadeMulRef();
  uint16_t n = NUM_LEDS;
  uint32_t n3 = (uint32_t)n * 3;
  uint8_t *px = strip.getPixels();
  if (fm < 255) { for (uint32_t k = 0; k < n3; k++) px[k] = (px[k] * fm) >> 8; }
  applyOffLeds(px, n);
  ledPush();
}
// Het beeld in de pixelbuffer versturen (ook opnieuw, voor flitsen/zwart als er niets nieuws getekend wordt)
static void ledPush() {
  uint16_t n = NUM_LEDS;
  uint32_t n3 = (uint32_t)n * 3;
  uint8_t *px = strip.getPixels();
  if (simMode) {                                        // niet versturen; wel ongeveer de echte beeldtijd aanhouden
    static uint32_t lastSim = 0;
    uint32_t need = (uint32_t)n * 30, el = micros() - lastSim;
    if (el < need) delay((need - el) / 1000);
    lastSim = micros();
    lastShowUs = 0; showCount++;
    return;
  }
  uint32_t t = micros();
  uint8_t *out = ledBegin();                            // wacht alleen als het vorige beeld nog onderweg is
  lastShowUs = micros() - t;
  showCount++;
  if (!out || !px) return;
  if (n > ledMax) { n = ledMax; n3 = (uint32_t)n * 3; }
  uint32_t f = 255;
  if (xfOn) {
    uint32_t e = millis() - xfT0;
    if (xfLeds != NUM_LEDS) xfOn = false; else if (xfHand) f = xfMix; else if (e >= xfMs) xfOn = false; else f = e * 255 / xfMs;
  }
  if (xfOn) {                                           // mengen: oud * (255 - f) + nieuw * f
    uint32_t g = 255 - f;
    for (uint32_t k = 0; k < n3; k++) out[k] = (xfBuf[k] * g + px[k] * f) >> 8;
  } else memcpy(out, px, n3);
  liveLeds(out, n3);
  if (dimMul < 255) { uint32_t dm = dimMul + 1; for (uint32_t k = 0; k < n3; k++) out[k] = (out[k] * dm) >> 8; }   // gedimd (alleen de leds, niet het voorbeeld)
  powerLimit(out, n);
  t = micros();
  ledSend(n);
  lastShowUs += micros() - t;
}

// Kleurblokken van de kerstman (alleen nog gebruikt om het eerste profiel te maken)
struct LedBlock { uint16_t start, end; uint8_t r, g, b; };
static const LedBlock blocks[] = {
  {0, 104, 255, 255, 255}, {105, 119, 255, 0, 0}, {120, 135, 0, 255, 0},
  {136, 221, 255, 0, 0},   {222, 234, 0, 255, 0}, {235, 250, 255, 0, 0},
  {251, 252, 255, 255, 255}, {253, 258, 0, 255, 0}, {259, 419, 255, 255, 255},
  {420, 422, 0, 255, 0},   {423, 430, 255, 0, 0}, {431, 433, 255, 255, 255},
  {434, 444, 0, 255, 0},   {445, 446, 255, 255, 255}, {447, 451, 255, 0, 0},
  {452, 494, 255, 255, 255}, {495, 506, 255, 0, 0}, {507, 515, 255, 255, 255},
};
const uint8_t NUM_BLOCKS = sizeof(blocks) / sizeof(blocks[0]);

// Bit nummer b van de code voor led i (10 data-bits + 2 controle-bits)
static uint8_t codeBit(uint16_t i, uint8_t b) {
  if (b < DATA_BITS) return (i >> b) & 1;
  uint8_t p = 0;
  for (uint8_t k = (b == DATA_BITS ? 0 : 1); k < DATA_BITS; k += 2) p ^= (i >> k) & 1;
  return p;
}

// Is led i aan in code-slot s?  bit 1 -> eerste helft aan, bit 0 -> tweede helft aan
static bool codeOn(uint16_t i, uint8_t s) {
  return codeBit(i, s / 2) == ((s % 2 == 0) ? 1 : 0);
}

static void showMapPattern() {
  uint32_t slot = ((millis() - mapStartMs) / SLOT_MS) % CYCLE_SLOTS;
  static int32_t lastSlot = -1;
  if ((int32_t)slot == lastSlot) return;
  lastSlot = slot;
  strip.setBrightness(255);
  if (slot < SYNC_SLOTS) {
    strip.fill(strip.Color(MAP_BRIGHT / 2, MAP_BRIGHT / 2, MAP_BRIGHT / 2), 0, NUM_LEDS);
  } else if (slot == SYNC_SLOTS || slot >= SYNC_SLOTS + 1 + CODE_SLOTS) {
    strip.clear();
  } else {
    uint8_t s = slot - SYNC_SLOTS - 1;
    for (uint16_t i = 0; i < NUM_LEDS; i++)
      strip.setPixelColor(i, codeOn(i, s) ? strip.Color(MAP_BRIGHT, 0, 0) : 0);
  }
  doShow();
}

// Positie 0..255; zonder map: led-nummer verdeeld over 0..255
static inline uint8_t posX(uint16_t i) { return curX[i]; }
static inline uint8_t posY(uint16_t i) { return curY[i]; }

static void showSweep(bool vertical) {
  uint8_t head = (animMs / 8) & 0xFF;           // ~2 s per veeg
  uint16_t hue = animMs * 4;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t p = vertical ? posY(i) : posX(i);
    uint8_t dist = head - p;                      // wrapt: staart achter de kop
    uint8_t v = dist < 60 ? 255 - dist * 4 : 0;
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue + p * 64, 255, v)));
  }
  doShow();
}

static void showCenter() {
  float t = animMs / 1000.0f;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float dx = posX(i) - 128.0f, dy = posY(i) - 128.0f;
    float r = sqrtf(dx * dx + dy * dy);
    float w = sinf(r / 18.0f - t * 4.0f);
    uint8_t v = w > 0 ? (uint8_t)(w * 255) : 0;
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV((uint16_t)(r * 200), 255, v)));
  }
  doShow();
}

static void showRainbow() {
  uint16_t base = animMs * 10;
  for (uint16_t i = 0; i < NUM_LEDS; i++)
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(base + i * 65536UL / 120)));
  doShow();
}

static void showChase() {
  static uint16_t pos = 0;
  static uint32_t last = 0;
  if (millis() - last < 60) return;
  last = millis();
  strip.clear();
  strip.setPixelColor(pos, pos % 50 == 0 ? strip.Color(255, 0, 0) : strip.Color(255, 255, 255));
  doShow();
  if (pos % 10 == 0) LOG("chase led %u\n", pos);
  pos = (pos + 1) % NUM_LEDS;
}

#include "options.h"
#include "groups.h"
#include "fastmath.h"
#include "animations.h"
#include "animations2.h"
#include "animations3.h"
#include "animations4.h"
#include "animations5.h"
#include "animations6.h"                // 90..93 kerstslinger, stroboscoop, praten, mozaïek
#include "animations7.h"                // 94..97
#include "animations8.h"                // 98..103
#include "animations9.h"                // 104..109
#include "text.h"                      // 89 tekstscroller (font5x7.h)
static void animImage();                // 110 afbeelding (image.h, na profiles.h)
static String imgPath(uint8_t i);
#include "programs.h"                   // demo's: parser + VM (puur C++, ook voor de simulatie)
#include "scenes.h"
#include "shows.h"
#include "fastmath_end.h"

// Demo's (prog_host.h, verderop)
static bool progKeyPlayable(uint8_t i);
static bool progEndlessIdx(uint8_t i);
static bool progInShowActive();
static bool progInShowDone();
static bool progStartInShow(uint8_t i);
static void progAbort();
static bool progPrepare();
static void progBegin();
static void progFrame();
static void progTap();
static void progStartFromSlot(uint8_t i);
static String progStatusJson();

// Show-modus wisselt tussen deze animaties
// (Zwaaien 7, Wielen 8, Fietsen 9 en Ho-ho-ho 23 horen bij een ontwerp: alleen als laag in een scène)
static const uint8_t SHOW_LIST[] = {13, 24, 18, 3, 12, 26, 20, 14, 10, 25, 17, 4, 28, 15, 21, 27, 19, 29, 5, 16, 31, 11, 2, 30,
                                     35, 41, 38, 46, 40, 45, 36, 49, 34, 43, 39, 50, 42, 37, 47, 44, 48, 6, 33, 32};
// Welke animaties in de show zitten (bit per modus); in te stellen via de webpagina
static uint64_t showMask = 0;
static uint64_t defaultShowMask() {
  uint64_t m = 0;
  for (uint8_t k = 0; k < sizeof(SHOW_LIST); k++)
    if (SHOW_LIST[k] != 6 && SHOW_LIST[k] != 32 && SHOW_LIST[k] != 33) m |= 1ULL << SHOW_LIST[k];
  return m;
}
static bool inShow(uint8_t m) { return m < 64 && ((showMask >> m) & 1); }

// Eigen volgorde van de oude show (sleutels: modus of scène). Wat er niet in staat,
// komt erachter in de standaardvolgorde.
static uint8_t showOrder[96];
static uint8_t showOrderLen = 0;

static bool showKeyOn(uint8_t key) {
  if (key < NUM_MODES) return key < NUM_MODES && key != MODE_SHOW && key != MODE_SCENE && !modeNeeds(key) && inShow(key);
  if (key >= SCENE_KEY) { uint8_t s = key - SCENE_KEY; return s < numScenes && scenes[s].show && scenes[s].nl; }
  return false;                                       // NUM_MODES..139: vrij (vroeger favorieten 100..139)
}
// Mag deze sleutel in een show van het actieve ontwerp spelen?
static bool modeShowable(uint8_t m) { return m < NUM_MODES && m != 1 && m != MODE_SHOW && m != MODE_SCENE && !modeNeeds(m); }
static bool showKeyPlayable(uint8_t key) {
  if (key < NUM_MODES) return modeShowable(key);
  if (key >= PROG_KEY) return key < PROG_KEY + MAX_PROGS && progKeyPlayable(key - PROG_KEY);
  if (key >= SCENE_KEY) { uint8_t s = key - SCENE_KEY; return s < numScenes && scenes[s].nl; }
  return false;                                       // NUM_MODES..139: vrij (vroeger favorieten 100..139)
}
static uint8_t showFadeMulRef() { return progFadeMul == 255 ? showFadeMul : (uint8_t)(showFadeMul * progFadeMul / 255); }
static bool showKeyValid(int v) { return (v >= 0 && v < NUM_MODES) || (v >= SCENE_KEY && v < SCENE_KEY + MAX_SCENES); }
#define SHOW_SEQ_MAX (sizeof(SHOW_LIST) + 3 + MAX_SCENES)   // oude show (omzetten)

static uint8_t buildOldShowSeq(uint8_t *seq) {
  bool used[SCENE_KEY + MAX_SCENES] = {false};
  uint8_t n = 0;
  auto add = [&](uint8_t key) { if (n < SHOW_SEQ_MAX && showKeyValid(key) && !used[key] && showKeyOn(key)) { used[key] = true; seq[n++] = key; } };
  for (uint8_t k = 0; k < showOrderLen; k++) add(showOrder[k]);
  for (uint8_t k = 0; k < sizeof(SHOW_LIST); k++) add(SHOW_LIST[k]);
  for (uint8_t sc = 0; sc < MAX_SCENES; sc++) add(SCENE_KEY + sc);
  return n;
}

// Onderdelen van de gekozen show die nu speelbaar zijn (+ hun duur in seconden)
// raw: de eigen duur zoals ingesteld (0 = standaard / bij een demo "eigen tijd")
static uint8_t buildShowSeq(uint8_t *seq, uint16_t *secs = nullptr, uint16_t *raw = nullptr) {
  if (curShow < 0 || curShow >= numShows) return 0;
  const ShowDef &sh = shows[curShow];
  uint8_t n = 0;
  for (uint8_t k = 0; k < sh.n; k++)
    if (showKeyPlayable(sh.it[k].key)) {
      if (secs) secs[n] = sh.it[k].secs ? sh.it[k].secs : sh.secs;
      if (raw) raw[n] = sh.it[k].secs;
      seq[n++] = sh.it[k].key;
    }
  return n;
}
// Welke modus speelt een show-sleutel
static uint8_t showKeyMode(uint8_t key) {
  if (key < NUM_MODES) return key;
  if (key >= PROG_KEY) return MODE_PROG;
  if (key >= SCENE_KEY) return MODE_SCENE;
  return 6;
}

static String showSeqText() {
  uint8_t seq[MAX_SHOW_ITEMS];
  uint8_t n = buildShowSeq(seq);
  String t;
  for (uint8_t k = 0; k < n; k++) { if (k) t += ','; t += seq[k]; }
  return t;
}

// Voor de statusbalk: wat speelt er echt, sinds wanneer, en waar staat de show
static uint8_t  playMode = 6;
static uint32_t playSince = 0;
static uint8_t  showPos = 0, showItems = 0;
static uint32_t showSince = 0;
static bool     showRestart = true;    // show vanaf het begin (setMode); anders blijft een opnieuw tekenen (animFresh) op dezelfde plek
static uint32_t showResumeLeftMs = 0;  // na "even tonen": dit onderdeel nog zo lang (0 = gewoon de hele duur)
static int16_t  showJumpTo = -1;       // statusbalk: naar onderdeel (0-based), of
static int8_t   showJumpDir = 0;       //   1 volgende / -1 vorige

// Testpatroon: blokjes van 10 leds rood, groen, blauw over de hele strip, met de gewone helderheid en
// stroomlimiet (doShow). Elke ronde opnieuw getekend, dus het blijft staan tot er iets anders gekozen wordt.
static void drawTestPattern() {
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t b = (i / 10) % 3;
    strip.setPixelColor(i, strip.Color(b == 0 ? 255 : 0, b == 1 ? 255 : 0, b == 2 ? 255 : 0));
  }
  doShow();
}

static void runAnim(uint8_t m) {
  switch (m) {
    case 0: animChaseOpt(); break;
    case 1: showMapPattern(); break;
    case 2: animRainbowOpt(); break;
    case 3: animSweepOpt(false); break;
    case 4: animSweepOpt(true); break;
    case 5: animCenterOpt(); break;
    case 6: animColors(); break;
    case 7: animWave(); break;
    case 8: animWheels(); break;
    case 9: animCycling(); break;
    case 10: animShine(); break;
    case 11: animRocket(); break;
    case 12: animPinwheel(); break;
    case 13: animFireworksShow(); break;
    case 14: animBounceLines(); break;
    case 15: animRadar(); break;
    case 16: animScanner(); break;
    case 17: animBall(); break;
    case 18: animSnow(); break;
    case 19: animBreathWave(); break;
    case 20: animTwinkle(); break;
    case 21: animPaint(); break;
    case 23: animHoHoHo(); break;
    case 24: animFire(); break;
    case 25: animLightning(); break;
    case 26: animAurora(); break;
    case 27: animCandles(); break;
    case 28: animPacman(); break;
    case 29: animMeteors(); break;
    case 30: animWiper(); break;
    case 31: animExplode(); break;
    case 32: animCountdown(); break;
    case 33: animClock(); break;
    case 34: animHeartbeat(); break;
    case 35: animCandyCane(); break;
    case 36: animTreeLights(); break;
    case 37: animFrost(); break;
    case 38: animStarSky(); break;
    case 39: animGifts(); break;
    case 40: animLava(); break;
    case 41: animPlasma(); break;
    case 42: animColorWheel(); break;
    case 43: animDisco(); break;
    case 44: animSpotlight(); break;
    case 45: animPond(); break;
    case 46: animSnake(); break;
    case 47: animTetris(); break;
    case 48: animPingPong(); break;
    case 49: animWind(); break;
    case 50: animMatrix(); break;
    case 52: animFireflies(); break;
    case 53: animSeaWaves(); break;
    case 54: animSunrise(); break;
    case 55: animLeaves(); break;
    case 56: animDistantStorm(); break;
    case 57: animWarp(); break;
    case 58: animBlackHole(); break;
    case 59: animPulsar(); break;
    case 60: animKaleido(); break;
    case 61: animAnts(); break;
    case 62: animBumperCars(); break;
    case 63: animLighthouse(); break;
    case 64: animStadiumWave(); break;
    case 65: animDomino(); break;
    case 66: animConfettiCannon(); break;
    case 67: animGlitterBall(); break;
    case 68: animNeonSign(); break;
    case 69: anim5Waterfall(); break;
    case 70: anim5Bloom(); break;
    case 71: anim5Hourglass(); break;
    case 72: anim5Tides(); break;
    case 73: anim5RadarEcho(); break;
    case 74: anim5HeartMonitor(); break;
    case 75: anim5LaserScan(); break;
    case 76: anim5Glitch(); break;
    case 77: anim5ChargeBar(); break;
    case 78: anim5Hologram(); break;
    case 79: anim5Tag(); break;
    case 80: anim5Painter(); break;
    case 81: anim5Maze(); break;
    case 82: anim5Chain(); break;
    case 83: anim5Memory(); break;
    case 84: anim5Parade(); break;
    case 85: anim5Valentine(); break;
    case 86: anim5Halloween(); break;
    case 87: anim5Easter(); break;
    case 88: anim5KingsDay(); break;
    case 89: anim6Text(); break;
    case 90: anim6Garland(); break;
    case 91: anim6Strobe(); break;
    case 92: anim6Talk(); break;
    case 93: anim6Mosaic(); break;
    case 94: anim7SnowGlobe(); break;
    case 95: anim7OldBulbs(); break;
    case 96: anim7Dissolve(); break;
    case 97: anim7Eyes(); break;
    case 98: anim8Bubbles(); break;
    case 99: anim8Clouds(); break;
    case 100: anim8Shadows(); break;
    case 101: anim8Popcorn(); break;
    case 102: anim8Life(); break;
    case 103: anim8Traffic(); break;
    case 104: anim9Julia(); break;
    case 105: anim9Lissajous(); break;
    case 106: anim9Dna(); break;
    case 107: anim9Tartan(); break;
    case 108: anim9SunRays(); break;
    case 109: anim9Tv(); break;
    case 110: animImage(); break;
    case MODE_SCENE: animScene(); break;
    case MODE_SHOW: {
      // De gekozen show (curShow) met "sleutels": 0..NUM_MODES-1 = modus (tot 139 vrij voor nieuwe animaties),
      // 140+ = scène nr. (sleutel - SCENE_KEY). Overgang (sh.trans): 0 = hard, 1 = via zwart (uitdoven,
      // wisselen, opkomen), 2 = mengen (laatste beeld vloeit over in het nieuwe onderdeel, zie xfStart).
      // 160+ = demo nr. (sleutel - PROG_KEY): speelt tot de duur om is of de demo klaar is; eigen duur 0 =
      // "eigen tijd" (tot hij klaar is; een demo die nooit klaar is krijgt de standaardduur).
      uint8_t seq[MAX_SHOW_ITEMS]; uint16_t secs[MAX_SHOW_ITEMS], raw[MAX_SHOW_ITEMS];
      uint8_t n = buildShowSeq(seq, secs, raw);
      static uint8_t curKey = 255, fadeState = 0;     // fadeState: 0 geen, 1 uit, 2 in
      static uint32_t fadeT0 = 0;
      static uint8_t hist[8], nh = 0;                 // gespeelde plekken, voor de knop vorige
      uint32_t &since = showSince;
      if (!n) { if (progInShowActive()) progAbort(); playMode = 6; showItems = 0; showFadeMul = 255; runAnim(6); break; }   // geen show: gewoon de kleuren
      const ShowDef &sh = shows[curShow];
      int pos = -1;
      for (uint8_t k = 0; k < n; k++) if (seq[k] == curKey && (pos < 0 || k == showPos - 1)) pos = k;
      uint32_t fadeMs = max<uint32_t>(100, sh.fade * 100UL);
      bool next = false;
      bool jump = showJumpTo >= 0 || showJumpDir;
      if (animFresh && (showRestart || pos < 0)) { since = millis(); pos = -1; next = true; fadeState = 0; xfStop(); if (!jump) nh = 0; showRestart = false; }
      else if (animFresh && !jump) {                   // schema, markering, vorm gewijzigd...: zelfde onderdeel opnieuw tekenen
        fadeState = 0; showFadeMul = 255; xfStop();
        if (curKey < NUM_MODES) loadOpts(curKey);
      }
      else if (jump) { next = true; fadeState = 0; showFadeMul = 255; if (sh.trans) xfStart(500); }   // statusbalk: kort mengen
      else if (pos < 0) { next = true; fadeState = 0; }
      else if (millis() - since > showItemMs || (curKey >= PROG_KEY && progInShowDone())) {
        if (!sh.trans) next = true;
        else if (sh.trans == 2) { next = true; fadeState = 0; xfStart(fadeMs); }   // mengen: meteen wisselen
        else if (fadeState == 0) { fadeState = 1; fadeT0 = millis(); }
      }
      if (fadeState == 1) {
        uint32_t e = millis() - fadeT0;
        if (e >= fadeMs) { next = true; fadeState = 2; fadeT0 = millis(); showFadeMul = 0; }
        else showFadeMul = 255 - e * 255 / fadeMs;
      } else if (fadeState == 2) {
        uint32_t e = millis() - fadeT0;
        if (e >= fadeMs) { fadeState = 0; showFadeMul = 255; } else showFadeMul = e * 255 / fadeMs;
      } else showFadeMul = 255;
      if (next) {                                          // volgende (of: huidige zit niet meer in de show)
        since = millis();
        if (showJumpTo >= 0) pos = showJumpTo < n ? showJumpTo : n - 1;
        else if (showJumpDir < 0) {                        // vorige: wat hiervoor speelde
          if (nh >= 2) { pos = hist[nh - 2]; nh -= 2; } else { pos = (pos - 1 + n) % n; nh = 0; }
          if (pos >= n) pos = 0;
        } else if (sh.rand && n > 1) {                     // willekeurig, maar niet twee keer dezelfde
          uint8_t k; do k = esp_random() % n; while (k == pos);
          pos = k;
        } else pos = (pos + 1) % n;                        // eigen volgorde
        showJumpTo = -1; showJumpDir = 0;
        if (!nh || hist[nh - 1] != pos) { if (nh == sizeof(hist)) { memmove(hist, hist + 1, sizeof(hist) - 1); nh--; } hist[nh++] = pos; }
        if (progInShowActive()) progAbort();               // vorig onderdeel was een demo
        curKey = seq[pos];
        showItemMs = secs[pos] * 1000UL;
        if (showResumeLeftMs) {                            // terug na "even tonen": de rest van dit onderdeel
          if (showResumeLeftMs < showItemMs) since = millis() - (showItemMs - showResumeLeftMs);
          showResumeLeftMs = 0;
        }
        animFresh = true; animEpoch = animMs;
        if (curKey < NUM_MODES) { loadOpts(curKey); LOG("show %s: %s\n", sh.name, MODE_NAMES[curKey]); }
        else if (curKey >= PROG_KEY) {
          uint8_t pi = curKey - PROG_KEY;
          if (!raw[pos] && !progEndlessIdx(pi)) showItemMs = 6UL * 3600 * 1000;   // eigen tijd: tot hij klaar is
          progStartInShow(pi);
          LOG("show %s: demo %u\n", sh.name, pi);
        }
        else if (curKey >= SCENE_KEY) { curScene = curKey - SCENE_KEY; sceneInvalidate(); LOG("show %s: scene %s\n", sh.name, scenes[curScene].name); }
        playMode = curKey >= PROG_KEY ? 6 : showKeyMode(curKey);   // demo: de basis zet playMode zelf
        playSince = millis();
      }
      showItems = n; showPos = pos + 1;
      runAnim(showKeyMode(curKey));
      break;
    }
    case MODE_PROG: progFrame(); break;
    case MODE_TEST: drawTestPattern(); break;
    default: break;  // off / single led / test
  }
}

// "even tonen" (peek.h, verderop)
static bool peekOn = false;            // er speelt nu iets "even"
static void peekEndedBy(const char *why);
static int32_t peekArg();
static void peekBegin();
static void peekCancelBegin();
static void peekStarted(int32_t secs);
static void peekRestore(const char *why);
static String peekStatusJson();
static void setMode(uint8_t m, bool save = true) {
  peekEndedBy("iets anders gekozen");                  // "even tonen" klaar zonder terugzetten (peek.h zet dit zelf uit)
  if (save && activeSlot >= 0) slotUserOverride = true;   // zelf gekozen tijdens een tijdvak: dat wint
  if (m == MODE_OFF) {                                 // terug naar "uit" (serieel off/test, led zoeken): niet 255 % NUM_MODES
    progAbort(); mode = MODE_OFF; playMode = MODE_OFF; strip.clear(); doShow(); return;
  }
  if (m == MODE_TEST) {                                // testpatroon: niet onthouden als laatste modus
    progAbort(); showFadeMul = 255; progFadeMul = 255; xfStop();
    mode = MODE_TEST; playMode = MODE_TEST; playSince = millis(); dbgFindLed = -1; animFresh = true;
    strip.setBrightness(brightness); drawTestPattern();
    LOG("testpatroon: rood, groen, blauw (blokjes van 10) over alle %u leds\n", NUM_LEDS);
    return;
  }
  progAbort();                                         // een lopende demo stopt (niets terugzetten)
  if (m == MODE_PROG && !progPrepare()) m = 6;         // demo: klaargezet door progPlay of de laatst gekozen
  showFadeMul = 255; progFadeMul = 255; xfStop();
  mode = m == MODE_PROG ? MODE_PROG : m % NUM_MODES;
  dbgFindLed = -1;                                     // led zoeken stopt bij een nieuwe keuze
  animFresh = true; showRestart = true;
  loadOpts(mode == MODE_PROG ? 6 : mode);
  playMode = mode == MODE_PROG ? 6 : mode; playSince = millis();
  strip.clear(); doShow();
  strip.setBrightness(brightness);
  if (mode == 1) mapStartMs = millis();
  if (mode == MODE_PROG) progBegin();
  if (save && mode != 1) prefs.putUChar("mode", mode);   // map-modus niet onthouden
  LOG("mode %u (%s)\n", mode, mode == MODE_PROG ? "demo" : MODE_NAMES[mode]);
}

static void setBrightness(int b) {
  brightness = constrain(b, 1, 255);
  strip.setBrightness(brightness);
  prefs.putUChar("bright", brightness);
  LOG("bright %u\n", brightness);
}

// ---------------------------------------------------------------- map opslag

// Alles wat van de kaart en de groepen afhangt opnieuw uitrekenen
static void rebuildGeometry() {
  if (!haveMap)                                         // zonder kaart: led-nummer over de diagonaal
    for (uint16_t i = 0; i < NUM_LEDS; i++) mapX[i] = mapY[i] = (uint32_t)i * 255 / max(1, NUM_LEDS - 1);
  buildAnimMap();
  initGeometry();
  buildGraph();
  LOG("geometrie: %u groepen, %u wielen, midden (%.0f,%.0f), top (%.0f,%.0f)\n", numGroups, numWheels,
      bellyX, bellyY, hatTopX, hatTopY);
}

// Tekst "x y\n" per led -> kaart van het actieve profiel. Geeft foutmelding of "" bij succes.
static bool saveActiveProfile();
static String storeMapText(const String &body) {
  // tijdelijke buffer alleen tijdens het opslaan (was 2 KB vast werkgeheugen); in plaats lezen, zonder substrings
  struct Tmp { uint8_t *p; ~Tmp() { free(p); } } tmp{(uint8_t *)malloc(2 * (size_t)max<uint16_t>(NUM_LEDS, 1))};
  uint8_t *buf = tmp.p;
  if (!buf) return "te weinig geheugen";
  uint16_t count = 0;
  const char *s = body.c_str(), *end = s + body.length();
  while (s < end && count < NUM_LEDS) {
    const char *eol = (const char *)memchr(s, '\n', end - s);
    if (!eol) eol = end;
    const char *a = s;
    s = eol + 1;
    while (a < eol && (*a == ' ' || *a == '\t' || *a == '\r')) a++;
    if (a >= eol || *a == '#' || *a == '\r') continue;
    char *q;
    long x = strtol(a, &q, 10);
    if (q == a || q >= eol || (*q != ' ' && *q != ',' && *q != '\t')) return "regel " + String(count) + " heeft geen 'x y'";
    while (q < eol && (*q == ' ' || *q == ',' || *q == '\t')) q++;
    char *q2;
    long y = strtol(q, &q2, 10);
    if (q2 == q) return "regel " + String(count) + " heeft geen 'x y'";
    if (x < 0 || x > 255 || y < 0 || y > 255) return "regel " + String(count) + " buiten 0..255";
    buf[2 * count] = x; buf[2 * count + 1] = y;
    count++;
  }
  if (count != NUM_LEDS) return "verwacht " + String(NUM_LEDS) + " regels, kreeg " + String(count);
  for (uint16_t i = 0; i < NUM_LEDS; i++) { mapX[i] = buf[2 * i]; mapY[i] = buf[2 * i + 1]; }
  haveMap = true; mapSource = "profiel";
  rebuildGeometry(); sceneInvalidate(); animFresh = true;
  if (!saveActiveProfile()) return "kaart staat erin, maar opslaan in het profiel mislukte";
  return "";
}

// ---------------------------------------------------------------- wifi + web

static bool apStarted = false;
static bool haveHome = false;           // thuisnetwerk ingesteld?
static uint32_t wifiStartMs = 0;

static void stopAccessPoint() {
  if (!apStarted) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  apStarted = false;
}

static void startWifi() {
  String ssid = prefs.getString("ssid", "");
  haveHome = ssid.length() > 0;
  stopAccessPoint();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  // Geen wifi-stroombesparing: die laat pakketjes ~2 s wachten, en zolang de
  // webserver wacht staat de animatie stil (haperingen, "opnieuw beginnen").
  WiFi.setSleep(false);
  // Zendvermogen: standaard maximaal. Sommige C3 Super Mini's verbinden juist
  // beter op laag vermogen (8.5 dBm); instelbaar met 'txpower laag|hoog'.
  bool low = prefs.getBool("txlow", false);
  WiFi.setTxPower(low ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
  LOG("wifi: zendvermogen %s\n", low ? "laag (8.5 dBm)" : "hoog (19.5 dBm)");
  if (haveHome) {
    // Standaard eist de ESP minimaal WPA2; oudere routers (WPA/TKIP) worden dan
    // geweigerd met reden 210. Accepteer alles: de router bepaalt de beveiliging.
    WiFi.setMinSecurity(WIFI_AUTH_WEP);
    String pass = prefs.getString("pass", "");
    WiFi.begin(ssid.c_str(), pass.c_str());
    LOG("wifi: verbinden met '%s' (wachtwoord %u tekens%s)...\n", ssid.c_str(), pass.length(),
        pass.length() > 0 && pass.length() < 8 ? " - te kort voor WPA2, minimaal 8" : "");
  } else {
    LOG("wifi: geen netwerk ingesteld - typ 'wifi' om er een te kiezen\n");
  }
  wifiStartMs = millis();
}

static void startAccessPoint() {
  // Zonder thuisnetwerk alleen AP: een STA die steeds opnieuw zoekt wisselt van
  // kanaal en maakt het eigen netwerk onbetrouwbaar.
  WiFi.mode(haveHome ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  apStarted = true;
  LOG("wifi: eigen netwerk '%s' (wachtwoord %s) -> http://%s\n", AP_SSID, AP_PASS,
      WiFi.softAPIP().toString().c_str());
}

// Uitleg bij de meest voorkomende redenen dat verbinden mislukt
static const char *reasonHint(uint8_t r) {
  switch (r) {
    case 201: return "netwerk niet gevonden: naam fout, te ver weg, of alleen 5 GHz (de C3 kan alleen 2,4 GHz)";
    case 210: return "beveiliging past niet (bv. WPA3-only of oude WPA/TKIP)";
    case 211: return "beveiliging lager dan het ingestelde minimum";
    case 212: return "signaal te zwak";
    case 202: case 15: case 204: case 2: return "wachtwoord waarschijnlijk fout";
    case 203: return "router weigert (bv. MAC-filter)";
    case 200: return "geen signaal meer (beacon timeout)";
    case 8:   return "zelf losgekoppeld";
    default:  return "";
  }
}

static void onWifiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  static uint8_t lastReason = 0;
  static uint32_t lastReasonMs = 0;
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      LOG("wifi: verbonden met router, wacht op IP-adres...\n");
      break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      dbgWifiConnects++;
      LOG("wifi: IP-adres %s (router %s, masker %s, signaal %d dBm)\n",
          WiFi.localIP().toString().c_str(), WiFi.gatewayIP().toString().c_str(),
          WiFi.subnetMask().toString().c_str(), WiFi.RSSI());
      LOG("wifi: bediening op http://%s of http://%s.local\n", WiFi.localIP().toString().c_str(), HOSTNAME);
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED: {
      uint8_t r = info.wifi_sta_disconnected.reason;
      dbgLastDiscReason = r;
      // niet elke herhaalpoging loggen: alleen als de reden verandert of elke 10 s
      if (r != lastReason || millis() - lastReasonMs > 10000) {
        LOG("wifi: verbinding mislukt/verbroken, reden %u (%s) %s\n", r,
            WiFi.disconnectReasonName((wifi_err_reason_t)r), reasonHint(r));
        lastReason = r; lastReasonMs = millis();
      }
      break;
    }
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:    LOG("wifi: telefoon/pc verbonden met eigen netwerk\n"); break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED: LOG("wifi: telefoon/pc weg uit eigen netwerk\n"); break;
    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:   LOG("wifi: IP-adres uitgedeeld aan telefoon/pc\n"); break;
    default: break;
  }
}

static void handleWifi() {
  static bool wasConnected = false;
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) {
    MDNS.end();
    MDNS.begin(HOSTNAME);
    MDNS.addService("http", "tcp", 80);
  }
  wasConnected = connected;
  // geen thuisnetwerk ingesteld: meteen eigen netwerk; anders na 20 s zonder verbinding
  if (!connected && !apStarted && (!haveHome || millis() - wifiStartMs > 20000)) startAccessPoint();
}

static void printWifiStatus() {
  bool c = WiFi.status() == WL_CONNECTED;
  LOG("wifi: netwerk '%s', %s", prefs.getString("ssid", "").c_str(), c ? "verbonden" : "niet verbonden");
  if (c) LOG(", IP %s, router %s, signaal %d dBm", WiFi.localIP().toString().c_str(),
             WiFi.gatewayIP().toString().c_str(), WiFi.RSSI());
  LOG("\nwifi: eigen netwerk %s\n", apStarted ? (String(AP_SSID) + " op " + WiFi.softAPIP().toString()).c_str() : "uit");
}

// ---- wifi-wizard via serial: 'wifi' -> netwerk kiezen -> wachtwoord -> verbinden
enum WizardStep { WIZ_OFF, WIZ_SSID, WIZ_PASS };
static WizardStep wizStep = WIZ_OFF;
static String wizSsid;
static int wizCount = 0;

static const char *authName(wifi_auth_mode_t a) {
  switch (a) {
    case WIFI_AUTH_OPEN: return "open";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA";
    case WIFI_AUTH_WPA2_PSK: return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Enterprise";
    case WIFI_AUTH_WPA3_PSK: return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
    default: return "anders";
  }
}

static void wizardStart() {
  LOG("\n--- Wifi instellen ---\nNetwerken zoeken...\n");
  if (WiFi.getMode() == WIFI_AP) WiFi.mode(WIFI_AP_STA);  // scannen kan alleen met STA aan
  wizCount = WiFi.scanNetworks();
  if (wizCount <= 0) LOG("Geen netwerken gevonden.\n");
  for (int i = 0; i < wizCount; i++)
    LOG("  %2d) %-32s %4d dBm  kanaal %2d  %s\n", i + 1, WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i),
        authName(WiFi.encryptionType(i)));
  LOG("Typ het nummer of de naam van je netwerk (leeg = annuleren):\n");
  wizStep = WIZ_SSID;
}

// Geeft true als de regel door de wizard is afgehandeld
static bool wizardInput(const String &line) {
  if (wizStep == WIZ_SSID) {
    if (line.length() == 0) { wizStep = WIZ_OFF; LOG("Geannuleerd.\n"); return true; }
    int n = line.toInt();
    wizSsid = (n >= 1 && n <= wizCount && String(n) == line) ? WiFi.SSID(n - 1) : line;
    WiFi.scanDelete();
    LOG("Netwerk: '%s'\nTyp het wachtwoord (leeg = open netwerk):\n", wizSsid.c_str());
    wizStep = WIZ_PASS;
    return true;
  }
  if (wizStep == WIZ_PASS) {
    prefs.putString("ssid", wizSsid);
    prefs.putString("pass", line);
    wizStep = WIZ_OFF;
    LOG("Opgeslagen (wachtwoord %u tekens). Verbinden...\n", line.length());
    startWifi();
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) { delay(250); }
    if (WiFi.status() == WL_CONNECTED) printWifiStatus();
    else LOG("Nog niet verbonden na 15 s - zie de reden hierboven. Typ 'wifi' om het opnieuw te proberen.\n");
    return true;
  }
  return false;
}

// De webpagina's staan in web/index.html en web/scan.html; web/embed.py zet ze
// (gzip) in web_pages.h.
static void logRequest();
static void sendPage(const uint8_t *data, size_t len) {
  logRequest();
  server.sendHeader("Content-Encoding", "gzip");
  server.sendBlob("text/html", data, len);
}

// Huidige kleur van elke led als 516 x RGB (voor live meekijken op de webpagina)
static void sendPixels() {                             // in stukjes van 128 leds (was een vaste buffer van 3 KB)
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength((size_t)NUM_LEDS * 3);
  server.send(200, "application/octet-stream", "");
  uint8_t buf[384];
  for (uint16_t i0 = 0; i0 < NUM_LEDS; i0 += 128) {
    uint16_t n = min<uint16_t>(128, NUM_LEDS - i0);
    for (uint16_t k = 0; k < n; k++) {
      uint32_t c = strip.getPixelColor(i0 + k);
      buf[3 * k] = c >> 16; buf[3 * k + 1] = c >> 8; buf[3 * k + 2] = c;
    }
    liveRgb(buf, i0, n);
    server.sendContent((const char *)buf, n * 3);
  }
}

static uint32_t maxLoopGapMs = 0;      // langste hapering van de hoofdlus (diagnose)

static String hhmm(uint16_t m) {
  char b[6]; snprintf(b, sizeof(b), "%02u:%02u", m / 60, m % 60); return String(b);
}
static uint16_t parseHhmm(const String &s, uint16_t def) {
  int c = s.indexOf(':');
  if (c < 1) return def;
  int h = s.substring(0, c).toInt(), m = s.substring(c + 1).toInt();
  return (h >= 0 && h < 24 && m >= 0 && m < 60) ? h * 60 + m : def;
}
static String timeNow() {
  struct tm t;
  if (!getLocalTime(&t, 0)) return "";
  char b[6]; strftime(b, sizeof(b), "%H:%M", &t); return String(b);
}

static String showListText() {
  String t;
  for (uint8_t m = 0; m < NUM_MODES; m++) if (inShow(m)) { if (t.length()) t += ','; t += m; }
  return t;
}

// Voor de statusbalk: hoe ver de spelende scène in haar cyclus is (echte ms, niet geschaald)
static String scenePosJson() {
  const Scene *sc = activeScene();
  bool playing = playMode == MODE_SCENE && sc && sc->cycle && scBufFor == curScene;
  if (!playing) return ",\"scene_pos\":-1";
  uint32_t cyc = sc->cycle * 100UL, el = (animMs - scStart) % cyc;
  uint32_t realCyc = cyc * 100 / max<uint16_t>(animSpeed, 1);      // snelheid 200% = cyclus in de helft van de tijd
  return ",\"scene_pos\":" + String(el * 1000 / cyc) + ",\"scene_cycle_ms\":" + String(realCyc);
}

String extrasStatusJson();
String clockStatusJson();
static String liveStatusJson();
static String catOffText; static bool catOffLoaded = false;   // verborgen groepen (NVS "catoff"), in het geheugen
static void sendJsonStatus() {
  if (!catOffLoaded) { catOffText = prefs.getString("catoff", ""); catOffLoaded = true; }
  String ip = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : (apStarted ? WiFi.softAPIP().toString() : "");
  String j;
  j.reserve(2048);                                    // één buffer: geen ~100 tijdelijke Strings per opvraag
  j += "{\"mode\":";
  j += String(mode);
  j += ",\"mode_name\":\"";
  j += (mode < NUM_MODES ? MODE_NAMES[mode] : mode == MODE_PROG ? "demo" : mode == MODE_TEST ? "testpatroon" : "off");
  j += "\",\"bright\":";
  j += String(brightness);
  j += ",\"leds\":";
  j += String(NUM_LEDS);
  j += ",\"map\":\"";
  j += mapSource;
  j += "\",\"wifi\":\"";
  j += (WiFi.status() == WL_CONNECTED ? "verbonden" : (apStarted ? "eigen netwerk" : "niet verbonden"));
  j += "\",\"ip\":\"";
  j += ip;
  j += "\",\"slot_ms\":";
  j += String(SLOT_MS);
  j += ",\"cycle_slots\":";
  j += String(CYCLE_SLOTS);
  j += ",\"uptime_ms\":";
  j += String(millis());
  j += ",\"speed\":";
  j += String(animSpeed);
  j += ",\"hue\":";
  j += String(accentHue);
  j += ",\"show_s\":";
  j += String(curShow >= 0 && curShow < numShows ? shows[curShow].secs : showSeconds);
  j += ",\"sched\":";
  j += (schedEnabled ? "true" : "false");
  j += ",\"sched_on\":\"";
  j += hhmm(schedOn);
  j += "\",\"sched_off\":\"";
  j += hhmm(schedOff);
  j += "\",\"time\":\"";
  j += timeNow();
  j += "\",\"time_ok\":";
  { struct tm tt; j += (getLocalTime(&tt, 0) ? "true" : "false"); }   // klok bekend (NTP): tijdvakken kunnen starten
  j += ",\"sleeping\":";
  j += (schedSleeping ? "true" : "false");
  j += ",\"max_gap_ms\":";
  j += String(maxLoopGapMs);
  j += ",\"modes\":";
  j += String(NUM_MODES);
  j += ",\"newyear\":";
  j += (newYearAuto ? "true" : "false");
  j += ",\"show_list\":\"";
  j += showListText();
  j += "\",\"play\":";
  j += String(playMode);
  j += ",\"play_ms\":";
  j += String(millis() - playSince);
  j += ",\"show_pos\":";
  j += String(showPos);
  j += ",\"show_count\":";
  j += String(showItems);
  j += ",\"show_left_ms\":";
  j += String(mode == MODE_SHOW && showItems ? (long)showItemMs - (long)(millis() - showSince) : -1);
  j += ",\"show_item_ms\":";
  j += String(showItemMs);
  j += ",\"show\":";
  j += String(curShow);
  j += ",\"show_name\":\"";
  j += (curShow >= 0 && curShow < numShows ? shows[curShow].name : "");
  j += "\",\"slot\":";
  j += String(activeSlot);
  j += ",\"ny_active\":";
  j += (playMode == 32 && mode != 32 ? "true" : "false");
  j += ",\"show_rand\":";
  j += (curShow >= 0 && curShow < numShows && shows[curShow].rand ? "true" : "false");
  j += ",\"show_seq\":\"";
  j += showSeqText();
  j += "\",\"show_custom\":";
  j += (showOrderLen ? "true" : "false");
  j += ",\"cat_off\":\"";
  j += catOffText;
  j += "\",\"profile\":\"";
  j += profName;
  j += "\",\"sim\":";
  j += (simMode ? "true" : "false");
  j += ",\"roles\":";
  j += String(rolesPresent);
  j += ",\"scene\":";
  j += String(curScene);
  j += ",\"scene_name\":\"";
  j += activeSceneName();
  j += "\"";
  j += scenePosJson();
  j += previewStatusJson();
  j += peekStatusJson();
  j += ",\"startup\":";                               // bij opstarten (startup.h), -1 = testpatroon
  j += String(startKey);
  j += ",\"amps\":";
  j += String(powerLastMa / 1000.0f, 2);
  j += ",\"max_ma\":";
  j += String(powerMaxMa);
  j += ",\"psu_w\":";
  j += String(psuWatt);
  j += ",\"volt\":";
  j += String(psuVolt);
  j += ",\"led_ma\":";
  j += String(ledFullMa);
  j += ",\"limited\":";
  j += (powerLimited ? "true" : "false");
  j += extrasStatusJson();
  j += clockStatusJson();
  j += progStatusJson();
  j += liveStatusJson();
  j += "}";
  server.send(200, "application/json", j);
}

static void logRequest() {
  LOG("[http] %s %s%s (van %s)\n", server.method() == HTTP_GET ? "GET" : server.method() == HTTP_POST ? "POST" : "...",
      server.hostHeader().c_str(), server.uri().c_str(), server.client().remoteIP().toString().c_str());
}

// Telefoons testen of er internet is (bv. /generate_204). Een doorverwijzing naar
// onze pagina laat ze de melding "Inloggen bij netwerk" tonen met de instelpagina.
static void redirectToPortal() {
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

#include "prog_host.h"                  // demo's: opslag, afspelen, tekenen (vóór profiles.h)
#include "debug.h"
#include "profiles.h"
#include "image.h"                      // 110 afbeelding: opslag per ontwerp + afspelen
#include "extras.h"
#include "clock.h"                     // dimmen, zon, locatie, weer
#include "preview.h"
#include "peek.h"                      // "even tonen": tijdelijk iets anders, daarna verder met de show
#include "prog_web.h"                   // demo's: webaanroepen + /api/profile/save
#include "startup.h"                    // bij opstarten: gekozen demo/show/scène/animatie of het testpatroon
#include "live.h"                       // flitsen, zwart, crossfader (niet bewaard)
#include "web_sim.h"                    // /sim.wasm voor de simulatie (andere agent; leeg zolang die er niet is)
#include "pwa.h"                       // "zet op beginscherm": manifest + icoon

static void setupWeb() {
  setupExtrasWeb();                                    // eerst: wachtwoord-controle voor alles
  clockSetupWeb();
  setupDebugWeb();
  setupProfileWeb();
  imageWeb();
  setupPreviewWeb();
  setupPeekWeb();
  setupProgWeb();
  setupStartupWeb();
  setupLiveWeb();
  setupSimWeb();
  pwaSetupWeb();
  server.on("/api/catoff", HTTP_POST, [] {             // ?list=Winter,Vuur  (groepen die verborgen zijn)
    String l = server.arg("list");
    if (l.length() > 200) l = l.substring(0, 200);
    l.replace("\"", ""); l.replace("\\", "");
    prefs.putString("catoff", l); catOffText = l; catOffLoaded = true;
    sendJsonStatus();
  });
  server.on("/", HTTP_GET, [] { sendPage(PAGE_INDEX, PAGE_INDEX_LEN); });
  server.on("/scan", HTTP_GET, [] { sendPage(PAGE_SCAN, PAGE_SCAN_LEN); });
  server.on("/api/pixels", HTTP_GET, sendPixels);
  server.on("/api/status", HTTP_GET, sendJsonStatus);
  server.on("/api/mode", HTTP_POST, [] {             // &peek=sec: "even tonen" (peek.h)
    if (!server.hasArg("m")) { server.send(400, "text/plain", "m ontbreekt"); return; }
    int32_t pk = peekArg();
    if (pk >= 0) peekBegin();
    setMode(server.arg("m").toInt(), pk < 0);
    if (pk >= 0) peekStarted(pk);
    sendJsonStatus();
  });
  server.on("/api/bright", HTTP_POST, [] {
    if (!server.hasArg("b")) { server.send(400, "text/plain", "b ontbreekt"); return; }
    setBrightness(server.arg("b").toInt());
    sendJsonStatus();
  });
  server.on("/api/speed", HTTP_POST, [] {
    animSpeed = constrain(server.arg("s").toInt(), 25, 400);
    prefs.putUShort("speed", animSpeed);
    sendJsonStatus();
  });
  server.on("/api/power", HTTP_POST, [] {              // ?max_ma=N (0 = geen limiet) [&psu_w=W&volt=V&led_ma=mA]
    if (!server.hasArg("max_ma")) { server.send(400, "text/plain", "max_ma ontbreekt"); return; }
    long v = server.arg("max_ma").toInt();
    if (v < 0 || v > 60000) { server.send(400, "text/plain", "max_ma moet 0..60000 zijn"); return; }
    long w = server.hasArg("psu_w") ? server.arg("psu_w").toInt() : psuWatt;
    long u = server.hasArg("volt") ? server.arg("volt").toInt() : psuVolt;
    long m = server.hasArg("led_ma") ? server.arg("led_ma").toInt() : ledFullMa;
    if (w < 0 || w > 2000) { server.send(400, "text/plain", "voeding moet 0..2000 W zijn"); return; }
    if (u < 3 || u > 24) { server.send(400, "text/plain", "spanning moet 3..24 V zijn"); return; }
    if (m < 5 || m > 200) { server.send(400, "text/plain", "per led 5..200 mA"); return; }
    powerMaxMa = v; psuWatt = w; psuVolt = u; ledFullMa = m;
    prefs.putUShort("maxma", powerMaxMa); prefs.putUShort("psuw", psuWatt);
    prefs.putUChar("volt", psuVolt); prefs.putUChar("ledma", ledFullMa);
    LOG("stroomlimiet: %s\n", powerMaxMa ? (String(powerMaxMa) + " mA").c_str() : "uit");
    sendJsonStatus();
  });
  // Teksten voor de tekstscroller (animatie 89), 8 per ontwerp. GET ?k=0..7 -> {"txt":"...","slot":k,"texts":[...8],"max":120}
  // POST k=<0..7>&t=<tekst> (k weg = tekst 1). Wordt in het ontwerpbestand bewaard.
  server.on("/api/text", HTTP_GET, [] {
    uint8_t k = server.hasArg("k") ? constrain(server.arg("k").toInt(), 0, TXT_SLOTS - 1) : 0;
    String j = "{\"txt\":" + textJsonStr(texts[k]) + ",\"slot\":" + String(k) + ",\"texts\":[";
    for (uint8_t s = 0; s < TXT_SLOTS; s++) { if (s) j += ','; j += textJsonStr(texts[s]); }
    server.send(200, "application/json", j + "],\"max\":" + String(TXT_MAX) + "}");
  });
  server.on("/api/text", HTTP_POST, [] {
    uint8_t k = server.hasArg("k") ? constrain(server.arg("k").toInt(), 0, TXT_SLOTS - 1) : 0;
    textSave(k, server.arg("t"));
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/hue", HTTP_POST, [] {
    accentHue = constrain(server.arg("h").toInt(), 0, 65535);
    prefs.putUShort("hue", accentHue);
    sendJsonStatus();
  });
  server.on("/api/opts", HTTP_GET, [] {                 // ?m=N -> waarden van modus N
    server.send(200, "application/json", optsJson(constrain(server.arg("m").toInt(), 0, NUM_MODES - 1)));
  });
  server.on("/api/opts", HTTP_POST, [] {                // ?m=N&k=K&v=V  of  ?m=N&reset=1
    uint8_t m = constrain(server.arg("m").toInt(), 0, NUM_MODES - 1);
    if (server.hasArg("reset")) setOpt(m, 255, 0);
    else setOpt(m, constrain(server.arg("k").toInt(), 0, NOPT - 1), constrain(server.arg("v").toInt(), 0, 255));
    if (m == mode) animFresh = true;                    // opnieuw beginnen met de nieuwe opties
    if (m == 32) refreshCountdownOpts();
    server.send(200, "application/json", optsJson(m));
  });
  server.on("/api/showorder", HTTP_POST, [] {            // ?list=12,3,100,7  of  ?reset=1
    showOrderLen = 0;
    if (!server.hasArg("reset")) {
      String l = server.arg("list");
      int pos = 0;
      while (pos < (int)l.length() && showOrderLen < sizeof(showOrder)) {
        int c = l.indexOf(',', pos); if (c < 0) c = l.length();
        int v = l.substring(pos, c).toInt();
        if (showKeyValid(v)) showOrder[showOrderLen++] = v;
        pos = c + 1;
      }
    }
    prefs.putBytes("showorder", showOrder, showOrderLen);
    if (!showOrderLen) prefs.remove("showorder");
    sendJsonStatus();
  });
  server.on("/api/showlist", HTTP_POST, [] {             // ?list=3,9,12  (leeg = niets)
    String l = server.arg("list");
    uint64_t m = 0;
    int pos = 0;
    while (pos < (int)l.length()) {
      int c = l.indexOf(',', pos); if (c < 0) c = l.length();
      int v = l.substring(pos, c).toInt();
      if (v >= 2 && v < NUM_MODES && v < 64 && v != MODE_SHOW) m |= 1ULL << v;
      pos = c + 1;
    }
    if (server.hasArg("reset")) m = defaultShowMask();
    showMask = m;
    prefs.putULong64("showmask", showMask);
    sendJsonStatus();
  });
  server.on("/api/show", HTTP_POST, [] {
    if (server.hasArg("s")) { showSeconds = constrain(server.arg("s").toInt(), 10, 3600); prefs.putUShort("show_s", showSeconds); }
    if (server.hasArg("rand")) { showRandom = server.arg("rand") == "1"; prefs.putBool("showrand", showRandom); }
    sendJsonStatus();
  });
  server.on("/api/schedule", HTTP_POST, [] {
    schedEnabled = server.arg("on") == "1";
    if (server.hasArg("ny")) { newYearAuto = server.arg("ny") == "1"; prefs.putBool("newyear", newYearAuto); }
    schedOn = parseHhmm(server.arg("start"), schedOn);
    schedOff = parseHhmm(server.arg("end"), schedOff);
    prefs.putBool("sched", schedEnabled);
    prefs.putUShort("sched_on", schedOn);
    prefs.putUShort("sched_off", schedOff);
    LOG("schema: %s, aan %s, uit %s\n", schedEnabled ? "aan" : "uit", hhmm(schedOn).c_str(), hhmm(schedOff).c_str());
    sendJsonStatus();
  });
  // Draadloos updaten: POST een firmware-.bin als formulierveld "firmware".
  //   curl -F "firmware=@KerstmanLeds.ino.bin" http://ropelight-studio.local/api/update
  server.on("/api/update", HTTP_POST, [] {
    bool ok = !Update.hasError();
    server.send(ok ? 200 : 500, "text/plain", ok ? "ok, herstarten" : String("fout: ") + Update.errorString());
    if (ok) { delay(500); ESP.restart(); }
  }, [] {
    if (!extrasAuthOk()) return;                         // zonder wachtwoord geen firmware
    HTTPUpload &up = server.upload();
    if (up.status == UPLOAD_FILE_START) {
      LOG("update: %s ontvangen...\n", up.filename.c_str());
      strip.clear(); doShow();
      Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (up.status == UPLOAD_FILE_WRITE) {
      Update.write(up.buf, up.currentSize);
    } else if (up.status == UPLOAD_FILE_END) {
      if (Update.end(true)) LOG("update: %u bytes ok\n", up.totalSize);
      else LOG("update fout: %s\n", Update.errorString());
    }
  });
  // Statusbalk: vorige/volgende/naar. what=demo|show|scene; d=1|-1, of to=<blok / onderdeel 1..n>, of (scène) t=<tienden s>
  server.on("/api/nav", HTTP_POST, [] {
    String what = server.arg("what");
    int d = server.hasArg("d") ? server.arg("d").toInt() : 1, to = server.hasArg("to") ? server.arg("to").toInt() : -1;
    if (what == "demo") {
      if (to > 254) { server.send(400, "text/plain", "onbekend blok"); return; }
      if (!progNav(d, to)) { server.send(409, "text/plain", "er speelt geen demo"); return; }
    } else if (what == "show") {
      if (mode != MODE_SHOW || !showItems) { server.send(409, "text/plain", "er speelt geen show"); return; }
      if (to >= 1) showJumpTo = to - 1; else showJumpDir = d < 0 ? -1 : 1;
    } else if (what == "scene") {
      const Scene *sc = activeScene();
      if (playMode != MODE_SCENE || !sc || !sc->cycle) { server.send(409, "text/plain", "er speelt geen scène met stappen"); return; }
      long t = constrain(server.arg("t").toInt(), 0L, (long)sc->cycle - 1);
      xfStart(400);
      scStart = animMs - (uint32_t)t * 100UL;                 // tijdlijn naar dat moment; lagen beginnen opnieuw
      memset(lActive, 0, sizeof(lActive));
    } else { server.send(400, "text/plain", "what=demo, show of scene"); return; }
    sendJsonStatus();
  });
  server.on("/api/nav/demo", HTTP_GET, [] { server.send(200, "application/json", progPartsJson()); });
  server.on("/api/tap", HTTP_POST, [] {                 // tik op het voorbeeld: rimpeling
    addTap(server.arg("x").toFloat(), server.arg("y").toFloat(),
           server.hasArg("h") ? server.arg("h").toInt() : esp_random() & 0xFFFF);
    progTap();                                         // demo met ontap: die onderbreekt de hoofdstapel
    server.send(200, "text/plain", "ok");
  });
  server.on("/api/map/start", HTTP_POST, [] {
    setMode(1);
    sendJsonStatus();
  });
  server.on("/api/map", HTTP_GET, [] {
    String out;
    out.reserve(NUM_LEDS * 8);
    for (uint16_t i = 0; i < NUM_LEDS; i++) out += String(mapX[i]) + " " + String(mapY[i]) + "\n";
    server.send(200, "text/plain", out);
  });
  server.on("/api/map", HTTP_POST, [] {
    String err = storeMapText(server.arg("plain"));
    if (err.length()) { LOG("map upload fout: %s\n", err.c_str()); server.send(400, "text/plain", err); return; }
    LOG("map ontvangen en opgeslagen\n");
    server.send(200, "text/plain", "ok");
  });
  server.on("/api/map", HTTP_DELETE, [] {
    haveMap = false; mapSource = "geen";
    rebuildGeometry(); sceneInvalidate(); animFresh = true;
    saveActiveProfile();
    server.send(200, "text/plain", String("map gewist, nu: ") + mapSource);
  });
  server.on("/api/wifi", HTTP_POST, [] {
    if (!server.hasArg("ssid") || server.arg("ssid").length() == 0) { server.send(400, "text/plain", "ssid ontbreekt"); return; }
    prefs.putString("ssid", server.arg("ssid"));
    prefs.putString("pass", server.arg("pass"));
    server.send(200, "text/plain", "opgeslagen, herstart");
    delay(500);
    ESP.restart();
  });
  server.onNotFound([] {
    logRequest();
    if (apStarted && server.client().localIP() == WiFi.softAPIP()) redirectToPortal();
    else server.send(404, "text/plain", "niet gevonden");
  });
  server.begin();
}

// ---------------------------------------------------------------- serial

static void handleSerial() {
  static String line;
  static char prev = 0;
  while (Serial.available()) {
    char c = Serial.read();
    bool crlf = (c == '\n' && prev == '\r');   // CR+LF telt als één Enter
    prev = c;
    if (c != '\n' && c != '\r') { line += c; continue; }
    if (crlf) continue;
    line.trim();
    if (wizStep != WIZ_OFF) {                  // wizard vraagt iets: ook lege regel is een antwoord
      LOG("[wifi] '%s'\n", wizStep == WIZ_PASS ? "***" : line.c_str());
      wizardInput(line);
      line = "";
      continue;
    }
    if (line.length() == 0) continue;
    // wachtwoord niet in de log zetten
    LOG("[cmd] '%s'\n", line.startsWith("pass ") ? "pass ***" : line.c_str());
    String rest = line.substring(line.indexOf(' ') + 1);
    int arg = rest.toInt();
    if (line == "map") setMode(1);
    else if (line == "off") { mode = MODE_OFF; strip.clear(); doShow(); }
    else if (line.startsWith("mode ")) setMode(arg);
    else if (line.startsWith("led ")) {
      mode = MODE_OFF; strip.clear();
      strip.setPixelColor(arg, strip.Color(255, 255, 255)); doShow();
      LOG("led %d aan\n", arg);
    }
    else if (line == "test") setMode(MODE_TEST);       // testpatroon over alle leds (zoals /api/testpattern)
    else if (line.startsWith("bright ")) setBrightness(arg);
    else if (line.startsWith("ssid ")) { prefs.putString("ssid", rest); LOG("ssid opgeslagen: '%s' (typ nu: pass <wachtwoord>)\n", rest.c_str()); }
    else if (line.startsWith("pass ")) { prefs.putString("pass", rest); LOG("wachtwoord opgeslagen (%u tekens), verbinden...\n", rest.length()); startWifi(); }
    else if (line == "wifi") wizardStart();
    else if (line == "wifi status" || line == "ip") printWifiStatus();
    else if (line == "wifi retry") startWifi();
    else if (line == "txpower laag" || line == "txpower hoog") { prefs.putBool("txlow", line.endsWith("laag")); startWifi(); }
    else if (extrasSerialCommand(line)) {}
    else if (line == "wifi forget") { prefs.remove("ssid"); prefs.remove("pass"); LOG("wifi-gegevens gewist\n"); startWifi(); }
    else LOG("commando's: mode N | map | off | led N | test | bright B | wifi (instellen) | wifi status | ip | wifi retry | wifi forget | wachtwoord wissen | txpower laag|hoog\n");
    line = "";
  }
}

// ---------------------------------------------------------------- main

void setup() {
  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 2000) delay(10);   // even wachten op USB-monitor
  webpoolBoot();
  heapMark("start");
  fastMathInit();
  LOG("\n=== Kerstman LEDs start ===\n");
  prefs.begin("kerstman", false);
  brightness = prefs.getUChar("bright", 50);
  animSpeed = prefs.getUShort("speed", 100);
  accentHue = prefs.getUShort("hue", 0);
  showSeconds = prefs.getUShort("show_s", 60);
  showRandom = prefs.getBool("showrand", false);
  showOrderLen = prefs.getBytes("showorder", showOrder, sizeof(showOrder));
  showMask = prefs.getULong64("showmask", defaultShowMask());
  dropOldFavs();
  refreshCountdownOpts();
  schedEnabled = prefs.getBool("sched", false);
  newYearAuto = prefs.getBool("newyear", true);
  schedOn = prefs.getUShort("sched_on", 17 * 60);
  schedOff = prefs.getUShort("sched_off", 23 * 60);
  powerMaxMa = min<uint32_t>(prefs.getUShort("maxma", 0), 60000);
  psuWatt = min<uint32_t>(prefs.getUShort("psuw", 0), 2000);
  textLoad();
  clockLoad();
  heapMark("instellingen");
  psuVolt = constrain(prefs.getUChar("volt", 5), 3, 24);
  ledFullMa = constrain(prefs.getUChar("ledma", 60), 5, 200);
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.google.com");   // Nederlandse tijd
  strip.begin();                                        // alleen de pixelbuffer; versturen doet leddriver.h
  if (!ledInit(DATA_PIN, MAX_LEDS)) LOG("leds: driver start niet!\n");
  strip.setBrightness(brightness);
  strip.clear(); doShow();
  heapMark("leds");
  setupProfiles();                                      // aantal leds, pin, kaart, groepen, scènes
  heapMark("ontwerp");
  ledWait();
  LOG("%u leds op GPIO%d, beeld versturen %lu us, vrij heap %u bytes\n", NUM_LEDS, DATA_PIN, ledFrameUs(), ESP.getFreeHeap());
  curScene = prefs.getUChar("scene", 0);
  if (curScene >= numScenes) curScene = -1;
  curShow = prefs.getUChar("showidx", 0);
  if (curShow >= numShows) curShow = numShows ? 0 : -1;
  { uint8_t p = prefs.getUChar("prog", 255); progLastIdx = p < numProgs ? p : -1; }   // modus "demo" na een herstart
  WiFi.onEvent(onWifiEvent);
  startWifi();
  heapMark("wifi");
  setupWeb();
  heapMark("web");
  startupBoot();                                        // "bij opstarten" van het ontwerp, anders het testpatroon
  heapMark("modus");
}

void loop() {
  static bool healthy = false;
  if (!healthy && millis() > 30000) { healthy = true; bootHealthy(); }   // geen crash-lus: teller op 0
  handleSerial();
  extrasTick();
  handleWifi();
  if (apStarted) dns.processNextRequest();
  { static bool m = false; if (!m && WiFi.status() == WL_CONNECTED && millis() > 20000) { m = true; heapMark("na 20 s"); } }
  server.handleClient();
  scratchGc();                                          // werkgeheugen van animaties die even niet spelen vrijgeven
  previewTick();
  peekTick();
  liveTick();

  static uint32_t lastStatus = 0;
  if (millis() - lastStatus >= 10000) {
    lastStatus = millis();
    LOG("[status] t=%lus mode=%u bright=%u map=%s wifi=%s %s show=%lu us tx=%lu us\n",
        millis() / 1000, mode, brightness, mapSource,
        WiFi.status() == WL_CONNECTED ? "ok" : (apStarted ? "AP" : "-"),
        WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "", lastShowUs, ledFrameUs());
  }

  // Geschaalde animatietijd. Maximaal 50 ms per beeld: na een hapering (wifi)
  // loopt de animatie vloeiend verder in plaats van vooruit te springen.
  static uint32_t lastLoop = millis();
  uint32_t now = millis(), gap = now - lastLoop;
  lastLoop = now;
  if (gap > maxLoopGapMs && now > 10000) {
    maxLoopGapMs = gap;
    if (gap > 200) LOG("hapering: hoofdlus stond %lu ms stil\n", gap);
  }
  uint32_t dtMs = min<uint32_t>(gap, 50) * animSpeed / 100;
  animMs += dtMs;
  animDt = dtMs / 1000.0f;

  // Tijdschema: buiten de tijden alles uit (webpagina blijft werken)
  static uint32_t lastSchedCheck = 0;
  if (now - lastSchedCheck > 1000) {
    lastSchedCheck = now;
    struct tm t;
    bool sleep = false;
    bool haveTime = getLocalTime(&t, 0);
    uint16_t nowMin = haveTime ? t.tm_hour * 60 + t.tm_min : 0;
    static int16_t sunDay = -1, sunMin = -1;
    if (haveTime && (t.tm_yday != sunDay || nowMin != sunMin)) { sunDay = t.tm_yday; sunMin = nowMin; sunUpdate(t); }
    dimTick(haveTime, nowMin);
    if (schedEnabled && haveTime) {
      uint16_t m = nowMin, on = schedOn, off = schedOff;
      clockSchedTimes(on, off);                         // aan bij zonsondergang / uit bij zonsopkomst
      sleep = on <= off ? !(m >= on && m < off) : (m >= off && m < on);
    }
    // Tijdvakken: tijdens een tijdvak automatisch die show; daarna de vorige keuze terug.
    // Werken zodra de klok bekend is, ook zonder tijdschema. Staat het schema aan en is het
    // buiten de tijden (alles uit), dan zet een tijdvak de leds niet aan: uit wint.
    int8_t slotNow = -1;
    if (haveTime && !sleep) {
      uint16_t mm = nowMin;
      for (uint8_t k = 0; k < numSlots; k++) {
        bool pr = slots[k].show & SLOT_PROG;          // tijdvak met een demo ("p3")
        bool ok = pr ? (slots[k].show & ~SLOT_PROG) < numProgs && progs[slots[k].show & ~SLOT_PROG].ok : slots[k].show < numShows;
        if (ok && slotCovers(slots[k], mm)) { slotNow = k; break; }
      }
    }
    static int8_t slotSavedProg = -1;
    if (slotNow != activeSlot) {
      if (slotNow >= 0) {
        if (activeSlot < 0) { slotSavedMode = mode; slotSavedShow = curShow; slotSavedProg = progLastIdx; }
        activeSlot = slotNow; slotUserOverride = false;
        if (slots[slotNow].show & SLOT_PROG) {
          uint8_t pi = slots[slotNow].show & ~SLOT_PROG;
          LOG("tijdvak %s-%s: demo %s\n", hhmmText(slots[slotNow].from).c_str(), hhmmText(slots[slotNow].to).c_str(), progs[pi].name);
          progStartFromSlot(pi);
        } else {
          curShow = slots[slotNow].show;
          LOG("tijdvak %s-%s: show %s\n", hhmmText(slots[slotNow].from).c_str(), hhmmText(slots[slotNow].to).c_str(), shows[curShow].name);
          setMode(MODE_SHOW, false);
        }
      } else {
        bool restore = !slotUserOverride;
        activeSlot = -1;
        if (restore) {
          curShow = slotSavedShow; progLastIdx = slotSavedProg;
          setMode(slotSavedMode, false);
          LOG("tijdvak voorbij: terug naar de vorige keuze\n");
        }
      }
    }
    if (sleep != schedSleeping) {
      schedSleeping = sleep;
      LOG("schema: %s\n", sleep ? "uit (buiten de tijden)" : "aan");
      if (sleep) { strip.clear(); doShow(); } else animFresh = true;
    }
  }
  static bool nyWas = false;
  bool ny = newYearAuto && mode != 1 && newYearOffset() != 9999;
  if (ny != nyWas) { nyWas = ny; animFresh = true; loadOpts(ny ? 32 : mode); LOG("oud en nieuw: %s\n", ny ? "aftellen gestart" : "klaar"); }
  if (ny) { playMode = 32; animCountdown(); animFresh = false; return; }
  if (schedSleeping && mode != 1) return;

  if (drawHighlight()) return;                          // groepeneditor: selectie op de echte leds
  // Na een dag dezelfde animatie: opnieuw beginnen, zodat tsec() klein en nauwkeurig blijft (een show wisselt zelf)
  if (mode != MODE_SHOW && animMs - animEpoch > 86400000UL) animFresh = true;
  if (animFresh) animEpoch = animMs;
  uint8_t m = mode;
  uint32_t t0 = micros(), shows0 = showCount;
  runAnim(m);
  debugLoopTick(micros() - t0 - (showCount != shows0 ? lastShowUs : 0));
  animFresh = false;
}
