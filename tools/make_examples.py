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


def write(name, fname, points, groups, scenes=()):
    pts = fit(points)
    lines = ["# KerstmanLeds profiel v1", f"name={name}", f"leds={len(pts)}", "pin=5", "sim=1",
             "map=" + "".join(f"{x:02x}{y:02x}" for x, y in pts)]
    for gname, roles, color, idx in groups:
        lines.append(f"group={gname}|{roles}|{color or '-'}|{ranges(idx)}")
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


# ---------------------------------------------------------------- rasters
for w, h, rows in ((10, 10, True), (25, 25, False), (100, 10, True)):
    p = grid(w, h)
    write(f"Raster {w}x{h}", f"raster-{w}x{h}.txt", p, grid_groups(w, h, p, rows))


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
# Scène: letters om de beurt (één stap per letter) en daarna alles samen
step = []
for k, letter in enumerate("ERIC"):
    step.append(f"0,1,{k},0,255,1,{k * 8},8,2,0,0,255,120,80,0,1,0,0,0,0,0,0")
step.append("0,8,255,0,255,0,32,24,4,0,0,255,90,80,0,2,0,0,0,0,0,0")
scenes = ["scene=Letters om de beurt|56|0|" + ";".join(step)]
write("Tekst Eric", "tekst-eric.txt", path, groups, scenes)
