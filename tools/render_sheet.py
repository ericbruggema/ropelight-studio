"""Overzichtsplaatjes van tools/render_all.js: per ontwerp een vel met per animatie een rij beelden.

    python tools/render_sheet.py <uitvoermap van render_all.js> [modi per vel]
"""
import json, os, sys, glob
from PIL import Image, ImageDraw

d = sys.argv[1]
PER = int(sys.argv[2]) if len(sys.argv) > 2 else 15
sys.path.insert(0, os.path.dirname(__file__))
names = []
ino = open(os.path.join(os.path.dirname(__file__), "..", "firmware", "KerstmanLeds", "KerstmanLeds.ino"), encoding="utf-8").read()
blk = ino.split("MODE_NAMES[NUM_MODES] = {", 1)[1].split("};", 1)[0]
names = [s.strip().strip('"') for s in blk.replace("\n", "").split(",")]

for fn in sorted(glob.glob(os.path.join(d, "p*.json"))):
    data = json.load(open(fn))
    mp = data["map"]
    xs = [p[0] for p in mp]; ys = [p[1] for p in mp]
    x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
    w = max(1, x1 - x0); h = max(1, y1 - y0)
    cw = 900 if w > 4 * h else 300; ch = max(40, int(cw * h / w)) if w >= h else 200
    if w < h: cw = int(ch * w / h)
    sc = min((cw - 8) / w, (ch - 8) / h)
    rad = max(1, min(4, int(sc * 3)))
    modes = sorted(data["frames"], key=int)
    for part in range(0, len(modes), PER):
        chunk = modes[part:part + PER]
        nshot = max(len(v) for v in data["frames"].values() if isinstance(v, list))
        img = Image.new("RGB", (110 + nshot * (cw + 4), len(chunk) * (ch + 4)), (20, 20, 26))
        dr = ImageDraw.Draw(img)
        for r, m in enumerate(chunk):
            y = r * (ch + 4)
            dr.text((4, y + 4), f"{m} {names[int(m)]}", fill=(230, 230, 230))
            fr = data["frames"][m]
            if isinstance(fr, dict):
                dr.text((4, y + 18), fr["error"][:40], fill=(255, 80, 80)); continue
            for c, (t, hx) in enumerate(fr):
                ox = 110 + c * (cw + 4)
                dr.rectangle([ox, y, ox + cw - 1, y + ch - 1], fill=(0, 0, 0))
                b = bytes.fromhex(hx)
                for i, (px, py) in enumerate(mp):
                    cx = ox + 4 + (px - x0) * sc; cy = y + 4 + (py - y0) * sc
                    col = (b[3 * i], b[3 * i + 1], b[3 * i + 2])
                    if col == (0, 0, 0):
                        dr.point((cx, cy), fill=(40, 40, 40)); continue
                    dr.ellipse([cx - rad, cy - rad, cx + rad, cy + rad], fill=col)
                if r == 0: dr.text((ox + 2, 0), f"{t}s", fill=(120, 120, 120))
        out = fn.replace(".json", f"_{part // PER:02d}.png")
        img.save(out); print(out)
