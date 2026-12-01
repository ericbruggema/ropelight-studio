// WebServer die niet vastloopt op lege verbindingen.
//
// De WebServer van de ESP32-core werkt met één verbinding tegelijk: hij accepteert er één en wacht dan tot
// 5 s (HTTP_MAX_DATA_WAIT) tot die iets stuurt. Chrome/Edge openen vooraf extra verbindingen die (nog) niets
// sturen ("preconnect"). Elke lege verbinding hield de server dan 5 s vast; met een paar tabbladen of een
// pagina die veel opvraagt raakten de sockets op en reageerde RopeLight minutenlang niet.
//
// PoolWebServer accepteert alle nieuwe verbindingen in een kleine wachtrij en geeft alleen een verbinding
// die al data heeft door aan de gewone WebServer. Lege verbindingen kosten zo geen tijd; ze worden gesloten
// als ze te lang niets doen, of als de wachtrij vol is (de oudste eerst).
//
// sendBlob() verstuurt grote bestanden (de pagina, sim.wasm, iconen) in stukjes van 1 KB. send_P schreef ze
// in één keer: met weinig vrij geheugen bleef dat na een paar KB hangen (5 s per poging), zodat sim.wasm
// nooit aankwam, de browser het steeds opnieuw vroeg en RopeLight minutenlang niet meer antwoordde.
#pragma once

#ifdef SIM_BUILD
static const bool webpoolBootPanic = false;
static void webpoolBoot() {}
class PoolWebServer : public WebServer {          // simulatie: geen netwerk
public:
  using WebServer::WebServer;
  void sendBlob(const char *type, const uint8_t *data, size_t len) { send_P(200, type, (const char *)data, len); }
};
#else
#include <lwip/sockets.h>
#include <esp_attr.h>
// overleeft een software-herstart: debug.h meldt dan "geheugen op (vangnet)" in plaats van "herstart"
RTC_NOINIT_ATTR static uint32_t webpoolPanicFlag;
static const uint32_t WEBPOOL_PANIC_MAGIC = 0x6D656D30;
static bool webpoolBootPanic = false;     // deze start kwam door het vangnet
static void webpoolBoot() { webpoolBootPanic = webpoolPanicFlag == WEBPOOL_PANIC_MAGIC; webpoolPanicFlag = 0; }
#include <errno.h>
class PoolWebServer : public WebServer {
public:
  using WebServer::WebServer;

  // Groot bestand: eerst de headers, daarna stuurt pumpOne() de rest op de achtergrond, een stukje per
  // lusronde (niet-blokkerend). Zo kan een trage of stilgevallen browser de rest niet ophouden.
  void sendBlob(const char *type, const uint8_t *data, size_t len) {
    setContentLength(len);
    send(200, type, "");
    for (uint8_t k = 0; k < STREAMS; k++) {
      Stream &st = streams[k];
      if (st.c) continue;
      st.c = client();                      // eigen verwijzing: de socket blijft open als de WebServer hem loslaat
      st.data = data; st.len = len; st.off = 0;
      st.t0 = st.moved = millis();
      pumpOne(st);
      return;
    }
    // alle stroom-plaatsen bezet: hier versturen, met dezelfde grenzen
    Stream st;
    st.c = client(); st.data = data; st.len = len; st.off = 0; st.t0 = st.moved = millis();
    while (st.c) { pumpOne(st); if (st.c) delay(2); }
  }

  void handleClient() override {
    // vangnet: blijft het geheugen lang bijna op, dan komt het netwerk niet meer bij; liever even herstarten
    if (ESP.getFreeHeap() < HEAP_PANIC) {
      if (!lowSince) lowSince = millis() | 1;
      else if (millis() - lowSince > 20000) { Serial.println("webpool: geheugen op, herstart"); webpoolPanicFlag = WEBPOOL_PANIC_MAGIC; delay(100); ESP.restart(); }
    } else lowSince = 0;
    for (uint8_t k = 0; k < STREAMS; k++) if (streams[k].c) pumpOne(streams[k]);
    if (_currentStatus == HC_NONE) {
      uint32_t now = millis();
      // 1. nieuwe verbindingen in de wachtrij (alleen als er plaats is; anders wachten ze bij lwIP)
      for (uint8_t n = 0; n < POOL; n++) {
        int8_t k = freeSlot(now);
        if (k < 0) break;
        NetworkClient c = _server.accept();
        if (!c) break;
        pool[k] = c;
        since[k] = now;
      }
      // 2. de oudste verbinding die iets gestuurd heeft gaat naar de WebServer
      int8_t pick = -1;
      for (uint8_t k = 0; k < POOL; k++) {
        if (!pool[k]) continue;
        if (pool[k].available()) {
          if (pick < 0 || (int32_t)(since[k] - since[pick]) < 0) pick = k;
        } else if (!pool[k].connected() || now - since[k] > IDLE_MS) {
          pool[k].stop();
          pool[k] = NetworkClient();
        }
      }
      // geheugen krap (vorige antwoorden nog onderweg): het volgende verzoek wacht even, dan wordt het niet afgekapt
      if (pick >= 0 && ESP.getFreeHeap() < MIN_HEAP && now - since[pick] < 3000) pick = -1;
      if (pick < 0) {
        if (_nullDelay) delay(1);
        return;
      }
      _currentClient = pool[pick];
      pool[pick] = NetworkClient();
      _currentStatus = HC_WAIT_READ;
      _statusChange = millis();
    }
    WebServer::handleClient();
  }

private:
  struct Stream {
    NetworkClient c;
    const uint8_t *data = nullptr;
    size_t len = 0, off = 0;
    uint32_t t0 = 0, moved = 0;
  };
  static const uint8_t STREAMS = 2;           // grote bestanden tegelijk onderweg (pagina + sim.wasm)
  static const size_t CHUNK = 1024;
  static const uint8_t CHUNKS_PER_ROUND = 8;  // max. zoveel KB per lusronde: de leds blijven vloeiend
  static const uint32_t BLOB_MAX_MS = 30000;  // hele bestand
  static const uint32_t STALL_MS = 5000;      // browser leest niets meer: opgeven
  Stream streams[STREAMS];

  // Verstuur wat er zonder wachten kan; sluit af als het klaar is, de browser weg is of het te lang duurt.
  void pumpOne(Stream &st) {
    uint32_t now = millis();
    if (!st.c.connected() || now - st.t0 > BLOB_MAX_MS || now - st.moved > STALL_MS) { finish(st); return; }
    for (uint8_t n = 0; n < CHUNKS_PER_ROUND && st.off < st.len; n++) {
      if (ESP.getFreeHeap() < MIN_HEAP) { st.moved = max(st.moved, now - STALL_MS / 2); break; }   // krap: eerst laten bevestigen wat onderweg is (telt niet als stilstand; BLOB_MAX_MS blijft gelden)
      int w = ::send(st.c.fd(), st.data + st.off, min(CHUNK, st.len - st.off), MSG_DONTWAIT);
      if (w > 0) { st.off += w; st.moved = millis(); continue; }
      if (w < 0 && errno != EAGAIN && errno != EWOULDBLOCK) { finish(st); return; }
      break;                                  // zendbuffer vol: volgende ronde verder
    }
    if (st.off >= st.len) finish(st);
  }
  void finish(Stream &st) { st.c.stop(); st.c = NetworkClient(); st.data = nullptr; }

  // Elke TCP-verbinding kan ~5,7 KB zend- en ~5,7 KB ontvangstbuffer kosten, en er is weinig vrij geheugen:
  // daarom maar een paar verbindingen tegelijk, en even wachten als het geheugen krap wordt.
  static const uint8_t POOL = 5;
  static const uint32_t IDLE_MS = 4000;     // lege verbinding na zo lang dicht
  static const uint32_t MIN_HEAP = 10000;  // daaronder wacht het volgende verzoek even
  static const uint32_t HEAP_PANIC = 6000;
  uint32_t lowSince = 0;
  NetworkClient pool[POOL];
  uint32_t since[POOL] = {0};

  // Vrije plaats; is alles bezet, dan wijkt de oudste verbinding die nog niets gestuurd heeft (preconnect).
  // Een verbinding met een verzoek erin wordt nooit weggegooid: dan -1 (nieuwe wachten bij lwIP).
  int8_t freeSlot(uint32_t now) {
    int8_t old = -1;
    for (uint8_t k = 0; k < POOL; k++) {
      if (!pool[k]) return k;
      if (!pool[k].available() && (old < 0 || now - since[k] > now - since[old])) old = k;
    }
    if (old < 0) return -1;
    pool[old].stop();
    pool[old] = NetworkClient();
    return old;
  }
};
#endif
