"""Neem animaties op via wifi (/api/pixels) en maak er een contactvel en gif van.

    python web/record.py 7 8 9 ...   [--host http://ropelight-studio.local] [--seconds 6] [--out rec]

Zet daarna de oorspronkelijke modus terug.
"""
import argparse
import json
import os
import time
import urllib.request

import cv2
import numpy as np


def get(url, data=None, method="GET"):
    req = urllib.request.Request(url, data=data, method=method)
    return urllib.request.urlopen(req, timeout=5).read()


def render(rgb, pos, size=320):
    img = np.zeros((size, size, 3), np.float32)
    s = size / 256
    for i, (x, y) in enumerate(pos):
        r, g, b = rgb[3 * i:3 * i + 3]
        if r + g + b == 0:
            cv2.circle(img, (int(x * s), int(y * s)), 1, (25, 25, 25), -1)
            continue
        cv2.circle(img, (int(x * s), int(y * s)), 3, (float(b), float(g), float(r)), -1)
    glow = cv2.GaussianBlur(img, (0, 0), 4)
    return np.clip(img + glow * 1.5, 0, 255).astype(np.uint8)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("modes", type=int, nargs="+")
    ap.add_argument("--host", default="http://ropelight-studio.local")
    ap.add_argument("--seconds", type=float, default=6)
    ap.add_argument("--out", default="rec")
    ap.add_argument("--cols", type=int, default=6)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    st = json.loads(get(a.host + "/api/status"))
    pos = [tuple(map(int, l.split())) for l in get(a.host + "/api/map").decode().split("\n") if l.strip()]
    try:
        for m in a.modes:
            get(f"{a.host}/api/mode?m={m}", b"", "POST")
            frames, t0 = [], time.time()
            while time.time() - t0 < a.seconds:
                frames.append((time.time() - t0, get(a.host + "/api/pixels")))
            name = json.loads(get(a.host + "/api/status"))["mode_name"]
            pick = [frames[int(k * (len(frames) - 1) / (a.cols - 1))] for k in range(a.cols)]
            tiles = []
            for t, f in pick:
                im = render(f, pos)
                cv2.putText(im, f"{t:.1f}s", (5, 15), cv2.FONT_HERSHEY_SIMPLEX, 0.4, (200, 200, 200), 1)
                tiles.append(im)
            sheet = np.hstack(tiles)
            cv2.putText(sheet, f"{m} {name} ({len(frames)} beelden)", (5, sheet.shape[0] - 6),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
            cv2.imwrite(os.path.join(a.out, f"{m:02d}_{name}.png"), sheet)
            # gif-achtige video voor wie wil kijken
            vw = cv2.VideoWriter(os.path.join(a.out, f"{m:02d}_{name}.mp4"), cv2.VideoWriter_fourcc(*"mp4v"),
                                 len(frames) / a.seconds, (320, 320))
            for _, f in frames:
                vw.write(render(f, pos))
            vw.release()
            print(f"{m:2d} {name:14s} {len(frames)} beelden")
    finally:
        get(f"{a.host}/api/mode?m={st['mode']}", b"", "POST")
        print("modus teruggezet:", st["mode_name"])


if __name__ == "__main__":
    main()
