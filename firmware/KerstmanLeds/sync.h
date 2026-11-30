// Samen spelen: meerdere RopeLights op hetzelfde netwerk synchroon.
// Eén leider stuurt 2x per seconde een UDP-broadcast (poort 4210) met wat hij speelt (animatie of scène-naam),
// de animatietijd, de snelheid en de opties. Volgers in dezelfde groep spelen hetzelfde op dezelfde tijd, met hun
// eigen helderheid. Kan een volger het niet spelen (rol ontbreekt, scène met die naam bestaat niet), dan speelt
// hij zijn eigen keuze. Valt de leider 3 s weg, dan speelt de volger weer zijn eigen keuze.
// Volgers sturen elke 2 s een groet, zodat de leider weet hoeveel volgers er zijn.
//   NVS: syncon (bool), syncrole (0 leider, 1 volger), syncgrp (0..9).  Web: POST /api/sync?on=&role=&grp=
#ifndef __EMSCRIPTEN__
#include <WiFiUdp.h>
static WiFiUDP syncUdp;
#endif

#define SYNC_PORT 4210
struct __attribute__((packed)) SyncPkt {
  char magic[4];            // "RLS1"
  uint8_t kind;             // 0 = leider, 1 = groet van een volger
  uint8_t grp;
  uint8_t play;             // animatie (playMode), of MODE_SCENE met scene-naam in name
  uint8_t pad;
  uint32_t t;               // animatietijd in ms sinds het begin van deze animatie (tsec() * 1000)
  uint16_t speed;
  uint16_t mask;            // opties die afwijken van de standaard
  uint8_t opt[NOPT];
  char name[17];            // naam van de scène (play == MODE_SCENE)
  char from[25];            // naam van het ontwerp van de afzender
};

static bool     syncOn = false;
static uint8_t  syncRole = 0, syncGrp = 0;
static bool     syncFollowing = false;          // volger: krijgt pakketjes van een leider
static uint32_t syncLastRx = 0;
static uint8_t  syncPlay = 255;                 // wat de volger nu van de leider speelt (255 = eigen keuze)
static int8_t   syncScene = -1, syncOwnScene = -1;   // eigen scène, terug na het volgen
static uint16_t syncSpeed = 100;
static char     syncLeader[25] = "";
static uint32_t syncPeerAt[8]; static IPAddress syncPeerIp[8];   // leider: gezien volgers

static bool syncModeOk(uint8_t m) { return m < NUM_MODES && m != 1 && m != MODE_SHOW && m != MODE_SCENE && modeAvailable(m); }

static void syncLoad() {
  syncOn = prefs.getBool("syncon", false);
  syncRole = min<uint8_t>(prefs.getUChar("syncrole", 0), 1);
  syncGrp = min<uint8_t>(prefs.getUChar("syncgrp", 0), 9);
}
static uint8_t syncPeers() {
  uint8_t n = 0;
  for (auto t : syncPeerAt) if (t && millis() - t < 8000) n++;
  return n;
}
static uint16_t syncAnimSpeed() { return syncFollowing && syncPlay != 255 ? syncSpeed : animSpeed; }

#ifndef __EMSCRIPTEN__
static void syncSend(const SyncPkt &p) {
  syncUdp.beginPacket(IPAddress(255, 255, 255, 255), SYNC_PORT);
  syncUdp.write((const uint8_t *)&p, sizeof p);
  syncUdp.endPacket();
}
#endif

// Terug naar de eigen keuze (leider weg, uitgezet, of iets wat hier niet kan)
static void syncRestoreOwn() {
  if (syncPlay != 255) { curScene = syncOwnScene; sceneInvalidate(); }
  syncPlay = 255; syncScene = -1;
  animFresh = true; showRestart = true;
  loadOpts(mode == MODE_PROG ? 6 : mode < NUM_MODES ? mode : 6);
}
// Volger: de leider speelt iets nieuws, of de tijd loopt uit de pas
static void syncApply(const SyncPkt &p) {
  syncLastRx = millis();
  strncpy(syncLeader, p.from, sizeof syncLeader - 1);
  syncSpeed = constrain(p.speed, 25, 400);
  uint8_t want = 255; int8_t sc = -1;
  if (p.play == MODE_SCENE) {
    for (uint8_t s = 0; s < numScenes; s++) if (strncmp(scenes[s].name, p.name, sizeof p.name) == 0) { sc = s; break; }
    if (sc >= 0) want = MODE_SCENE;
  } else if (syncModeOk(p.play)) want = p.play;
  bool fresh = !syncFollowing || want != syncPlay || (want == MODE_SCENE && sc != syncScene);
  syncFollowing = true;
  if (fresh) {
    bool wasOwn = syncPlay == 255;
    if (want == 255) { if (!wasOwn) syncRestoreOwn(); return; }   // kan dit niet spelen: eigen keuze
    if (wasOwn) syncOwnScene = curScene;
    syncPlay = want; syncScene = sc;
    animFresh = true; showRestart = true;
    if (want == MODE_SCENE) { curScene = sc; sceneInvalidate(); }
    else { loadOpts(want); memcpy(optVal, p.opt, NOPT); optMask = p.mask; }
    animEpoch = animMs - p.t;
    LOG("samen spelen: volg %s (%s)\n", p.from, want == MODE_SCENE ? scenes[sc].name : MODE_NAMES[want]);
    return;
  }
  if (want == 255) return;
  memcpy(optVal, p.opt, NOPT); optMask = p.mask;               // opties live mee
  int32_t mine = (int32_t)(animMs - animEpoch), diff = (int32_t)p.t + 5 - mine;   // +5 ms: onderweg
  if (diff > 400 || diff < -400) animEpoch -= diff;          // ver uit de pas: meteen
  else animEpoch -= diff / 4;                                 // anders zacht bijsturen
}

// Elke ronde van loop(): leider stuurt, volger luistert. Geeft het nummer dat de volger moet spelen (255 = eigen keuze).
static uint8_t syncTick() {
#ifndef __EMSCRIPTEN__
  static bool started = false;
  bool net = syncOn && WiFi.status() == WL_CONNECTED;
  if (net && !started) { started = syncUdp.begin(SYNC_PORT); LOG("samen spelen: %s, groep %u\n", syncRole ? "volger" : "leider", syncGrp + 1); }
  if (!net && started) { syncUdp.stop(); started = false; }
  if (!started) { if (syncFollowing) { syncFollowing = false; syncRestoreOwn(); } return 255; }
  for (int k = 0; k < 6; k++) {                               // binnengekomen pakketjes
    int len = syncUdp.parsePacket();
    if (len <= 0) break;
    SyncPkt p;
    if (len != sizeof p) { syncUdp.flush(); continue; }
    syncUdp.read((uint8_t *)&p, sizeof p);
    if (memcmp(p.magic, "RLS1", 4) || p.grp != syncGrp) continue;
    p.name[16] = 0; p.from[24] = 0;
    if (syncRole == 1 && p.kind == 0) syncApply(p);
    else if (syncRole == 0 && p.kind == 1) {                  // leider: groet van een volger
      IPAddress ip = syncUdp.remoteIP(); int slot = -1, old = 0;
      for (int s = 0; s < 8; s++) { if (syncPeerIp[s] == ip) { slot = s; break; } if (syncPeerAt[s] < syncPeerAt[old]) old = s; }
      if (slot < 0) slot = old;
      syncPeerIp[slot] = ip; syncPeerAt[slot] = millis();
    }
  }
  if (syncRole == 1 && syncFollowing && millis() - syncLastRx > 6000) {   // leider weg: eigen keuze
    LOG("samen spelen: leider weg, eigen keuze\n");
    syncFollowing = false; syncRestoreOwn();
  }
  static uint32_t lastTx = 0;
  uint32_t every = syncRole == 0 ? 500 : 2000;
  if (millis() - lastTx >= every) {
    lastTx = millis();
    SyncPkt p; memset(&p, 0, sizeof p);
    memcpy(p.magic, "RLS1", 4); p.kind = syncRole == 0 ? 0 : 1; p.grp = syncGrp;
    strncpy(p.from, profName, sizeof p.from - 1);
    if (syncRole == 0) {
      p.play = playMode; p.t = animMs - animEpoch; p.speed = animSpeed;
      memcpy(p.opt, optVal, NOPT); p.mask = optMask;
      if (playMode == MODE_SCENE) { const Scene *s = activeScene(); if (s) strncpy(p.name, s->name, 16); }
    }
    syncSend(p);
  }
  return syncRole == 1 && syncFollowing ? syncPlay : 255;
#else
  return 255;
#endif
}

String syncStatusJson() {
  char b[160];
  snprintf(b, sizeof b, ",\"sync_on\":%s,\"sync_role\":%u,\"sync_grp\":%u,\"sync_peers\":%u,\"sync_follow\":%s,\"sync_leader\":",
           syncOn ? "true" : "false", syncRole, syncGrp, syncPeers(), syncFollowing && syncPlay != 255 ? "true" : "false");
  String s = b; s += '"';
  for (const char *p = syncLeader; *p; p++) if (*p != '"' && *p != '\\') s += *p;
  return s + '"';
}

static void syncSetupWeb() {
  server.on("/api/sync", HTTP_POST, [] {
    if (server.hasArg("on")) { syncOn = server.arg("on") == "1"; prefs.putBool("syncon", syncOn); }
    if (server.hasArg("role")) { syncRole = constrain(server.arg("role").toInt(), 0, 1); prefs.putUChar("syncrole", syncRole); }
    if (server.hasArg("grp")) { syncGrp = constrain(server.arg("grp").toInt(), 0, 9); prefs.putUChar("syncgrp", syncGrp); }
    if ((!syncOn || syncRole == 0) && syncFollowing) { syncFollowing = false; syncRestoreOwn(); }
    memset(syncPeerAt, 0, sizeof syncPeerAt);
    LOG("samen spelen: %s, %s, groep %u\n", syncOn ? "aan" : "uit", syncRole ? "volger" : "leider", syncGrp + 1);
    sendJsonStatus();
  });
}
