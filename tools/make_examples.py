"""Voorbeeldontwerpen maken om mee te simuleren (zonder echte ledstrip).

    python tools/make_examples.py        -> examples/*.txt

Elk bestand is een profiel dat je in de webpagina importeert (Maken > Ontwerp > Importeren).
Ze staan op `sim=1`: de ESP rekent alles door en je ziet het in het voorbeeld, maar er gaat niets
naar de leds. Rasters zijn slangsgewijs bedraad (zoals de meeste ledmatrixen): rij 1 van links naar
rechts, rij 2 terug, enz.
"""
import math
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "examples")


def fit(points, margin=6):
    """Punten (x, y) passend in 0..255 met behoud van verhouding, gecentreerd."""
    xs, ys = [p[0] for p in points], [p[1] for p in points]
    x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
    span = max(x1 - x0, y1 - y0, 1e-9)
    s = (255 - 2 * margin) / span
    ox = (255 - (x1 - x0) * s) / 2
    oy = (255 - (y1 - y0) * s) / 2
    return [(round(ox + (x - x0) * s), round(oy + (y - y0) * s)) for x, y in points]


def ranges(idx):
    idx = sorted(set(idx))
    out, k = [], 0
    while k < len(idx):
        j = k
        while j + 1 < len(idx) and idx[j + 1] == idx[j] + 1:
            j += 1
        out.append(f"{idx[k]}-{idx[j]}" if j > k else f"{idx[k]}")
        k = j + 1
    return ",".join(out)


# ---------------------------------------------------------------- scènes, shows en demo's als tekst
# Laag: kind,src,group,blend,bright,stretch,start,len,fade,mask,v0..v11 (zie ONTWERP.md, "Laag als tekst").
# Tijden in tienden van seconden. Tint 0..255: 0 rood, 25 amber, 32 goud, 42 geel, 85 groen, 128 cyaan,
# 165 blauw, 190 paars, 213 magenta, 230 roze.
ALL = 255


def fx(no, g, hue=0, sat=255, speed=128, size=128, dir=0, src=0, pal=0, hue2=0, sat2=255,
       blend=0, bright=255, stretch=0, start=0, ln=0, fade=0):
    """Effectlaag (effect 0..15)."""
    v = [hue, sat, speed, size, dir, src, pal, hue2, sat2, 0, 0, 0]
    return ",".join(str(x) for x in [0, no, g, blend, bright, stretch, start, ln, fade, 0] + v)


def anim(m, g=ALL, opts=None, blend=0, bright=255, stretch=0, start=0, ln=0, fade=0):
    """Animatielaag: opts = {vakje: waarde}; alleen die vakjes tellen als aangepast (masker)."""
    v, mask = [0] * 12, 0
    for k, x in (opts or {}).items():
        v[k] = x
        mask |= 1 << k
    return ",".join(str(x) for x in [1, m, g, blend, bright, stretch, start, ln, fade, mask] + v)


def scene(name, cycle, *layers):
    assert len(name) <= 16 and 1 <= len(layers) <= 6, name
    return f"scene={name}|{cycle}|0|" + ";".join(layers)


def show(name, secs, rand, trans, fade, items):
    """items: [(sleutel, sec)], sleutel 0..109 animatie, 140+i scène, 160+i demo; sec 0 = standaard/eigen tijd."""
    assert len(name) <= 16 and len(items) <= 64, name
    return f"show={name}|{secs}|{rand}|{trans}|{fade}|" + ",".join(f"{k}:{s}" for k, s in items)


def prog(name, code):
    """Demo: regels (of ; binnen een regel) worden ; in het bestand; # is commentaar tot het eind van de regel."""
    assert len(name) <= 16, name
    st = []
    for line in code.splitlines():
        line = line.split("#", 1)[0]
        st += [s.strip() for s in line.split(";") if s.strip()]
    text = ";".join(st)
    assert len(text) <= 2000, (name, len(text))
    return f"prog={name}|{text}"


def write(name, fname, points, groups, scenes=()):
    pts = fit(points)
    lines = ["# KerstmanLeds profiel v1", f"name={name}", f"leds={len(pts)}", "pin=5", "sim=1",
             "map=" + "".join(f"{x:02x}{y:02x}" for x, y in pts)]
    for gname, roles, color, idx, *parent in groups:      # optioneel 5e veld: nummer van de hoofdgroep
        lines.append(f"group={gname}|{roles}|{color or '-'}|{ranges(idx)}" + (f"|{parent[0]}" if parent else ""))
    for sc in scenes:
        lines.append(sc)
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, fname), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print(f"{fname}: {len(pts)} leds, {len(groups)} groepen")


def grid(w, h):
    pts = []
    for r in range(h):
        cols = range(w) if r % 2 == 0 else range(w - 1, -1, -1)   # slangsgewijs
        pts += [(c, r) for c in cols]
    return pts


def grid_groups(w, h, pts, row_groups):
    idx_of = {p: i for i, p in enumerate(pts)}
    g = []
    if row_groups:
        g += [(f"Rij {r + 1}", "", None, [idx_of[(c, r)] for c in range(w)]) for r in range(h)]
    else:
        half = h // 2
        g.append(("Bovenste helft", "", None, [i for (c, r), i in idx_of.items() if r < half]))
        g.append(("Onderste helft", "", None, [i for (c, r), i in idx_of.items() if r >= half]))
    g.append(("Rand", "", None, [i for (c, r), i in idx_of.items() if c in (0, w - 1) or r in (0, h - 1)]))
    cw, ch = max(1, w // 5), max(1, h // 5)
    g.append(("Midden", "midden", None, [i for (c, r), i in idx_of.items()
                                         if abs(c - (w - 1) / 2) <= cw and abs(r - (h - 1) / 2) <= ch]))
    g.append(("Bovenrand", "top", None, [idx_of[(c, 0)] for c in range(w)]))
    return g


# ---------------------------------------------------------------- rasters: scènes, shows en demo's
RAINBOW10 = ["ff0000", "ff6000", "ffc000", "a0ff00", "00ff40", "00ffc0", "00a0ff", "2040ff", "8020ff", "ff00c0"]


def bar_code(up_down=True, colors=RAINBOW10, dt=0.12):
    """Een balk van twee rijen die van onder naar boven (en terug) loopt; rijgroepen 0..9 = Rij 1..10 (boven = 0)."""
    out, seq = [], list(range(9, -1, -1))
    if up_down:
        seq += list(range(1, 10))
    prev = []
    for r in seq:
        out.append(f"color {r} {colors[r]}")
        prev.append(r)
        if len(prev) > 2:
            out.append(f"uncolor {prev.pop(0)}")
        out.append(f"wait {dt}")
    out += [f"uncolor {r}" for r in prev]
    return "\n".join(out)


def raster10_content():
    RAND, MID, TOP = 10, 11, 12
    return [
        # 0: plasma met een gouden rand die rustig naar wit ademt
        scene("Plasma kader", 0,
              anim(41),
              fx(15, RAND, hue=32, speed=60, size=0, hue2=0, sat2=0)),
        # 1: een cadeautje: rood vlak, gouden lint over rij 5 en 6, een fonkelende strik in het midden
        scene("Cadeautje", 0,
              fx(0, ALL, hue=0, bright=200),
              fx(0, 4, hue=32, sat=230),
              fx(0, 5, hue=32, sat=230),
              fx(0, MID, hue=36, sat=200),
              fx(4, MID, hue=0, sat=0, speed=150, size=160, blend=1),
              fx(1, RAND, hue=0, speed=60)),
        # 2: Game of Life, met een kader dat langzaam tussen blauw en cyaan ademt
        scene("Levend kader", 0,
              anim(102),
              fx(15, RAND, hue=165, speed=50, size=60, hue2=128)),
        # 3: matrixregen; de bovenrij flakkert groen als bron van de druppels
        scene("Matrixregen", 0,
              anim(50, opts={0: 230, 1: 190}),
              fx(5, TOP, hue=90, speed=160, blend=1, bright=180)),
        # 4: Schotse ruit met fonkels in het midden
        scene("Schotse ruit", 0,
              anim(107),
              fx(4, MID, hue=0, sat=0, speed=140, size=200, blend=1)),
        show("Raster avond", 20, 0, 2, 15,
             [(140, 0), (160, 0), (142, 0), (104, 20), (143, 0), (161, 0), (141, 0), (105, 20), (144, 0)]),
        show("Raster spel", 15, 1, 1, 5,
             [(102, 20), (47, 25), (46, 20), (28, 20), (143, 0), (160, 0), (48, 15), (142, 0)]),
        # demo 0: een gekleurde balk loopt rij voor rij op en neer over zwart, daarna 2D-animaties
        prog("Rijen lift", "trans 2 1\nrepeat 3 {\nplay 105 0\noff\nwait 0.5\n" + bar_code() + "\n"
             + bar_code(colors=["ffffff"] * 10, dt=0.08) + "\nclear\nwait 5\nplay 104 8\n}"),
        # demo 1: willekeurige 2D-animaties, met halverwege iets op de rand of in het midden
        prog("Raster mix", """
trans 2 2
repeat 4 {
together {
random { play 41 12; play 104 12; play 102 12; play 107 12; play 60 12; play 50 12 }
do {
wait 4
random { fx 14 10 ffffff 30 30 0 0; fx 15 10 ff0000 50 50 0 1; fx 4 11 ffd040 70 70 0 0; fx 1 11 ffffff 60 50 0 2; fx 2 255 ffffff 60 40 0 0 }
wait 4
clear
}
}
if chance 40 { repeat 3 { off; wait 0.15; clear; wait 0.15 } }
}"""),
    ]


def raster25_content():
    UP, DOWN, RAND, MID, TOP = 0, 1, 2, 3, 4
    return [
        # 0: sterren boven, golven onder: de zee bij nacht
        scene("Zee bij nacht", 0,
              anim(38, UP, stretch=1),
              anim(53, DOWN, opts={2: 2, 1: 255}, stretch=1)),
        # 1: Julia-fractal in een gouden lijst die naar rood ademt
        scene("Julia in lijst", 0,
              anim(104),
              fx(15, RAND, hue=32, speed=70, size=40, hue2=0)),
        # 2: Lissajous-figuur over een zachte plasma
        scene("Lissajous gloed", 0,
              anim(41, bright=70),
              anim(105, blend=2)),
        # 3: Game of Life met een regenboogrand die naar buiten golft
        scene("Levend kader", 0,
              anim(102),
              fx(3, RAND, speed=120, size=90, dir=4, src=2, stretch=1)),
        # 4: tekst 1 (bv. "Gelukkig nieuwjaar!") in goud met glinsters over een sterrenhemel
        scene("Sterrentekst", 0,
              anim(38, bright=150),
              anim(89, opts={4: 0, 7: 1}, blend=2)),
        show("Groot raster", 20, 0, 2, 15,
             [(140, 0), (160, 0), (141, 0), (57, 15), (142, 0), (161, 0), (143, 0), (104, 20), (144, 25)]),
        show("Raster nacht", 20, 1, 1, 8,
             [(140, 30), (38, 20), (26, 20), (144, 30), (98, 20), (99, 20), (160, 0), (142, 0)]),
        # demo 0: boven en onder krijgen elk iets anders over het noorderlicht
        prog("Boven en onder", """
trans 2 1
repeat 2 {
play 26 0
fx 3 1 0040ff 40 60 1 0
wait 6
fx 12 0 ffffff 50 60 0 0
wait 6
uncolor 1
fx 9 1 ff4000 50 50 1 2
wait 5
clear
trans 2 2
play 104 0
together {
do { repeat 6 { color 2 ffd040; wait 0.3; color 2 ff0000; wait 0.3 }; uncolor 2 }
do { wait 1; fx 1 3 ffffff 80 50 0 0; wait 4; uncolor 3 }
}
play 102 10
}"""),
        # demo 1: kader en kern: een willekeurige basis, fonkelende rand, pulserend midden, soms tekst
        prog("Kader en kern", """
trans 2 2
repeat 3 {
random { play 41 0; play 60 0; play 107 0; play 108 0 }
fx 4 2 ffffff 60 70 0 0
wait 4
fx 1 3 ff0000 70 50 0 2
wait 4
if chance 50 { repeat 4 { off; wait 0.15; uncolor 255; wait 0.15 } }
clear
play 89 12 o=000000000100000100000000 m=90
}"""),
    ]


def raster100_content():
    RAND, MID, TOP, BOTTOM = 10, 11, 12, 9
    rows = "\n".join(f"color {r} {c}" for r, c in enumerate(RAINBOW10))
    return [
        # 0: lichtkrant: tekst 1 met een kleur per letter, boven en onder een lopende regenboog
        scene("Lichtkrant", 0,
              anim(89, opts={4: 2}),
              fx(8, 0, speed=120, size=60, blend=1),
              fx(8, BOTTOM, speed=120, size=60, dir=1, blend=1)),
        # 1: plasma over de hele band, boven en onder een looplicht als lampjes van een theater
        scene("Plasmaband", 0,
              anim(41),
              fx(2, 0, hue=32, sat=160, speed=150, size=50, blend=2),
              fx(2, BOTTOM, hue=32, sat=160, speed=150, size=50, blend=2)),
        # 2: matrixregen met een flakkerende groene bovenrand
        scene("Matrixregen", 0,
              anim(50, opts={0: 230, 1: 190}),
              fx(5, TOP, hue=90, speed=160, blend=1, bright=180)),
        # 3: Schotse ruit in een gouden lijst
        scene("Schotse ruit", 0,
              anim(107),
              fx(15, RAND, hue=32, speed=70, size=30, hue2=0, sat2=0, bright=200)),
        # 4: kerstslinger met fonkels in het midden
        scene("Kerstslinger", 0,
              anim(90),
              fx(4, MID, hue=0, sat=0, speed=150, size=120, blend=1)),
        show("Lichtkrant", 20, 0, 2, 12,
             [(140, 30), (160, 0), (141, 0), (89, 25), (142, 0), (161, 0), (143, 0), (144, 0)]),
        show("Breedbeeld", 20, 1, 1, 6,
             [(64, 15), (29, 20), (57, 15), (75, 15), (106, 20), (141, 0), (143, 0), (161, 0), (102, 20)]),
        # demo 0: tekst 1 in drie stijlen, met een balk die over de rijen veegt
        prog("Lichtkrant mix", "trans 2 1\nrepeat 2 {\nplay 89 12 o=000000000200000000000000 m=10\nplay 105 0\noff\n"
             + bar_code(up_down=False, dt=0.1) + "\nclear\n"
             + "play 89 0 o=000000000100000100000000 m=90\nfx 2 0 ffd040 80 60 0 0\nfx 2 9 ffd040 80 60 1 0\nwait 12\nclear\n"
             + "play 89 12 o=000000010300000000000000 m=18\n}"),
        # demo 1: rijen in willekeurige kleuren; er blijven er hooguit 8 staan, de oudste valt weg
        prog("Rijen schudden", "trans 2 1\nrepeat 2 {\nplay 105 0\nrepeat 50 {\nrandom {\n" + rows + "\n}\nwait 0.2\n}\n"
             + "clear\nwait 2\nplay 64 0\nfx 14 10 ffffff 20 20 0 0\nwait 4\nclear\nplay 57 8\n}"),
    ]


# ---------------------------------------------------------------- rasters
GRID_CONTENT = {(10, 10): raster10_content, (25, 25): raster25_content, (100, 10): raster100_content}
for w, h, rows in ((10, 10, True), (25, 25, False), (100, 10, True)):
    p = grid(w, h)
    write(f"Raster {w}x{h}", f"raster-{w}x{h}.txt", p, grid_groups(w, h, p, rows), GRID_CONTENT[(w, h)]())


# ---------------------------------------------------------------- de tekst ERIC als één streng
# Letters als lijnen; tussen de letters (en de losse streep van de E) loopt de streng verder
# "onzichtbaar": die leds zitten in de groep Verbinding met rol "uit" en blijven altijd donker.
STEP = 4.0   # afstand tussen leds (eenheden; letterhoogte 60)


def line(a, b):
    n = max(1, round(math.dist(a, b) / STEP))
    return [(a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n) for k in range(1, n + 1)]


def arc(cx, cy, r, a0, a1):
    n = max(1, round(abs(a1 - a0) * r / STEP))
    return [(cx + r * math.cos(a0 + (a1 - a0) * k / n), cy + r * math.sin(a0 + (a1 - a0) * k / n)) for k in range(1, n + 1)]


path, owner = [], []          # owner: E, R, I, C of Verbinding


def add(pts, who):
    path.extend(pts); owner.extend([who] * len(pts))


x = 0.0
start = (x + 36, 60)                                                  # E: onder rechts beginnen
add([start], "E")
add(line(start, (x, 60)), "E"); add(line((x, 60), (x, 0)), "E"); add(line((x, 0), (x + 36, 0)), "E")
add(line((x + 36, 0), (x, 30)), "Verbinding")                          # naar de middenstreep
add(line((x, 30), (x + 28, 30)), "E")
x = 50.0                                                               # R
add(line((x - 22, 30), (x, 60)), "Verbinding")
add(line((x, 60), (x, 0)), "R"); add(line((x, 0), (x + 20, 0)), "R")
add(arc(x + 20, 15, 15, -math.pi / 2, math.pi / 2), "R")
add(line((x + 20, 30), (x, 30)), "R"); add(line((x, 30), (x + 34, 60)), "R")
x = 100.0                                                              # I
add(line((x - 16, 60), (x, 0)), "Verbinding")
add(line((x, 0), (x, 60)), "I")
x = 114.0                                                              # C (boog van rechtsboven via links naar rechtsonder)
cx, cy, r = x + 30, 30, 30
a0, a1 = -math.pi / 3, -math.pi * 5 / 3
cs = (cx + r * math.cos(a0), cy + r * math.sin(a0))
add(line((100, 60), cs), "Verbinding")
add(arc(cx, cy, r, a0, a1), "C")

colors = {"E": "ff2020", "R": "20e040", "I": "ffffff", "C": "ffb020"}
groups = [(f"Letter {k}", "focus" if k == "E" else ("midden" if k == "I" else ""), colors[k],
           [i for i, o in enumerate(owner) if o == k]) for k in "ERIC"]
groups.append(("Verbinding", "uit", None, [i for i, o in enumerate(owner) if o == "Verbinding"]))
# Scènes, shows en demo's. Groepen: 0 E, 1 R, 2 I, 3 C, 4 Verbinding (altijd uit, nooit gebruikt).
LETTER_HEX = ["ff2020", "20e040", "ffffff", "ffb020"]


def eric_content():
    typing = "\n".join(f"color {k} ffff80\nwait 0.12\ncolor {k} {c}\nwait 0.7" for k, c in enumerate(LETTER_HEX))
    return [
        # 0: de letters gaan een voor een aan en blijven aan, daarna vonken over alles, dan even donker
        scene("Letter na letter", 60,
              fx(0, 0, src=1, start=0, ln=50, fade=3),
              fx(0, 1, src=1, start=8, ln=42, fade=3),
              fx(0, 2, src=1, start=16, ln=34, fade=3),
              fx(0, 3, src=1, start=24, ln=26, fade=3),
              fx(11, ALL, hue=36, sat=120, speed=150, size=140, blend=1, start=32, ln=18, fade=3)),
        # 1: handschrift: de streng vult zich (de letters worden "geschreven"), blijft staan en fonkelt
        scene("Handschrift", 90,
              fx(9, ALL, src=1, speed=30, start=0, ln=50),
              fx(0, ALL, src=1, start=50, ln=40, fade=4),
              fx(4, ALL, hue=0, sat=0, speed=160, size=110, blend=1, start=50, ln=40, fade=4)),
        # 2: elke letter ademt tussen twee eigen kleuren, met witte twinkels erover
        scene("Letters in kleur", 0,
              fx(15, 0, hue=0, speed=70, size=100, hue2=213),
              fx(15, 1, hue=85, speed=55, size=100, hue2=42),
              fx(15, 2, hue=0, sat=0, speed=90, size=100, hue2=150, sat2=140),
              fx(15, 3, hue=25, speed=60, size=100, hue2=42),
              fx(4, ALL, hue=0, sat=0, speed=140, size=60, blend=1, bright=200)),
        # 3: looplichten over de hele streng (over de verbindingen springen ze naar de volgende letter)
        scene("Looplicht ERIC", 0,
              fx(0, ALL, src=1, bright=140),
              fx(2, ALL, hue=0, sat=0, speed=140, size=160, blend=1),
              fx(2, ALL, hue=36, speed=90, size=120, dir=1, blend=1)),
        # 4: een regenboogverloop dat van links naar rechts door de letters schuift
        scene("Regenboogschrift", 0,
              fx(10, ALL, speed=90, size=70, dir=0, src=3, pal=5, stretch=1),
              fx(4, ALL, hue=0, sat=0, speed=150, size=70, blend=1)),
        show("Eric avond", 20, 0, 2, 15,
             [(140, 12), (160, 0), (142, 0), (27, 20), (143, 0), (141, 18), (161, 0), (144, 0), (95, 20)]),
        show("Eric feest", 15, 1, 1, 6,
             [(144, 0), (142, 0), (161, 0), (68, 20), (84, 15), (13, 20), (140, 12), (160, 0), (96, 15), (143, 0)]),
        # demo 0: typemachine: alles uit, letter voor letter een tik (licht geel) en dan de eigen kleur,
        # daarna knipperen en een looplicht
        prog("Typemachine", "trans 2 1\nrepeat 2 {\nplay 6 0\noff\nwait 1\n" + typing +
             "\nwait 1.5\nrepeat 3 { off; wait 0.25; uncolor 255; wait 0.25 }\nclear\n"
             "fx 2 255 ffffff 70 60 0 0\nwait 5\nclear\nplay 2 6\n}"),
        # demo 1: letterdans: per letter een looplicht dat telkens iets later start, dan iets willekeurigs
        prog("Letterdans", """
trans 2 1
repeat 3 {
play 6 0
together {
do { fx 2 0 ffffff 80 50 0 0; wait 3; uncolor 0 }
do { wait 0.7; fx 2 1 ffffff 80 50 1 0; wait 2.3; uncolor 1 }
do { wait 1.4; fx 6 2 ffd040 80 50 0 0; wait 1.6; uncolor 2 }
do { wait 2.1; fx 2 3 ffffff 80 50 0 0; wait 0.9; uncolor 3 }
}
random { play 68 10; play 84 8; scene 2 8; play 27 8; play 90 8 }
if chance 50 { fx 11 255 ffd040 60 60 0 0; wait 3; clear }
}"""),
    ]


write("Tekst Eric", "tekst-eric.txt", path, groups, eric_content())


# ---------------------------------------------------------------- ROPELIGHT als lichtreclame (neon-letters)
# Twee regels: ROPE boven, LIGHT eronder. Elke letter is een vlak (buitenrand + gaten) en krijgt twee
# contouren: de BUITENKANT (de rand zelf) en de BINNENKANT (dezelfde rand een vaste afstand naar het
# midden van de letterstreep geschoven). De streng loopt letter voor letter: eerst de buitencontour(en),
# dan de binnencontour(en); van letter naar letter (en tussen de lussen) loopt gewoon draad, geen leds.
RL_T = 18.0          # streepdikte (letterhoogte 100)
RL_IN = 5.5          # binnencontour: zoveel naar binnen (~30 % van de streepdikte)
RL_STEP = 7.4        # afstand tussen leds
RL_GAP, RL_ROWGAP = 16.0, 30.0


def rl_arc(cx, cy, rx, ry, a0, a1, n=None):
    """Punten op een (ellips)boog, graden, y omlaag; inclusief begin en eind."""
    n = n or max(2, round(abs(a1 - a0) / 5))
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * k / n)),
             cy + ry * math.sin(math.radians(a0 + (a1 - a0) * k / n))) for k in range(n + 1)]


def rl_letters():
    """Per letter: (breedte, [ring, ...]); de eerste ring is de buitenrand, de rest zijn gaten."""
    T = RL_T
    bowl = 30.0                                                    # straal van de boog van P en R

    def pr_hole():
        return ([(T, T), (32, T)] + rl_arc(32, bowl, bowl - T, bowl - T, -90, 90)[1:-1] +
                [(32, 2 * bowl - T), (T, 2 * bowl - T)])
    # R: poot evenwijdig aan (32,60)->(64,100), onderkant 24 breed
    lx = 64 - 24
    ly = 100 - (lx - T) * 40 / 32
    R = [(0, 100), (0, 0), (32, 0)] + rl_arc(32, bowl, bowl, bowl, -90, 90)[1:] + [(64, 100), (lx, 100), (T, ly), (T, 100)]
    P = [(0, 100), (0, 0), (32, 0)] + rl_arc(32, bowl, bowl, bowl, -90, 90)[1:] + [(T, 2 * bowl), (T, 100)]
    O = rl_arc(34, 50, 34, 50, 90, 450, 96)[:-1]
    Oh = rl_arc(34, 50, 34 - T, 50 - T, 90, 450, 72)[:-1]
    E = [(0, 0), (52, 0), (52, T), (T, T), (T, 50 - T / 2), (44, 50 - T / 2), (44, 50 + T / 2), (T, 50 + T / 2),
         (T, 100 - T), (52, 100 - T), (52, 100), (0, 100)]
    L = [(0, 0), (T, 0), (T, 100 - T), (48, 100 - T), (48, 100), (0, 100)]
    I = [(0, 0), (T, 0), (T, 100), (0, 100)]
    # G: boog van rechtsboven (-40 gr) linksom naar rechtsmidden, dan het dwarsstuk naar binnen
    irx, iry = 34 - T, 50 - T
    yb = 50 + T                                                    # onderkant dwarsstuk
    ab = math.degrees(math.asin((yb - 50) / iry))                  # hoek op de binnenboog bij yb
    G = (rl_arc(34, 50, 34, 50, -40, -360, 64) + [(36, 50), (36, yb)] +
         rl_arc(34, 50, irx, iry, ab - 360, -40, 48))
    H = [(0, 0), (T, 0), (T, 50 - T / 2), (64 - T, 50 - T / 2), (64 - T, 0), (64, 0), (64, 100), (64 - T, 100),
         (64 - T, 50 + T / 2), (T, 50 + T / 2), (T, 100), (0, 100)]
    Tt = [(0, 0), (60, 0), (60, T), (30 + T / 2, T), (30 + T / 2, 100), (30 - T / 2, 100), (30 - T / 2, T), (0, T)]
    return {"R": (64, [R, pr_hole()]), "O": (68, [O, Oh]), "P": (62, [P, pr_hole()]), "E": (52, [E]),
            "L": (48, [L]), "I": (T, [I]), "G": (68, [G]), "H": (64, [H]), "T": (60, [Tt])}


def rl_area(ring):
    return sum(ring[i][0] * ring[i - 1][1] - ring[i - 1][0] * ring[i][1] for i in range(len(ring))) / 2


def rl_clean(ring):
    out = []
    for p in ring:
        if not out or math.dist(p, out[-1]) > 1e-6:
            out.append(p)
    while len(out) > 1 and math.dist(out[0], out[-1]) < 1e-6:
        out.pop()
    return out


def rl_offset(ring, d):
    """Verschuiving (met verstek) van een gesloten ring: d > 0 = naar het binnenste van de ring."""
    s = -1 if rl_area(ring) > 0 else 1
    n, out = len(ring), []

    def nrm(a, b):                            # normaal van a->b naar het binnenste
        dx, dy = b[0] - a[0], b[1] - a[1]
        ln = math.hypot(dx, dy)
        return (-dy / ln * s, dx / ln * s)
    for i in range(n):
        a, b, c = ring[i - 1], ring[i], ring[(i + 1) % n]
        n1, n2 = nrm(a, b), nrm(b, c)
        bx, by = n1[0] + n2[0], n1[1] + n2[1]
        bl = math.hypot(bx, by)
        bx, by = bx / bl, by / bl
        k = d / max(0.3, bx * n1[0] + by * n1[1])
        out.append((b[0] + bx * k, b[1] + by * k))
    return out


def rl_sample(ring, step):
    """Gelijkmatig leds langs een gesloten ring; hoeken (bocht > 25 gr) krijgen altijd een led."""
    n = len(ring)

    def turn(i):
        a, b, c = ring[i - 1], ring[i], ring[(i + 1) % n]
        a1 = math.atan2(b[1] - a[1], b[0] - a[0])
        a2 = math.atan2(c[1] - b[1], c[0] - b[0])
        return abs((a2 - a1 + math.pi) % (2 * math.pi) - math.pi)
    corners = [i for i in range(n) if turn(i) > math.radians(25)] or [0]
    pts = []
    for ci, c0 in enumerate(corners):
        c1 = corners[(ci + 1) % len(corners)]
        run, j = [ring[c0]], c0
        while True:
            j = (j + 1) % n
            run.append(ring[j])
            if j == c1:
                break
        seg = [math.dist(run[k], run[k + 1]) for k in range(len(run) - 1)]
        total = sum(seg)
        m = max(1, round(total / step))
        for q in range(m):                     # begin van de run t/m net voor het volgende hoekpunt
            t, k = total * q / m, 0
            while k < len(seg) - 1 and t > seg[k]:
                t -= seg[k]
                k += 1
            f = t / seg[k] if seg[k] else 0
            pts.append((run[k][0] + (run[k + 1][0] - run[k][0]) * f, run[k][1] + (run[k + 1][1] - run[k][1]) * f))
    out = []                                   # leds die te dicht op elkaar komen (korte stukjes) samenvoegen
    for p in pts:
        if not out or math.dist(p, out[-1]) >= step * 0.6:
            out.append(p)
    if len(out) > 2 and math.dist(out[0], out[-1]) < step * 0.6:
        out.pop()
    return out


def rl_start(ring):
    """Ring steeds dezelfde kant op laten lopen en laten beginnen linksonder."""
    ring = rl_clean(ring)
    if rl_area(ring) < 0:
        ring = ring[::-1]
    k = max(range(len(ring)), key=lambda i: ring[i][1] - ring[i][0] * 0.5)
    return ring[k:] + ring[:k]


rl_rows = ["ROPE", "LIGHT"]
rl_font = rl_letters()
rl_full = max(sum(rl_font[ch][0] for ch in w) + RL_GAP * (len(w) - 1) for w in rl_rows)
rl_path, rl_letter, rl_side = [], [], []        # per led: letternummer en "out"/"in"
li = 0
for r, word in enumerate(rl_rows):
    width = sum(rl_font[ch][0] for ch in word) + RL_GAP * (len(word) - 1)
    x0, y0 = (rl_full - width) / 2, r * (100 + RL_ROWGAP)
    for ch in word:
        w, rings = rl_font[ch]
        rings = [rl_clean([(x0 + x, y0 + y) for x, y in rg]) for rg in rings]
        outer = [rl_start(rg) for rg in rings]
        # binnenkant: buitenrand naar binnen, gaten naar buiten (steeds de letterstreep in)
        inner = [rl_start(rl_offset(rg, RL_IN if k == 0 else -RL_IN)) for k, rg in enumerate(rings)]
        for side, rl in (("out", outer), ("in", inner)):
            for rg in rl:
                pts = rl_sample(rg, RL_STEP)
                rl_path.extend(pts)
                rl_letter.extend([li] * len(pts))
                rl_side.extend([side] * len(pts))
        x0 += w + RL_GAP
        li += 1


def rl_idx(cond):
    return [i for i in range(len(rl_path)) if cond(i)]


rl_word = "".join(rl_rows)
rl_colors = ["ff3020", "ff8a10", "ffd000", "60e020", "10d0a0", "10b0ff", "4060ff", "a040ff", "ff40c0"]
rl_groups = [("Rope", "", None, rl_idx(lambda i: rl_letter[i] < 4)),          # hoofdgroepen: leds = hun letters
             ("Light", "", None, rl_idx(lambda i: rl_letter[i] >= 4))]
for k, ch in enumerate(rl_word):
    rl_groups.append((f"Letter {ch}", "", rl_colors[k], rl_idx(lambda i, k=k: rl_letter[i] == k), 0 if k < 4 else 1))
rl_groups.append(("Buitenkant", "", None, rl_idx(lambda i: rl_side[i] == "out")))
rl_groups.append(("Binnenkant", "", None, rl_idx(lambda i: rl_side[i] == "in")))
G_ROPE, G_LIGHT, G_OUT, G_IN = 0, 1, 11, 12


LETTERS_RL = list(range(2, 11))                     # groepen Letter R .. Letter T


def ropelight_content():
    # typen: letter voor letter een witte tik en dan de eigen kleur (fx 0 met kleurbron 1 = kleur van de groep);
    # na ROPE wordt het hele woord een bovenlaag (Rope), zodat er nooit meer dan 8 bovenlagen nodig zijn
    def typ(gs):
        return "\n".join(f"color {g} ffffff\nwait 0.1\nfx 0 {g} ffffff 50 50 0 1\nwait 0.45" for g in gs)
    glitch = "\n".join(f"do {{ fx 6 {g} ffffff 90 40 0 1; wait 1.2; uncolor {g} }}" for g in LETTERS_RL)
    return [
        # 0: neon: de buitenkant ademt rood (vaste zachte laag + pulserende laag erbij), binnenin ijsblauwe plasma
        scene("Neon rood", 0,
              fx(0, G_OUT, hue=0, bright=110),
              fx(1, G_OUT, hue=0, speed=25, blend=1, bright=145),
              anim(41, G_IN, opts={1: 2})),
        # 1: R-O-P-E wordt langs de streng "getekend", dan L-I-G-H-T; flits; daarna flakkeren de contouren als neon
        scene("Letter na letter", 140,
              fx(9, G_ROPE, src=1, speed=39, start=0, ln=40),
              fx(0, G_ROPE, src=1, start=40, ln=100, fade=2),
              fx(9, G_LIGHT, src=1, speed=39, start=40, ln=40),
              fx(0, G_LIGHT, src=1, start=80, ln=60, fade=2),
              fx(14, ALL, hue=0, sat=0, speed=60, size=60, blend=1, start=80, ln=12),
              fx(5, G_OUT, src=1, speed=170, blend=1, start=95, ln=45, fade=5)),
        # 2: Rope en Light om en om goud en blauw, met een wit looplicht over de buitenkant
        scene("Om en om", 60,
              fx(0, G_ROPE, hue=32, sat=230, bright=220, start=0, ln=30, fade=5),
              fx(0, G_LIGHT, hue=165, bright=220, start=0, ln=30, fade=5),
              fx(0, G_ROPE, hue=165, bright=220, start=30, ln=30, fade=5),
              fx(0, G_LIGHT, hue=32, sat=230, bright=220, start=30, ln=30, fade=5),
              fx(2, G_OUT, hue=0, sat=0, speed=130, size=120, blend=1)),
        # 3: neonletters: de buitenkant is een neonbord (letters springen flakkerend aan en haperen), de binnenkant gloeit zacht
        scene("Neonletters", 0,
              fx(0, G_IN, src=1, bright=120),
              anim(68, G_OUT)),
        # 4: contourjacht: een wit looplicht rond de buitenkanten, een cyaan andersom over de binnenkanten
        scene("Contourjacht", 0,
              fx(0, ALL, src=1, bright=140),
              fx(2, G_OUT, hue=0, sat=0, speed=170, size=90, blend=1),
              fx(2, G_IN, hue=128, speed=130, size=110, dir=1, blend=1)),
        # 5: vuur en ijs: ROPE brandt, LIGHT bevriest (rijp)
        scene("Vuur en ijs", 0,
              anim(24, G_ROPE, stretch=1),
              anim(37, G_LIGHT, stretch=1)),
        show("Lichtreclame", 20, 0, 2, 15,
             [(140, 20), (160, 0), (141, 0), (143, 20), (68, 20), (144, 20), (161, 0), (142, 0), (145, 20)]),
        show("RopeLight feest", 15, 1, 1, 6,
             [(145, 0), (162, 0), (84, 15), (13, 20), (90, 15), (144, 0), (142, 0), (76, 10), (141, 0), (160, 0)]),
        # demo 0: ROPELIGHT typen, dan knipperen, dan het neonbord (letters als delen) en de neonscène
        prog("ROPELIGHT typen", "trans 2 1\nrepeat 2 {\nplay 6 0\noff\nwait 0.8\n" + typ([2, 3, 4, 5]) +
             "\nfx 0 0 ffffff 50 50 0 1\nuncolor 2\nuncolor 3\nuncolor 4\nuncolor 5\nwait 0.6\n" + typ(range(6, 11)) +
             "\nwait 1.5\nrepeat 3 { off; wait 0.2; uncolor 255; wait 0.2 }\nclear\ntrans 2 2\nplay 68 12\nscene 3 10\n}"),
        # demo 1: neon met storingen: rode neon als basis, steeds een willekeurige letter die hapert,
        # soms valt de stroom even weg
        prog("Neonstoring", "trans 2 1\nrepeat 10 {\nscene 0 1\nrandom {\n" + glitch +
             "\n}\nwait 0.8\nif chance 35 { off; wait 0.1; uncolor 255; wait 0.15; off; wait 0.4; uncolor 255 }\n}"),
        # demo 2: Rope tegen Light: om en om rood en blauw, dan looplichten over beide contouren, dan scènes
        prog("Rope tegen Light", """
trans 2 1
repeat 2 {
play 41 0
repeat 6 { color 0 ff3000; color 1 0040ff; wait 0.6; color 0 0040ff; color 1 ff3000; wait 0.6 }
uncolor 0
uncolor 1
together {
do { fx 2 11 ffffff 80 70 0 0; wait 6 }
do { wait 1; fx 2 12 00ffff 80 70 1 0; wait 5 }
}
clear
trans 2 2
scene 4 12
scene 5 12
}"""),
    ]


write("RopeLight", "ropelight.txt", rl_path, rl_groups, ropelight_content())
