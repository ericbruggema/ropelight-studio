// Debug-tabblad: meetgegevens, logboek, led zoeken, back-up/terugzetten en acties.
// Wordt ingevoegd onderaan de globale code van KerstmanLeds.ino (na setupWeb-hulpjes).
#pragma once
#include <esp_partition.h>
#include <nvs.h>
#include <esp_idf_version.h>
#include <esp_sntp.h>

#define FW_VERSION "2026.11.27"

// ---- metingen die de hoofdlus bijhoudt
static uint16_t dbgFps = 0;              // beelden per seconde (gemeten over 1 s)
static uint32_t dbgAnimUs = 0;           // rekentijd van de animatie zonder wachten op de leds, gemiddeld
static time_t   dbgLastNtp = 0;          // laatste tijdsynchronisatie

static void onNtpSync(struct timeval *) { dbgLastNtp = time(nullptr); }

static void debugLoopTick(uint32_t animUs) {
  static uint32_t lastSec = 0, lastCount = 0;
  dbgAnimUs = (dbgAnimUs * 7 + animUs) / 8;
  if (millis() - lastSec >= 1000) { dbgFps = showCount - lastCount; lastCount = showCount; lastSec = millis(); }
}

static const char *resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "stroom aan";
    case ESP_RST_EXT:       return "resetknop";
    case ESP_RST_SW:        return webpoolBootPanic ? "geheugen op (vangnet)" : "herstart (software/update)";
    case ESP_RST_PANIC:     return "crash";
    case ESP_RST_INT_WDT:   return "watchdog (interrupt)";
    case ESP_RST_TASK_WDT:  return "watchdog (taak)";
    case ESP_RST_WDT:       return "watchdog";
    case ESP_RST_DEEPSLEEP: return "uit diepe slaap";
    case ESP_RST_BROWNOUT:  return "spanningsdip (brown-out)";
    default:                return "onbekend";
  }
}

// Geschat stroomverbruik van de leds: ~15 mA per kleurkanaal op vol + ~0,6 mA rust per led.
// doShow() rekent dit per beeld uit over wat er echt verstuurd wordt (na mengen en stroomlimiet).
static float estimateAmps() { return powerLastMa / 1000.0f; }

static String jsonStr(const String &s) {
  String o = "\"";
  for (char c : s) { if (c == '"' || c == '\\') o += '\\'; if ((uint8_t)c >= 32) o += c; }
  return o + "\"";
}

static String debugJson() {
  String j = "{";
  auto kv = [&](const char *k, const String &v) { if (j.length() > 1) j += ','; j += '"'; j += k; j += "\":"; j += v; };
  auto ks = [&](const char *k, const String &v) { kv(k, jsonStr(v)); };
  // Trage metingen (flash doorlezen, temperatuursensor, NVS doorzoeken) hooguit eens per
  // 30 s: anders staat de animatie bij elke verversing van het Debug-tabblad ~0,2 s stil.
  static uint32_t slowAt = 0;
  static float cTemp = 0;
  static uint32_t cSketch = 0, cSketchFree = 0;
  static nvs_stats_t cNs = {};
  static bool cNsOk = false;
  static uint8_t cOpts = 0;
  if (!slowAt || millis() - slowAt > 30000) {
    slowAt = millis() | 1;
    cTemp = temperatureRead();
    if (!cSketch) { cSketch = ESP.getSketchSize(); cSketchFree = ESP.getFreeSketchSpace(); }
    cNsOk = nvs_get_stats(NULL, &cNs) == ESP_OK;
    cOpts = 0;
    for (uint8_t m = 0; m < NUM_MODES; m++) if (prefs.isKey(optKey(m).c_str())) cOpts++;
  }
  // hardware
  ks("chip", String(ESP.getChipModel()) + " rev " + ESP.getChipRevision() + ", " + ESP.getChipCores() + " kern(en)");
  kv("cpu_mhz", String(ESP.getCpuFreqMHz()));
  kv("flash_mb", String(ESP.getFlashChipSize() / 1048576.0f, 1));
  kv("flash_mhz", String(ESP.getFlashChipSpeed() / 1000000));
  ks("mac", WiFi.macAddress());
  kv("temp_c", String(cTemp, 1));
  ks("reset", resetReasonText());
  kv("uptime_s", String(millis() / 1000));
  // geheugen
  kv("heap_total", String(ESP.getHeapSize()));
  kv("heap_free", String(ESP.getFreeHeap()));
  kv("heap_min", String(ESP.getMinFreeHeap()));
  kv("heap_block", String(ESP.getMaxAllocHeap()));
  kv("stack_free", String(uxTaskGetStackHighWaterMark(NULL)));
  { String m; for (uint8_t k = 0; k < heapMarkN; k++) { m += k ? ", " : ""; m += heapMarkName[k]; m += '='; m += heapMarkVal[k]; } ks("heap_marks", m); }
  ks("heap_bufs", "scene=" + String(scBufSize) + ", buren=" + String(nb ? (size_t)NUM_LEDS * sizeof(*nb) : 0) + ", animatiebuffers=" + String(scratchCount()));
  // opslag
  kv("sketch", String(cSketch));
  kv("sketch_free", String(cSketchFree));
  if (cNsOk) { kv("nvs_used", String(cNs.used_entries)); kv("nvs_total", String(cNs.total_entries)); }
  kv("opts_saved", String(cOpts));
  String parts = "[";
  esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);
  while (it) {
    const esp_partition_t *p = esp_partition_get(it);
    if (parts.length() > 1) parts += ',';
    parts += "[" + jsonStr(p->label) + "," + String(p->address) + "," + String(p->size) + "]";
    it = esp_partition_next(it);
  }
  esp_partition_iterator_release(it);
  kv("partitions", parts + "]");
  // software
  ks("fw", String(FW_VERSION) + " (gebouwd " + __DATE__ + " " + __TIME__ + ")");
  ks("core", String(ESP_ARDUINO_VERSION_MAJOR) + "." + ESP_ARDUINO_VERSION_MINOR + "." + ESP_ARDUINO_VERSION_PATCH);
  ks("idf", esp_get_idf_version());
  kv("page_index", String(PAGE_INDEX_LEN)); kv("page_scan", String(PAGE_SCAN_LEN));
  // wifi
  bool c = WiFi.status() == WL_CONNECTED;
  ks("ssid", c ? WiFi.SSID() : String(""));
  kv("rssi", String(c ? WiFi.RSSI() : 0));
  kv("channel", String(c ? WiFi.channel() : 0));
  ks("ip", c ? WiFi.localIP().toString() : String(""));
  ks("gateway", c ? WiFi.gatewayIP().toString() : String(""));
  ks("dns", c ? WiFi.dnsIP().toString() : String(""));
  ks("subnet", c ? WiFi.subnetMask().toString() : String(""));
  ks("hostname", String(HOSTNAME) + ".local");
  kv("txpower_dbm", String(WiFi.getTxPower() / 4.0f, 1));
  kv("wifi_connects", String(dbgWifiConnects));
  kv("wifi_last_reason", String(dbgLastDiscReason));
  kv("ap_active", apStarted ? "true" : "false");
  kv("ap_clients", String(apStarted ? WiFi.softAPgetStationNum() : 0));
  // leds en prestaties
  kv("fps", String(dbgFps));
  kv("show_us", String(lastShowUs));                     // zo lang wachtte doShow() op het vorige beeld
  kv("tx_us", String(ledFrameUs()));                     // zo lang is een beeld onderweg (op de achtergrond)
  kv("led_errors", String(ledErrors));
  kv("anim_us", String(dbgAnimUs));
  kv("max_gap_ms", String(maxLoopGapMs));
  kv("amps", String(estimateAmps(), 2));
  kv("max_ma", String(powerMaxMa));
  kv("limited", powerLimited ? "true" : "false");
  kv("amps_max", String(NUM_LEDS * (0.0006f + 3 * 0.015f), 1));
  kv("leds", String(NUM_LEDS));
  kv("bright", String(brightness));
  kv("find_led", String(dbgFindLed));
  // map
  ks("map", mapSource);
  kv("wheel1", "[" + String(wheelCx[1], 0) + "," + String(wheelCy[1], 0) + "," + String(wheelR[1], 0) + "]");
  kv("wheel2", "[" + String(wheelCx[2], 0) + "," + String(wheelCy[2], 0) + "," + String(wheelR[2], 0) + "]");
  kv("belly", "[" + String(bellyX, 0) + "," + String(bellyY, 0) + "," + String(bellyReach, 0) + "]");
  kv("face", "[" + String(faceX, 0) + "," + String(faceY, 0) + "]");
  uint32_t nbSum = 0; uint16_t lonely = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) { nbSum += nbCount[i]; if (!nbCount[i]) lonely++; }
  kv("nb_avg", String(nbSum / (float)NUM_LEDS, 2)); kv("nb_lonely", String(lonely));
  // tijd
  struct tm t;
  bool synced = getLocalTime(&t, 0);
  kv("time_ok", synced ? "true" : "false");
  if (synced) { char b[20]; strftime(b, sizeof(b), "%d-%m-%Y %H:%M:%S", &t); ks("time", b); }
  kv("ntp_ago_s", String(dbgLastNtp ? (long)(time(nullptr) - dbgLastNtp) : -1));
  ks("tz", "CET-1CEST (Nederland)");
  kv("sched", schedEnabled ? "true" : "false");
  kv("sleeping", schedSleeping ? "true" : "false");
  return j + "}";
}

// ---- back-up: alle instellingen als tekstregels "soort sleutel waarde" (wifi-wachtwoord niet)
static String toHex(const uint8_t *b, size_t n) {
  static const char *h = "0123456789abcdef";
  String s; s.reserve(n * 2);
  for (size_t i = 0; i < n; i++) { s += h[b[i] >> 4]; s += h[b[i] & 15]; }
  return s;
}

static String backupText() {
  String o = "# Kerstman back-up " + String(FW_VERSION) + "\n";
  auto u8 = [&](const char *k) { if (prefs.isKey(k)) o += String("u8 ") + k + " " + prefs.getUChar(k) + "\n"; };
  auto u16 = [&](const char *k) { if (prefs.isKey(k)) o += String("u16 ") + k + " " + prefs.getUShort(k) + "\n"; };
  auto u32 = [&](const char *k) { if (prefs.isKey(k)) o += String("u32 ") + k + " " + prefs.getULong(k) + "\n"; };
  auto i32 = [&](const char *k) { if (prefs.isKey(k)) o += String("i32 ") + k + " " + prefs.getInt(k) + "\n"; };
  auto i16 = [&](const char *k) { if (prefs.isKey(k)) o += String("i16 ") + k + " " + prefs.getShort(k) + "\n"; };
  auto bo = [&](const char *k) { if (prefs.isKey(k)) o += String("bool ") + k + " " + (prefs.getBool(k) ? 1 : 0) + "\n"; };
  auto blob = [&](const char *k) {
    size_t n = prefs.getBytesLength(k);
    if (!n) return;
    uint8_t *b = (uint8_t *)malloc(n);
    if (!b) return;
    prefs.getBytes(k, b, n);
    o += String("hex ") + k + " " + toHex(b, n) + "\n";
    free(b);
  };
  u8("mode"); u8("bright"); u16("speed"); u16("hue"); u16("show_s"); u16("sched_on"); u16("sched_off"); u16("maxma"); u16("psuw"); u8("volt"); u8("ledma");
  bo("sched"); bo("newyear"); bo("showrand"); bo("txlow");
  bo("dim"); u16("dimfrom"); u16("dimto"); u8("dimpct"); i32("lat"); i32("lon");     // klok-extra's (clock.h)
  bo("sunon"); bo("sunoff"); i16("sunonofs"); i16("sunoffofs"); bo("wx"); bo("syncon"); u8("syncrole"); u8("syncgrp");
  if (prefs.isKey("showmask")) o += "u64 showmask " + String((uint32_t)(showMask >> 32)) + ":" + String((uint32_t)showMask) + "\n";
  blob("map"); blob("showorder"); blob("txt");
  for (uint8_t m = 0; m < NUM_MODES; m++) blob(optKey(m).c_str());
  return o;
}

// Terugzetten: geeft het aantal ingelezen regels; daarna herstart de ESP
static int restoreText(const String &body) {
  int count = 0, pos = 0, len = body.length();
  while (pos < len) {
    int eol = body.indexOf('\n', pos); if (eol < 0) eol = len;
    String line = body.substring(pos, eol); pos = eol + 1;
    line.trim();
    if (!line.length() || line[0] == '#') continue;
    int a = line.indexOf(' '), b = line.indexOf(' ', a + 1);
    if (a < 0 || b < 0) continue;
    String type = line.substring(0, a), key = line.substring(a + 1, b), val = line.substring(b + 1);
    if (key == "ssid" || key == "pass" || key.length() > 15) continue;     // wifi blijft zoals het is
    if (key == "favs" || key == "favshow" || key == "favshow32") continue;  // favorieten bestaan niet meer
    if (type == "u8") prefs.putUChar(key.c_str(), val.toInt());
    else if (type == "u16") prefs.putUShort(key.c_str(), val.toInt());
    else if (type == "u32") prefs.putULong(key.c_str(), strtoul(val.c_str(), NULL, 10));
    else if (type == "i32") prefs.putInt(key.c_str(), val.toInt());
    else if (type == "i16") prefs.putShort(key.c_str(), val.toInt());
    else if (type == "bool") prefs.putBool(key.c_str(), val.toInt() != 0);
    else if (type == "u64") {
      int c = val.indexOf(':');
      uint64_t v = ((uint64_t)strtoul(val.substring(0, c).c_str(), NULL, 10) << 32) | strtoul(val.substring(c + 1).c_str(), NULL, 10);
      prefs.putULong64(key.c_str(), v);
    } else if (type == "hex") {
      size_t n = val.length() / 2;
      uint8_t *bb = (uint8_t *)malloc(n);
      if (!bb) continue;
      for (size_t i = 0; i < n; i++) bb[i] = strtoul(val.substring(2 * i, 2 * i + 2).c_str(), NULL, 16);
      prefs.putBytes(key.c_str(), bb, n);
      free(bb);
    } else continue;
    count++;
  }
  return count;
}

// ---- led zoeken: alleen deze led licht op (wit), de rest uit
static void drawFindLed() {
  strip.clear();
  if (dbgFindLed >= 0 && dbgFindLed < NUM_LEDS) {
    strip.setBrightness(255);
    strip.setPixelColor(dbgFindLed, strip.Color(255, 255, 255));
    if (dbgFindLed > 0) strip.setPixelColor(dbgFindLed - 1, strip.Color(40, 0, 0));          // buren: rood/blauw
    if (dbgFindLed < NUM_LEDS - 1) strip.setPixelColor(dbgFindLed + 1, strip.Color(0, 0, 60));
  }
  doShow();
}

static void setupDebugWeb() {
  sntp_set_time_sync_notification_cb(onNtpSync);
  server.on("/api/debug", HTTP_GET, [] { server.send(200, "application/json", debugJson()); });
  server.on("/api/log", HTTP_GET, [] {                  // ?since=N -> regels na volgnummer N
    uint32_t since = server.hasArg("since") ? strtoul(server.arg("since").c_str(), NULL, 10) : 0;
    logSend(since);
  });
  server.on("/api/restart", HTTP_POST, [] { server.send(200, "text/plain", "herstarten"); delay(300); ESP.restart(); });
  server.on("/api/debug/resetgap", HTTP_POST, [] { maxLoopGapMs = 0; server.send(200, "text/plain", "ok"); });
  server.on("/api/findled", HTTP_POST, [] {             // ?i=N  of  ?stop=1
    if (server.hasArg("stop")) {
      if (dbgFindLed >= 0) { dbgFindLed = -1; setMode(dbgModeBeforeFind); }
    } else {
      if (dbgFindLed < 0 && mode != MODE_OFF) dbgModeBeforeFind = mode;
      dbgFindLed = constrain(server.arg("i").toInt(), 0, NUM_LEDS - 1);
      mode = MODE_OFF; playMode = MODE_OFF;
      drawFindLed();
      LOG("led zoeken: led %d\n", dbgFindLed);
    }
    server.send(200, "application/json", "{\"find_led\":" + String(dbgFindLed) + "}");
  });
  server.on("/api/testpattern", HTTP_POST, [] {
    mode = MODE_OFF; strip.clear(); strip.setBrightness(255);
    for (int i = 0; i < 30; i++) strip.setPixelColor(i, i < 10 ? strip.Color(255, 0, 0) : i < 20 ? strip.Color(0, 255, 0) : strip.Color(0, 0, 255));
    doShow();
    LOG("testpatroon: led 0-9 rood, 10-19 groen, 20-29 blauw\n");
    server.send(200, "text/plain", "ok");
  });
  server.on("/api/backup", HTTP_GET, [] {
    server.sendHeader("Content-Disposition", "attachment; filename=\"kerstman-backup.txt\"");
    server.send(200, "text/plain", backupText());
  });
  server.on("/api/restore", HTTP_POST, [] {
    int n = restoreText(server.arg("plain"));
    LOG("back-up teruggezet: %d instellingen, herstarten\n", n);
    server.send(200, "text/plain", String(n) + " instellingen teruggezet, herstarten...");
    delay(500); ESP.restart();
  });
  server.on("/api/factory", HTTP_POST, [] {             // ?confirm=ja ; wifi blijft bewaard
    if (server.arg("confirm") != "ja") { server.send(400, "text/plain", "bevestiging ontbreekt"); return; }
    String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
    prefs.clear();
    if (ssid.length()) { prefs.putString("ssid", ssid); prefs.putString("pass", pass); }
    LOG("fabrieksinstellingen: alles gewist behalve wifi, herstarten\n");
    server.send(200, "text/plain", "gewist, herstarten...");
    delay(500); ESP.restart();
  });
}
