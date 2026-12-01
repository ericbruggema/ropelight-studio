// Groepen en rollen van het actieve profiel.
//
// Een groep = een naam, een set leds, een basiskleur (optioneel) en rollen.
// Groepen mogen overlappen. De basiskleur van een led komt van de laatste groep met een
// kleur waar hij in zit (zonder groep: wit).
//
// Rollen vertellen speciale animaties waar ze moeten werken. Zonder groep met de rol
// valt zo'n animatie terug op iets algemeens (midden van de kaart, bovenste led) of
// wordt hij verborgen (wielen, zwaaien, fietsen, ho-ho-ho).
#pragma once

#define MAX_GROUPS 24
#define GBYTES ((MAX_LEDS + 7) / 8)

enum : uint8_t {
  ROLE_WHEEL  = 1 << 0,   // "wiel":   draaiende cirkel (wielen, fietsen, vuurrad-kleuren)
  ROLE_CENTER = 1 << 1,   // "midden": middelpunt voor rimpels, golven, rijp (was: buik)
  ROLE_FOCUS  = 1 << 2,   // "focus":  tweede middelpunt (was: gezicht)
  ROLE_TOP    = 1 << 3,   // "top":    bovenkant/punt, scharnier van de ruitenwisser (was: muts)
  ROLE_WAVE   = 1 << 4,   // "zwaai":  deel dat zwaait (hand), in led-volgorde
  ROLE_PEDAL  = 1 << 5,   // "trap":   twee delen die om de beurt oplichten (schoenen)
  ROLE_PULSE  = 1 << 6,   // "puls":   delen die meepulseren bij ho-ho-ho
  ROLE_OFF    = 1 << 7,   // "uit":    altijd donker (verborgen stukjes slang, verbindingen tussen letters)
};
#define NUM_ROLES 8
static const char *ROLE_IDS[NUM_ROLES] = {"wiel", "midden", "focus", "top", "zwaai", "trap", "puls", "uit"};

struct Group {
  char name[17];
  uint8_t roles;            // bitmasker ROLE_*
  bool hasColor;
  uint8_t r, g, b;
  uint8_t parent;           // valt onder groep nr. (GROUP_NONE = geen); zie groupsFixParents
};
#define GROUP_NONE 255
static Group groups[MAX_GROUPS];
static uint8_t gBits[MAX_GROUPS][GBYTES];
static uint8_t numGroups = 0;
static uint8_t rolesPresent = 0;            // welke rollen het profiel heeft
static char profName[25] = "Kerstman";       // naam van het actieve profiel (profiles.h)

static uint32_t gHasKids = 0;               // bit g: groep g heeft onderdelen (is een "oudergroep")
static inline bool groupIsParent(uint8_t g) { return g < 32 && ((gHasKids >> g) & 1); }

static inline bool inGroup(uint8_t g, uint16_t i) { return (gBits[g][i >> 3] >> (i & 7)) & 1; }
static inline void groupSet(uint8_t g, uint16_t i, bool on) {
  if (on) gBits[g][i >> 3] |= 1 << (i & 7); else gBits[g][i >> 3] &= ~(1 << (i & 7));
}
static uint16_t groupSize(uint8_t g) {
  uint16_t n = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) n += inGroup(g, i);
  return n;
}
// Rollen per led (bijgewerkt in applyGroupColors): snel genoeg voor elk beeld
static uint8_t ledRoles[MAX_LEDS];
static inline bool ledHasRole(uint16_t i, uint8_t role) { return ledRoles[i] & role; }

// Alleen veilige tekens in namen (geen | ; , = in het profielbestand, geen escapes in JSON)
static void cleanName(char *dst, size_t cap, const String &src, const char *fallback) {
  size_t o = 0;
  for (size_t c = 0; c < src.length() && o < cap - 1; c++) {
    char ch = src[c];
    if (isalnum((unsigned char)ch) || ch == ' ' || ch == '-' || ch == '_' || ch == '.' || ch == '(' || ch == ')') dst[o++] = ch;
  }
  dst[o] = 0;
  while (o && dst[o - 1] == ' ') dst[--o] = 0;
  if (!o) { strncpy(dst, fallback, cap - 1); dst[cap - 1] = 0; }
}

// "0-104,120,130-135" <-> leds van groep g
static void rangesToGroup(uint8_t g, const String &s) {
  memset(gBits[g], 0, GBYTES);
  int pos = 0, len = s.length();
  while (pos < len) {
    int c = s.indexOf(',', pos); if (c < 0) c = len;
    String part = s.substring(pos, c); part.trim();
    pos = c + 1;
    if (!part.length()) continue;
    int d = part.indexOf('-');
    int a = part.substring(0, d < 0 ? part.length() : d).toInt(), b = d < 0 ? a : part.substring(d + 1).toInt();
    if (a > b) { int t = a; a = b; b = t; }
    for (int i = max(0, a); i <= b && i < NUM_LEDS; i++) groupSet(g, i, true);
  }
}
static String groupToRanges(uint8_t g) {
  String s;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    if (!inGroup(g, i)) continue;
    uint16_t j = i;
    while (j + 1 < NUM_LEDS && inGroup(g, j + 1)) j++;
    if (s.length()) s += ',';
    s += i; if (j > i) { s += '-'; s += j; }
    i = j;
  }
  return s;
}
static String rolesText(uint8_t roles) {
  String s;
  for (uint8_t k = 0; k < NUM_ROLES; k++) if (roles & (1 << k)) { if (s.length()) s += '+'; s += ROLE_IDS[k]; }
  return s;
}
static uint8_t rolesFromText(const String &s) {
  uint8_t r = 0;
  for (uint8_t k = 0; k < NUM_ROLES; k++) {
    String id = ROLE_IDS[k];
    int p = s.indexOf(id);
    if (p >= 0 && (p == 0 || s[p - 1] == '+') && (p + id.length() == s.length() || s[p + id.length()] == '+')) r |= 1 << k;
  }
  return r;
}

// Nesten (één niveau): een groep kan onder een andere groep vallen. Een groep die zelf onder een
// andere valt, kan geen ouder zijn. Een oudergroep (met minstens één onderdeel) heeft precies de
// leds van zijn onderdelen samen; die worden hier opnieuw uitgerekend. Oudergroepen tellen niet mee
// voor de basiskleur en niet als losse "delen" in animaties (rollen wel).
// Aanroepen na laden, opslaan, verwijderen en verplaatsen van een groep.
static void groupsFixParents() {
  for (uint8_t g = 0; g < numGroups; g++) {
    uint8_t p = groups[g].parent;
    if (p >= numGroups || p == g) groups[g].parent = GROUP_NONE;
  }
  for (uint8_t g = 0; g < numGroups; g++) {          // ouder valt zelf ergens onder: koppeling vervalt
    uint8_t p = groups[g].parent;
    if (p != GROUP_NONE && groups[p].parent != GROUP_NONE) groups[g].parent = GROUP_NONE;
  }
  gHasKids = 0;
  for (uint8_t g = 0; g < numGroups; g++) if (groups[g].parent != GROUP_NONE) gHasKids |= 1UL << groups[g].parent;
  for (uint8_t p = 0; p < numGroups; p++) {
    if (!groupIsParent(p)) continue;
    memset(gBits[p], 0, GBYTES);
    for (uint8_t c = 0; c < numGroups; c++)
      if (groups[c].parent == p) for (uint16_t k = 0; k < GBYTES; k++) gBits[p][k] |= gBits[c][k];
  }
}
// Na verwijderen (gone = nr, map: gone -> GROUP_NONE, erna één lager) of verwisselen (map: i <-> j)
static void groupsRemapParents(const uint8_t *map, uint8_t nOld) {
  for (uint8_t g = 0; g < numGroups; g++) {
    uint8_t &p = groups[g].parent;
    if (p < nOld) p = map[p];
  }
}

// Basiskleuren uit de groepen (zonder groep met kleur: wit)
static uint8_t baseCol[MAX_LEDS][3];
static void applyGroupColors() {
  for (uint16_t i = 0; i < NUM_LEDS; i++) { baseCol[i][0] = baseCol[i][1] = baseCol[i][2] = 255; ledRoles[i] = 0; }
  rolesPresent = 0;
  for (uint8_t g = 0; g < numGroups; g++) {
    if (groupSize(g)) rolesPresent |= groups[g].roles;
    if (groups[g].roles) for (uint16_t i = 0; i < NUM_LEDS; i++) if (inGroup(g, i)) ledRoles[i] |= groups[g].roles;
    if (!groups[g].hasColor || groupIsParent(g)) continue;
    for (uint16_t i = 0; i < NUM_LEDS; i++)
      if (inGroup(g, i)) { baseCol[i][0] = groups[g].r; baseCol[i][1] = groups[g].g; baseCol[i][2] = groups[g].b; }
  }
}

// Welke rollen een animatie echt nodig heeft (anders verborgen en niet in de show)
static uint8_t modeNeeds(uint8_t m) {
  switch (m) {
    case 7: return ROLE_WAVE;       // zwaaien
    case 8: case 9: return ROLE_WHEEL;   // wielen, fietsen
    case 23: return ROLE_PULSE;     // ho-ho-ho
    default: return 0;
  }
}
static bool modeAvailable(uint8_t m) { return (rolesPresent & modeNeeds(m)) == modeNeeds(m); }

// Leds van groepen met rol "uit" altijd donker (in de pixelbuffer, dus ook in het voorbeeld)
static void applyOffLeds(uint8_t *px, uint16_t n) {
  if (!(rolesPresent & ROLE_OFF) || !px) return;
  for (uint16_t i = 0; i < n; i++) if (ledRoles[i] & ROLE_OFF) { px[3 * i] = px[3 * i + 1] = px[3 * i + 2] = 0; }
}
