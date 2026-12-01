// Demo's: programma's van blokken (zie ONTWERP.md, hoofdstuk "Demo's").
//
// Dit bestand is puur C++ (geen Arduino, WebServer, Preferences of LittleFS): de firmware en de
// simulatie in de browser (WebAssembly) compileren precies dezelfde parser en dezelfde VM.
//
//   tekst  --progCompile()-->  Program (compacte boom, knoop-nummer = statement-nummer)
//   Program --progVmStart()/progVmTick()-->  hooks naar de host (basis wisselen) + bovenlagen
//
// De host (firmware: prog_host.h, simulatie: eigen bestand) maakt de functies progHost...()
// hieronder. De VM zelf tekent niets: de host leest de bovenlagen (vm.ovl) en de helderheid
// (vm.bright) en tekent die over het beeld.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#define PROG_MAX_TEXT    2000     // tekens tekst
#define PROG_MAX_STMTS   160      // statements (knopen)
#define PROG_MAX_DEPTH   8        // nesting
#define PROG_MAX_THREADS 4        // draden per stapel (hoofdstapel en ontap elk)
#define PROG_FRAMES      (PROG_MAX_DEPTH + 2)
#define PROG_MAX_OPTS    24       // play-statements met o=
#define PROG_NOPT        12       // opt-bytes per animatie (zelfde als NOPT in options.h)
#define PROG_MAX_OVL     8        // bovenlagen tegelijk
#define PROG_MAX_SECS    3600     // langste wait/play
#define PROG_ERR_LEN     100
#define PROG_NONE        255
#define MAX_PROGS        12       // demo's per ontwerp
#define PROG_KEY         160      // show-sleutel van demo i = PROG_KEY + i
#define MODE_PROG        253      // modus "demo" (geen animatie uit de lijst)

enum : uint8_t {
  PO_PLAY, PO_SCENE, PO_FAV, PO_SHOW, PO_WAIT, PO_TRANS, PO_COLOR, PO_UNCOLOR, PO_FX, PO_BRIGHT, PO_OFF,
  PO_CLEAR, PO_SET, PO_ADD, PO_REPEAT, PO_FOREVER, PO_TOGETHER, PO_RANDOM, PO_DO, PO_IF, PO_STOP, PO_ONTAP
};
enum : uint8_t { PC_WEEKEND, PC_WEEKDAY, PC_CHANCE, PC_TIME, PC_MONTH, PC_EQ, PC_GT, PC_LT, PC_EVERY };
enum : uint8_t { PK_MODE, PK_SCENE, PK_FAV, PK_SHOW, PK_GROUP };      // soorten voor progHostName/Valid
enum : uint8_t { PB_NONE, PB_ANIM, PB_SCENE, PB_FAV, PB_SHOW };       // soort basisinhoud
enum : uint8_t { OV_COLOR = 1, OV_FX = 2, OV_OFF = 3 };               // soort bovenlaag

// Eén statement. Betekenis van de velden per op:
//   PLAY  a=modus g=groep x=opts-index (255 = geen) v=tienden s
//   SCENE/SHOW a=nummer v=tienden s      WAIT v=tienden s      TRANS a=soort v=tienden s
//   COLOR g=groep rgb       UNCOLOR g        FX a=effect g=groep rgb x=snelheid% y=grootte% w=richting|bron<<8
//   BRIGHT x=0..100         SET/ADD a=var g=1: waarde is var nr. v   v=waarde
//   REPEAT g=1: aantal uit var v, anders v=aantal     IF a=voorwaarde g=var x=1: v is var  v,w=waarden
//   child = eerste kind, alt = eerste kind van else, next = volgende in de lijst
struct PNode {
  uint8_t op, a, g, x;
  uint8_t child, alt, next, y;
  int16_t v, w;
  uint32_t rgb;
};
struct Program {
  PNode n[PROG_MAX_STMTS];
  uint8_t opt[PROG_MAX_OPTS][PROG_NOPT + 2];   // 12 waarden + masker (laag, hoog)
  uint8_t nn, nopt;
  uint8_t main, tap;        // eerste statement van de hoofdstapel / knoop van ontap (PROG_NONE = geen)
  uint8_t endless;          // 1 = speelt nooit vanzelf af (forever, of alleen ontap)
};

// Wat de host als basis moet laten spelen
struct ProgBase {
  uint8_t kind;             // PB_*
  uint8_t idx;              // modus / scène / show
  uint8_t group;            // alleen PB_ANIM: 255 = alle leds
  const uint8_t *opts;      // alleen PB_ANIM: 12 waarden of nullptr (= opgeslagen opties van de animatie)
  uint16_t mask;            // welke opts aangepast zijn
  uint8_t trans;            // 0 hard, 1 via zwart, 2 mengen
  uint32_t transMs;
};

struct ProgOvl {            // bovenlaag op een groep (255 = alle leds)
  uint8_t kind;             // 0 = vrij, OV_*
  uint8_t g, fx, speed, size, dir, src;
  uint8_t fresh;            // 1 = nieuw gezet (host: effect opnieuw beginnen), host zet op 0
  uint16_t seq;             // volgorde: laagste eerst tekenen
  uint32_t rgb;
};

struct PFrame { uint8_t node, st; uint16_t cnt, n; };       // st: 1 = bezig, 0x80 = één statement (geen lijst)
struct PThread {
  uint8_t on, parent, kids, nf, timed;
  uint32_t until;
  PFrame f[PROG_FRAMES];
};
struct PVm {
  const Program *p;
  PThread th[PROG_MAX_THREADS * 2];         // 0..3 hoofdstapel, 4..7 ontap
  int16_t var[4];
  uint8_t transKind, transPending;
  uint32_t transMs;
  ProgOvl ovl[PROG_MAX_OVL];
  uint16_t ovlSeq;
  uint8_t bright;           // 0..100
  uint8_t tapOn, done, stopped, hadMain, wake;
  uint32_t now;
  // navigatie (statusbalk): vooruit/terug/naar een blok. Tijdens het doorspoelen (quiet) gaat de basis niet
  // naar de host; alleen de laatste wordt aan het eind gezet.
  uint8_t seek, quiet, qHave, qId, qHit;   // qHit: het doelblok is langsgekomen (ook als het 0 s duurt)
  ProgBase qb;
  uint16_t baseCount;
  uint8_t hist[8], nh;      // laatst gestarte basis-blokken (play/scene/show), voor "vorige"
};

// ---------------------------------------------------------------- hooks (door de host te maken)
void     progHostBase(const ProgBase &b);                    // basisinhoud wisselen
uint32_t progHostSceneMs(uint8_t scene);                     // echte duur van één cyclus (ms); 0 = geen tijdlijn
uint32_t progHostRandom();                                   // willekeurig getal
bool     progHostClock(uint8_t &wday, uint8_t &month, uint16_t &minute);   // false = tijd onbekend; wday 0 = zondag
int      progHostName(uint8_t kind, const char *name, uint8_t len);       // naam -> nummer, -1 = onbekend
bool     progHostValid(uint8_t kind, int v);                 // bestaat dit nummer (alleen bij strikt controleren)

// ================================================================ parser

enum : uint8_t { PT_EOF, PT_SEP, PT_OPEN, PT_CLOSE, PT_WORD };
struct PTok { uint8_t t, n; const char *s; int line; };
struct PParse {
  const char *s; int len, pos, line;
  Program *p;
  bool strict, failed;
  uint8_t depth;
  char *err;
};

static void pFail(PParse &P, const char *fmt, ...) {
  if (P.failed) return;
  P.failed = true;
  if (!P.err) return;
  va_list ap; va_start(ap, fmt); vsnprintf(P.err, PROG_ERR_LEN, fmt, ap); va_end(ap);
}

static PTok pLex(PParse &P) {
  for (;;) {
    while (P.pos < P.len && (P.s[P.pos] == ' ' || P.s[P.pos] == '\t' || P.s[P.pos] == '\r')) P.pos++;
    if (P.pos >= P.len) return PTok{PT_EOF, 0, P.s + P.pos, P.line};
    char c = P.s[P.pos];
    if (c == '#') {                                   // commentaar tot einde regel (of ';' in de opgeslagen vorm)
      while (P.pos < P.len && P.s[P.pos] != '\n' && P.s[P.pos] != ';') P.pos++;
      continue;
    }
    PTok t{PT_SEP, 1, P.s + P.pos, P.line};
    if (c == '\n') { P.pos++; P.line++; return t; }
    if (c == ';') { P.pos++; return t; }
    if (c == '{') { P.pos++; t.t = PT_OPEN; return t; }
    if (c == '}') { P.pos++; t.t = PT_CLOSE; return t; }
    int a = P.pos;
    while (P.pos < P.len) {
      char d = P.s[P.pos];
      if (d == ' ' || d == '\t' || d == '\r' || d == '\n' || d == ';' || d == '{' || d == '}') break;
      P.pos++;
    }
    t.t = PT_WORD; t.n = (P.pos - a) > 255 ? 255 : (uint8_t)(P.pos - a);
    return t;
  }
}
static PTok pPeek(PParse &P) { int pos = P.pos, line = P.line; PTok t = pLex(P); P.pos = pos; P.line = line; return t; }

static bool pEq(const PTok &t, const char *w) {
  size_t n = strlen(w);
  if (t.t != PT_WORD || t.n != n) return false;
  for (size_t k = 0; k < n; k++) {
    char c = t.s[k]; if (c >= 'A' && c <= 'Z') c += 32;
    if (c != w[k]) return false;
  }
  return true;
}
// Tekst van een token voor in een foutmelding (max 20 tekens)
#define PTXT(t) (int)((t).n > 20 ? 20 : (t).n), (t).s

static bool pInt(const PTok &t, long &v) {
  if (t.t != PT_WORD || !t.n) return false;
  uint8_t k = 0; bool neg = false;
  if (t.s[0] == '-' || t.s[0] == '+') { neg = t.s[0] == '-'; k = 1; if (t.n == 1) return false; }
  long r = 0;
  for (; k < t.n; k++) { if (t.s[k] < '0' || t.s[k] > '9') return false; r = r * 10 + (t.s[k] - '0'); if (r > 1000000) return false; }
  v = neg ? -r : r;
  return true;
}
// Seconden met hooguit één decimaal ("0.5" of "0,5") -> tienden
static bool pTenths(const PTok &t, long &v) {
  if (t.t != PT_WORD || !t.n) return false;
  long r = 0; int dec = -1;
  for (uint8_t k = 0; k < t.n; k++) {
    char c = t.s[k];
    if ((c == '.' || c == ',') && dec < 0) { dec = 0; continue; }
    if (c < '0' || c > '9') return false;
    if (dec < 0) { r = r * 10 + (c - '0'); if (r > 100000) return false; }
    else if (dec++ == 0) r = r * 10 + (c - '0');
  }
  if (dec <= 0) r *= 10;                              // geen decimaal (of "5.")
  v = r;
  return true;
}
static bool pHexColor(const PTok &t, uint32_t &rgb) {
  if (t.t != PT_WORD || t.n != 6) return false;
  uint32_t r = 0;
  for (uint8_t k = 0; k < 6; k++) {
    char c = t.s[k]; int h = c >= '0' && c <= '9' ? c - '0' : (c >= 'a' && c <= 'f' ? c - 'a' + 10 : (c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1));
    if (h < 0) return false;
    r = (r << 4) | h;
  }
  rgb = r;
  return true;
}
static int pVar(const PTok &t) {
  if (t.t != PT_WORD || t.n != 1) return -1;
  char c = t.s[0]; if (c >= 'A' && c <= 'Z') c += 32;
  return c >= 'a' && c <= 'd' ? c - 'a' : -1;
}

static uint8_t pAlloc(PParse &P, uint8_t op) {
  if (P.p->nn >= PROG_MAX_STMTS) { pFail(P, "te veel blokken (max %d)", PROG_MAX_STMTS); return PROG_NONE; }
  uint8_t i = P.p->nn++;
  PNode &N = P.p->n[i];
  memset(&N, 0, sizeof(N));
  N.op = op; N.g = 255; N.x = 255; N.child = N.alt = N.next = PROG_NONE;
  return i;
}

static const char *PK_TXT[] = {"animatie", "scène", "favoriet", "show", "groep"};

// Nummer of naam van een animatie/scène/favoriet/show/groep. Groep: ook "all"/"alles" = 255.
static bool pRef(PParse &P, uint8_t kind, const PTok &t, uint8_t &out) {
  long v;
  if (kind == PK_GROUP && (pEq(t, "all") || pEq(t, "alles") || pEq(t, "alle"))) { out = 255; return true; }
  if (pInt(t, v)) {
    if (v < 0 || v > 255 || (kind != PK_GROUP && v == 255)) { pFail(P, "regel %d: %s %ld bestaat niet", t.line, PK_TXT[kind], v); return false; }
    if (P.strict && !(kind == PK_GROUP && v == 255) && !progHostValid(kind, (int)v)) {
      pFail(P, kind == PK_MODE ? "regel %d: %s %ld kan niet in een demo" : "regel %d: %s %ld bestaat niet", t.line, PK_TXT[kind], v);
      return false;
    }
    out = (uint8_t)v;
    return true;
  }
  int r = progHostName(kind, t.s, t.n);
  if (r < 0 || r > 254) {
    if (P.strict) { pFail(P, "regel %d: onbekende %s '%.*s'", t.line, PK_TXT[kind], PTXT(t)); return false; }
    out = 255;                                        // niet streng: wordt bij het afspelen overgeslagen
    return true;
  }
  out = (uint8_t)r;
  return true;
}
static bool pNum(PParse &P, const PTok &t, long lo, long hi, long &v, const char *what) {
  if (!pInt(t, v)) { pFail(P, "regel %d: '%.*s' is geen getal (%s)", t.line, PTXT(t), what); return false; }
  if (v < lo || v > hi) { pFail(P, "regel %d: %s moet tussen %ld en %ld liggen", t.line, what, lo, hi); return false; }
  return true;
}
static bool pSecs(PParse &P, const PTok &t, long maxS, long &v) {
  if (!pTenths(t, v)) { pFail(P, "regel %d: '%.*s' is geen tijd in seconden", t.line, PTXT(t)); return false; }
  if (v > maxS * 10) { pFail(P, "regel %d: tijd te lang (max %ld s)", t.line, maxS); return false; }
  return true;
}
static bool pMinutes(PParse &P, const PTok &t, int16_t &m) {
  int h = -1, mm = -1;
  if (t.t == PT_WORD && t.n >= 4 && t.n <= 5) {
    int c = t.n == 4 ? 1 : 2;
    if (t.s[c] == ':') {
      PTok a{PT_WORD, (uint8_t)c, t.s, t.line}, b{PT_WORD, 2, t.s + c + 1, t.line};
      long x, y;
      if (pInt(a, x) && pInt(b, y)) { h = x; mm = y; }
    }
  }
  if (h < 0 || h > 23 || mm < 0 || mm > 59) { pFail(P, "regel %d: tijd '%.*s' moet UU:MM zijn", t.line, PTXT(t)); return false; }
  m = h * 60 + mm;
  return true;
}

// Argumenten van een statement: woorden tot het einde van het statement (of '{' / '}')
#define PMAXARG 10
static uint8_t pArgs(PParse &P, PTok *a) {
  uint8_t n = 0;
  for (;;) {
    PTok t = pPeek(P);
    if (t.t != PT_WORD) break;
    pLex(P);
    if (n >= PMAXARG) { pFail(P, "regel %d: te veel waarden", t.line); return n; }
    a[n++] = t;
  }
  return n;
}
static bool pArgCount(PParse &P, const PTok &kw, uint8_t n, uint8_t lo, uint8_t hi, const char *need) {
  if (n >= lo && n <= hi) return true;
  if (n < lo) pFail(P, "regel %d: '%.*s' mist %s", kw.line, PTXT(kw), need);
  else pFail(P, "regel %d: te veel waarden na '%.*s'", kw.line, PTXT(kw));
  return false;
}

static uint8_t pList(PParse &P, bool top, const PTok *open, bool sum, uint8_t &need);
static uint8_t pStmt(PParse &P, const PTok &kw, uint8_t &need);

// Blok na een statement: optioneel '{', dan statements tot '}' of 'end'
static uint8_t pBody(PParse &P, const PTok &kw, bool sum, uint8_t &need) {
  int pos = P.pos, line = P.line;
  PTok t = pLex(P);
  while (t.t == PT_SEP) t = pLex(P);
  if (t.t != PT_OPEN) { P.pos = pos; P.line = line; }
  if (++P.depth > PROG_MAX_DEPTH) { pFail(P, "regel %d: te diep genest (max %d)", kw.line, PROG_MAX_DEPTH); return PROG_NONE; }
  uint8_t first = pList(P, false, &kw, sum, need);
  P.depth--;
  return first;
}

static bool pCond(PParse &P, const PTok &kw, PNode &N, const PTok *a, uint8_t n) {
  if (!n) { pFail(P, "regel %d: 'if' mist een voorwaarde", kw.line); return false; }
  long v;
  if (pEq(a[0], "weekend") && n == 1) { N.a = PC_WEEKEND; return true; }
  if ((pEq(a[0], "weekday") || pEq(a[0], "werkdag")) && n == 1) { N.a = PC_WEEKDAY; return true; }
  if (pEq(a[0], "chance") || pEq(a[0], "kans")) {
    if (n != 2) { pFail(P, "regel %d: 'chance' heeft één getal nodig (0-100)", kw.line); return false; }
    if (!pNum(P, a[1], 0, 100, v, "kans")) return false;
    N.a = PC_CHANCE; N.v = v; return true;
  }
  if (pEq(a[0], "time") || pEq(a[0], "tijd")) {
    if (n != 3) { pFail(P, "regel %d: 'time' heeft twee tijden nodig (UU:MM UU:MM)", kw.line); return false; }
    N.a = PC_TIME;
    return pMinutes(P, a[1], N.v) && pMinutes(P, a[2], N.w);
  }
  if (pEq(a[0], "month") || pEq(a[0], "maand")) {
    if (n < 2 || n > 3) { pFail(P, "regel %d: 'month' heeft een maand nodig (1-12)", kw.line); return false; }
    if (!pNum(P, a[1], 1, 12, v, "maand")) return false;
    N.a = PC_MONTH; N.v = N.w = v;
    if (n == 3) { if (!pNum(P, a[2], 1, 12, v, "maand")) return false; N.w = v; }
    return true;
  }
  if (pEq(a[0], "every") || pEq(a[0], "elke")) {
    if (n != 3 || pVar(a[1]) < 0) { pFail(P, "regel %d: schrijf 'every a 3'", kw.line); return false; }
    if (!pNum(P, a[2], 1, 30000, v, "deler")) return false;
    N.a = PC_EVERY; N.g = pVar(a[1]); N.v = v; return true;
  }
  int var = pVar(a[0]);
  if (var >= 0 && n == 3) {
    if (pEq(a[1], "=") || pEq(a[1], "==")) N.a = PC_EQ;
    else if (pEq(a[1], ">")) N.a = PC_GT;
    else if (pEq(a[1], "<")) N.a = PC_LT;
    else { pFail(P, "regel %d: vergelijk met =, > of <", kw.line); return false; }
    N.g = var;
    int v2 = pVar(a[2]);
    if (v2 >= 0) { N.x = 1; N.v = v2; return true; }
    if (!pNum(P, a[2], -32768, 32767, v, "waarde")) return false;
    N.x = 0; N.v = v; return true;
  }
  pFail(P, "regel %d: onbekende voorwaarde '%.*s'", a[0].line, PTXT(a[0]));
  return false;
}

// Eén statement (het sleutelwoord is al gelezen). Geeft de knoop, of PROG_NONE.
static uint8_t pStmt(PParse &P, const PTok &kw, uint8_t &need) {
  need = 1;
  PTok a[PMAXARG];
  long v;
  struct KW { const char *w; uint8_t op; };
  static const KW KWS[] = {
    {"play", PO_PLAY}, {"scene", PO_SCENE}, {"fav", PO_FAV}, {"show", PO_SHOW}, {"wait", PO_WAIT}, {"trans", PO_TRANS},
    {"color", PO_COLOR}, {"uncolor", PO_UNCOLOR}, {"fx", PO_FX}, {"bright", PO_BRIGHT}, {"off", PO_OFF}, {"clear", PO_CLEAR},
    {"set", PO_SET}, {"add", PO_ADD}, {"repeat", PO_REPEAT}, {"forever", PO_FOREVER}, {"together", PO_TOGETHER},
    {"random", PO_RANDOM}, {"do", PO_DO}, {"if", PO_IF}, {"stop", PO_STOP}, {"ontap", PO_ONTAP},
  };
  uint8_t op = PROG_NONE;
  for (auto &k : KWS) if (pEq(kw, k.w)) { op = k.op; break; }
  if (op == PROG_NONE) { pFail(P, "regel %d: onbekend blok '%.*s'", kw.line, PTXT(kw)); return PROG_NONE; }
  uint8_t id = pAlloc(P, op);                          // eerst de ouder: nummering in pre-order
  if (P.failed) return PROG_NONE;
  uint8_t n = pArgs(P, a);
  if (P.failed) return PROG_NONE;
  PNode *N = &P.p->n[id];
  switch (op) {
    case PO_PLAY: {
      uint8_t pos = 0;
      PTok kv[PMAXARG]; uint8_t nkv = 0;
      for (uint8_t k = 0; k < n; k++) {
        bool isKv = false;
        for (uint8_t c = 0; c < a[k].n; c++) if (a[k].s[c] == '=') isKv = true;
        if (isKv) kv[nkv++] = a[k]; else a[pos++] = a[k];
      }
      if (pos != 2) { pFail(P, pos < 2 ? "regel %d: 'play' heeft een animatie en een tijd nodig" : "regel %d: te veel waarden na 'play'", kw.line); return PROG_NONE; }
      if (!pRef(P, PK_MODE, a[0], N->a) || !pSecs(P, a[1], PROG_MAX_SECS, v)) return PROG_NONE;
      N->v = v;
      int optIdx = -1; long mask = 0xFFF; bool haveMask = false;
      for (uint8_t k = 0; k < nkv; k++) {
        PTok t = kv[k];
        char key = t.s[0]; if (key >= 'A' && key <= 'Z') key += 32;
        if (t.n < 2 || t.s[1] != '=') { pFail(P, "regel %d: onbekende instelling '%.*s'", t.line, PTXT(t)); return PROG_NONE; }
        PTok val{PT_WORD, (uint8_t)(t.n - 2), t.s + 2, t.line};
        if (key == 'g') { if (!pRef(P, PK_GROUP, val, N->g)) return PROG_NONE; }
        else if (key == 'o') {
          if (val.n != PROG_NOPT * 2) { pFail(P, "regel %d: o= moet %d hex-tekens zijn", t.line, PROG_NOPT * 2); return PROG_NONE; }
          if (P.p->nopt >= PROG_MAX_OPTS) { pFail(P, "regel %d: te veel o= (max %d)", t.line, PROG_MAX_OPTS); return PROG_NONE; }
          optIdx = P.p->nopt++;
          for (uint8_t b = 0; b < PROG_NOPT; b++) {
            PTok h{PT_WORD, 6, nullptr, t.line};
            char buf[7] = {'0', '0', '0', '0', val.s[b * 2], val.s[b * 2 + 1], 0};
            h.s = buf; uint32_t x;
            if (!pHexColor(h, x)) { pFail(P, "regel %d: o= moet hex zijn", t.line); return PROG_NONE; }
            P.p->opt[optIdx][b] = (uint8_t)x;
          }
        } else if (key == 'm') {
          char buf[8] = {0}; uint32_t x = 0;
          if (val.n < 1 || val.n > 4) { pFail(P, "regel %d: m= moet 1-4 hex-tekens zijn", t.line); return PROG_NONE; }
          memset(buf, '0', 6); memcpy(buf + 6 - val.n, val.s, val.n);
          PTok h{PT_WORD, 6, buf, t.line};
          if (!pHexColor(h, x)) { pFail(P, "regel %d: m= moet hex zijn", t.line); return PROG_NONE; }
          mask = x & 0xFFF; haveMask = true;
        } else { pFail(P, "regel %d: onbekende instelling '%.*s'", t.line, PTXT(t)); return PROG_NONE; }
      }
      if (optIdx >= 0) {
        N = &P.p->n[id];
        N->x = optIdx;
        P.p->opt[optIdx][PROG_NOPT] = mask & 255; P.p->opt[optIdx][PROG_NOPT + 1] = mask >> 8;
      } else if (haveMask) { pFail(P, "regel %d: m= zonder o=", kw.line); return PROG_NONE; }
      break;
    }
    case PO_FAV:                                       // oud: "fav <favoriet> <tijd>". Favorieten bestaan niet meer: wacht die tijd
      if (!pArgCount(P, kw, n, 2, 2, "een favoriet en een tijd") || !pSecs(P, a[1], PROG_MAX_SECS, v)) return PROG_NONE;
      N->op = PO_WAIT; N->v = v;
      break;
    case PO_SCENE: case PO_SHOW: {
      static const char *NEED[] = {"een scène en een tijd", "", "een show en een tijd"};
      uint8_t kind = op == PO_SCENE ? PK_SCENE : PK_SHOW;
      if (!pArgCount(P, kw, n, 2, 2, NEED[op - PO_SCENE])) return PROG_NONE;
      if (!pRef(P, kind, a[0], N->a) || !pSecs(P, a[1], PROG_MAX_SECS, v)) return PROG_NONE;
      N->v = v;
      break;
    }
    case PO_WAIT:
      if (!pArgCount(P, kw, n, 1, 1, "een tijd") || !pSecs(P, a[0], PROG_MAX_SECS, v)) return PROG_NONE;
      N->v = v;
      break;
    case PO_TRANS:
      if (!pArgCount(P, kw, n, 2, 2, "een soort (0-2) en een tijd")) return PROG_NONE;
      if (pEq(a[0], "hard")) v = 0; else if (pEq(a[0], "zwart")) v = 1; else if (pEq(a[0], "mengen")) v = 2;
      else if (!pNum(P, a[0], 0, 2, v, "overgang")) return PROG_NONE;
      N->a = v;
      if (!pSecs(P, a[1], 30, v)) return PROG_NONE;
      N->v = v;
      break;
    case PO_COLOR:
      if (!pArgCount(P, kw, n, 2, 2, "een groep en een kleur (rrggbb)") || !pRef(P, PK_GROUP, a[0], N->g)) return PROG_NONE;
      if (!pHexColor(a[1], N->rgb)) { pFail(P, "regel %d: kleur '%.*s' moet rrggbb zijn", a[1].line, PTXT(a[1])); return PROG_NONE; }
      break;
    case PO_UNCOLOR:
      if (!pArgCount(P, kw, n, 1, 1, "een groep") || !pRef(P, PK_GROUP, a[0], N->g)) return PROG_NONE;
      break;
    case PO_FX: {
      if (!pArgCount(P, kw, n, 3, 7, "een effect, een groep en een kleur")) return PROG_NONE;
      if (!pNum(P, a[0], 0, 15, v, "effect")) return PROG_NONE;
      N->a = v;
      if (!pRef(P, PK_GROUP, a[1], N->g)) return PROG_NONE;
      if (!pHexColor(a[2], N->rgb)) { pFail(P, "regel %d: kleur '%.*s' moet rrggbb zijn", a[2].line, PTXT(a[2])); return PROG_NONE; }
      N->x = 50; N->y = 50; N->w = 0;
      if (n > 3) { if (!pNum(P, a[3], 0, 100, v, "snelheid")) return PROG_NONE; N->x = v; }
      if (n > 4) { if (!pNum(P, a[4], 0, 100, v, "grootte")) return PROG_NONE; N->y = v; }
      if (n > 5) { if (!pNum(P, a[5], 0, 7, v, "richting")) return PROG_NONE; N->w = v; }
      if (n > 6) { if (!pNum(P, a[6], 0, 3, v, "kleurbron")) return PROG_NONE; N->w |= v << 8; }
      break;
    }
    case PO_BRIGHT:
      if (!pArgCount(P, kw, n, 1, 1, "een helderheid (0-100)") || !pNum(P, a[0], 0, 100, v, "helderheid")) return PROG_NONE;
      N->x = v;
      break;
    case PO_OFF: case PO_CLEAR: case PO_STOP: case PO_FOREVER: case PO_TOGETHER: case PO_RANDOM: case PO_DO: case PO_ONTAP:
      if (!pArgCount(P, kw, n, 0, 0, "")) return PROG_NONE;
      break;
    case PO_SET: case PO_ADD: {
      if (!pArgCount(P, kw, n, 2, 2, "een variabele (a-d) en een waarde")) return PROG_NONE;
      int var = pVar(a[0]);
      if (var < 0) { pFail(P, "regel %d: variabele moet a, b, c of d zijn", a[0].line); return PROG_NONE; }
      N->a = var;
      int v2 = pVar(a[1]);
      if (v2 >= 0) { N->g = 1; N->v = v2; }
      else { if (!pNum(P, a[1], -32768, 32767, v, "waarde")) return PROG_NONE; N->g = 0; N->v = v; }
      break;
    }
    case PO_REPEAT: {
      if (!pArgCount(P, kw, n, 1, 1, "een aantal")) return PROG_NONE;
      int var = pVar(a[0]);
      if (var >= 0) { N->g = 1; N->v = var; }
      else { if (!pNum(P, a[0], 0, 30000, v, "aantal")) return PROG_NONE; N->g = 0; N->v = v; }
      break;
    }
    case PO_IF:
      if (!pCond(P, kw, *N, a, n)) return PROG_NONE;
      break;
  }
  if (P.failed) return PROG_NONE;
  // blokken
  uint8_t sub = 1;
  switch (op) {
    case PO_REPEAT: case PO_FOREVER: case PO_DO: case PO_RANDOM: case PO_TOGETHER: case PO_ONTAP: {
      uint8_t first = pBody(P, kw, op == PO_TOGETHER, sub);
      if (P.failed) return PROG_NONE;
      P.p->n[id].child = first;
      need = sub;
      if (op == PO_TOGETHER && sub > PROG_MAX_THREADS) {
        pFail(P, "regel %d: 'together' maakt te veel draden (%u, max %d)", kw.line, sub, PROG_MAX_THREADS);
        return PROG_NONE;
      }
      if (op == PO_FOREVER) P.p->endless = 1;
      break;
    }
    case PO_IF: {
      uint8_t first = pBody(P, kw, false, sub);
      if (P.failed) return PROG_NONE;
      P.p->n[id].child = first;
      need = sub;
      int pos = P.pos, line = P.line;                 // else?
      PTok t = pLex(P);
      while (t.t == PT_SEP) t = pLex(P);
      if (pEq(t, "else")) {
        PTok t2 = pPeek(P);
        uint8_t alt;
        if (pEq(t2, "if")) {                           // else if ... : één if-statement als else-tak
          pLex(P);
          if (++P.depth > PROG_MAX_DEPTH) { pFail(P, "regel %d: te diep genest (max %d)", t2.line, PROG_MAX_DEPTH); return PROG_NONE; }
          alt = pStmt(P, t2, sub);
          P.depth--;
        } else alt = pBody(P, t, false, sub);
        if (P.failed) return PROG_NONE;
        P.p->n[id].alt = alt;
        if (sub > need) need = sub;
      } else { P.pos = pos; P.line = line; }
      break;
    }
    default: break;
  }
  return id;
}

// Lijst van statements. top: tot het einde van de tekst; anders tot '}' of 'end'.
// sum: need = som van de statements (together), anders het maximum.
static uint8_t pList(PParse &P, bool top, const PTok *open, bool sum, uint8_t &need) {
  uint8_t first = PROG_NONE, last = PROG_NONE;
  need = sum ? 0 : 1;
  auto link = [&](uint8_t id) {
    if (first == PROG_NONE) first = id; else P.p->n[last].next = id;
    last = id;
    while (P.p->n[last].next != PROG_NONE) last = P.p->n[last].next;
  };
  for (;;) {
    if (P.failed) return PROG_NONE;
    PTok t = pLex(P);
    if (t.t == PT_SEP) continue;
    if (t.t == PT_EOF) {
      if (!top) pFail(P, "regel %d: einde van '%.*s' ontbreekt ('}' of 'end')", open->line, PTXT(*open));
      break;
    }
    if (t.t == PT_CLOSE || pEq(t, "end")) {
      if (!top) break;
      pFail(P, "regel %d: '%.*s' zonder begin", t.line, PTXT(t));
      break;
    }
    if (t.t == PT_OPEN) { pFail(P, "regel %d: '{' zonder blok ervoor", t.line); break; }
    if (pEq(t, "else")) { pFail(P, "regel %d: 'else' zonder 'if'", t.line); break; }
    if (pEq(t, "start")) {                            // hoed "bij start": geen statement
      if (!top || P.depth) { pFail(P, "regel %d: 'start' mag alleen bovenaan", t.line); break; }
      PTok n = pPeek(P);
      if (n.t == PT_WORD) { pFail(P, "regel %d: te veel waarden na 'start'", t.line); break; }
      if (n.t == PT_OPEN) {                           // start { ... }: inhoud hoort bij de hoofdstapel
        pLex(P);
        uint8_t sub;
        P.depth++;
        uint8_t f = pList(P, false, &t, false, sub);
        P.depth--;
        if (P.failed) break;
        if (f != PROG_NONE) link(f);
        if (sub > need) need = sub;
      }
      continue;
    }
    bool tap = pEq(t, "ontap");
    if (tap) {
      if (!top || P.depth) { pFail(P, "regel %d: 'ontap' mag alleen bovenaan", t.line); break; }
      if (P.p->tap != PROG_NONE) { pFail(P, "regel %d: maar één 'ontap' per demo", t.line); break; }
    }
    uint8_t sn;
    uint8_t id = pStmt(P, t, sn);
    if (P.failed) break;
    if (tap) { P.p->tap = id; continue; }            // eigen stapel, niet in de lijst
    link(id);
    if (sum) need += sn; else if (sn > need) need = sn;
  }
  if (need == 0) need = 1;
  return first;
}

// Tekst -> programma. Geeft true, of false met een Nederlandse foutmelding in err (PROG_ERR_LEN).
// strict: nummers en namen controleren met progHostValid/progHostName (bij opslaan en testen);
// niet streng: alleen de vorm (bij het laden van een profiel), onbekende verwijzingen worden overgeslagen.
static bool progCompile(const char *text, int len, Program &p, char *err, bool strict) {
  memset(&p, 0, sizeof(p));
  p.main = p.tap = PROG_NONE;
  if (err) err[0] = 0;
  if (len > PROG_MAX_TEXT) { if (err) snprintf(err, PROG_ERR_LEN, "te lang (%d tekens, max %d)", len, PROG_MAX_TEXT); return false; }
  PParse P{text, len, 0, 1, &p, strict, false, 0, err};
  uint8_t need;
  p.main = pList(P, true, nullptr, false, need);
  if (P.failed) return false;
  if (p.main == PROG_NONE && p.tap != PROG_NONE) p.endless = 1;   // alleen ontap: wacht op tikken
  return true;
}

// ---------------------------------------------------------------- groepnummers omzetten
// Na het verwijderen/verplaatsen van een groep: groepverwijzingen met een NUMMER in de tekst
// aanpassen (namen blijven gewoon werken). repl[oud] = nieuwe tekst voor dat nummer, of nullptr
// = laten staan. Alleen de groepplekken worden geraakt: "color G", "uncolor G", "fx E G", "play .. g=G".
// out == nullptr: alleen de lengte uitrekenen. Geeft de lengte van de nieuwe tekst (zonder 0).
static int progRemapGroupText(const char *s, int len, const char *const *repl, uint8_t nrepl, char *out, int cap) {
  PParse P{s, len, 0, 1, nullptr, false, false, 0, nullptr};
  int o = 0, last = 0;
  auto put = [&](const char *a, int n) { for (int k = 0; k < n; k++) { if (out && o < cap - 1) out[o] = a[k]; o++; } };
  uint8_t kind = 0, arg = 0;                          // kind: 0 anders, 1 color/uncolor, 2 fx, 3 play
  bool start = true;
  for (;;) {
    PTok t = pLex(P);
    if (t.t == PT_EOF) break;
    if (t.t != PT_WORD) { start = true; continue; }
    if (start) {
      start = false; arg = 0;
      kind = (pEq(t, "color") || pEq(t, "uncolor")) ? 1 : pEq(t, "fx") ? 2 : pEq(t, "play") ? 3 : 0;
      continue;
    }
    arg++;
    PTok v = t; uint8_t skip = 0;
    if (kind == 3) {
      if (t.n < 2 || t.s[1] != '=' || (t.s[0] != 'g' && t.s[0] != 'G')) continue;
      skip = 2; v.s += 2; v.n -= 2;
    } else if (!((kind == 1 && arg == 1) || (kind == 2 && arg == 2))) continue;
    long num;
    if (!pInt(v, num) || num < 0 || num >= nrepl || !repl[num]) continue;
    int at = (int)(t.s - s) + skip;
    put(s + last, at - last);
    put(repl[num], (int)strlen(repl[num]));
    last = at + v.n;
  }
  put(s + last, len - last);
  if (out && cap > 0) out[o < cap ? o : cap - 1] = 0;
  return o;
}
// Hetzelfde voor een al vertaald programma en de lopende VM: map[oud] = nieuw (255 = alle leds)
static void progRemapGroupNodes(Program &p, PVm &vm, const uint8_t *map, uint8_t nmap) {
  for (uint8_t k = 0; k < p.nn; k++) {
    PNode &N = p.n[k];
    if ((N.op == PO_PLAY || N.op == PO_COLOR || N.op == PO_UNCOLOR || N.op == PO_FX) && N.g < nmap) N.g = map[N.g];
  }
  for (auto &o : vm.ovl) if (o.kind && o.g < nmap) o.g = map[o.g];
  if (vm.qb.group < nmap) vm.qb.group = map[vm.qb.group];
}

// ================================================================ VM

static void progVmReset(PVm &vm) {
  const Program *p = vm.p;
  memset(&vm, 0, sizeof(vm));
  vm.p = p; vm.bright = 100; vm.done = 1; vm.seek = PROG_NONE;
}
static void pvHistPush(PVm &vm, uint8_t id) {
  if (vm.nh && vm.hist[vm.nh - 1] == id) return;
  if (vm.nh == sizeof(vm.hist)) { memmove(vm.hist, vm.hist + 1, sizeof(vm.hist) - 1); vm.nh--; }
  vm.hist[vm.nh++] = id;
}
// Zit blok target in (de boom onder) node?
static bool pvContains(const Program *p, uint8_t node, uint8_t target) {
  if (node == PROG_NONE) return false;
  if (node == target) return true;
  const PNode &N = p->n[node];
  for (uint8_t c = N.child; c != PROG_NONE; c = p->n[c].next) if (pvContains(p, c, target)) return true;
  for (uint8_t c = N.alt; c != PROG_NONE; c = p->n[c].next) if (pvContains(p, c, target)) return true;
  return false;
}
static bool pvListContains(const Program *p, uint8_t first, uint8_t target) {
  for (uint8_t c = first; c != PROG_NONE; c = p->n[c].next) if (pvContains(p, c, target)) return true;
  return false;
}

static bool pvPush(PThread &T, uint8_t node, bool single) {
  if (node == PROG_NONE || T.nf >= PROG_FRAMES) return false;
  PFrame &F = T.f[T.nf++];
  F.node = node; F.st = single ? 0x80 : 0; F.cnt = 0; F.n = 0;
  return true;
}
static void pvAdvance(const Program *p, PThread &T) {
  PFrame &F = T.f[T.nf - 1];
  if (F.st & 0x80) { T.nf--; return; }
  F.node = p->n[F.node].next; F.st = 0; F.cnt = 0; F.n = 0;
  if (F.node == PROG_NONE) T.nf--;
}
static int pvSpawn(PVm &vm, uint8_t pool, uint8_t parent, uint8_t node) {
  for (uint8_t k = pool; k < pool + PROG_MAX_THREADS; k++) {
    PThread &T = vm.th[k];
    if (T.on) continue;
    memset(&T, 0, sizeof(T));
    T.on = 1; T.parent = parent;
    pvPush(T, node, true);
    return k;
  }
  return -1;
}

static void pvOvlSet(PVm &vm, const ProgOvl &o) {
  int slot = -1;
  for (uint8_t k = 0; k < PROG_MAX_OVL; k++) if (vm.ovl[k].kind && vm.ovl[k].g == o.g) { slot = k; break; }
  if (slot < 0) for (uint8_t k = 0; k < PROG_MAX_OVL; k++) if (!vm.ovl[k].kind) { slot = k; break; }
  if (slot < 0) {                                     // vol: de oudste eruit
    slot = 0;
    for (uint8_t k = 1; k < PROG_MAX_OVL; k++) if (vm.ovl[k].seq < vm.ovl[slot].seq) slot = k;
  }
  vm.ovl[slot] = o;
  vm.ovl[slot].fresh = 1;
  vm.ovl[slot].seq = ++vm.ovlSeq;
  if (vm.ovlSeq >= 60000) {                          // bijna rond: opnieuw nummeren (zelfde volgorde)
    uint16_t rank[PROG_MAX_OVL];
    for (uint8_t k = 0; k < PROG_MAX_OVL; k++) {
      rank[k] = 1;
      for (uint8_t j = 0; j < PROG_MAX_OVL; j++) if (vm.ovl[j].kind && vm.ovl[j].seq < vm.ovl[k].seq) rank[k]++;
    }
    for (uint8_t k = 0; k < PROG_MAX_OVL; k++) vm.ovl[k].seq = rank[k];
    vm.ovlSeq = PROG_MAX_OVL + 1;
  }
}

static bool pvCond(PVm &vm, const PNode &N) {
  uint8_t wday = 0, month = 0; uint16_t minute = 0;
  bool clk = (N.a == PC_WEEKEND || N.a == PC_WEEKDAY || N.a == PC_TIME || N.a == PC_MONTH) && progHostClock(wday, month, minute);
  switch (N.a) {
    case PC_WEEKEND: return clk && (wday == 0 || wday == 6);
    case PC_WEEKDAY: return clk && wday >= 1 && wday <= 5;
    case PC_CHANCE: return (int)(progHostRandom() % 100) < N.v;
    case PC_TIME: if (!clk) return false;
      return N.v <= N.w ? (minute >= N.v && minute < N.w) : (minute >= N.v || minute < N.w);
    case PC_MONTH: if (!clk) return false;
      return N.v <= N.w ? (month >= N.v && month <= N.w) : (month >= N.v || month <= N.w);
    case PC_EQ: case PC_GT: case PC_LT: {
      int a = vm.var[N.g & 3], b = N.x == 1 ? vm.var[N.v & 3] : N.v;
      return N.a == PC_EQ ? a == b : N.a == PC_GT ? a > b : a < b;
    }
    case PC_EVERY: return N.v > 0 && vm.var[N.g & 3] % N.v == 0;
  }
  return false;
}

static void pvBase(PVm &vm, uint8_t kind, const PNode &N) {
  ProgBase b{kind, N.a, 255, nullptr, 0, 0, 0};
  if (kind == PB_ANIM) {
    b.group = N.g;
    if (N.x != PROG_NONE && N.x < vm.p->nopt) {
      b.opts = vm.p->opt[N.x];
      b.mask = vm.p->opt[N.x][PROG_NOPT] | (vm.p->opt[N.x][PROG_NOPT + 1] << 8);
    }
  }
  if (vm.transPending) { b.trans = vm.transKind; b.transMs = vm.transMs; vm.transPending = 0; }
  if (N.a == 255) return;                             // onbekende verwijzing (niet streng gecontroleerd)
  uint8_t id = (uint8_t)(&N - vm.p->n);
  vm.baseCount++;
  if (vm.quiet) { vm.qb = b; vm.qHave = 1; vm.qId = id; if (id == vm.seek) vm.qHit = 1; return; }   // doorspoelen: alleen onthouden
  pvHistPush(vm, id);
  progHostBase(b);
}

static void pvWait(PVm &vm, PThread &T, uint32_t ms) {
  T.f[T.nf - 1].st |= 1;
  T.timed = 1; T.until = vm.now + ms;
}

// Eén draad zo ver mogelijk laten lopen (tot hij wacht, of na een maximum aantal stappen)
static void pvRun(PVm &vm, uint8_t ti) {
  const Program *p = vm.p;
  PThread &T = vm.th[ti];
  uint8_t pool = ti < PROG_MAX_THREADS ? 0 : PROG_MAX_THREADS;
  for (uint8_t budget = 64; budget && T.on && !vm.stopped; budget--) {
    if (!T.nf) {                                      // klaar
      T.on = 0;
      if (T.parent != PROG_NONE && vm.th[T.parent].kids) { vm.th[T.parent].kids--; vm.wake = 1; }
      return;
    }
    PFrame &F = T.f[T.nf - 1];
    const PNode &N = p->n[F.node];
    if (F.st & 1) {                                   // bezig
      if (T.timed) {
        if ((int32_t)(vm.now - T.until) < 0) return;
        T.timed = 0;
        if (N.op == PO_FOREVER) { F.st &= 0x80; continue; }   // lege forever: blijft wachten
        pvAdvance(p, T);
        continue;
      }
      if (N.op == PO_TOGETHER && T.kids) return;      // wacht op de andere draden
      if (N.op == PO_REPEAT && ++F.cnt < F.n) { pvPush(T, N.child, false); continue; }
      if (N.op == PO_FOREVER) { pvPush(T, N.child, false); continue; }
      pvAdvance(p, T);
      continue;
    }
    // nieuw statement
    switch (N.op) {
      case PO_PLAY: pvBase(vm, PB_ANIM, N); if (N.v) { pvWait(vm, T, N.v * 100UL); return; } break;
      case PO_SHOW: pvBase(vm, PB_SHOW, N); if (N.v) { pvWait(vm, T, N.v * 100UL); return; } break;
      case PO_SCENE: {
        pvBase(vm, PB_SCENE, N);
        uint32_t ms = N.v ? N.v * 100UL : (N.a == 255 ? 0 : progHostSceneMs(N.a));
        if (ms) { pvWait(vm, T, ms); return; }
        break;
      }
      case PO_WAIT: if (N.v) { pvWait(vm, T, N.v * 100UL); return; } break;
      case PO_TRANS: vm.transKind = N.a; vm.transMs = N.v * 100UL; vm.transPending = 1; break;
      case PO_COLOR: case PO_FX: case PO_OFF: {
        ProgOvl o; memset(&o, 0, sizeof(o));
        o.kind = N.op == PO_COLOR ? OV_COLOR : N.op == PO_FX ? OV_FX : OV_OFF;
        o.g = N.op == PO_OFF ? 255 : N.g;
        o.rgb = N.rgb; o.fx = N.a; o.speed = N.op == PO_FX ? N.x : 0; o.size = N.op == PO_FX ? N.y : 0; o.dir = N.w & 255; o.src = N.w >> 8;
        pvOvlSet(vm, o);
        break;
      }
      case PO_UNCOLOR: for (auto &o : vm.ovl) if (o.kind && o.g == N.g) o.kind = 0; break;
      case PO_CLEAR: for (auto &o : vm.ovl) o.kind = 0; vm.bright = 100; break;
      case PO_BRIGHT: vm.bright = N.x; break;
      case PO_SET: vm.var[N.a & 3] = N.g ? vm.var[N.v & 3] : N.v; break;
      case PO_ADD: vm.var[N.a & 3] = (int16_t)(vm.var[N.a & 3] + (N.g ? vm.var[N.v & 3] : N.v)); break;
      case PO_STOP: vm.stopped = 1; return;
      case PO_REPEAT: {
        int cnt = N.g ? vm.var[N.v & 3] : N.v;
        if (cnt <= 0 || N.child == PROG_NONE) break;
        F.st |= 1; F.cnt = 0; F.n = cnt;
        pvPush(T, N.child, false);
        continue;
      }
      case PO_FOREVER:
        if (N.child == PROG_NONE) { pvWait(vm, T, 1000); return; }
        F.st |= 1;
        pvPush(T, N.child, false);
        continue;
      case PO_DO: case PO_ONTAP:
        if (N.child == PROG_NONE) break;
        F.st |= 1; pvPush(T, N.child, false);
        continue;
      case PO_IF: {
        uint8_t list;
        if (vm.seek != PROG_NONE && pvListContains(p, N.child, vm.seek)) list = N.child;      // naar een blok: die tak
        else if (vm.seek != PROG_NONE && pvListContains(p, N.alt, vm.seek)) list = N.alt;
        else list = pvCond(vm, N) ? N.child : N.alt;
        if (list == PROG_NONE) break;
        F.st |= 1; pvPush(T, list, false);
        continue;
      }
      case PO_RANDOM: {
        uint8_t k = 0;
        for (uint8_t c = N.child; c != PROG_NONE; c = p->n[c].next) k++;
        if (!k) break;
        uint8_t pick = progHostRandom() % k, c = N.child;
        while (pick--) c = p->n[c].next;
        if (vm.seek != PROG_NONE)                         // naar een blok: precies de tak waar het in zit
          for (uint8_t d = N.child; d != PROG_NONE; d = p->n[d].next) if (pvContains(p, d, vm.seek)) { c = d; break; }
        F.st |= 1; pvPush(T, c, true);
        continue;
      }
      case PO_TOGETHER: {
        if (N.child == PROG_NONE) break;
        F.st |= 1;
        for (uint8_t c = p->n[N.child].next; c != PROG_NONE; c = p->n[c].next)
          if (pvSpawn(vm, pool, ti, c) >= 0) T.kids++;
        pvPush(T, N.child, true);                     // het eerste kind doet deze draad zelf
        continue;
      }
    }
    pvAdvance(p, T);                                  // direct klaar: volgende
  }
}

// Programma starten (p moet blijven bestaan zolang de VM loopt)
static void progVmStart(PVm &vm, const Program *p, uint32_t now) {
  vm.p = p;
  progVmReset(vm);
  vm.now = now;
  vm.done = 0;
  for (auto &t : vm.th) t.parent = PROG_NONE;
  if (p->main != PROG_NONE) {
    PThread &T = vm.th[0];
    T.on = 1; T.parent = PROG_NONE;
    pvPush(T, p->main, false);
    vm.hadMain = 1;
  } else if (p->tap == PROG_NONE) vm.done = 1;       // leeg programma
}

// Een tik: ontap onderbreekt de hoofdstapel (opnieuw tikken = ontap opnieuw). Geeft true als er een ontap is.
static bool progVmTap(PVm &vm, uint32_t now) {
  if (vm.done || !vm.p || vm.p->tap == PROG_NONE) return false;
  vm.now = now;
  for (uint8_t k = PROG_MAX_THREADS; k < 2 * PROG_MAX_THREADS; k++) { memset(&vm.th[k], 0, sizeof(PThread)); vm.th[k].parent = PROG_NONE; }
  PThread &T = vm.th[PROG_MAX_THREADS];
  T.on = 1; T.parent = PROG_NONE;
  if (!pvPush(T, vm.p->n[vm.p->tap].child, false)) T.on = 0;
  vm.tapOn = T.on;
  return true;
}

// Elke beeld aanroepen
static void progVmTick(PVm &vm, uint32_t now) {
  if (vm.done || !vm.p) return;
  vm.now = now;
  for (uint8_t pass = 0; pass < 3; pass++) {          // nog een ronde als een draad een andere wakker maakte
    vm.wake = 0;
    if (vm.tapOn) {
      for (uint8_t k = PROG_MAX_THREADS; k < 2 * PROG_MAX_THREADS && !vm.stopped; k++) if (vm.th[k].on) pvRun(vm, k);
      if (!vm.th[PROG_MAX_THREADS].on) {              // ontap klaar: hoofdstapel verder bij het volgende statement
        vm.tapOn = 0;
        for (uint8_t k = PROG_MAX_THREADS; k < 2 * PROG_MAX_THREADS; k++) vm.th[k].on = 0;
        for (uint8_t k = 0; k < PROG_MAX_THREADS; k++) if (vm.th[k].on && vm.th[k].timed) vm.th[k].until = now;
        vm.wake = 1;
      }
    } else {
      for (uint8_t k = 0; k < PROG_MAX_THREADS && !vm.stopped; k++) if (vm.th[k].on) pvRun(vm, k);
    }
    if (vm.stopped || !vm.wake) break;
  }
  if (vm.stopped || (vm.hadMain && !vm.th[0].on)) vm.done = 1;
}

static bool progVmDone(const PVm &vm) { return vm.done; }

// ---------------------------------------------------------------- navigatie (statusbalk)
static bool pvRunsAt(const PVm &vm, uint8_t id) {
  for (uint8_t k = 0; k < PROG_MAX_THREADS; k++) {
    const PThread &T = vm.th[k];
    if (T.on && T.nf && T.f[T.nf - 1].node == id) return true;
  }
  return false;
}
// Doorspoelen: wachten in de hoofdstapel meteen laten aflopen tot er een nieuw basis-blok speelt
// (target = PROG_NONE) of tot blok target speelt. Alleen de laatste basis gaat naar de host (mengend).
static void pvSkip(PVm &vm, uint32_t now, uint8_t target) {
  if (vm.tapOn) {                                     // een lopende ontap houdt op
    vm.tapOn = 0;
    for (uint8_t k = PROG_MAX_THREADS; k < 2 * PROG_MAX_THREADS; k++) vm.th[k].on = 0;
  }
  vm.quiet = 1; vm.qHave = 0; vm.qHit = 0;
  uint16_t bc = vm.baseCount;
  for (uint16_t it = 0; it < 600 && !vm.done; it++) {
    if (target == PROG_NONE ? vm.baseCount != bc
        : (vm.qHit || (it && pvRunsAt(vm, target)))) break;   // ook een blok van 0 s (dan speelt wat erna komt)
    for (uint8_t k = 0; k < PROG_MAX_THREADS; k++) if (vm.th[k].on && vm.th[k].timed) vm.th[k].until = now;
    progVmTick(vm, now);
  }
  vm.quiet = 0; vm.seek = PROG_NONE;
  if (vm.qHave) {
    vm.qHave = 0;
    vm.qb.trans = 2; vm.qb.transMs = 600;             // springen: kort mengen
    pvHistPush(vm, vm.qId);
    progHostBase(vm.qb);
  }
}
// Volgende onderdeel
static void progVmNext(PVm &vm, uint32_t now) {
  if (vm.done || !vm.p) return;
  pvSkip(vm, now, PROG_NONE);
}
// Naar blok id: opnieuw beginnen en doorspoelen (kies willekeurig / als: de tak met dat blok)
static void progVmGoto(PVm &vm, uint32_t now, uint8_t id) {
  if (!vm.p || id >= vm.p->nn) return;
  uint8_t hist[sizeof(vm.hist)], nh = vm.nh;
  memcpy(hist, vm.hist, sizeof(hist));
  progVmStart(vm, vm.p, now);
  memcpy(vm.hist, hist, sizeof(hist)); vm.nh = nh;
  if (vm.done) return;
  vm.seek = id;
  pvSkip(vm, now, id);
}
// Vorige onderdeel (het blok dat hiervoor speelde; anders dit blok opnieuw)
static void progVmPrev(PVm &vm, uint32_t now) {
  if (!vm.p) return;
  uint8_t to = PROG_NONE;
  if (vm.nh >= 2) { to = vm.hist[vm.nh - 2]; vm.nh -= 2; }
  else if (vm.nh == 1) { to = vm.hist[0]; vm.nh = 0; }
  if (to == PROG_NONE) { progVmStart(vm, vm.p, now); return; }
  progVmGoto(vm, now, to);
}
// Basis-blokken van het programma (voor "Ga naar"): id, soort (PO_*), nummer, tienden van seconden
static uint8_t progVmParts(const PVm &vm, uint8_t *id, uint8_t *op, uint8_t *a, int16_t *v, uint8_t max) {
  uint8_t n = 0;
  if (!vm.p) return 0;
  for (uint8_t k = 0; k < vm.p->nn && n < max; k++) {
    const PNode &N = vm.p->n[k];
    if (N.op != PO_PLAY && N.op != PO_SCENE && N.op != PO_SHOW) continue;
    if (vm.p->tap != PROG_NONE && pvContains(vm.p, vm.p->tap, k)) continue;   // niet de blokken van ontap
    id[n] = k; op[n] = N.op; a[n] = N.a; v[n] = N.v; n++;
  }
  return n;
}

// Nummers van de statements die nu lopen (voor oplichten in de editor). Geeft het aantal.
static uint8_t progVmAt(const PVm &vm, uint8_t *ids, uint8_t max) {
  uint8_t n = 0;
  if (vm.done || !vm.p) return 0;
  uint8_t pool = vm.tapOn ? PROG_MAX_THREADS : 0;
  for (uint8_t k = pool; k < pool + PROG_MAX_THREADS && n < max; k++) {
    const PThread &T = vm.th[k];
    if (!T.on || !T.nf) continue;
    const PFrame &F = T.f[T.nf - 1];
    if (vm.p->n[F.node].op == PO_TOGETHER && (F.st & 1) && T.kids) continue;   // wacht alleen op de rest
    bool dup = false;
    for (uint8_t j = 0; j < n; j++) if (ids[j] == F.node) dup = true;
    if (!dup) ids[n++] = F.node;
  }
  return n;
}

// Korte uitleg voor de statusbalk, bv. "herhaal 2 van 3 · nog 4 s"
static void progVmInfo(const PVm &vm, char *buf, size_t cap) {
  buf[0] = 0;
  if (vm.done || !vm.p || !cap) return;
  const PThread &T = vm.th[vm.tapOn ? PROG_MAX_THREADS : 0];
  size_t o = 0;
  if (vm.tapOn) o += snprintf(buf + o, cap - o, "tik");
  if (!T.on) return;
  for (int k = T.nf - 1; k >= 0; k--) {
    const PFrame &F = T.f[k];
    const PNode &N = vm.p->n[F.node];
    if (!(F.st & 1)) continue;
    if (N.op == PO_REPEAT) { o += snprintf(buf + o, o < cap ? cap - o : 0, "%sherhaal %u van %u", o ? " · " : "", F.cnt + 1, F.n); break; }
    if (N.op == PO_FOREVER && N.child != PROG_NONE) { o += snprintf(buf + o, o < cap ? cap - o : 0, "%sherhaal altijd", o ? " · " : ""); break; }
  }
  if (T.timed && o < cap) {
    int32_t left = (int32_t)(T.until - vm.now);
    if (left >= 1000) snprintf(buf + o, cap - o, "%snog %ld s", o ? " · " : "", (long)((left + 999) / 1000));
  }
}
