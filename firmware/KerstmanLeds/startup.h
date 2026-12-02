// "Bij opstarten": wat RopeLight speelt na aanzetten of een herstart. Per ontwerp (profielregel
// "startup=N", dus ook in export en volledige back-up); de sleutel staat in shows.h (startKey):
//   -1 niets gekozen -> testpatroon (MODE_TEST: blokjes van 10 leds rood, groen, blauw over alle leds)
//   0..109 animatie, SCENE_KEY + i scène, PROG_KEY + i demo, STARTUP_SHOW_KEY + i show
// Bestaat het gekozen onderdeel niet meer (of kan de animatie niet op dit ontwerp), dan ook het testpatroon.
// Tijdvakken gaan daarna gewoon voor (loop() kiest ze bij de eerste controle); het schema blijft gelden.
//
//   POST /api/startup?key=N     N = -1 (niets) of een sleutel zoals hierboven -> design-JSON
//   GET  /api/status, /api/design: "startup":N
//
// Ingevoegd na prog_web.h (gebruikt setMode, progPlay, designSaved, server).
#pragma once

// Bestaat de sleutel in het actieve ontwerp en kan hij spelen?
static bool startupKeyExists(int k) {
  if (k >= 0 && k < NUM_MODES) return k != 1 && k != MODE_SHOW && k != MODE_SCENE && modeAvailable(k);
  if (k >= STARTUP_SHOW_KEY && k < STARTUP_SHOW_KEY + MAX_SHOWS) return k - STARTUP_SHOW_KEY < numShows;
  if (k >= PROG_KEY && k < PROG_KEY + MAX_PROGS) return k - PROG_KEY < numProgs;
  if (k >= SCENE_KEY && k < SCENE_KEY + MAX_SCENES) return k - SCENE_KEY < numScenes;
  return false;
}

// Het gekozen onderdeel spelen, zoals de gebruiker het zou kiezen (niet als "laatste keuze" onthouden).
// false: niets gekozen, of het bestaat niet (meer).
static bool startupPlay() {
  int k = startKey;
  if (k < 0 || !startupKeyExists(k)) return false;
  if (k < NUM_MODES) { setMode(k, false); return true; }
  if (k >= STARTUP_SHOW_KEY) { curShow = k - STARTUP_SHOW_KEY; setMode(MODE_SHOW, false); return true; }
  if (k >= PROG_KEY) return progPlay(k - PROG_KEY, nullptr, "", false).length() == 0;   // fout in de demo: testpatroon
  curScene = k - SCENE_KEY; sceneInvalidate(); setMode(MODE_SCENE, false);
  return true;
}

// Aan het eind van setup() (en sim_boot in de simulatie)
static void startupBoot() {
  if (startupPlay()) { LOG("bij opstarten: sleutel %d\n", startKey); return; }
  if (startKey >= 0) LOG("bij opstarten: sleutel %d bestaat niet (meer), testpatroon\n", startKey);
  setMode(MODE_TEST, false);
}

static void setupStartupWeb() {
  server.on("/api/startup", HTTP_POST, [] {
    if (!server.hasArg("key")) { server.send(400, "text/plain", "key ontbreekt"); return; }
    int k = server.arg("key").toInt();
    if (k < -1) k = -1;
    if (!startKeyValid(k)) { server.send(400, "text/plain", "onbekende sleutel"); return; }
    if (k >= 0 && !startupKeyExists(k)) { server.send(404, "text/plain", "bestaat niet in dit ontwerp"); return; }
    startKey = k;
    LOG("bij opstarten: %d\n", startKey);
    designSaved();
  });
}
