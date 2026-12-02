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


def lay(*v):
    return ",".join(str(x) for x in v + (0,) * (22 - len(v)))


rl_scenes = [
    # Neon: buitenkant rood die rustig ademt tussen zacht (vaste laag ~43 %) en fel (pulserende laag erbij);
    # binnenkant plasma
    "scene=Neon adem|0|0|" + ";".join([
        lay(0, 0, G_OUT, 0, 110, 0, 0, 0, 0, 0, 0, 255),                # vaste kleur rood, zacht
        lay(0, 1, G_OUT, 1, 145, 0, 0, 0, 0, 0, 0, 255, 25),            # pulseren rood, optellen, langzaam
        lay(1, 41, G_IN, 0, 255),                                       # plasma (standaardopties)
    ]),
    # Eerst ROPE, dan LIGHT in de eigen letterkleuren; een wit looplicht over de buitenkant
    "scene=Rope en Light|80|0|" + ";".join([
        lay(0, 0, G_ROPE, 0, 255, 0, 0, 40, 5, 0, 0, 0, 0, 0, 0, 1),
        lay(0, 0, G_LIGHT, 0, 255, 0, 40, 40, 5, 0, 0, 0, 0, 0, 0, 1),
        lay(0, 2, G_OUT, 1, 255, 0, 0, 0, 0, 0, 0, 0, 120, 60, 0, 0),
    ]),
]
write("RopeLight", "ropelight.txt", rl_path, rl_groups, rl_scenes)
