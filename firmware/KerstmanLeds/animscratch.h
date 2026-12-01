// Werkgeheugen van animaties op aanvraag.
//
// Veel animaties hadden een vaste buffer (vaak MAX_LEDS groot) die altijd geheugen bezette, ook als die animatie
// nooit speelde: samen tientallen KB. Er bleef daardoor maar ~20 KB over voor WiFi en de webserver, en een
// browser die een paar dingen tegelijk vroeg liet RopeLight vastlopen.
//
// Nu vraagt een animatie haar buffer bij elk beeld op met scratch(ptr, n). De eerste keer wordt hij gemaakt
// (gevuld met nullen, net als een static) en krijgt de animatie animFresh = true; daarna is het gewoon dezelfde
// buffer. Speelt de animatie (of de scènelaag) 3 s niet, dan ruimt scratchGc() hem op.
//
// Gebruik in een animatie (de naam blijft een echte array, dus sizeof en for (auto &x : buf) blijven werken):
//   static uint8_t (*twP)[MAX_LEDS] = nullptr;
//   if (!scratch(twP)) return;                 // geen geheugen: dit beeld overslaan
//   uint8_t (&tw)[MAX_LEDS] = *twP;
#pragma once

struct ScratchEnt { void **key; void *p; uint32_t last; };
static ScratchEnt scratchTab[24];
static const uint32_t SCRATCH_IDLE_MS = 3000;

template <typename T> static T *scratch(T *&ptr, size_t n = 1) {
  uint32_t now = millis();
  for (auto &e : scratchTab)
    if (e.key == (void **)&ptr) { e.last = now; return ptr; }
  ptr = nullptr;
  for (auto &e : scratchTab) {
    if (e.key) continue;
    void *p = calloc(n, sizeof(T));
    if (!p) return nullptr;
    e.key = (void **)&ptr; e.p = p; e.last = now;
    ptr = (T *)p;
    animFresh = true;                         // nieuwe (lege) buffer: de animatie begint opnieuw
    return ptr;
  }
  return nullptr;                             // tabel vol (kan niet: minder gebruikers dan plaatsen)
}

// In de hoofdlus: buffers die even niet gebruikt zijn weer vrijgeven.
static void scratchGc() {
  uint32_t now = millis();
  for (auto &e : scratchTab)
    if (e.key && now - e.last > SCRATCH_IDLE_MS) { free(e.p); *e.key = nullptr; e.key = nullptr; e.p = nullptr; }
}

static size_t scratchCount() {               // voor /api/debug: zoveel buffers nu in gebruik
  size_t n = 0;
  for (auto &e : scratchTab) if (e.key) n++;
  return n;
}
