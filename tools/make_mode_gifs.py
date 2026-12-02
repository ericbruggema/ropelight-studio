"""Bewegende voorbeelden (GIF) van alle modi, van de ruwe beelden die make_mode_gifs.js maakte.

    python tools/make_mode_gifs.py <map met map.json en NNN.bin> <uitmap>   -> <uitmap>/NNN.gif
"""
import json, os, sys
from PIL import Image, ImageDraw

SIZE, RAD = 160, 2.2


def frames_for(mp, raw):
    xs = [p[0] for p in mp]; ys = [p[1] for p in mp]
    x0, y0 = min(xs), min(ys)
    span = max(max(xs) - x0, max(ys) - y0, 1)
    sc = (SIZE - 12) / span
    ox = (SIZE - (max(xs) - x0) * sc) / 2
    oy = (SIZE - (max(ys) - y0) * sc) / 2
    pos = [(ox + (x - x0) * sc, oy + (y - y0) * sc) for x, y in mp]
    n = len(mp) * 3
    out = []
    for f in range(len(raw) // n):
        b = raw[f * n:(f + 1) * n]
        img = Image.new("RGB", (SIZE, SIZE), (0, 0, 0))
        d = ImageDraw.Draw(img)
        for i, (cx, cy) in enumerate(pos):
            c = (b[3 * i], b[3 * i + 1], b[3 * i + 2])
            if c == (0, 0, 0):
                d.point((cx, cy), fill=(40, 40, 46))
            else:
                d.ellipse([cx - RAD, cy - RAD, cx + RAD, cy + RAD], fill=c)
        out.append(img)
    return out


def main():
    src, dst = sys.argv[1], sys.argv[2]
    meta = json.load(open(os.path.join(src, "map.json"), encoding="utf-8"))
    os.makedirs(dst, exist_ok=True)
    total = 0
    bins = {f[:-4] for f in os.listdir(src) if f.endswith(".bin")}
    for f in os.listdir(dst):            # oude GIF van een modus die nu overgeslagen wordt
        if f.endswith(".gif") and f[:-4] not in bins:
            os.remove(os.path.join(dst, f))
    for name in sorted(f for f in os.listdir(src) if f.endswith(".bin")):
        raw = open(os.path.join(src, name), "rb").read()
        imgs = frames_for(meta["map"], raw)
        # één gezamenlijk palet voor alle beelden: kleiner en geen flikkerende kleuren
        strip = Image.new("RGB", (SIZE, SIZE * min(len(imgs), 25)))
        for k, im in enumerate(imgs[::max(1, len(imgs) // 25)][:25]):
            strip.paste(im, (0, k * SIZE))
        pal = strip.quantize(colors=48, method=Image.Quantize.MEDIANCUT)
        q = [im.quantize(palette=pal, dither=Image.Dither.NONE) for im in imgs]
        out = os.path.join(dst, name[:-4] + ".gif")
        q[0].save(out, save_all=True, append_images=q[1:], duration=meta["ms"], loop=0, optimize=True, disposal=1)
        total += os.path.getsize(out)
        print(name[:-4], os.path.getsize(out) // 1024, "KB")
    print("totaal", total // 1024, "KB ->", dst)


if __name__ == "__main__":
    main()
