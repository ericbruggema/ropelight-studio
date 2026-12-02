// Live-knoppen (tabblad Live en het bedieningsscherm): flitsen, zwart en de crossfader.
// Alles is vluchtig: niets wordt bewaard, na een herstart is het weg.
//
//   POST /api/live?flash=1&hz=8   witte flitsen (stroboscoop) over het beeld; hz 1..25 (standaard 8).
//                                 Zonder nieuw flash=1 binnen 10 s gaat het flitsen vanzelf uit (veiligheid:
//                                 de knop wordt vastgehouden en de pagina herhaalt het verzoek elke paar s).
//        ?flash=0                 flitsen uit
//        ?blackout=1 / 0 / t      zwart: alle leds meteen uit (t = omschakelen). De animatie loopt eronder door;
//                                 blijft aan bij een andere keuze, tot iemand het uitzet.
//   POST /api/xfade?to=K&mix=M    crossfader: mengen van wat nu speelt (A) naar K (B). K = sleutel zoals bij
//                                 "bij opstarten": 0..109 animatie, 140+i scène, 160+i demo, 180+i show.
//                                 M = 0..255. Het eerste verzoek met 0 < M < 255 start B (zoals "even tonen",
//                                 peek.h) en houdt het laatste beeld van A vast; daarna mengt M tussen dat beeld
//                                 en B (zelfde zendbuffer als de show-overgang "mengen", xfStart in het .ino).
//                                 M = 255: B is de nieuwe keuze (bewaard zoals gewoon kiezen). M = 0: terug naar A.
//                                 Begint het met M = 255, dan speelt B meteen. 60 s niets: naar de dichtstbijzijnde kant.
//   Status: "flash", "flash_hz", "blackout", "xf_mix" (-1 = geen crossfade), "xf_to".
//
// De effecten zitten alleen in de zendbuffer (doShow -> liveLeds) en in /api/pixels en de simulatie
// (liveRgb); de pixelbuffer van de animatie blijft het echte beeld.
// Ingevoegd na startup.h (gebruikt startupKeyExists, setMode, progPlay, peek.h en server).
#pragma once

static bool liveFlash = false, liveBlack = false;
static uint8_t liveHz = 8;
static uint32_t liveFlashT0 = 0, liveFlashSeen = 0;
static int16_t liveXfTo = -1;

static bool liveFlashNow() {
  if (!liveFlash) return false;
  uint32_t per = 1000 / liveHz;
  return (millis() - liveFlashT0) % per < per / 2;
}

// Zendbuffer (GRB, met helderheid): na het mengen, vóór dimmen en stroomlimiet
static void liveLeds(uint8_t *out, uint32_t n3) {
  if (liveBlack) memset(out, 0, n3);
  if (liveFlashNow()) memset(out, strip.getBrightness(), n3);
}

// Kleuren zoals /api/pixels (RGB, zonder helderheid) voor leds i0..i0+n-1: mengen + flitsen/zwart
static void liveRgb(uint8_t *rgb, uint16_t i0, uint16_t n) {
  if (xfOn && xfLeds == NUM_LEDS) {
    uint32_t f = xfMix, e = millis() - xfT0;
    if (xfHand || e < xfMs) {
      if (!xfHand) f = e * 255 / xfMs;
      uint32_t g = 255 - f;
      uint8_t br = strip.getBrightness() + 1;           // xfBuf staat in GRB, met helderheid
      for (uint16_t i = 0; i < n; i++) {
        const uint8_t *p = xfBuf + 3 * (i0 + i);
        uint32_t old[3] = {p[1], p[0], p[2]};
        for (uint8_t k = 0; k < 3; k++) {
          uint32_t o = br ? (old[k] << 8) / br : old[k];
          if (o > 255) o = 255;
          rgb[3 * i + k] = (o * g + rgb[3 * i + k] * f) >> 8;
        }
      }
    }
  }
  if (liveBlack) memset(rgb, 0, n * 3);
  if (liveFlashNow()) memset(rgb, 255, n * 3);
}

static bool livePlay(int k, bool save) {               // sleutel spelen zoals gewoon kiezen
  if (k < 0 || !startupKeyExists(k)) return false;
  if (k < NUM_MODES) setMode(k, save);
  else if (k >= STARTUP_SHOW_KEY) { curShow = k - STARTUP_SHOW_KEY; if (save) prefs.putUChar("showidx", curShow); setMode(MODE_SHOW, save); }
  else if (k >= PROG_KEY) return progPlay(k - PROG_KEY, nullptr, "", save).length() == 0;
  else { curScene = k - SCENE_KEY; if (save) prefs.putUChar("scene", curScene); sceneInvalidate(); setMode(MODE_SCENE, save); }
  return true;
}

// Crossfade klaar: B houden (en bewaren als keuze) of terug naar A
static void liveXfEnd(bool keepB) {
  xfHand = false; xfOn = false; liveXfTo = -1;
  if (!keepB) { peekRestore("crossfader terug"); return; }
  peekEndedBy("crossfader");
  if (activeSlot >= 0) slotUserOverride = true;
  if (mode != 1) prefs.putUChar("mode", mode);
  if (mode == MODE_SHOW) prefs.putUChar("showidx", curShow);
  else if (mode == MODE_SCENE && curScene >= 0) prefs.putUChar("scene", curScene);
  else if (mode == MODE_PROG) prefs.putUChar("prog", progLastIdx >= 0 ? progLastIdx : 255);
  LOG("crossfader: B speelt nu\n");
}

// Elke ronde van loop()
static void liveTick() {
  if (liveFlash && millis() - liveFlashSeen > 10000) { liveFlash = false; ledPush(); LOG("flitsen: vanzelf uit (10 s niets)\n"); }
  if (xfHand) {
    if (!peekOn || !xfOn) { xfHand = false; xfOn = false; liveXfTo = -1; }   // iets anders gekozen
    else if (millis() - xfT0 > 60000) liveXfEnd(xfMix >= 128);
  }
  // Flitsen terwijl er niets nieuws getekend wordt (uit, stilstaand beeld): zelf opnieuw versturen
  static uint32_t lastCount = 0, lastMs = 0;
  if (showCount != lastCount) { lastCount = showCount; lastMs = millis(); }
  else if (liveFlash && millis() - lastMs >= 15) { ledPush(); lastCount = showCount; lastMs = millis(); }
}

static String liveStatusJson() {
  String j = ",\"flash\":"; j += liveFlash ? "true" : "false";
  j += ",\"flash_hz\":"; j += liveHz;
  j += ",\"blackout\":"; j += liveBlack ? "true" : "false";
  j += ",\"xf_mix\":"; j += xfHand ? (int)xfMix : -1;
  j += ",\"xf_to\":"; j += liveXfTo;
  return j;
}

static void setupLiveWeb() {
  server.on("/api/live", HTTP_POST, [] {
    if (server.hasArg("hz")) liveHz = constrain(server.arg("hz").toInt(), 1, 25);
    if (server.hasArg("flash")) {
      bool on = server.arg("flash").toInt() != 0;
      if (on && !liveFlash) liveFlashT0 = millis();
      liveFlash = on; liveFlashSeen = millis();
    }
    if (server.hasArg("blackout")) {
      String b = server.arg("blackout");
      liveBlack = b == "t" ? !liveBlack : b.toInt() != 0;
      LOG("zwart: %s\n", liveBlack ? "aan" : "uit");
    }
    ledPush();                                           // meteen zichtbaar
    sendJsonStatus();
  });
  server.on("/api/xfade", HTTP_POST, [] {
    int mix = server.hasArg("mix") ? constrain(server.arg("mix").toInt(), 0, 255) : 255;
    if (xfHand) {                                        // loopt al: alleen de stand
      xfMix = mix; xfT0 = millis();
      if (mix == 0 || mix == 255) liveXfEnd(mix == 255);
      sendJsonStatus(); return;
    }
    int k = server.hasArg("to") ? server.arg("to").toInt() : -1;
    if (k < 0 || !startKeyValid(k) || !startupKeyExists(k)) { server.send(404, "text/plain", "bestaat niet in dit ontwerp"); return; }
    if (mix == 255) livePlay(k, true);                   // meteen helemaal naar B
    else if (mix > 0) {
      xfStart(1);                                        // laatste beeld van A vasthouden
      if (!xfOn) { server.send(409, "text/plain", "geen beeld om te mengen"); return; }
      peekBegin();
      xfHand = true; xfMix = mix;                        // xfStop() van setMode laat het nu staan
      if (!livePlay(k, false)) { xfHand = false; xfOn = false; peekCancelBegin(); server.send(400, "text/plain", "kan niet spelen"); return; }
      peekStarted(0);
      xfOn = true; xfT0 = millis(); liveXfTo = k;
      LOG("crossfader: naar %d\n", k);
    }
    sendJsonStatus();
  });
}
