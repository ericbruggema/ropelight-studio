// Live voorbeeld van een (nog) niet opgeslagen scène, en de eigen paletten.
//
// POST /api/scene/preview  (cycle, layers, name)  speelt de scène meteen, zonder op te slaan.
//   De keuze van daarvoor (modus + scène) wordt bij het eerste verzoek onthouden.
//   ?stop=1 zet die keuze terug. Na 10 minuten zonder nieuw verzoek stopt het voorbeeld vanzelf.
//   Kiest iemand intussen iets anders (modus, scène, show, tijdvak), dan is het voorbeeld gewoon klaar.
// POST /api/palette  (i 8..11, name, colors)  eigen palet opslaan in het ontwerp (lege colors = wissen).
//
// Ingevoegd na profiles.h (gebruikt setMode, saveActiveProfile en designJson).
#pragma once

#define PREVIEW_TIMEOUT_MS (10UL * 60 * 1000)

static uint8_t previewPrevMode = 0;
static int8_t previewPrevScene = -1;
static uint32_t previewLastMs = 0;


static void previewStop(bool restore) {
  bool was = previewActive();
  previewOn = false;
  if (!was || !restore) return;
  curScene = previewPrevScene >= 0 && previewPrevScene < numScenes ? previewPrevScene : -1;
  sceneInvalidate();
  setMode(previewPrevMode, false);
  LOG("voorbeeld klaar: terug naar modus %u\n", previewPrevMode);
}

// previewActive() en previewStatusJson() staan in scenes.h (nodig vóór sendJsonStatus)

// Elke ronde van loop() aanroepen
static void previewTick() {
  if (!previewOn) return;
  if (!previewActive()) { previewOn = false; LOG("voorbeeld klaar (iets anders gekozen)\n"); return; }
  if (millis() - previewLastMs > PREVIEW_TIMEOUT_MS) previewStop(true);
}


static void setupPreviewWeb() {
  server.on("/api/scene/preview", HTTP_POST, [] {
    if (server.hasArg("stop") && server.arg("stop").toInt()) {
      previewStop(true);
      server.send(200, "text/plain", "ok");
      return;
    }
    if (!server.hasArg("layers")) { server.send(400, "text/plain", "layers ontbreekt"); return; }
    Scene ns; memset(&ns, 0, sizeof(ns));
    cleanName(ns.name, sizeof(ns.name), server.hasArg("name") ? server.arg("name") : String(), "Voorbeeld");
    ns.cycle = server.hasArg("cycle") ? constrain(server.arg("cycle").toInt(), 0, 36000) : 0;
    layersFromText(ns, server.arg("layers"));
    bool was = previewActive();
    if (was) {
      // Al bezig: alleen de lagen die echt anders zijn beginnen opnieuw, de klok loopt door
      for (uint8_t k = 0; k < MAX_LAYERS; k++) {
        bool same = k < ns.nl && k < previewScene.nl && ns.l[k].kind == previewScene.l[k].kind &&
                    ns.l[k].src == previewScene.l[k].src && ns.l[k].group == previewScene.l[k].group &&
                    ns.l[k].stretch == previewScene.l[k].stretch;
        if (!same) lActive[k] = false;
      }
      previewScene = ns;
      sceneInvalidate();
      scKeepClock = true;
    } else {
      previewPrevMode = mode; previewPrevScene = curScene;
      previewScene = ns;
      previewOn = true;
      curScene = PREVIEW_SCENE;
      sceneInvalidate();
      setMode(MODE_SCENE, false);
      LOG("voorbeeld: %u lagen (was modus %u)\n", ns.nl, previewPrevMode);
    }
    previewLastMs = millis();
    server.send(200, "text/plain", "ok");
  });

  // Eigen palet: ?i=8..11 &name= &colors=rrggbb,rrggbb,...  (lege colors = wissen; zonder colors = alleen hernoemen)
  server.on("/api/palette", HTTP_POST, [] {
    int i = server.hasArg("i") ? server.arg("i").toInt() : -1;
    if (i < PAL_BUILTIN || i >= NUM_PAL) { server.send(400, "text/plain", "i moet 8..11 zijn"); return; }
    Palette &P = palCustom[i - PAL_BUILTIN];
    char fbName[10]; snprintf(fbName, sizeof(fbName), "Palet %d", i);
    if (server.hasArg("colors")) {
      String cs = server.arg("colors"); cs.trim();
      if (!cs.length()) memset(&P, 0, sizeof(P));
      else {
        Palette np; memset(&np, 0, sizeof(np));
        int n = palParseColors(cs, np);
        if (n < 2) { server.send(400, "text/plain", "2 tot 8 kleuren nodig (rrggbb,rrggbb,...)"); return; }
        cleanName(np.name, sizeof(np.name), server.hasArg("name") ? server.arg("name") : String(P.n >= 2 ? P.name : ""), fbName);
        P = np;
      }
    } else if (server.hasArg("name") && P.n >= 2) cleanName(P.name, sizeof(P.name), server.arg("name"), fbName);
    if (!saveActiveProfile()) { server.send(500, "text/plain", "opslaan mislukt"); return; }
    server.send(200, "application/json", designJson());
  });
}
