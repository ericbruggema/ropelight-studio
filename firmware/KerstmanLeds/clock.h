// Klok-extra's: helderheid volgens de klok (dimmen), aan/uit op zonsondergang/-opkomst, locatie en weer.
//   NVS: dim (bool), dimfrom/dimto (minuten), dimpct (0-100), lat/lon (graden x 10000, int32), sunon/sunoff (bool),
//        sunonofs/sunoffofs (minuten -120..120, int16), wx (bool, weer ophalen).
//   Web: POST /api/dim?on=&from=&to=&pct=   POST /api/sun?on=&on_ofs=&off=&off_ofs=   POST /api/location?lat=&lon=
//        POST /api/weather?on=   (status: clockStatusJson())
// Weer: elke 30 min van api.open-meteo.com (gratis, geen sleutel) met de locatie op 2 decimalen (~1 km),
// in een eigen taak zodat de animaties niet haperen. Alleen als je het aanzet.

static bool     dimOn = false;
static uint16_t dimFrom = 23 * 60, dimTo = 7 * 60;
static uint8_t  dimPct = 40;
static int32_t  locLat = 0, locLon = 0;        // x 10000; 0,0 = niet ingesteld
static bool     sunOnUse = false, sunOffUse = false;
static int16_t  sunOnOfs = 0, sunOffOfs = 0;
static int16_t  sunRise = -1, sunSet = -1;     // minuten lokale tijd, vandaag (-1 = onbekend)
static bool     wxOn = false;
static volatile float wxTemp = NAN;
static volatile int   wxCode = -1;
static volatile uint32_t wxAtMs = 0;

static bool locSet() { return locLat != 0 || locLon != 0; }

// ---- zon (NOAA-benadering, ±1-2 min). doy = dag van het jaar (1..366), tz = minuten t.o.v. UTC.
static bool sunTimes(int doy, float lat, float lon, int tz, int16_t &rise, int16_t &set) {
  float g = TWO_PI / 365.0f * (doy - 1);
  float eq = 229.18f * (0.000075f + 0.001868f * cosf(g) - 0.032077f * sinf(g) - 0.014615f * cosf(2 * g) - 0.040849f * sinf(2 * g));
  float decl = 0.006918f - 0.399912f * cosf(g) + 0.070257f * sinf(g) - 0.006758f * cosf(2 * g) + 0.000907f * sinf(2 * g)
               - 0.002697f * cosf(3 * g) + 0.00148f * sinf(3 * g);
  float la = lat * DEG_TO_RAD;
  float c = cosf(90.833f * DEG_TO_RAD) / (cosf(la) * cosf(decl)) - tanf(la) * tanf(decl);
  if (c > 1 || c < -1) { rise = set = -1; return false; }   // poolnacht of middernachtzon
  float ha = acosf(c) * RAD_TO_DEG;
  int r = (int)lroundf(720 - 4 * (lon + ha) - eq) + tz, s = (int)lroundf(720 - 4 * (lon - ha) - eq) + tz;
  rise = (int16_t)(((r % 1440) + 1440) % 1440); set = (int16_t)(((s % 1440) + 1440) % 1440);
  return true;
}
static int tzOffsetMin() {
  time_t now = time(nullptr);
  struct tm g;
  gmtime_r(&now, &g);
  g.tm_isdst = -1;                                            // UTC-tijd lezen als lokale tijd: het verschil is de tijdzone
  time_t asLocal = mktime(&g);
  return (int)((now - asLocal) / 60);
}
// Elke minuut: zon opnieuw uitrekenen
static void sunUpdate(const struct tm &t) {
  if (!locSet()) { sunRise = sunSet = -1; return; }
  sunTimes(t.tm_yday + 1, locLat / 10000.0f, locLon / 10000.0f, tzOffsetMin(), sunRise, sunSet);
}
// Schema-tijden met de zon erin (aan bij zonsondergang, uit bij zonsopkomst, elk met verschuiving)
static void clockSchedTimes(uint16_t &on, uint16_t &off) {
  if (sunOnUse && sunSet >= 0) on = (uint16_t)(((sunSet + sunOnOfs) % 1440 + 1440) % 1440);
  if (sunOffUse && sunRise >= 0) off = (uint16_t)(((sunRise + sunOffOfs) % 1440 + 1440) % 1440);
}

// ---- dimmen: dimMul (0..255) gaat in doShow over wat naar de leds gaat; zacht in ongeveer 2 minuten
static bool dimWindow(uint16_t m) {
  if (dimFrom == dimTo) return false;
  return dimFrom < dimTo ? (m >= dimFrom && m < dimTo) : (m >= dimFrom || m < dimTo);
}
static void dimTick(bool haveTime, uint16_t m) {               // elke seconde
  static uint32_t last = 0;
  uint8_t target = 255;
  if (dimOn && haveTime && dimWindow(m)) target = (uint8_t)max(5, dimPct * 255 / 100);
  uint32_t now = millis();
  int step = max<int>(1, (int)((now - last) * 255 / 120000UL));
  last = now;
  if (dimMul < target) dimMul = min<int>(target, dimMul + step);
  else if (dimMul > target) dimMul = max<int>(target, dimMul - step);
}

// ---- weer
static const char *wxName(int c) {                            // WMO-weercode, kort in het Nederlands
  if (c < 0) return "?";
  if (c == 0) return "zonnig";
  if (c <= 2) return "half bewolkt";
  if (c == 3) return "bewolkt";
  if (c == 45 || c == 48) return "mist";
  if (c >= 51 && c <= 57) return "motregen";
  if (c >= 61 && c <= 67) return "regen";
  if (c >= 71 && c <= 77) return "sneeuw";
  if (c >= 80 && c <= 82) return "buien";
  if (c == 85 || c == 86) return "sneeuwbuien";
  if (c >= 95) return "onweer";
  return "?";
}
String wxText(uint8_t what) {                                 // 0 = temperatuur, 1 = weer (voor text.h)
  bool fresh = wxOn && wxAtMs && millis() - wxAtMs < 3 * 3600000UL;
  if (!fresh) return "?";
  if (what == 0) { float t = wxTemp; if (isnan(t)) return "?"; return String((int)lroundf(t)) + (char)130; }
  return wxName(wxCode);
}
#ifndef __EMSCRIPTEN__
static bool wxFetch() {                                       // eenvoudig HTTP/1.0 (HTTPClient trekt TLS mee: 135 KB)
  WiFiClient c;
  c.setTimeout(6);
  if (!c.connect("api.open-meteo.com", 80, 5000)) { LOG("weer: geen verbinding\n"); return false; }
  c.print(String("GET /v1/forecast?latitude=") + String(locLat / 10000.0f, 2) + "&longitude=" + String(locLon / 10000.0f, 2) +
          "&current=temperature_2m,weather_code HTTP/1.0\r\nHost: api.open-meteo.com\r\nUser-Agent: RopeLight\r\nConnection: close\r\n\r\n");
  String b; b.reserve(1200);
  uint32_t t0 = millis();
  while ((c.connected() || c.available()) && millis() - t0 < 8000 && b.length() < 4000) {
    while (c.available() && b.length() < 4000) b += (char)c.read();
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  c.stop();
  bool ok = false;
  int code = b.startsWith("HTTP/1.") ? b.substring(9, 12).toInt() : 0;
  int cur = b.indexOf("\"current\":{");
  if (code == 200 && cur >= 0) {
    int t = b.indexOf("\"temperature_2m\":", cur), w = b.indexOf("\"weather_code\":", cur);
    if (t > 0) { wxTemp = b.substring(t + 17).toFloat(); ok = true; }
    if (w > 0) wxCode = b.substring(w + 15).toInt();
  }
  if (ok) LOG("weer: %.1f graden, %s\n", (float)wxTemp, wxName(wxCode));
  else LOG("weer: mislukt (http %d)\n", code);
  return ok;
}
static void wxTask(void *) {
  vTaskDelay(pdMS_TO_TICKS(15000));                           // eerst wifi en tijd
  for (;;) {
    bool ok = false;
    if (wxOn && locSet() && WiFi.status() == WL_CONNECTED) { ok = wxFetch(); if (ok) wxAtMs = millis(); }
    for (uint32_t w = 0; w < (ok ? 1800UL : 300UL); w++) {   // 30 min, of na een fout 5 min (eerder als je het aanzet)
      vTaskDelay(pdMS_TO_TICKS(1000));
      static bool was = wxOn;
      if (wxOn && !was) { was = wxOn; break; }
      was = wxOn;
    }
  }
}
#endif

static void clockLoad() {
  dimOn = prefs.getBool("dim", false);
  dimFrom = min<uint16_t>(prefs.getUShort("dimfrom", 23 * 60), 1439);
  dimTo = min<uint16_t>(prefs.getUShort("dimto", 7 * 60), 1439);
  dimPct = min<uint8_t>(prefs.getUChar("dimpct", 40), 100);
  locLat = prefs.getInt("lat", 0); locLon = prefs.getInt("lon", 0);
  sunOnUse = prefs.getBool("sunon", false); sunOffUse = prefs.getBool("sunoff", false);
  sunOnOfs = constrain(prefs.getShort("sunonofs", 0), -120, 120); sunOffOfs = constrain(prefs.getShort("sunoffofs", 0), -120, 120);
  wxOn = prefs.getBool("wx", false);
#ifndef __EMSCRIPTEN__
  xTaskCreate(wxTask, "weer", 6144, nullptr, 1, nullptr);
#endif
}

static String wxTempJson() {                                  // voor de app: UTF-8 graden (het lettertype gebruikt teken 130)
  String t = wxText(0);
  if (t.length() && (uint8_t)t[t.length() - 1] == 130) { t.remove(t.length() - 1); t += "\xC2\xB0"; }
  return t;
}
String clockStatusJson() {
  char b[420];
  snprintf(b, sizeof b, ",\"dim_on\":%s,\"dim_from\":\"%s\",\"dim_to\":\"%s\",\"dim_pct\":%u,\"dim_now\":%u"
           ",\"lat\":%.4f,\"lon\":%.4f,\"sun_on\":%s,\"sun_on_ofs\":%d,\"sun_off\":%s,\"sun_off_ofs\":%d"
           ",\"sunrise\":\"%s\",\"sunset\":\"%s\",\"wx_on\":%s,\"wx\":\"%s\",\"wx_temp\":\"%s\"",
           dimOn ? "true" : "false", hhmm(dimFrom).c_str(), hhmm(dimTo).c_str(), dimPct, (unsigned)(dimMul * 100 / 255),
           locLat / 10000.0, locLon / 10000.0, sunOnUse ? "true" : "false", sunOnOfs, sunOffUse ? "true" : "false", sunOffOfs,
           sunRise >= 0 ? hhmm(sunRise).c_str() : "", sunSet >= 0 ? hhmm(sunSet).c_str() : "",
           wxOn ? "true" : "false", wxText(1).c_str(), wxTempJson().c_str());
  return b;
}

static void clockSetupWeb() {
  server.on("/api/dim", HTTP_POST, [] {
    if (server.hasArg("on")) { dimOn = server.arg("on") == "1"; prefs.putBool("dim", dimOn); }
    if (server.hasArg("from")) { dimFrom = parseHhmm(server.arg("from"), dimFrom); prefs.putUShort("dimfrom", dimFrom); }
    if (server.hasArg("to")) { dimTo = parseHhmm(server.arg("to"), dimTo); prefs.putUShort("dimto", dimTo); }
    if (server.hasArg("pct")) { dimPct = constrain(server.arg("pct").toInt(), 5, 100); prefs.putUChar("dimpct", dimPct); }
    LOG("dimmen: %s, %s-%s naar %u%%\n", dimOn ? "aan" : "uit", hhmm(dimFrom).c_str(), hhmm(dimTo).c_str(), dimPct);
    sendJsonStatus();
  });
  server.on("/api/sun", HTTP_POST, [] {
    if (server.hasArg("on")) { sunOnUse = server.arg("on") == "1"; prefs.putBool("sunon", sunOnUse); }
    if (server.hasArg("off")) { sunOffUse = server.arg("off") == "1"; prefs.putBool("sunoff", sunOffUse); }
    if (server.hasArg("on_ofs")) { sunOnOfs = constrain(server.arg("on_ofs").toInt(), -120, 120); prefs.putShort("sunonofs", sunOnOfs); }
    if (server.hasArg("off_ofs")) { sunOffOfs = constrain(server.arg("off_ofs").toInt(), -120, 120); prefs.putShort("sunoffofs", sunOffOfs); }
    struct tm t; if (getLocalTime(&t, 0)) sunUpdate(t);
    sendJsonStatus();
  });
  server.on("/api/location", HTTP_POST, [] {
    float la = server.arg("lat").toFloat(), lo = server.arg("lon").toFloat();
    if (la < -90 || la > 90 || lo < -180 || lo > 180) { server.send(400, "text/plain", "breedte -90..90, lengte -180..180"); return; }
    locLat = lroundf(la * 10000); locLon = lroundf(lo * 10000);
    prefs.putInt("lat", locLat); prefs.putInt("lon", locLon);
    struct tm t; if (getLocalTime(&t, 0)) sunUpdate(t);
    wxAtMs = 0; wxTemp = NAN; wxCode = -1;                    // andere plek: opnieuw ophalen
    LOG("locatie: %.2f, %.2f\n", la, lo);
    sendJsonStatus();
  });
  server.on("/api/weather", HTTP_POST, [] {
    wxOn = server.arg("on") == "1"; prefs.putBool("wx", wxOn);
    sendJsonStatus();
  });
}
