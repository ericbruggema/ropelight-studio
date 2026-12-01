# Videoplan RopeLight Studio

4 video's × 3 apparaten (desktop / tablet / mobiel) = 12 video's. De schermopnames maakt
`tools/record_demos.py` automatisch; echte beelden van de kerstman worden er later tussen gemonteerd.

## Opnemen

```
python tools/record_demos.py                                   # alles, tegen ropelight-studio.local
python tools/record_demos.py --device mobiel --video 2,3       # een deel
python web/devserver.py --port 8797                            # proefopname zonder RopeLight:
python tools/record_demos.py --base http://localhost:8797      #   (importeer eerst een Kerstman-ontwerp)
```

Uitvoer: `docs/video/<apparaat>/<n>-<naam>.webm` + `.mp4` (ffmpeg). Afspelen gebeurt alleen in de simulatie
in de browser; aan het eind wordt teruggezet wat RopeLight speelde. Video 2 en 3 bewaren hun demo op het
actieve ontwerp; video 4 werkt alleen in het ontwerp "Raster 25x25" (wordt geïmporteerd uit `examples/` als het ontbreekt).

| Apparaat | Viewport (opname) | Uitvoer (mp4) |
|---|---|---|
| Desktop | 1440×810, schaal 1,33 | 1920×1080 (16:9) |
| Tablet | 768×1024, schaal 2 | 1536×2048 (3:4) |
| Mobiel | 390×693, schaal 3 | 1080×1920 (9:16, Shorts/Reels) |

## Video 1 — Promo (~1 min)

Titelkaarten, daarna een rondje animaties op de kerstman (Sneeuw, Vuurwerkshow, Plasma, Boven→onder),
Maken (groepen, scènes, demo's), hetzelfde op "Raster 25x25" (Plasma, Caleidoscoop) en een afsluiter.
In de montage vooraan: echte kerstman in het donker die aangaat (3 s).

## Video 2 — Mijn eerste demo (~1,5 min)

Maken → Demo's → nieuwe demo: herhaal 3 keer { Sneeuw 6 s, muts rood, wacht 1 s, Regenboog 5 s },
opslaan, afspelen in de simulatie.

## Video 3 — Oud en nieuw (~3 min, alleen effecten, geen tekst op de kerstman)

herhaal altijd { overgang mengen 1 s · Sterrenhemel 8 s · Aftellen 25 s · tegelijk { Vuurwerkpijl, muts goud }
· herhaal 4 keer { muts goud / wit knipperen } · eigen kleur terug · kies willekeurig { Vuurwerkshow,
Confetti-kanon, Glitterbal } · als kans 30% { Bliksem } }, opslaan, tekstweergave, afspelen in de simulatie.

## Video 4 — Raster 25×25: tekst + scène + demo (~2,5 min, stap voor stap)

1. Maken → **Werken in: Raster 25x25** (RopeLight speelt gewoon door).
2. Demo's → Tekst → Tekstscroller: tekst "Gelukkig nieuwjaar! %ster%".
3. Scène "Nieuwjaar" (sjabloon Leeg): laag 1 Plasma 35% · laag 2 Tekstscroller (optellen) · laag 3 Twinkelen (optellen).
4. Demo "Nieuwjaarsshow": herhaal altijd { overgang mengen · scène Nieuwjaar 15 s · Aftellen 25 s · Vuurwerkshow 10 s }.
5. Afspelen in de simulatie.

## Nog te doen (montage)

1. Echte beelden: kerstman in het donker filmen met handmatige belichting (auto-exposure verpest de kleuren).
2. Intro/outro, rechtenvrije muziek; eventueel EN-ondertitels.
3. Opnemen tegen het echte apparaat, zodat het Live-beeld links ook echt is (de devserver toont daar een nepbeeld).
