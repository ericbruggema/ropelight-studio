// Webaanroepen voor de demo's (zie ONTWERP.md, "Demo's") en POST /api/profile/save.
// Ingevoegd na profiles.h, extras.h en preview.h (gebruikt designSaved, profilesJson, writeFileSafe, ...).
#pragma once

#define PROG_FILE_HDR "# KerstmanLeds demo v1"

// Tekst uit een formulierveld of de body
static String progArgText(const char *key) { return server.hasArg(key) ? server.arg(key) : server.arg("plain"); }

static void setupProgWeb() {
  // Demo opslaan: i (-1 = nieuw), name, code (editor-tekst met newlines)
  server.on("/api/prog", HTTP_POST, [] {
    int i = server.hasArg("i") ? server.arg("i").toInt() : -1;
    bool isNew = i < 0 || i >= numProgs;
    if (isNew && numProgs >= MAX_PROGS) { server.send(400, "text/plain", "maximaal " + String(MAX_PROGS) + " demo's"); return; }
    if (isNew && !server.hasArg("code")) { server.send(400, "text/plain", "code ontbreekt"); return; }
    String code;
    bool endless = false;
    if (server.hasArg("code")) {
      code = progStoreForm(server.arg("code"));
      String err = progCheck(server.arg("code"), true, &endless);   // editor-tekst: foutmelding met regelnummer
      if (err.length()) { server.send(400, "text/plain", err); return; }
    }
    if (isNew) { i = numProgs++; progs[i] = ProgDef{}; strcpy(progs[i].name, "Demo"); }
    ProgDef &P = progs[i];
    if (server.hasArg("name")) { char keep[17]; strcpy(keep, P.name); cleanName(P.name, sizeof(P.name), server.arg("name"), keep); }
    if (server.hasArg("code")) { P.code = code; P.ok = true; P.endless = endless; }
    LOG("demo %d opgeslagen: %s\n", i, P.name);
    if (progRun && !progInShow && mode == MODE_PROG && progIdx == i) progPlay(i, nullptr, "", false);   // speelt al: opnieuw
    designSaved();
  });
  server.on("/api/prog", HTTP_DELETE, [] {
    int i = server.arg("i").toInt();
    if (!server.hasArg("i") || i < 0 || i >= numProgs) { server.send(404, "text/plain", "bestaat niet"); return; }
    bool running = progRun && progIdx == i;
    bool inShow = progInShow;
    if (running) { if (inShow) progAbort(); else progStopRestore(); }
    for (int k = i; k + 1 < numProgs; k++) progs[k] = progs[k + 1];
    progs[numProgs - 1] = ProgDef{};
    numProgs--;
    progRemoved(i);
    if (mode == MODE_SHOW) animFresh = true;
    designSaved();
  });
  // Afspelen: ?i=N (opgeslagen) of code=... (test, niet opgeslagen; i/name mogen erbij voor de status)
  server.on("/api/prog/play", HTTP_POST, [] {
    int i = server.hasArg("i") ? server.arg("i").toInt() : -1;
    int32_t pk = peekArg();                            // &peek=sec: even tonen (peek.h)
    if (pk >= 0) peekBegin();
    String err;
    if (server.hasArg("code")) { String c = server.arg("code"); err = progPlay(i, &c, server.arg("name"), pk < 0); }
    else err = progPlay(i, nullptr, "", pk < 0);
    if (err.length()) { if (pk >= 0) peekCancelBegin(); server.send(400, "text/plain", err); return; }
    if (pk >= 0) peekStarted(pk);
    sendJsonStatus();
  });
  server.on("/api/prog/stop", HTTP_POST, [] {
    if (progRun && !progInShow && mode == MODE_PROG) progStopRestore();
    else if (progInShowActive()) progVm.done = 1;      // in een show: door naar het volgende onderdeel
    sendJsonStatus();
  });
  server.on("/api/prog/export", HTTP_GET, [] {
    int i = server.arg("i").toInt();
    if (!server.hasArg("i") || i < 0 || i >= numProgs) { server.send(404, "text/plain", "bestaat niet"); return; }
    String t = String(PROG_FILE_HDR) + "\nname=" + progs[i].name + "\n" + progEditForm(progs[i].code) + "\n";
    server.sendHeader("Content-Disposition", String("attachment; filename=\"demo-") + progs[i].name + ".txt\"");
    server.send(200, "text/plain", t);
  });
  // Importeren: het exportbestand (kopregel, name=, tekst) of een of meer "prog=naam|tekst"-regels
  server.on("/api/prog/import", HTTP_POST, [] {
    String body = server.arg("plain");
    body.replace("\r", "");
    struct In { String name, code; };
    In in[MAX_PROGS]; uint8_t nIn = 0;
    bool lines = false;
    forLines(body, [&](const String &l) { if (l.startsWith("prog=")) lines = true; });
    if (lines) {
      forLines(body, [&](const String &l) {
        if (!l.startsWith("prog=") || nIn >= MAX_PROGS) return;
        int bar = l.indexOf('|', 5);
        in[nIn].name = bar < 0 ? String() : l.substring(5, bar);
        in[nIn].code = bar < 0 ? String() : l.substring(bar + 1);
        nIn++;
      });
    } else {
      int p = body.indexOf("name=");
      if (p < 0 || (p > 0 && body[p - 1] != '\n')) { server.send(400, "text/plain", "geen demo (name= of prog= ontbreekt)"); return; }
      int e = body.indexOf('\n', p); if (e < 0) e = body.length();
      in[0].name = body.substring(p + 5, e); in[0].name.trim();
      in[0].code = progStoreForm(e < (int)body.length() ? body.substring(e + 1) : String());
      nIn = 1;
    }
    if (!nIn) { server.send(400, "text/plain", "geen demo gevonden"); return; }
    if (numProgs + nIn > MAX_PROGS) { server.send(400, "text/plain", "maximaal " + String(MAX_PROGS) + " demo's: verwijder er eerst " + String(numProgs + nIn - MAX_PROGS)); return; }
    bool endless[MAX_PROGS];
    for (uint8_t k = 0; k < nIn; k++) {
      String err = progCheck(in[k].code, true, &endless[k]);
      if (err.length()) { server.send(400, "text/plain", (nIn > 1 ? "demo " + String(k + 1) + ": " : String()) + err); return; }
    }
    for (uint8_t k = 0; k < nIn; k++) {
      ProgDef &P = progs[numProgs++];
      P = ProgDef{};
      cleanName(P.name, sizeof(P.name), in[k].name, "Demo");
      P.code = in[k].code; P.ok = true; P.endless = endless[k];
    }
    LOG("%u demo('s) geïmporteerd\n", nIn);
    designSaved();
  });

  // Volledige profieltekst naar een NIET-actief profiel schrijven (bewerken in de simulatie)
  server.on("/api/profile/save", HTTP_POST, [] {
    int i = server.arg("i").toInt();
    if (!server.hasArg("i") || i < 0 || i >= MAX_PROFILES) { server.send(404, "text/plain", "bestaat niet"); return; }
    if (i == profIdx) { server.send(400, "text/plain", "dit is het actieve ontwerp: gebruik de gewone knoppen"); return; }
    if (!fsOk) { server.send(500, "text/plain", "flashgeheugen (LittleFS) werkt niet"); return; }
    String t = progArgText("text");
    t.replace("\r", "");
    String name; uint16_t leds; uint8_t pin;
    if (!profileHeader(t, name, leds, pin)) { server.send(400, "text/plain", "geen geldig profiel (leds= ontbreekt of buiten 1.." + String(MAX_LEDS) + ")"); return; }
    if (!pinOk(pin)) { server.send(400, "text/plain", PIN_RULE); return; }
    String err; int nProg = 0;
    forLines(t, [&](const String &l) {                 // demo's: alleen de vorm (groepen enz. horen bij dat ontwerp)
      if (err.length() || !l.startsWith("prog=")) return;
      nProg++;
      int bar = l.indexOf('|', 5);
      String e = progCheck(bar < 0 ? String() : l.substring(bar + 1), false);
      if (e.length()) err = "demo " + String(nProg) + ": " + e;
    });
    if (err.length()) { server.send(400, "text/plain", err); return; }
    if (!t.endsWith("\n")) t += '\n';
    if (!writeFileSafe(profPath(i), t)) { server.send(500, "text/plain", "opslaan mislukt"); return; }
    LOG("profiel %d opgeslagen (bewerkt): %s\n", i, name.c_str());
    server.send(200, "application/json", profilesJson());
  });
}
