"""Bepaal led-posities uit een filmpje van het map-patroon.

Gebruik:
    python decode.py video.mp4 --leds 516 [--header ../firmware/KerstmanLeds/ledmap.h]

Het patroon (firmware/KerstmanLeds/KerstmanLeds.ino, modus 1 "map") herhaalt
zich elke 5,8 s, in slots van 200 ms:
    [wit x2][zwart][12 bits als slot-paren][zwart][zwart]
Elk bit is een paar slots: rood-uit = 1, uit-rood = 0. De decoder vergelijkt
alleen welke helft van het paar feller is. Dat werkt ook als de camera de
leds overbelicht of zijn belichting steeds aanpast. 10 bits zijn het
led-nummer (max 1024), 2 bits zijn controle.

Elke pixel wordt apart gedecodeerd; de positie van een led is het midden van
alle pixels met zijn nummer. Een reflectie (vloer) geeft hetzelfde nummer,
lager in beeld: de bovenste vlek telt.
Film minstens 20 s, met de camera stil.
"""
import argparse
import json
import sys

import cv2
import numpy as np

SLOT_S = 0.200
SYNC_SLOTS = 2
DATA_BITS = 10
CHECK_BITS = 2
N_BITS = DATA_BITS + CHECK_BITS
CODE_SLOTS = 2 * N_BITS
FIRST_CODE_SLOT = SYNC_SLOTS + 1
CYCLE_SLOTS = FIRST_CODE_SLOT + CODE_SLOTS + 2
PERIOD = CYCLE_SLOTS * SLOT_S
WHITE = CODE_SLOTS          # index voor het sync/wit-slot in de verzamelde data
BLACK = CODE_SLOTS + 1      # index voor de zwarte slots (achtergrond)
N_KINDS = CODE_SLOTS + 2


def code_bits(i):
    b = [(i >> k) & 1 for k in range(DATA_BITS)]
    return b + [sum(b[0::2]) & 1, sum(b[1::2]) & 1]


def frames_of(path, max_width):
    cap = cv2.VideoCapture(path)
    if not cap.isOpened():
        sys.exit(f"Kan video niet openen: {path}")
    while True:
        ok, f = cap.read()
        if not ok:
            break
        t = cap.get(cv2.CAP_PROP_POS_MSEC) / 1000.0   # echte tijd: telefoons filmen vaak met variabele fps
        if f.shape[1] > max_width:
            s = max_width / f.shape[1]
            f = cv2.resize(f, None, fx=s, fy=s, interpolation=cv2.INTER_AREA)
        yield t, f
    cap.release()


def video_fps(path):
    cap = cv2.VideoCapture(path)
    fps = cap.get(cv2.CAP_PROP_FPS) or 30.0
    cap.release()
    return fps


def slot_at(t, phi):
    """(cyclus, soort) of None tijdens een overgang. Soort: code-slot, WHITE of BLACK."""
    c, rest = divmod(t - phi, PERIOD)
    slot, frac = divmod(rest, SLOT_S)
    if not 0.25 <= frac / SLOT_S <= 0.75:      # alleen het midden van een slot
        return None
    slot = int(slot)
    if slot < SYNC_SLOTS:
        return int(c), WHITE
    if FIRST_CODE_SLOT <= slot < FIRST_CODE_SLOT + CODE_SLOTS:
        return int(c), slot - FIRST_CODE_SLOT
    return int(c), BLACK


def find_phase(path, fps):
    """Zoek wanneer de witte sync-slots vallen (alleen knipperende pixels)."""
    pairs = list(frames_of(path, 320))
    if not pairs:
        sys.exit("Video bevat geen beelden")
    small = np.stack([f.astype(np.float32) for _, f in pairs])
    t = np.array([tt for tt, _ in pairs])
    var = small.std(axis=0).max(axis=2)
    lit = var >= np.percentile(var, 97)
    w = small.min(axis=3)[:, lit].mean(axis=1)    # wit = alle kanalen aan, rood niet
    best, best_phi = -1e9, 0.0
    for phi in np.linspace(0, PERIOD, 1000, endpoint=False):
        inside = (t - phi) % PERIOD < SYNC_SLOTS * SLOT_S
        if inside.any() and (~inside).any():
            score = w[inside].mean() - w[~inside].mean()
            if score > best:
                best, best_phi = score, phi
    return best_phi, len(pairs)


def dense_decode(path, fps, phi, max_width, n_leds, margin=0.3, min_light=30, min_core=120):
    """Decodeer elke pixel en neem per led het midden van zijn pixels."""
    state = {"cur": None, "acc": None, "cnt": None}
    labels = []
    maxi = None

    def finish():
        acc, cnt = state["acc"], state["cnt"]
        if acc is None or (cnt[:CODE_SLOTS + 1] == 0).any():
            return
        data = acc / np.maximum(cnt, 1)[:, None, None, None]
        light = data[WHITE].sum(axis=2) - (data[BLACK].sum(axis=2) if cnt[BLACK] else 0)
        # Alleen groen+blauw: de gloed van rode leds is puur rood, maar de
        # overbelichte kern van een brandende led is geel/wit.
        lum = data[:CODE_SLOTS, :, :, :2].sum(axis=3)            # (slots, H, W)
        a, b = lum[0::2], lum[1::2]                               # eerste / tweede helft
        diff = (a - b) / (a + b + 20.0)
        bits = (diff > 0).astype(np.int32)
        ok = (light > min_light) & (lum.max(axis=0) > min_core) & (np.abs(diff) > margin).all(axis=0)
        idx = np.zeros(light.shape, np.int32)
        for k in range(DATA_BITS):
            idx |= bits[k] << k
        ok &= (bits[0:DATA_BITS:2].sum(axis=0) & 1) == bits[DATA_BITS]
        ok &= (bits[1:DATA_BITS:2].sum(axis=0) & 1) == bits[DATA_BITS + 1]
        if n_leds:
            ok &= idx < n_leds
        labels.append(np.where(ok, idx, -1))

    for t, img in frames_of(path, max_width):
        maxi = img.copy() if maxi is None else np.maximum(maxi, img)
        s = slot_at(t, phi)
        if s is None:
            continue
        if s[0] != state["cur"]:
            finish()
            state["cur"] = s[0]
            state["acc"] = np.zeros((N_KINDS,) + img.shape, np.float32)
            state["cnt"] = np.zeros(N_KINDS)
        state["acc"][s[1]] += img
        state["cnt"][s[1]] += 1
    finish()
    if not labels:
        sys.exit("Geen volledige cyclus in de video gevonden (film langer)")

    # stemmen over de cycli: een pixel telt als minstens de helft het eens is
    L = np.stack(labels)
    need = max(1, len(labels) // 2)
    final = np.full(L.shape[1:], -1, np.int32)
    for c in range(len(labels)):
        same = (L == L[c][None]).sum(axis=0)
        final = np.where((final < 0) & (L[c] >= 0) & (same >= need), L[c], final)

    bright = maxi.astype(np.float32).max(axis=2) + 1
    ys, xs = np.nonzero(final >= 0)
    ids = final[ys, xs]
    order = np.argsort(ids, kind="stable")
    ys, xs, ids = ys[order], xs[order], ids[order]
    bounds = np.flatnonzero(np.diff(ids)) + 1
    pts, result, n_refl = [], {}, 0
    for y, x, i in zip(np.split(ys, bounds), np.split(xs, bounds), np.split(ids, bounds)):
        if len(i) == 0:
            continue
        x0, y0 = x.min(), y.min()
        mask = np.zeros((y.max() - y0 + 1, x.max() - x0 + 1), np.uint8)
        mask[y - y0, x - x0] = 255
        mask = cv2.dilate(mask, np.ones((5, 5), np.uint8))
        n, lab = cv2.connectedComponents(mask)
        groups = []
        for g in range(1, n):
            sel = lab[y - y0, x - x0] == g
            if sel.sum() >= 3:
                w = bright[y[sel], x[sel]]
                groups.append((sel.sum(), (x[sel] * w).sum() / w.sum(), (y[sel] * w).sum() / w.sum()))
        if not groups:
            continue
        big = max(g[0] for g in groups)
        cand = [g for g in groups if g[0] >= 0.3 * big]
        size, cx, cy = min(cand, key=lambda g: g[2])            # bovenste
        n_refl += len(cand) - 1
        result[int(i[0])] = (len(pts), size)
        pts.append((int(round(cx)), int(round(cy))))
    return result, np.array(pts), maxi, n_refl, len(labels)


def drop_outliers(known):
    """Een led die ver van allebei zijn buren ligt, terwijl die buren dicht
    bij elkaar liggen, is fout gelezen."""
    steps = [np.hypot(*(np.subtract(known[i], known[i + 1]))) for i in known if i + 1 in known]
    if not steps:
        return known, []
    med = float(np.median(steps))
    dist = lambda a, b: np.hypot(*(np.subtract(known[a], known[b])))
    bad = []
    for i in known:
        lo = next((j for j in range(i - 1, i - 4, -1) if j in known), None)
        hi = next((j for j in range(i + 1, i + 4) if j in known), None)
        if lo is None or hi is None:
            continue
        if (dist(lo, hi) < (hi - lo + 1.5) * med and dist(i, lo) > (i - lo + 2) * med
                and dist(i, hi) > (hi - i + 2) * med):
            bad.append(i)
    return {i: p for i, p in known.items() if i not in bad}, bad


def build_map(result, pts, size, n_leds=0):
    W, H = size
    count = max(int(max(result)) + 1 if result else 0, n_leds)
    known, bad = drop_outliers({i: pts[n] for i, (n, _) in result.items()})
    if bad:
        print(f"{len(bad)} uitschieters weggelaten: {bad}")
    leds = []
    for i in range(count):
        if i in known:
            x, y = known[i]
            leds.append({"i": i, "x": int(x), "y": int(y), "interpolated": False})
            continue
        lo = max((k for k in known if k < i), default=None)
        hi = min((k for k in known if k > i), default=None)
        if lo is None or hi is None:
            x, y = known[lo if lo is not None else hi]
        else:
            f = (i - lo) / (hi - lo)
            x = known[lo][0] + f * (known[hi][0] - known[lo][0])
            y = known[lo][1] + f * (known[hi][1] - known[lo][1])
        leds.append({"i": i, "x": int(round(x)), "y": int(round(y)), "interpolated": True})
    if leds:
        xs = np.array([l["x"] for l in leds]); ys = np.array([l["y"] for l in leds])
        span = max(xs.max() - xs.min(), ys.max() - ys.min(), 1)
        for l in leds:   # 0..1, gelijke schaal voor x en y, gecentreerd
            l["nx"] = round(float((l["x"] - xs.min()) / span + (1 - (xs.max() - xs.min()) / span) / 2), 4)
            l["ny"] = round(float((l["y"] - ys.min()) / span + (1 - (ys.max() - ys.min()) / span) / 2), 4)
    return {"image_width": W, "image_height": H, "count": count, "leds": leds}


def map_lines(m):
    return "".join(f"{min(255, int(l['nx'] * 255 + 0.5))} {min(255, int(l['ny'] * 255 + 0.5))}\n"
                   for l in m["leds"])


def upload_map(m, url):
    """Stuur de map via wifi naar de ESP (POST /api/map); die slaat hem op."""
    import urllib.request
    req = urllib.request.Request(url.rstrip("/") + "/api/map", data=map_lines(m).encode(),
                                 method="POST", headers={"Content-Type": "text/plain"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            print(f"map geupload naar {url}: {r.read().decode()}")
    except Exception as e:  # noqa: BLE001 - melding voor de gebruiker
        print(f"uploaden naar {url} mislukt: {e}")


def write_header(m, path):
    xs = ", ".join(str(min(255, int(l["nx"] * 255 + 0.5))) for l in m["leds"])
    ys = ", ".join(str(min(255, int(l["ny"] * 255 + 0.5))) for l in m["leds"])
    n = max(1, m["count"])
    with open(path, "w") as f:
        f.write("// Gegenereerd door mapper/decode.py - niet met de hand aanpassen\n")
        f.write("#pragma once\n#include <stdint.h>\n")
        f.write(f"#define LEDMAP_COUNT {m['count']}\n")
        f.write(f"static const uint8_t LEDMAP_X[{n}] = {{{xs or 0}}};\n")
        f.write(f"static const uint8_t LEDMAP_Y[{n}] = {{{ys or 0}}};\n")


def draw_preview(maxi, m, path):
    img = (maxi.astype(np.float32) * 0.5).astype(np.uint8)
    scale = max(0.3, img.shape[1] / 3000)
    for l in m["leds"]:
        c = (0, 165, 255) if l["interpolated"] else (0, 255, 0)
        cv2.circle(img, (l["x"], l["y"]), max(3, int(10 * scale)), c, 1)
        cv2.putText(img, str(l["i"]), (l["x"] + 5, l["y"] - 3), cv2.FONT_HERSHEY_SIMPLEX,
                    scale, (255, 255, 255), 1)
    cv2.imwrite(path, img)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("video")
    ap.add_argument("--out", default="ledmap.json")
    ap.add_argument("--preview", default="ledmap_preview.png")
    ap.add_argument("--header", help="schrijf ook ledmap.h voor de firmware")
    ap.add_argument("--upload", metavar="URL", help="stuur de map via wifi naar de ESP, bv. http://ropelight-studio.local")
    ap.add_argument("--max-width", type=int, default=1080, help="verklein breder beeld hiertoe")
    ap.add_argument("--leds", type=int, default=0, help="aantal leds; hogere nummers zijn fout gelezen")
    a = ap.parse_args()

    fps = video_fps(a.video)
    phi, n_frames = find_phase(a.video, fps)
    print(f"{n_frames} beelden, {fps:.1f} fps, ~{n_frames / fps / PERIOD:.1f} cycli")
    result, pts, maxi, n_refl, n_cyc = dense_decode(a.video, fps, phi, a.max_width, a.leds)
    m = build_map(result, pts, (maxi.shape[1], maxi.shape[0]), a.leds)
    n_interp = sum(l["interpolated"] for l in m["leds"])
    print(f"{n_refl} dubbele vondsten (reflecties) genegeerd")
    print(f"{n_cyc} volledige cycli; {len(result)} leds herkend, hoogste nummer {m['count'] - 1}, "
          f"{n_interp} ontbrekend (geinterpoleerd)")
    with open(a.out, "w") as f:
        json.dump(m, f, indent=1)
    draw_preview(maxi, m, a.preview)
    if a.header:
        write_header(m, a.header)
        print(f"header geschreven: {a.header}")
    if a.upload:
        upload_map(m, a.upload)
    print(f"klaar: {a.out}, {a.preview}")


if __name__ == "__main__":
    main()
