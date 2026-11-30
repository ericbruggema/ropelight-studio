# Maakt de app-iconen voor "Zet op beginscherm" (PWA): web/icon-192.png (ook als apple-touch-icon en 512-plek; flash is krap)
# en web/apple-touch-icon.png (180 px). Eigen ontwerp: donkere achtergrond met een gloeiende
# lichtslang van gekleurde leds in de vorm van een ster.
#
#     python tools/make_icons.py      (daarna python web/embed.py)
#
# De achtergrond vult het hele vierkant (iOS en Android maken zelf de ronde hoeken / het masker);
# de ster blijft binnen de middelste 80% zodat hij ook als "maskable" icoon heel blijft.
import colorsys
import math
import os

from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
WEB = os.path.join(HERE, "..", "web")
BIG = 1024  # tekenformaat; daarna verkleinen (anti-aliasing)


def star_points(cx, cy, r_out, r_in, n=5):
    pts = []
    for i in range(2 * n):
        r = r_out if i % 2 == 0 else r_in
        a = -math.pi / 2 + i * math.pi / n
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def along(poly, count):
    """count punten op gelijke afstand langs een gesloten polygoon."""
    segs = list(zip(poly, poly[1:] + poly[:1]))
    lens = [math.dist(a, b) for a, b in segs]
    total = sum(lens)
    out = []
    for k in range(count):
        d = k * total / count
        for (a, b), L in zip(segs, lens):
            if d <= L:
                t = d / L
                out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
                break
            d -= L
    return out


def draw_icon():
    S = BIG
    # achtergrond: donker met een zachte gloed in het midden
    bg = Image.new("RGB", (S, S), (17, 17, 17))
    glow_bg = Image.new("L", (S, S), 0)
    ImageDraw.Draw(glow_bg).ellipse((S * 0.18, S * 0.18, S * 0.82, S * 0.82), fill=255)
    glow_bg = glow_bg.filter(ImageFilter.GaussianBlur(S * 0.12))
    bg = Image.composite(Image.new("RGB", (S, S), (40, 28, 52)), bg, glow_bg)

    cx, cy = S / 2, S * 0.52
    poly = star_points(cx, cy, S * 0.36, S * 0.155)
    leds = along(poly, 40)
    rd = S * 0.026  # led-straal

    def color(i):
        r, g, b = colorsys.hsv_to_rgb(i / len(leds), 0.85, 1.0)
        return int(r * 255), int(g * 255), int(b * 255)

    # draad tussen de leds
    wire = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(wire).line(poly + poly[:1], fill=(70, 70, 70, 255), width=int(S * 0.008), joint="curve")
    bg.paste(wire, (0, 0), wire)

    # gloed: grote vage stippen in de led-kleur, opgeteld
    glow = Image.new("RGB", (S, S), (0, 0, 0))
    gd = ImageDraw.Draw(glow)
    for i, (x, y) in enumerate(leds):
        R = rd * 2.6
        gd.ellipse((x - R, y - R, x + R, y + R), fill=color(i))
    glow = glow.filter(ImageFilter.GaussianBlur(S * 0.03))
    from PIL import ImageChops
    img = ImageChops.add(bg, ImageChops.multiply(glow, Image.new("RGB", (S, S), (200, 200, 200))))

    # de leds zelf, met een witte kern
    d = ImageDraw.Draw(img)
    for i, (x, y) in enumerate(leds):
        c = color(i)
        d.ellipse((x - rd, y - rd, x + rd, y + rd), fill=c)
        k = rd * 0.45
        core = tuple(min(255, v + 150) for v in c)
        d.ellipse((x - k, y - k, x + k, y + k), fill=core)
    return img


def save(img, size, name):
    path = os.path.join(WEB, name)
    small = img.resize((size, size), Image.LANCZOS)
    # palet-PNG: veel kleiner dan RGB. Eerst het palet kiezen, dan met dithering omzetten
    # (anders krijgt de gloed zichtbare ringen).
    # 48 kleuren zonder dithering: ~4 KB (flash is krap); met 128 + dithering werd het 13-62 KB
    pal = small.quantize(colors=48, method=Image.MEDIANCUT, kmeans=3)
    small = small.quantize(palette=pal, dither=Image.NONE)
    small.save(path, optimize=True)
    print(f"{name}: {size}x{size}, {os.path.getsize(path)} bytes")


if __name__ == "__main__":
    icon = draw_icon()
    save(icon, 192, "icon-192.png")
