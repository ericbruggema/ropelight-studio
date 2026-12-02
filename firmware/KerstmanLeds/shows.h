// Shows: afspeellijsten per ontwerp (profiel). Een show speelt onderdelen na elkaar:
// animaties, scènes en demo's, elk met een eigen duur, op volgorde of willekeurig,
// hard wisselend of met uit- en infaden. Tijdvakken kiezen automatisch een show.
// Zie SHOWS_API.md / ONTWERP.md. Opgeslagen in het profielbestand (profiles.h).
#pragma once

#define MAX_SHOWS 8
#define MAX_SHOW_ITEMS 64
#define MAX_SLOTS 6
#define SHOW_FADE_MAX 100            // overgangsduur van een show: 1..100 tienden = 0,1..10 s

struct ShowItem { uint8_t key; uint16_t secs; };     // secs 0 = standaardduur van de show
struct ShowDef {
  char name[17];
  uint16_t secs;            // standaardduur per onderdeel
  bool rand;                // willekeurige volgorde
  uint8_t trans;            // 0 = hard wisselen, 1 = via zwart faden, 2 = mengen
  uint8_t fade;             // fadeduur in tienden van seconden (1..SHOW_FADE_MAX)
  uint8_t n;
  ShowItem it[MAX_SHOW_ITEMS];
};
static ShowDef shows[MAX_SHOWS];
static uint8_t numShows = 0;
static int8_t curShow = -1;

struct Slot { uint16_t from, to; uint8_t show; };    // minuten na middernacht; show | SLOT_PROG = demo nr.
#define SLOT_PROG 0x80                              // tijdvak speelt een demo (tekst "p<nr>")
static Slot slots[MAX_SLOTS];
static uint8_t numSlots = 0;
static int8_t activeSlot = -1;          // tijdvak dat nu loopt
static bool slotUserOverride = false;   // gebruiker koos zelf iets tijdens het tijdvak
static uint8_t slotSavedMode = 6;
static int8_t slotSavedShow = -1;

// Bij opstarten (per ontwerp, profielregel "startup=N", startup.h): wat RopeLight speelt na aanzetten.
// -1 = niets gekozen: het testpatroon. Anders een sleutel: 0..NUM_MODES-1 animatie, SCENE_KEY + i scène,
// PROG_KEY + i demo, STARTUP_SHOW_KEY + i show (alleen hier; shows zitten niet in een show).
#define STARTUP_SHOW_KEY 180
static int16_t startKey = -1;
static bool startKeyValid(int v) {
  return v == -1 || (v >= 0 && v < NUM_MODES) || (v >= SCENE_KEY && v < SCENE_KEY + MAX_SCENES) ||
         (v >= PROG_KEY && v < PROG_KEY + MAX_PROGS) || (v >= STARTUP_SHOW_KEY && v < STARTUP_SHOW_KEY + MAX_SHOWS);
}
// Onderdeel i (scène, show of demo; sleutels base..base+count-1) verwijderd: weg of één opschuiven
static void startupItemRemoved(int base, uint8_t count, uint8_t i) {
  if (startKey < base || startKey >= base + count) return;
  if (startKey == base + i) startKey = -1; else if (startKey > base + i) startKey--;
}

static uint8_t showFadeMul = 255;       // 255 = geen fade; doShow() schaalt de leds hiermee
static uint32_t showItemMs = 60000;     // duur van het huidige onderdeel (statusbalk)

static bool slotCovers(const Slot &s, uint16_t m) { return s.from <= s.to ? (m >= s.from && m < s.to) : (m >= s.from || m < s.to); }

static String hhmmText(uint16_t m) { char b[6]; snprintf(b, sizeof(b), "%02u:%02u", m / 60, m % 60); return b; }
static int parseHHMM(const String &t) {
  int c = t.indexOf(':'); if (c < 0) return -1;
  int h = t.substring(0, c).toInt(), m = t.substring(c + 1).toInt();
  return (h >= 0 && h < 24 && m >= 0 && m < 60) ? h * 60 + m : -1;
}

// "13:0,140:20" -> onderdelen (sleutelcontrole gebeurt bij het afspelen)
static void showItemsFromText(ShowDef &sh, const String &t) {
  sh.n = 0; int pos = 0;
  while (pos < (int)t.length() && sh.n < MAX_SHOW_ITEMS) {
    int c = t.indexOf(',', pos); if (c < 0) c = t.length();
    String part = t.substring(pos, c); pos = c + 1;
    part.trim(); if (!part.length()) continue;
    int d = part.indexOf(':');
    int key = part.substring(0, d < 0 ? part.length() : d).toInt(), secs = d < 0 ? 0 : part.substring(d + 1).toInt();
    if (key < 0 || key > 255) continue;
    sh.it[sh.n].key = key; sh.it[sh.n].secs = constrain(secs, 0, 36000); sh.n++;
  }
}
static String showItemsText(const ShowDef &sh) {
  String s;
  for (uint8_t k = 0; k < sh.n; k++) { if (k) s += ','; s += sh.it[k].key; s += ':'; s += sh.it[k].secs; }
  return s;
}
static void slotsFromText(const String &t) {
  numSlots = 0; int pos = 0;
  while (pos < (int)t.length() && numSlots < MAX_SLOTS) {
    int c = t.indexOf(';', pos); if (c < 0) c = t.length();
    String part = t.substring(pos, c); pos = c + 1;
    int d1 = part.indexOf('-'), d2 = d1 < 0 ? -1 : part.indexOf('-', d1 + 1);
    if (d2 < 0) continue;
    String what = part.substring(d2 + 1); what.trim();
    bool prog = what.startsWith("p") || what.startsWith("P");
    int a = parseHHMM(part.substring(0, d1)), b = parseHHMM(part.substring(d1 + 1, d2)), s = (prog ? what.substring(1) : what).toInt();
    if (a < 0 || b < 0 || a == b || s < 0 || s >= (prog ? MAX_PROGS : MAX_SHOWS)) continue;
    slots[numSlots++] = {(uint16_t)a, (uint16_t)b, (uint8_t)(prog ? (SLOT_PROG | s) : s)};
  }
}
static String slotsText() {
  String s;
  for (uint8_t k = 0; k < numSlots; k++) {
    if (k) s += ';';
    s += hhmmText(slots[k].from) + '-' + hhmmText(slots[k].to) + '-';
    if (slots[k].show & SLOT_PROG) { s += 'p'; s += slots[k].show & ~SLOT_PROG; } else s += slots[k].show;
  }
  return s;
}

// Scène i verwijderd: onderdelen die ernaar wezen weg, hogere scènes schuiven op
static void showsSceneRemoved(uint8_t i) {
  for (uint8_t s = 0; s < numShows; s++) {
    ShowDef &sh = shows[s]; uint8_t n = 0;
    for (uint8_t k = 0; k < sh.n; k++) {
      ShowItem it = sh.it[k];
      if (it.key == SCENE_KEY + i) continue;
      if (it.key > SCENE_KEY + i && it.key < SCENE_KEY + MAX_SCENES) it.key--;
      sh.it[n++] = it;
    }
    sh.n = n;
  }
  startupItemRemoved(SCENE_KEY, MAX_SCENES, i);
}
static void showsShowRemoved(uint8_t i) {                // show i verwijderd: tijdvakken bijwerken
  uint8_t n = 0;
  for (uint8_t k = 0; k < numSlots; k++) {
    if (slots[k].show == i) continue;
    Slot s = slots[k]; if (!(s.show & SLOT_PROG) && s.show > i) s.show--;
    slots[n++] = s;
  }
  numSlots = n;
  startupItemRemoved(STARTUP_SHOW_KEY, MAX_SHOWS, i);
  if (curShow == i) curShow = numShows ? 0 : -1; else if (curShow > i) curShow--;
}
