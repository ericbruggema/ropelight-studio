"""Vergelijk ledmap.json met de waarheid van simulate.py."""
import json
import sys

import numpy as np

m = json.load(open(sys.argv[1]))
truth = {int(k): v for k, v in json.load(open(sys.argv[2])).items()}
ok = bad = interp = 0
for l in m["leds"]:
    if l["interpolated"]:
        interp += 1
        continue
    d = np.hypot(l["x"] - truth[l["i"]][0], l["y"] - truth[l["i"]][1])
    ok += d < 3
    bad += d >= 3
print(f"echt: {len(truth)}  correct: {ok}  fout geplaatst: {bad}  geinterpoleerd: {interp}  "
      f"(count in map: {m['count']})")
