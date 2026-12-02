"""Voorbeeldplaatjes en README-tabel van alle modi.

    node tools/make_mode_previews.js <ontwerp.txt> modes.json     (simuleert elke modus, 3 momenten)
    python tools/make_mode_previews.py modes.json [raster.json]   -> docs/modes/NNN.png (+ docs/modes/raster/NNN.png)
                                                                     en de tabel in README.md
Het eerste bestand is de kerstman, het tweede (optioneel) het raster 25x25 (examples/raster-25x25.txt).

De tabel staat in README.md tussen <!-- modi:begin --> en <!-- modi:end --> en wordt in zijn geheel vervangen.
"""
import json, os, re, sys
from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OUT = os.path.join(ROOT, "docs", "modes")
GIFCFG = json.load(open(os.path.join(ROOT, "tools", "mode_gifs.json"), encoding="utf-8"))
PANEL, GAP, RAD = 150, 6, 2.2

# sleutels zoals in demo-tekst en firmware (MODE_NAMES), uit web/blocks.js
def mode_keys():
    js = open(os.path.join(ROOT, "web", "blocks.js"), encoding="utf-8").read()
    body = re.search(r"const MODE_KEYS = \[(.*?)\];", js, re.S).group(1)
    return re.findall(r'"([^"]+)"', body)


def opt_text(o):
    """Eén optie als tekst, met de standaardwaarde: [naam, soort, standaard, extra] uit web/opts*.js."""
    name, kind, dflt = o[0], o[1], o[2]
    extra = o[3] if len(o) > 3 else None
    name = name.replace("|", "/")
    if kind == "S":
        return f"{name} <sub>({dflt}%)</sub>"
    if kind == "A":
        return f"{name} <sub>({'aan' if dflt else 'uit'})</sub>"
    if kind == "K" and extra:
        return f"{name} <sub>(" + " / ".join(f"**{c}**" if i == dflt else str(c) for i, c in enumerate(extra)) + ")</sub>"
    if kind == "N" and extra:
        return f"{name} <sub>({dflt}, {extra[0]}–{extra[1]})</sub>"
    if kind == "C":
        return f"{name} <sub>(kleur)</sub>"
    return name


def render(mp, frames, path):
    xs = [p[0] for p in mp]; ys = [p[1] for p in mp]
    x0, y0 = min(xs), min(ys)
    span = max(max(xs) - x0, max(ys) - y0, 1)
    sc = (PANEL - 12) / span
    ox = (PANEL - (max(xs) - x0) * sc) / 2
    oy = (PANEL - (max(ys) - y0) * sc) / 2
    img = Image.new("RGB", (3 * PANEL + 2 * GAP, PANEL), (14, 14, 18))
    d = ImageDraw.Draw(img)
    for k, hx in enumerate(frames):
        b = bytes.fromhex(hx)
        px0 = k * (PANEL + GAP)
        d.rectangle([px0, 0, px0 + PANEL - 1, PANEL - 1], fill=(0, 0, 0))
        for i, (x, y) in enumerate(mp):
            c = (b[3 * i], b[3 * i + 1], b[3 * i + 2])
            cx, cy = px0 + ox + (x - x0) * sc, oy + (y - y0) * sc
            if c == (0, 0, 0):
                d.point((cx, cy), fill=(40, 40, 46))
            else:
                d.ellipse([cx - RAD, cy - RAD, cx + RAD, cy + RAD], fill=c)
    img = img.quantize(colors=128, method=Image.Quantize.MEDIANCUT)
    img.save(path, optimize=True)


def main():
    data = json.load(open(sys.argv[1], encoding="utf-8"))
    grid = json.load(open(sys.argv[2], encoding="utf-8")) if len(sys.argv) > 2 else None
    os.makedirs(OUT, exist_ok=True)
    if grid:
        os.makedirs(os.path.join(OUT, "raster"), exist_ok=True)
        gmodes = {x["m"]: x for x in grid["modes"]}
    keys = mode_keys()
    rows = []
    for x in data["modes"]:
        m = x["m"]
        render(data["map"], x["frames"], os.path.join(OUT, f"{m:03d}.png"))
        if grid and m in gmodes:
            render(grid["map"], gmodes[m]["frames"], os.path.join(OUT, "raster", f"{m:03d}.png"))
        key = keys[m] if m < len(keys) else ""
        name = x["name"].replace("|", "/")
        uitleg = x["help"].replace("|", "/").strip() or "&nbsp;"
        if x.get("group"):
            uitleg += f" <sub>({x['group']})</sub>"
        if x.get("opts"):
            uitleg += "<br><br>**Opties:** " + " · ".join(opt_text(o) for o in x["opts"])
        gk, gr = f"docs/modes/gif/kerstman/{m:03d}.gif", f"docs/modes/gif/raster/{m:03d}.gif"
        c = dict(GIFCFG["default"], **GIFCFG["modes"].get(str(m), {}))
        if os.path.exists(os.path.join(ROOT, gk)):     # bewegend (make_mode_gifs), stilstaand als link
            pic = f'<img src="{gk}" width="160">'
            if os.path.exists(os.path.join(ROOT, gr)):
                pic += f' <img src="{gr}" width="160">'
            notes = []
            if c["every"] > 2:
                notes.append(f"{c['secs']} s, {c['every'] // 2}x versneld")
            elif c["secs"] != GIFCFG["default"]["secs"]:
                notes.append(f"{c['secs']} s")
            if c.get("clockx"):
                notes.append(f"de tijd loopt {c['clockx']}x zo snel ({c['secs'] * c['clockx'] // 3600} uur in {c['secs']} s)")
            if c.get("skip") == "raster":
                notes.append("raster: " + c["why"])
            pic += "<br><sub>" + "".join(n + "; " for n in notes)
            pic += f'stilstaand: [kerstman](docs/modes/{m:03d}.png)'
            pic += f' · [raster](docs/modes/raster/{m:03d}.png)</sub>' if grid else '</sub>'
        else:
            pic = f'<img src="docs/modes/{m:03d}.png" width="300">'
            if grid:
                pic += f'<br><img src="docs/modes/raster/{m:03d}.png" width="300">'
            if c.get("skip") == "all":
                pic += f'<br><sub>{c["why"]}</sub>'
        rows.append(f'| {m} | **{name}**<br>`{key}` | {uitleg} | {pic} |')
    if os.path.isdir(os.path.join(OUT, "gif")):
        uitleg_pic = ("gesimuleerd op de kerstman (links) en het raster 25x25 (rechts): bewegend (standaard 10 seconden, trage modi langer of versneld; zie `tools/mode_gifs.json`), "
                      "plus stilstaand 3 momenten (na 1,5, 4 en 7 seconden). ")
    else:
        waar = "de kerstman (boven) en het raster 25x25 (onder)" if grid else "de kerstman"
        uitleg_pic = "gesimuleerd op " + waar + " (3 momenten: na 1,5, 4 en 7 seconden). "
    table = ("<!-- modi:begin -->\n"
             "Alle " + str(len(rows)) + " modi, " + uitleg_pic +
             "Het **ID** gebruik je in de web-API (`/api/mode?m=ID`), de sleutel (`code`) in de tekst van een demo "
             "(`play sneeuw 10`). Gemaakt met `tools/make_mode_previews.js` + `.py` en `tools/make_mode_gifs.js` + `.py`.\n\n"
             "| ID | Naam | Uitleg | Voorbeeld |\n|---:|---|---|---|\n" + "\n".join(rows) + "\n<!-- modi:end -->")
    rp = os.path.join(ROOT, "README.md")
    s = open(rp, encoding="utf-8").read()
    if "<!-- modi:begin -->" in s:
        s = re.sub(r"<!-- modi:begin -->.*?<!-- modi:end -->", lambda _: table, s, flags=re.S)
    else:   # eerste keer: de oude tabel onder "## 3. Modi" vervangen
        s = re.sub(r"(## 3\. Modi\n\n)\| Modus \| Wat \|\n\|---\|---\|\n(?:\|.*\n)+", lambda mm: mm.group(1) + table + "\n", s, count=1)
    open(rp, "w", encoding="utf-8", newline="\n").write(s)
    print(len(rows), "modi; plaatjes in", OUT)


if __name__ == "__main__":
    main()
