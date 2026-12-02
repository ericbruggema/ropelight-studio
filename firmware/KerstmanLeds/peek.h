// "Even tonen": iets tijdelijk afspelen en daarna terug naar wat er speelde. Was dat een show, dan
// gaat die verder bij hetzelfde onderdeel, met de tijd die dat onderdeel nog had.
//
//   POST /api/mode?m=43&peek=300          (ook /api/scene/play, /api/showdef/play, /api/prog/play)
//        peek=1..36000: zoveel seconden, peek=0: tot iemand stopt.
//   POST /api/peek/stop                   meteen terug.
//   Status: "peek_left" (seconden, -1 = tot ik stop), "peek_what", "peek_back", "peek_pos" (1-based
//   showonderdeel of 0). Alleen aanwezig zolang er iets even speelt.
//
// Loopt er al iets "even", dan vervangt een nieuw verzoek alleen de inhoud en de tijd; waar we naar
// terug gaan blijft hetzelfde. Gewoon iets kiezen (zonder peek), een tijdvak, het schema of uitzetten
// maakt het "even tonen" klaar zonder terug te zetten (zie setMode).
//
// Ingevoegd na preview.h (gebruikt setMode, de show-, scène- en demovariabelen en server).
#pragma once

static bool peekBusy = false, peekForever = false;   // peekOn: KerstmanLeds.ino (ook nodig in prog_host.h)
static uint32_t peekT0 = 0, peekMs = 0;
static uint8_t peekBackMode = 6;
static int8_t peekBackShow = -1, peekBackScene = -1, peekBackProg = -1;
static int16_t peekBackPos = -1;            // showonderdeel (0-based), -1 = geen show
static uint32_t peekBackLeftMs = 0;         // zoveel had dat onderdeel nog

// -1: geen peek-argument; anders 0..36000 seconden
static int32_t peekArg() {
  if (!server.hasArg("peek")) return -1;
  return constrain(server.arg("peek").toInt(), 0L, 36000L);
}

static void peekEndedBy(const char *why) {
  if (!peekOn || peekBusy) return;
  peekOn = false;
  LOG("even: klaar (%s), blijft zo\n", why);
}

// Vóór het afspelen: terugkeerstand onthouden (alleen als er nog niets "even" speelt)
static void peekBegin() {
  if (!peekOn) {
    uint8_t m = mode;
    if (m == 1 || (m == MODE_SCENE && curScene == PREVIEW_SCENE)) m = 6;   // kaartpatroon / voorbeeld: niet terug
    peekBackMode = m;
    peekBackShow = curShow; peekBackScene = curScene; peekBackProg = progLastIdx;
    peekBackPos = -1; peekBackLeftMs = 0;
    if (mode == MODE_SHOW && showItems && showPos) {
      peekBackPos = showPos - 1;
      uint32_t e = millis() - showSince;
      peekBackLeftMs = showItemMs > e ? showItemMs - e : 1;
    }
  }
  peekBusy = true;
}
static void peekCancelBegin() { peekBusy = false; }      // afspelen mislukte

static const char *peekNameOf(uint8_t m, int8_t sh, int8_t sc, int8_t pr, bool now) {
  if (m == MODE_SHOW) return sh >= 0 && sh < numShows ? shows[sh].name : "show";
  if (m == MODE_SCENE) return sc >= 0 && sc < numScenes ? scenes[sc].name : "scène";
  if (m == MODE_PROG) return now ? progName : (pr >= 0 && pr < numProgs ? progs[pr].name : "demo");
  if (m == MODE_OFF) return "uit";
  if (m == MODE_TEST) return "testpatroon";
  return m < NUM_MODES ? MODE_NAMES[m] : "?";
}
static const char *peekWhat() { return peekNameOf(mode, curShow, curScene, -1, true); }
static const char *peekBack() { return peekNameOf(peekBackMode, peekBackShow, peekBackScene, peekBackProg, false); }

// Na het afspelen: vanaf nu loopt het "even tonen"
static void peekStarted(int32_t secs) {
  peekBusy = false; peekOn = true;
  peekForever = secs == 0; peekMs = (uint32_t)secs * 1000UL; peekT0 = millis();
  if (peekBackPos >= 0) LOG("even: %s %s (daarna show %s bij %d)\n", peekWhat(), peekForever ? "tot stop" : (String(secs) + " s").c_str(), peekBack(), peekBackPos + 1);
  else LOG("even: %s %s (daarna %s)\n", peekWhat(), peekForever ? "tot stop" : (String(secs) + " s").c_str(), peekBack());
}

static void peekRestore(const char *why) {
  if (!peekOn) return;
  peekBusy = true;
  curShow = peekBackShow < numShows ? peekBackShow : (numShows ? 0 : -1);
  curScene = peekBackScene >= 0 && peekBackScene < numScenes ? peekBackScene : -1;
  sceneInvalidate();
  progLastIdx = peekBackProg < numProgs ? peekBackProg : -1;
  if (peekBackMode == MODE_SHOW && peekBackPos >= 0) { showJumpTo = peekBackPos; showJumpDir = 0; showResumeLeftMs = peekBackLeftMs; }
  setMode(peekBackMode, false);
  peekBusy = false; peekOn = false;
  if (peekBackPos >= 0) LOG("even: klaar (%s), terug naar show %s bij %d\n", why, peekBack(), peekBackPos + 1);
  else LOG("even: klaar (%s), terug naar %s\n", why, peekBack());
}

// Elke ronde van loop()
static void peekTick() {
  if (!peekOn) return;
  if (mode == MODE_OFF) { peekEndedBy("uitgezet"); return; }
  if (schedSleeping) { peekEndedBy("schema: uit"); return; }
  if (!peekForever && millis() - peekT0 >= peekMs) peekRestore("tijd om");
}

static uint32_t peekLeftSecs() {
  uint32_t e = millis() - peekT0;
  return e >= peekMs ? 0 : (peekMs - e + 999) / 1000;
}

// Voor sendJsonStatus: ,"peek_left":..,"peek_what":"..","peek_back":"..","peek_pos":..  (of niets)
static String peekStatusJson() {
  if (!peekOn) return "";
  auto q = [](const char *s) { String t; for (; *s; s++) if (*s != '"' && *s != '\\' && (uint8_t)*s >= 32) t += *s; return t; };
  String j = ",\"peek_left\":";
  j += peekForever ? String(-1) : String(peekLeftSecs());
  j += ",\"peek_what\":\""; j += q(peekWhat());
  j += "\",\"peek_back\":\""; j += q(peekBack());
  j += "\",\"peek_pos\":"; j += String(peekBackPos >= 0 ? peekBackPos + 1 : 0);
  return j;
}

static void setupPeekWeb() {
  server.on("/api/peek/stop", HTTP_POST, [] {
    peekRestore("gestopt");
    sendJsonStatus();
  });
}
