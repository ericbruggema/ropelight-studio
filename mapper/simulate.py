"""Maak een nep-video van het map-patroon om decode.py te testen zonder hardware.

    python simulate.py test.mp4 --leds 800
    python decode.py test.mp4      (en vergelijk met test_truth.json)
"""
import argparse
import json

import cv2
import numpy as np

from decode import CYCLE_SLOTS, FIRST_CODE_SLOT, SLOT_S, SYNC_SLOTS, CODE_SLOTS, code_bits


def make_positions(n, w, h, spacing, rng):
    """Leds langs een paar kronkelende 'lichtslangen', deels kruisend."""
    pts = []
    while len(pts) < n:
        cx, cy = rng.uniform(0.2, 0.8) * w, rng.uniform(0.2, 0.8) * h
        r = rng.uniform(0.08, 0.3) * min(w, h)
        a0, wob = rng.uniform(0, 6.28), rng.uniform(0.05, 0.3)
        circ = 2 * np.pi * r
        for k in range(int(circ / spacing)):
            a = a0 + k * spacing / r
            rr = r * (1 + wob * np.sin(3 * a))
            pts.append((cx + rr * np.cos(a), cy + 0.8 * rr * np.sin(a)))
            if len(pts) == n:
                break
    return np.array(pts)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--leds", type=int, default=800)
    ap.add_argument("--seconds", type=float, default=9)
    ap.add_argument("--fps", type=float, default=30)
    ap.add_argument("--size", default="1280x720")
    ap.add_argument("--spacing", type=float, default=7.0)
    ap.add_argument("--seed", type=int, default=1)
    a = ap.parse_args()
    rng = np.random.default_rng(a.seed)
    w, h = map(int, a.size.split("x"))
    pos = make_positions(a.leds, w, h, a.spacing, rng)
    codes = np.array([code_bits(i) for i in range(a.leds)])
    offset = rng.uniform(0, CYCLE_SLOTS * SLOT_S)
    tint = np.array([1.0, 0.85, 1.15])                       # camera-kleurzweem (BGR)
    gain = rng.uniform(0.6, 1.4, a.leds)                       # leds verschillen in helderheid
    xi, yi = np.clip(pos[:, 0].astype(int), 0, w - 1), np.clip(pos[:, 1].astype(int), 0, h - 1)
    rgb_of_digit = np.array([[0, 0, 1], [0, 1, 0], [0, 0, 0]], np.float32)  # rood, groen, uit (BGR)
    vw = cv2.VideoWriter(a.out, cv2.VideoWriter_fourcc(*"mp4v"), a.fps, (w, h))
    for f in range(int(a.seconds * a.fps)):
        t = f / a.fps + offset
        slot = int(t / SLOT_S) % CYCLE_SLOTS
        if slot < SYNC_SLOTS:
            col = np.full((a.leds, 3), 0.5, np.float32)
        elif FIRST_CODE_SLOT <= slot < FIRST_CODE_SLOT + CODE_SLOTS:
            k = slot - FIRST_CODE_SLOT
            on = codes[:, k // 2] == (1 if k % 2 == 0 else 0)     # 1 = aan-uit, 0 = uit-aan
            col = np.zeros((a.leds, 3), np.float32)
            col[on, 2] = 1.0                                       # rood
        else:
            col = np.zeros((a.leds, 3), np.float32)
        img = np.zeros((h, w, 3), np.float32)
        np.add.at(img, (yi, xi), col * gain[:, None] * 900)
        img = cv2.GaussianBlur(img, (0, 0), 1.8) * tint
        img += 12 + rng.normal(0, 3, img.shape)               # achtergrond + ruis
        vw.write(np.clip(img, 0, 255).astype(np.uint8))
    vw.release()
    truth = {i: [float(x), float(y)] for i, (x, y) in enumerate(pos)}
    with open(a.out.rsplit(".", 1)[0] + "_truth.json", "w") as fh:
        json.dump(truth, fh)
    print(f"geschreven: {a.out} ({a.leds} leds)")


if __name__ == "__main__":
    main()
