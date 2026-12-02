"""Testserver voor web/index.html en web/scan.html zonder ESP: bootst de API na.

    python web/devserver.py [video.mp4] [--port N]   -> http://localhost:8795/  (scan: /scan.html?video=/video)

Poort ook via de omgevingsvariabele PORT. Bestaat web/devmock_extra.py, dan krijgt die eerst elk verzoek:
devmock_extra.handle(handler, method, path, params, body) -> True = afgehandeld (wordt herladen als het bestand wijzigt).

POST /api/map wordt opgeslagen in web/received_map.txt.
Profielen, groepen, scenes, shows en tijdvakken staan alleen in het geheugen (weg na herstart).
"""
import http.server
import json
import math
import os
import sys
import threading
import time
import traceback
from urllib.parse import urlparse, parse_qs

HERE = os.path.dirname(os.path.abspath(__file__))
ARGS = sys.argv[1:]
PORT = int(os.environ.get("PORT", "8795"))
if "--port" in ARGS:
    _k = ARGS.index("--port")
    PORT = int(ARGS[_k + 1])
    del ARGS[_k:_k + 2]
VIDEO = ARGS[0] if ARGS else None

MAX_LEDS = 1000
MAX_PROFILES = 8
MAX_GROUPS = 24
MAX_SCENES = 16
MAX_LAYERS = 6
NUM_MODES = 52
MODE_SCENE = 51
MODE_SHOW = 22
MAX_SHOWS = 8
MAX_SHOW_ITEMS = 64
MAX_SLOTS = 6
NOT_IN_SHOW = {1, 22, 51, 7, 8, 9, 23}
MOCK_TIME = "20:41"
ROLE_IDS = ["wiel", "midden", "focus", "top", "zwaai", "trap", "puls"]
MODE_NEEDS = {7: 16, 8: 1, 9: 1, 23: 64}     # zwaai, wiel, wiel, puls
NUM_FX = 16
PREVIEW_TIMEOUT = 600                        # voorbeeld stopt vanzelf na 10 minuten zonder verzoek
BUILTIN_PALETTES = [("Kerst", "ff0000,00a000,ffffff"), ("IJs", "ffffff,a0e0ff,2060ff"), ("Vuur", "ff2000,ff8000,ffd000"),
                    ("Goud", "ffb000,ffd870,a06000"), ("Pastel", "ffb0c0,b0ffd0,b0c0ff,fff0a0"),
                    ("Regenboog", "ff0000,ffff00,00ff00,00ffff,0000ff,ff00ff"), ("Oceaan", "003080,0080c0,00c0c0,80ffff"),
                    ("Snoepstok", "ff0000,ffffff")]


class ApiError(Exception):
    def __init__(self, code, msg):
        super().__init__(msg)
        self.code, self.msg = code, msg


# ---- hulpjes, zoals in de firmware (groups.h / scenes.h)
def clean_name(s, cap, fallback):
    out = "".join(ch for ch in (s or "") if ch.isascii() and (ch.isalnum() or ch in " -_.()"))[:cap - 1].rstrip()
    return out or fallback


def to_int(s, default=0):
    try:
        return int(str(s).strip())
    except (TypeError, ValueError):
        return default


def roles_from_text(s):
    parts = (s or "").split("+")
    return sum(1 << k for k, r in enumerate(ROLE_IDS) if r in parts)


def roles_text(r):
    return "+".join(rid for k, rid in enumerate(ROLE_IDS) if r & (1 << k))


def parse_ranges(s, leds):
    out = set()
    for part in (s or "").split(","):
        part = part.strip()
        if not part:
            continue
        a, _, b = part.partition("-")
        a = to_int(a)
        b = to_int(b) if b else a
        if a > b:
            a, b = b, a
        out.update(range(max(0, a), min(b, leds - 1) + 1))
    return out


def ranges_text(leds_set):
    s, run = [], None
    for i in sorted(leds_set):
        if run and i == run[1] + 1:
            run[1] = i
        else:
            if run:
                s.append(str(run[0]) if run[0] == run[1] else f"{run[0]}-{run[1]}")
            run = [i, i]
    if run:
        s.append(str(run[0]) if run[0] == run[1] else f"{run[0]}-{run[1]}")
    return ",".join(s)


def clamp(v, lo, hi):
    return max(lo, min(hi, v))


def layers_clean(t):
    """'laag;laag' -> zelfde tekst zoals de firmware hem terugschrijft (max 6 lagen, 22 getallen)."""
    out = []
    for lt in (t or "").split(";"):
        if len(out) >= MAX_LAYERS or not lt.strip():
            continue
        v = [to_int(x) for x in lt.split(",")][:22]
        if len(v) < 10:
            continue
        v += [0] * (22 - len(v))
        kind = 1 if v[0] else 0
        src = v[1]
        if kind == 0 and not 0 <= src < NUM_FX:
            src = 0
        if kind == 1 and (not 0 <= src < NUM_MODES or src in (1, 22, 25, MODE_SCENE)):
            continue
        grp = 255 if v[2] < 0 or v[2] > 255 else v[2]
        L = [kind, src, grp, clamp(v[3], 0, 3), clamp(v[4], 0, 255), 1 if v[5] else 0,
             clamp(v[6], 0, 36000), clamp(v[7], 0, 36000), clamp(v[8], 0, 255), v[9] & 0xFFFF]
        L += [clamp(x, 0, 255) for x in v[10:22]]
        out.append(",".join(map(str, L)))
    return ";".join(out)


def empty_palettes():
    return [{"name": "", "colors": ""} for _ in range(4)]


def palette_colors(t):
    """'rrggbb,...' -> nette tekst; leeg = wissen. Fout -> ApiError."""
    cols = [c.strip().lower().replace("#", "") for c in (t or "").split(",") if c.strip()]
    if not cols:
        return ""
    if not 2 <= len(cols) <= 8 or not all(len(c) == 6 and all(ch in "0123456789abcdef" for ch in c) for c in cols):
        raise ApiError(400, "een palet heeft 2 tot 8 kleuren (rrggbb)")
    return ",".join(cols)


def palettes_json(p):
    out = [{"i": i, "name": n, "colors": c, "builtin": True} for i, (n, c) in enumerate(BUILTIN_PALETTES)]
    for k, pl in enumerate(p.setdefault("palettes", empty_palettes())):
        out.append({"i": 8 + k, "name": pl["name"], "colors": pl["colors"], "builtin": False})
    return out


def items_clean(t, p, favs):
    """'sleutel:sec,...' -> zoals de firmware: ongeldige sleutels stil weg, max 64."""
    out = []
    rp = 0
    for g in p["groups"]:
        if g["set"]:
            rp |= g["roles"]
    for part in (t or "").split(","):
        if len(out) >= MAX_SHOW_ITEMS or not part.strip():
            continue
        k, _, sec = part.partition(":")
        k, sec = to_int(k, -1), clamp(to_int(sec), 0, 3600)
        if 0 <= k < 100:
            ok = k < NUM_MODES and k not in NOT_IN_SHOW and (rp & MODE_NEEDS.get(k, 0)) == MODE_NEEDS.get(k, 0)
        elif 100 <= k < 132:
            f = next((f for f in favs if f["i"] == k - 100), None)
            ok = f is not None and f["m"] not in NOT_IN_SHOW
        elif 140 <= k < 156:
            ok = k - 140 < len(p["scenes"])
        else:
            ok = False
        if ok:
            out.append(f"{k}:{sec}")
    return ",".join(out)


def parse_slots(t, nshows, strict=True):
    out = []
    for part in (t or "").split(";"):
        part = part.strip()
        if not part:
            continue
        f = part.split("-")
        ok = len(f) == 3 and all(len(x) == 5 and x[2] == ":" and x[:2].isdigit() and x[3:].isdigit()
                                 and int(x[:2]) < 24 and int(x[3:]) < 60 for x in f[:2])
        if ok:
            sh = to_int(f[2], -1)
            ok = 0 <= sh < nshows and f[0] != f[1]
        if not ok:
            if strict:
                raise ApiError(400, f"ongeldig tijdvak: {part}")
            continue
        if len(out) >= MAX_SLOTS:
            if strict:
                raise ApiError(400, f"maximaal {MAX_SLOTS} tijdvakken")
            break
        out.append({"from": f[0], "to": f[1], "show": sh})
    return out


def slots_text(slots):
    return ";".join(f"{x['from']}-{x['to']}-{x['show']}" for x in slots)


def in_slot(now, a, b):
    return a <= now < b if a < b else (now >= a or now < b)      # over middernacht


def new_group(name, roles, color, leds_txt, leds, parent=-1):
    return {"name": clean_name(name, 17, "Groep"), "roles": roles, "color": color, "set": parse_ranges(leds_txt, leds),
            "parent": parent}


def fix_parents(G):
    """Zoals groupsFixParents (groups.h): een niveau; een ouder heeft de leds van zijn onderdelen samen."""
    for k, g in enumerate(G):
        par = g.get("parent", -1)
        if not 0 <= par < len(G) or par == k:
            g["parent"] = -1
    for g in G:
        if g["parent"] >= 0 and G[g["parent"]]["parent"] >= 0:
            g["parent"] = -1
    for k, g in enumerate(G):
        kids = [c for c in G if c["parent"] == k]
        if kids:
            g["set"] = set().union(*(c["set"] for c in kids))


def remap_parents(G, m):
    for g in G:
        if g["parent"] >= 0:
            g["parent"] = m.get(g["parent"], g["parent"])


def santa_profile():
    parts = [("Voorwiel", "wiel", "ffffff", "0-104"), ("Pak onder", "puls", "ff0000", "105-119"),
             ("Schoen links", "trap", "00ff00", "120-135"), ("Buik", "midden+puls", "ff0000", "136-221"),
             ("Schoen rechts", "trap", "00ff00", "222-234"), ("Frame", "", "ffffff", "259-419"),
             ("Achterwiel", "wiel", "ffffff", "300-360"), ("Zwaaihand", "zwaai", "00ff00", "434-444"),
             ("Gezicht", "focus", "ffffff", "452-494"), ("Muts", "top", "ff0000", "495-506"),
             ("Bolletje", "top", "ffffff", "507-515")]
    groups = [new_group(n, roles_from_text(r), c, l, 516) for n, r, c, l in parts]
    # voorbeeld: alles regenboog, buik pulseert rood erbovenop, muts knippert 0-3 s van 6 s
    layers = "1,3,255,0,255,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0;" \
             "0,1,3,2,255,1,0,0,0,0,0,255,128,128,0,0,0,0,0,0,0,0;" \
             "0,6,9,0,255,0,0,30,5,0,0,0,160,128,0,0,0,0,0,0,0,0"
    scenes = [{"name": "Voorbeeld", "cycle": 60, "show": False, "layers": layers_clean(layers)}]
    pals = empty_palettes()
    pals[0] = {"name": "Kerstman", "colors": "ff0000,ffffff,00a000,ffd000"}
    p = {"name": "Kerstman", "leds": 516, "pin": 5, "have_map": True, "groups": groups, "scenes": scenes, "palettes": pals}
    alles = [6, 10, 34, 19, 20, 18, 37, 38, 39, 36, 35, 26, 27, 11, 12, 13, 24, 25, 2, 40, 41, 42, 43, 44, 21,
             3, 4, 5, 14, 15, 16, 17, 29, 30, 31, 45, 49, 50, 28, 46, 47, 48]
    p["shows"] = [
        {"name": "Alles", "secs": 60, "rand": False, "trans": 1, "fade": 10,
         "items": items_clean(",".join(f"{m}:0" for m in alles) + ",140:20", p, [])},
        {"name": "Rustig", "secs": 120, "rand": True, "trans": 1, "fade": 25,
         "items": items_clean("19:0,20:0,27:0,38:0,26:180,6:0", p, [])},
    ]
    p["slots"] = [{"from": "17:00", "to": "19:00", "show": 1}]
    return p


class State:
    lock = threading.RLock()
    profiles = {0: santa_profile()}
    active = 0
    cur_scene = -1
    mode = 22
    cur_show = 0
    show_t0 = time.time() - 21
    scene_t0 = time.time()
    preview = None          # {"cycle": tienden, "layers": tekst, "t0": start, "last": laatste verzoek, "prev": (mode, scene)}
    sched = {"on": False, "start": "17:00", "end": "23:00", "ny": True}

    @classmethod
    def p(cls):
        return cls.profiles[cls.active]


def roles_present(p):
    r = 0
    for g in p["groups"]:
        if g["set"]:
            r |= g["roles"]
    return r


def startup_removed(p, base, count, i):
    """Bij opstarten (startup.h): onderdeel i van base..base+count-1 verwijderd -> weg of opschuiven."""
    k = p.get("startup", -1)
    if base <= k < base + count:
        p["startup"] = -1 if k == base + i else (k - 1 if k > base + i else k)


def design_json():
    p = State.p()
    rp = roles_present(p)
    wheels = min(2, sum(1 for g in p["groups"] if g["roles"] & 1 and g["set"]))
    return {"profile": State.active, "name": p["name"], "leds": p["leds"], "pin": p["pin"], "have_map": p["have_map"],
            "roles_present": rp, "wheels": wheels,
            "groups": [{"name": g["name"], "roles": roles_text(g["roles"]), "color": g["color"],
                        "leds": ranges_text(g["set"]), "n": len(g["set"]), "parent": g.get("parent", -1)} for g in p["groups"]],
            "scenes": [dict(s) for s in p["scenes"]],
            "shows": [dict(s) for s in p.get("shows", [])],
            "slots": [dict(s) for s in p.get("slots", [])],
            "startup": p.get("startup", -1),
            "palettes": palettes_json(p),
            "modes_off": [m for m in range(NUM_MODES) if (rp & MODE_NEEDS.get(m, 0)) != MODE_NEEDS.get(m, 0)],
            "heap_block": 110000 - p["leds"] * 20, "max_leds": MAX_LEDS}


def profile_text(i):
    p = State.profiles[i]
    s = f"# KerstmanLeds profiel v1\nname={p['name']}\nleds={p['leds']}\npin={p['pin']}\n"
    if p["have_map"]:
        s += "map=" + "".join(f"{x:02x}{y:02x}" for x, y in map_points(p["leds"])) + "\n"
    for g in p["groups"]:
        par = f"|{g['parent']}" if g.get("parent", -1) >= 0 else ""
        s += f"group={g['name']}|{roles_text(g['roles'])}|{g['color'] or '-'}|{ranges_text(g['set'])}{par}\n"
    for sc in p["scenes"]:
        s += f"scene={sc['name']}|{sc['cycle']}|{1 if sc['show'] else 0}|{sc['layers']}\n"
    for sh in p.get("shows", []):
        s += f"show={sh['name']}|{sh['secs']}|{1 if sh['rand'] else 0}|{sh['trans']}|{sh['fade']}|{sh['items']}\n"
    if p.get("slots"):
        s += "slots=" + slots_text(p["slots"]) + "\n"
    if p.get("startup", -1) >= 0:
        s += f"startup={p['startup']}\n"
    for pl in p.get("palettes", empty_palettes()):
        s += f"palette={pl['name']}|{pl['colors']}\n"
    return s


def parse_profile(text):
    head = {"name": "", "leds": 0, "pin": 5}
    lines = [l.strip() for l in text.replace("\r", "").split("\n")]
    for l in lines:
        if l.startswith(("map=", "group=")):
            break
        if l.startswith("name="):
            head["name"] = l[5:]
        elif l.startswith("leds="):
            head["leds"] = to_int(l[5:])
        elif l.startswith("pin="):
            head["pin"] = to_int(l[4:], 5)
    leds = head["leds"]
    if not 1 <= leds <= MAX_LEDS:
        raise ApiError(400, "geen geldig profiel")
    p = {"name": clean_name(head["name"], 25, "Profiel"), "leds": leds, "pin": head["pin"], "have_map": False,
         "groups": [], "scenes": [], "shows": [], "slots": [], "palettes": empty_palettes()}
    slots, npal = "", 0
    for l in lines:
        if l.startswith("map="):
            p["have_map"] = len(l) - 4 == leds * 4
        elif l.startswith("group=") and len(p["groups"]) < MAX_GROUPS:
            f = (l[6:].split("|") + ["", "", "", "", ""])[:5]
            c = f[2].lower() if len(f[2]) == 6 else ""
            p["groups"].append(new_group(f[0], roles_from_text(f[1]), c, f[3], leds, to_int(f[4], -1) if f[4] else -1))
        elif l.startswith("scene=") and len(p["scenes"]) < MAX_SCENES:
            f = (l[6:].split("|") + ["", "", "", ""])[:4]
            p["scenes"].append({"name": clean_name(f[0], 17, "Scene"), "cycle": clamp(to_int(f[1]), 0, 36000),
                                "show": to_int(f[2]) != 0, "layers": layers_clean(f[3])})
        elif l.startswith("show=") and len(p["shows"]) < MAX_SHOWS:
            f = (l[5:].split("|") + [""] * 6)[:6]
            p["shows"].append({"name": clean_name(f[0], 17, "Show"), "secs": clamp(to_int(f[1], 60), 5, 3600),
                               "rand": to_int(f[2]) != 0, "trans": clamp(to_int(f[3]), 0, 2),
                               "fade": clamp(to_int(f[4], 10), 1, 100), "items": f[5]})
        elif l.startswith("slots="):
            slots = l[6:]
        elif l.startswith("startup="):
            p["startup"] = to_int(l[8:], -1)
        elif l.startswith("palette=") and npal < 4:
            name, _, cols = l[8:].partition("|")
            try:
                cols = palette_colors(cols)
            except ApiError:
                cols = ""
            p["palettes"][npal] = {"name": clean_name(name, 17, "Palet") if cols else "", "colors": cols}
            npal += 1
    for sh in p["shows"]:
        sh["items"] = items_clean(sh["items"], p, H.FAVS)
    p["slots"] = parse_slots(slots, len(p["shows"]), strict=False)
    return p


def profiles_json():
    used = sum(len(profile_text(i)) for i in State.profiles) + 8192
    return {"active": State.active, "fs": True,
            "list": [{"i": i, "name": p["name"], "leds": p["leds"], "pin": p["pin"]} for i, p in sorted(State.profiles.items())],
            "fs_used": used, "fs_total": 131072}


def free_slot():
    for i in range(MAX_PROFILES):
        if i not in State.profiles:
            return i
    raise ApiError(400, f"maximaal {MAX_PROFILES} profielen")


def check_leds_pin(leds, pin):
    if not 1 <= leds <= MAX_LEDS:
        raise ApiError(400, f"aantal leds 1..{MAX_LEDS}")
    if not (0 <= pin <= 21 and pin not in (18, 19)):
        raise ApiError(400, "pin 0..21, niet 18/19")


# ---- kaart: 516 = de opgeslagen scan, anders een verzonnen vorm (spiraal)
def map_points(n):
    src = os.path.join(HERE, "received_map.txt")
    if os.path.exists(src):
        pts = []
        for l in open(src):
            v = l.split()
            if len(v) >= 2:
                pts.append((clamp(to_int(v[0]), 0, 255), clamp(to_int(v[1]), 0, 255)))
        if len(pts) == n:
            return pts
    pts = []
    turns = max(1.5, math.sqrt(n) / 6)
    for i in range(n):
        t = i / max(1, n - 1)
        a = t * turns * 2 * math.pi
        r = 20 + 105 * t
        pts.append((clamp(int(128 + r * math.cos(a)), 0, 255), clamp(int(128 + r * math.sin(a)), 0, 255)))
    return pts


def stop_preview(restore=True):
    pv = State.preview
    if pv is None:
        return
    State.preview = None
    if restore:
        State.mode, State.cur_scene = pv["prev"]
    print("voorbeeld: gestopt")


def preview_fields():
    """Statusvelden van het live voorbeeld (ook gebruikt na devmock_extra)."""
    pv = State.preview
    if pv is not None and time.time() - pv["last"] > PREVIEW_TIMEOUT:
        stop_preview()
        pv = None
    if pv is None:
        return {"preview": False}
    out = {"preview": True, "mode": MODE_SCENE, "play": MODE_SCENE, "scene": -1, "scene_name": "voorbeeld",
           "play_ms": int((time.time() - pv["t0"]) * 1000), "scene_pos": -1, "scene_cycle_ms": 0,
           "show_left_ms": -1, "show_count": 0, "play_fav": -1}
    if pv["cycle"]:
        cyc = pv["cycle"] * 100
        out.update(scene_pos=int((time.time() - pv["t0"]) * 1000 % cyc * 1000 / cyc), scene_cycle_ms=cyc)
    return out


def scene_line(x):
    return f"scene={x['name']}|{x['cycle']}|{1 if x['show'] else 0}|{x['layers']}\n"


def groupnames_line(p, scenes):
    used = set()
    for x in scenes:
        for lt in filter(None, x["layers"].split(";")):
            g = to_int(lt.split(",")[2], 255)
            if g != 255 and g < len(p["groups"]):
                used.add(g)
    return "groupnames=" + ",".join(f"{g}:{p['groups'][g]['name']}" for g in sorted(used)) + "\n"


def parse_share(text):
    """Tekst van een export -> (scene-velden, {idx: naam}, show-regels)."""
    scs, gmap, shows = [], {}, []
    for l in text.replace("\r", "").split("\n"):
        l = l.strip()
        if l.startswith("scene="):
            scs.append((l[6:].split("|") + ["", "", "", ""])[:4])
        elif l.startswith("groupnames="):
            for part in filter(None, l[11:].split(",")):
                k, _, n = part.partition(":")
                gmap[to_int(k, -1)] = n
        elif l.startswith("show="):
            shows.append(l[5:])
    return scs, gmap, shows


def import_scene(p, f, gmap):
    """Groepen op naam koppelen; onbekend -> alle leds."""
    names = {g["name"]: i for i, g in enumerate(p["groups"])}
    ls = []
    for lt in filter(None, f[3].split(";")):
        v = lt.split(",")
        if len(v) > 2:
            g = to_int(v[2], 255)
            v[2] = "255" if g == 255 else str(names.get(gmap.get(g, ""), 255))
        ls.append(",".join(v))
    return {"name": clean_name(f[0], 17, "Scene"), "cycle": clamp(to_int(f[1]), 0, 36000),
            "show": to_int(f[2]) != 0, "layers": layers_clean(";".join(ls))}


_EXTRA = {"mod": None, "mtime": None}


def extra_handle(handler, method):
    """web/devmock_extra.py (als die er is) mag elk verzoek eerst afhandelen; herladen bij wijziging."""
    fn = os.path.join(HERE, "devmock_extra.py")
    try:
        mt = os.path.getmtime(fn)
    except OSError:
        return False
    try:
        if _EXTRA["mtime"] != mt:
            _EXTRA["mtime"] = mt                   # ook bij een fout: pas opnieuw proberen na een wijziging
            import importlib
            if HERE not in sys.path:
                sys.path.insert(0, HERE)
            if _EXTRA["mod"] is None or "devmock_extra" not in sys.modules:
                _EXTRA["mod"] = importlib.import_module("devmock_extra")
            else:
                _EXTRA["mod"] = importlib.reload(_EXTRA["mod"])
            print("devmock_extra geladen")
        if _EXTRA["mod"] is None:
            return False
        return bool(_EXTRA["mod"].handle(handler, method, urlparse(handler.path).path, handler._args(), handler._body()))
    except Exception:
        traceback.print_exc()
        return False


class H(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a, **kw):
        super().__init__(*a, directory=HERE, **kw)

    def _send(self, code, body, ctype="text/plain", headers=None):
        if isinstance(body, dict) and urlparse(self.path).path == "/api/status" and "leds" in body:
            with State.lock:
                body = dict(body, **preview_fields())
        if isinstance(body, (dict, list)):
            body, ctype = json.dumps(body), "application/json"
        data = body.encode() if isinstance(body, str) else body
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        for k, v in (headers or {}).items():
            self.send_header(k, v)
        self.end_headers()
        self.wfile.write(data)

    FAVS = []

    def _opts(self):
        q = {k: v[0] for k, v in parse_qs(urlparse(self.path).query, keep_blank_values=True).items()}
        return q

    def _route(self):
        return urlparse(self.path).path

    def _body(self):
        if not hasattr(self, "_raw"):
            n = int(self.headers.get("Content-Length") or 0)
            self._raw = self.rfile.read(n) if n else b""
        return self._raw

    def _args(self):
        """Query-string plus x-www-form-urlencoded body, zoals server.arg() op de ESP."""
        a = self._opts()
        if "application/x-www-form-urlencoded" in (self.headers.get("Content-Type") or ""):
            body = self._body().decode("utf-8", "replace")
            a.update({k: v[0] for k, v in parse_qs(body, keep_blank_values=True).items()})
        return a

    def _status(self):
        p = State.p()
        SH, sc = p.get("shows", []), State.cur_scene
        sched = State.sched
        slot = -1
        # Tijdvakken werken zodra de klok bekend is (mock: altijd), ook zonder tijdschema;
        # schema aan en buiten de tijden: alles uit, ook geen tijdvak
        sleeping = sched["on"] and (sched["start"] == sched["end"] or not in_slot(MOCK_TIME, sched["start"], sched["end"]))
        if not sleeping:
            slot = next((k for k, x in enumerate(p.get("slots", [])) if in_slot(MOCK_TIME, x["from"], x["to"])), -1)
        slot_show = p["slots"][slot]["show"] if slot >= 0 else State.cur_show
        show = SH[slot_show] if 0 <= slot_show < len(SH) else None
        mode = MODE_SHOW if slot >= 0 else State.mode
        out = {"leds": p["leds"], "mode": mode, "bright": 115, "map": "test",
               "wifi": "test", "ip": "127.0.0.1", "speed": 100, "hue": 0, "show_s": 60,
               "sched": sched["on"], "sched_on": sched["start"], "sched_off": sched["end"], "newyear": sched["ny"],
               "show_list": "", "play": 12 if mode == MODE_SHOW else mode, "play_fav": -1, "play_ms": 21000,
               "show_pos": 0, "show_count": 0, "show_left_ms": -1, "show_item_ms": 0, "ny_active": False,
               "show": slot_show if show else -1, "show_name": show["name"] if show else "", "show_seq": "",
               "show_custom": False, "show_rand": bool(show and show["rand"]), "slot": slot,
               "time": MOCK_TIME, "time_ok": True, "sleeping": sleeping, "fav": -1,
               "profile": p["name"], "roles": roles_present(p), "scene": sc,
               "scene_name": p["scenes"][sc]["name"] if 0 <= sc < len(p["scenes"]) else "",
               "startup": p.get("startup", -1)}
        if mode == 254:                                 # testpatroon (/api/testpattern, bij opstarten)
            out["mode_name"] = "testpatroon"
        out.update(preview=False, scene_pos=-1, scene_cycle_ms=0)
        if mode == MODE_SCENE and 0 <= sc < len(p["scenes"]) and p["scenes"][sc]["cycle"]:
            cyc = p["scenes"][sc]["cycle"] * 100
            out.update(scene_pos=int((time.time() - State.scene_t0) * 1000 % cyc * 1000 / cyc), scene_cycle_ms=cyc)
        if mode == MODE_SHOW and show:
            items = [(to_int(k), to_int(v)) for k, _, v in (x.partition(":") for x in show["items"].split(",") if x)]
            out["show_seq"] = ",".join(str(k) for k, _ in items)
            out["show_count"] = len(items)
            if items:
                durs = [(v or show["secs"]) * 1000 for _, v in items]
                t = (time.time() - State.show_t0) * 1000 % sum(durs)
                pos = 0
                while t >= durs[pos]:
                    t -= durs[pos]
                    pos += 1
                k = items[pos][0]
                out.update(show_pos=pos + 1, show_item_ms=durs[pos], show_left_ms=int(durs[pos] - t), play_ms=int(t))
                if k >= 140:
                    out.update(play=MODE_SCENE, scene=k - 140, scene_name=p["scenes"][k - 140]["name"] if k - 140 < len(p["scenes"]) else "")
                elif k >= 100:
                    f = next((f for f in H.FAVS if f["i"] == k - 100), None)
                    out.update(play=f["m"] if f else 6, play_fav=k - 100)
                else:
                    out["play"] = k
        out.update(preview_fields())
        return out

    # ---- profielen / groepen / scenes
    def _design_api(self, method):
        r, a = self._route(), self._args()
        with State.lock:
            if method == "GET" and r == "/api/design":
                return design_json()
            if method == "POST" and r == "/api/startup":   # bij opstarten: -1, 0..109, 140+ scène, 160+ demo, 180+ show
                p = State.p()
                k = to_int(a.get("key"), -2)
                if k < -1 or k >= 188 or 110 <= k < 140 or 156 <= k < 160 or 172 <= k < 180:
                    raise ApiError(400, "onbekende sleutel")
                base = 180 if k >= 180 else 160 if k >= 160 else 140 if k >= 140 else 0
                n = {140: len(p["scenes"]), 160: len(design_json().get("progs", [])), 180: len(p.get("shows", []))}
                if base and k - base >= n[base]:
                    raise ApiError(404, "bestaat niet in dit ontwerp")
                p["startup"] = k
                print("bij opstarten:", k)
                return design_json()
            if method == "GET" and r == "/api/profiles":
                return profiles_json()
            if method == "GET" and r == "/api/profile/export":
                i = to_int(a["i"]) if "i" in a else State.active
                if i not in State.profiles:
                    raise ApiError(404, "bestaat niet")
                fn = clean_name(State.profiles[i]["name"], 25, "profiel")
                return ("text", profile_text(i), {"Content-Disposition": f'attachment; filename="profiel-{fn}.txt"'})
            if method == "POST" and r == "/api/profile/new":
                slot = free_slot()
                leds = to_int(a.get("leds"))
                pin = to_int(a["pin"], -1) if "pin" in a else State.p()["pin"]
                check_leds_pin(leds, pin)
                p = {"name": clean_name(a.get("name"), 25, "Nieuw ontwerp"), "leds": leds, "pin": pin,
                     "have_map": False, "groups": [], "scenes": [], "shows": [], "slots": []}
                if "copy" in a:
                    src = State.profiles.get(to_int(a["copy"], -1))
                    if src and src["leds"] == leds:
                        cp = parse_profile(profile_text(to_int(a["copy"])))
                        p.update(have_map=cp["have_map"], groups=cp["groups"], scenes=cp["scenes"],
                                 shows=cp["shows"], slots=cp["slots"])
                State.profiles[slot] = p
                if "activate" in a:
                    State.active, State.cur_scene = slot, -1
                return profiles_json()
            if method == "POST" and r == "/api/profile/activate":
                i = to_int(a.get("i"), -1)
                if i not in State.profiles:
                    raise ApiError(400, f"profiel {i} bestaat niet")
                State.active, State.cur_scene = i, -1
                State.cur_show, State.show_t0 = (0 if State.p().get("shows") else -1), time.time()
                if State.mode == MODE_SCENE:
                    State.mode = 6
                return profiles_json()
            if method == "POST" and r == "/api/profile/edit":
                p = State.p()
                leds = to_int(a["leds"], -1) if "leds" in a else p["leds"]
                pin = to_int(a["pin"], -1) if "pin" in a else p["pin"]
                check_leds_pin(leds, pin)
                if "name" in a:
                    p["name"] = clean_name(a["name"], 25, p["name"])
                if leds != p["leds"]:
                    p["have_map"] = False
                    for g in p["groups"]:
                        g["set"] = {i for i in g["set"] if i < leds}
                p["leds"], p["pin"] = leds, pin
                return design_json()
            if method == "DELETE" and r == "/api/profile":
                i = to_int(a.get("i"), -1)
                if i == State.active:
                    raise ApiError(400, "het actieve profiel kan niet weg")
                if i not in State.profiles:
                    raise ApiError(404, "bestaat niet")
                del State.profiles[i]
                return profiles_json()
            if method == "POST" and r == "/api/profile/import":
                p = parse_profile(self._body().decode("utf-8", "replace"))
                State.profiles[free_slot()] = p
                return profiles_json()

            p = State.p()
            G, S = p["groups"], p["scenes"]
            if method == "POST" and r == "/api/group":
                i = to_int(a["i"], -1) if "i" in a else -1
                par = None
                if "parent" in a:
                    par = to_int(a["parent"], -1) if a["parent"].strip() else -1
                    if not 0 <= par < 255:
                        par = -1
                    is_new = not 0 <= i < len(G)
                    if par >= 0:
                        if par >= len(G) or (not is_new and par == i):
                            raise ApiError(400, "die groep bestaat niet")
                        if G[par].get("parent", -1) >= 0:
                            raise ApiError(400, "die groep valt zelf al onder een andere groep")
                        if not is_new and any(c.get("parent", -1) == i for c in G):
                            raise ApiError(400, "deze groep heeft zelf onderdelen en kan nergens onder vallen")
                if not 0 <= i < len(G):
                    if len(G) >= MAX_GROUPS:
                        raise ApiError(400, f"maximaal {MAX_GROUPS} groepen")
                    G.append(new_group("Groep", 0, "", "", p["leds"]))
                    i = len(G) - 1
                g = G[i]
                if "name" in a:
                    g["name"] = clean_name(a["name"], 17, "Groep")
                if "roles" in a:
                    g["roles"] = roles_from_text(a["roles"])
                if "color" in a:
                    c = a["color"].replace("#", "").lower()
                    g["color"] = c if len(c) == 6 and all(ch in "0123456789abcdef" for ch in c) else ""
                if "leds" in a and not any(c.get("parent", -1) == i for c in G):
                    g["set"] = parse_ranges(a["leds"], p["leds"])
                if par is not None:
                    g["parent"] = par
                fix_parents(G)
                return design_json()
            if method == "DELETE" and r == "/api/group":
                i = to_int(a.get("i"), -1)
                if not 0 <= i < len(G):
                    raise ApiError(404, "bestaat niet")
                del G[i]
                remap_parents(G, {k: (-1 if k == i else k - 1) for k in range(i, len(G) + 1)})
                fix_parents(G)
                for sc in S:                       # lagen naar deze groep -> alle leds, hogere schuiven op
                    ls = []
                    for lt in filter(None, sc["layers"].split(";")):
                        v = lt.split(",")
                        lg = to_int(v[2])
                        v[2] = "255" if lg == i else (str(lg - 1) if lg != 255 and lg > i else v[2])
                        ls.append(",".join(v))
                    sc["layers"] = ";".join(ls)
                return design_json()
            if method == "POST" and r == "/api/group/move":
                i = to_int(a.get("i"), -1)
                j = i + to_int(a.get("d"))
                if 0 <= i < len(G) and 0 <= j < len(G):
                    G[i], G[j] = G[j], G[i]
                    remap_parents(G, {i: j, j: i})
                    fix_parents(G)
                    for sc in S:
                        ls = []
                        for lt in filter(None, sc["layers"].split(";")):
                            v = lt.split(",")
                            lg = to_int(v[2])
                            v[2] = str(j if lg == i else i if lg == j else lg)
                            ls.append(",".join(v))
                        sc["layers"] = ";".join(ls)
                return design_json()
            if method == "POST" and r == "/api/highlight":
                if "stop" in a:
                    print("highlight: stop")
                else:
                    print(f"highlight: {a.get('leds', '')} ({clamp(to_int(a.get('s'), 20), 1, 300)} s)")
                return ("text", "ok", None)
            if method == "POST" and r == "/api/scene":
                i = to_int(a["i"], -1) if "i" in a else -1
                if not 0 <= i < len(S):
                    if len(S) >= MAX_SCENES:
                        raise ApiError(400, f"maximaal {MAX_SCENES} scenes")
                    S.append({"name": "Scene", "cycle": 0, "show": False, "layers": ""})
                    i = len(S) - 1
                sc = S[i]
                if "name" in a:
                    sc["name"] = clean_name(a["name"], 17, "Scene")
                if "cycle" in a:
                    sc["cycle"] = clamp(to_int(a["cycle"]), 0, 36000)
                if "show" in a:
                    sc["show"] = to_int(a["show"]) != 0
                if "layers" in a:
                    sc["layers"] = layers_clean(a["layers"])
                return design_json()
            if method == "DELETE" and r == "/api/scene":
                i = to_int(a.get("i"), -1)
                if not 0 <= i < len(S):
                    raise ApiError(404, "bestaat niet")
                del S[i]
                startup_removed(p, 140, MAX_SCENES, i)
                for sh in p.get("shows", []):
                    its = []
                    for part in filter(None, sh["items"].split(",")):
                        k, _, sec = part.partition(":")
                        k = to_int(k)
                        if k == 140 + i:
                            continue
                        its.append(f"{k - 1 if k > 140 + i and k < 156 else k}:{sec}")
                    sh["items"] = ",".join(its)
                if State.cur_scene == i:
                    State.cur_scene = -1
                    if State.mode == MODE_SCENE:
                        State.mode = 6
                elif State.cur_scene > i:
                    State.cur_scene -= 1
                return design_json()
            if method == "POST" and r == "/api/palette":
                i = to_int(a.get("i"), -1)
                if not 8 <= i <= 11:
                    raise ApiError(400, "eigen paletten zijn nummer 8..11")
                cols = palette_colors(a.get("colors", ""))
                pl = p.setdefault("palettes", empty_palettes())
                pl[i - 8] = {"name": clean_name(a.get("name"), 17, "Palet") if cols else "", "colors": cols}
                print(f"palet {i}: {pl[i - 8]}")
                return design_json()
            if method == "POST" and r == "/api/scene/preview":
                if "stop" in a:
                    stop_preview()
                    return ("text", "ok", None)
                now = time.time()
                cyc, lay = clamp(to_int(a.get("cycle")), 0, 36000), layers_clean(a.get("layers", ""))
                pv = State.preview
                if pv is None:
                    pv = State.preview = {"prev": (State.mode, State.cur_scene), "t0": now}
                elif pv.get("cycle") != cyc:
                    pv["t0"] = now
                pv.update(cycle=cyc, layers=lay, last=now)
                print(f"voorbeeld: cyclus {cyc / 10} s, {len(lay.split(';')) if lay else 0} lagen")
                return ("text", "ok", None)
            if method == "GET" and r == "/api/scene/export":
                i = to_int(a.get("i"), -1)
                if not 0 <= i < len(S):
                    raise ApiError(404, "bestaat niet")
                fn = clean_name(S[i]["name"], 17, "scene")
                return ("text", scene_line(S[i]) + groupnames_line(p, [S[i]]),
                        {"Content-Disposition": f'attachment; filename="scene-{fn}.txt"'})
            if method == "POST" and r == "/api/scene/import":
                scs, gmap, _ = parse_share(self._body().decode("utf-8", "replace"))
                if not scs:
                    raise ApiError(400, "geen scene= gevonden")
                if len(S) + len(scs) > MAX_SCENES:
                    raise ApiError(400, f"maximaal {MAX_SCENES} scenes")
                for x in scs:
                    S.append(import_scene(p, x, gmap))
                return design_json()
            if method == "POST" and r == "/api/scene/play":
                i = to_int(a.get("i"), -1)
                if not 0 <= i < len(S):
                    raise ApiError(404, "bestaat niet")
                stop_preview(restore=False)
                State.cur_scene, State.mode, State.scene_t0 = i, MODE_SCENE, time.time()
                return self._status()

            SH = p.setdefault("shows", [])
            if method == "POST" and r == "/api/showdef":
                i = to_int(a["i"], -1) if "i" in a else -1
                secs = to_int(a.get("secs"), 60)
                if not 5 <= secs <= 3600:
                    raise ApiError(400, "seconden per onderdeel: 5..3600")
                if not 0 <= i < len(SH):
                    if len(SH) >= MAX_SHOWS:
                        raise ApiError(400, f"maximaal {MAX_SHOWS} shows")
                    SH.append({"name": "Show", "secs": 60, "rand": False, "trans": 0, "fade": 10, "items": ""})
                    i = len(SH) - 1
                sh = SH[i]
                if "name" in a:
                    sh["name"] = clean_name(a["name"], 17, "Show")
                sh["secs"] = secs
                if "rand" in a:
                    sh["rand"] = to_int(a["rand"]) != 0
                if "trans" in a:
                    sh["trans"] = clamp(to_int(a["trans"]), 0, 2)
                if "fade" in a:
                    sh["fade"] = clamp(to_int(a["fade"], 10), 1, 100)
                if "items" in a:
                    sh["items"] = items_clean(a["items"], p, H.FAVS)
                print(f"showdef {i}: {sh}")
                return design_json()
            if method == "DELETE" and r == "/api/showdef":
                i = to_int(a.get("i"), -1)
                if not 0 <= i < len(SH):
                    raise ApiError(404, "bestaat niet")
                del SH[i]
                startup_removed(p, 180, MAX_SHOWS, i)
                p["slots"] = [dict(x, show=x["show"] - (x["show"] > i)) for x in p.get("slots", []) if x["show"] != i]
                if State.cur_show == i:
                    State.cur_show = 0 if SH else -1
                elif State.cur_show > i:
                    State.cur_show -= 1
                return design_json()
            if method == "GET" and r == "/api/showdef/export":
                i = to_int(a.get("i"), -1)
                if not 0 <= i < len(SH):
                    raise ApiError(404, "bestaat niet")
                sh, used, its = SH[i], [], []
                for part in filter(None, sh["items"].split(",")):
                    k, _, sec = part.partition(":")
                    k = to_int(k, -1)
                    if 100 <= k < 132:
                        continue                         # favorieten vallen weg
                    if 140 <= k < 156 and k - 140 < len(S):
                        if k - 140 not in used:
                            used.append(k - 140)
                        k = 140 + used.index(k - 140)
                    its.append(f"{k}:{sec or 0}")
                scs = [S[j] for j in used]
                txt = (f"show={sh['name']}|{sh['secs']}|{1 if sh['rand'] else 0}|{sh['trans']}|{sh['fade']}|{','.join(its)}\n"
                       + "".join(scene_line(x) for x in scs) + groupnames_line(p, scs))
                fn = clean_name(sh["name"], 17, "show")
                return ("text", txt, {"Content-Disposition": f'attachment; filename="show-{fn}.txt"'})
            if method == "POST" and r == "/api/showdef/import":
                scs, gmap, shows = parse_share(self._body().decode("utf-8", "replace"))
                if not shows:
                    raise ApiError(400, "geen show= gevonden")
                if len(SH) >= MAX_SHOWS:
                    raise ApiError(400, f"maximaal {MAX_SHOWS} shows")
                if len(S) + len(scs) > MAX_SCENES:
                    raise ApiError(400, f"maximaal {MAX_SCENES} scenes")
                base = len(S)
                for x in scs:
                    S.append(import_scene(p, x, gmap))
                f = (shows[0].split("|") + [""] * 6)[:6]
                its = []
                for part in filter(None, f[5].split(",")):
                    k, _, sec = part.partition(":")
                    k = to_int(k, -1)
                    if 140 <= k < 156:
                        if k - 140 >= len(scs):
                            continue
                        k = 140 + base + (k - 140)
                    its.append(f"{k}:{sec or 0}")
                SH.append({"name": clean_name(f[0], 17, "Show"), "secs": clamp(to_int(f[1], 60), 5, 3600),
                           "rand": to_int(f[2]) != 0, "trans": clamp(to_int(f[3]), 0, 2),
                           "fade": clamp(to_int(f[4], 10), 1, 100), "items": items_clean(",".join(its), p, H.FAVS)})
                return design_json()
            if method == "POST" and r == "/api/showdef/play":
                i = to_int(a.get("i"), -1)
                if not 0 <= i < len(SH):
                    raise ApiError(404, "bestaat niet")
                stop_preview(restore=False)
                State.cur_show, State.mode, State.show_t0 = i, MODE_SHOW, time.time()
                return self._status()
            if method == "POST" and r == "/api/slots":
                p["slots"] = parse_slots(a.get("slots", ""), len(SH))
                print("slots:", slots_text(p["slots"]))
                return design_json()
            if method == "POST" and r == "/api/schedule":
                sc = State.sched
                if "on" in a:
                    sc["on"] = to_int(a["on"]) != 0
                if "ny" in a:
                    sc["ny"] = to_int(a["ny"]) != 0
                for k in ("start", "end"):
                    if len(a.get(k, "")) == 5:
                        sc[k] = a[k]
                return self._status()
        return None

    def _try_design(self, method):
        try:
            res = self._design_api(method)
        except ApiError as e:
            self._send(e.code, e.msg)
            return True
        if res is None:
            return False
        if isinstance(res, tuple):
            self._send(200, res[1], "text/plain", res[2])
        else:
            self._send(200, res)
        return True

    def do_DELETE(self):
        if extra_handle(self, "DELETE"):
            return
        if not self._try_design("DELETE"):
            self._send(404, "niet gevonden")

    def do_GET(self):
        if extra_handle(self, "GET"):
            return
        if self._try_design("GET"):
            return
        if self.path.startswith("/api/opts"):
            return self._send(200, json.dumps({"m": int(self._opts().get("m", 0)), "set": 0, "v": [0] * 12}), "application/json")
        if self.path.startswith("/api/debug"):
            import random
            d = {"chip": "ESP32-C3 rev 4, 1 kern(en)", "cpu_mhz": 160, "flash_mb": "4.0", "flash_mhz": 80, "mac": "AA:BB:CC:DD:EE:FF",
                 "temp_c": 43.5, "reset": "herstart (software/update)", "uptime_s": 4567, "heap_total": 290000,
                 "heap_free": 190000 + random.randint(-3000, 3000), "heap_min": 170000, "heap_block": 110000, "stack_free": 5200,
                 "sketch": 1250503, "sketch_free": 1966080, "nvs_used": 120, "nvs_total": 630, "opts_saved": 8, "favs": 12, "favs_max": 32,
                 "partitions": [["nvs", 36864, 20480], ["otadata", 57344, 8192], ["app0", 65536, 1966080], ["app1", 2031616, 1966080],
                                ["spiffs", 3997696, 131072], ["coredump", 4128768, 65536]],
                 "fw": "2026.11.27 (gebouwd test)", "core": "3.3.12", "idf": "v5.5", "page_index": 12000, "page_scan": 5949,
                 "ssid": "testnet", "rssi": -66 + random.randint(-4, 4), "channel": 1, "ip": "192.168.178.45", "gateway": "192.168.178.1",
                 "dns": "192.168.178.1", "subnet": "255.255.255.0", "hostname": "ropelight-studio.local", "txpower_dbm": "19.5",
                 "wifi_connects": 1, "wifi_last_reason": 0, "ap_active": False, "ap_clients": 0, "fps": 30 + random.randint(-5, 5),
                 "show_us": 16300, "anim_us": 5200, "max_gap_ms": 64, "amps": round(1.2 + random.random(), 2), "amps_max": "23.5",
                 "leds": State.p()["leds"], "bright": 115, "find_led": -1, "map": "ledmap.h", "wheel1": [203, 205, 43], "wheel2": [49, 212, 42],
                 "belly": [161, 108, 201], "face": [150, 60], "nb_avg": "3.10", "nb_lonely": 0, "time_ok": True, "time": "27-11-2026 21:30:00",
                 "ntp_ago_s": 1200, "tz": "CET-1CEST (Nederland)", "sched": False, "sleeping": False}
            return self._send(200, json.dumps(d), "application/json")
        if self.path.startswith("/api/log"):
            import time as _t
            return self._send(200, f"{int(_t.time())}\n[  123.4] mode 22 (show)\n[  124.0] show: vuurrad\n")
        if self.path.startswith("/api/favs"):
            return self._send(200, json.dumps(H.FAVS), "application/json")
        if self.path.startswith("/api/status"):
            with State.lock:
                return self._send(200, self._status())
        if self.path.startswith("/api/map"):
            pts = map_points(State.p()["leds"])
            return self._send(200, "".join(f"{x} {y}\n" for x, y in pts))
        if self.path.startswith("/api/pixels"):
            # nep-animatie: veeg van links naar rechts, zoals modus 3
            import colorsys
            import time
            pos = map_points(State.p()["leds"])
            head = (time.time() * 128) % 256
            out = bytearray()
            for x, y in pos:
                dist = (head - x) % 256
                v = max(0.0, 1 - dist / 60) if dist < 60 else 0.0
                r, g, b = colorsys.hsv_to_rgb((x / 256 + time.time() / 4) % 1, 1, v)
                out += bytes((int(r * 255), int(g * 255), int(b * 255)))
            return self._send(200, bytes(out), "application/octet-stream")
        if self.path.startswith("/video") and VIDEO:
            self.path = "/__video__"
            size = os.path.getsize(VIDEO)
            rng = self.headers.get("Range")
            start, end = 0, size - 1
            if rng:
                a, b = rng.replace("bytes=", "").split("-")
                start = int(a)
                end = int(b) if b else size - 1
            with open(VIDEO, "rb") as f:
                f.seek(start)
                data = f.read(end - start + 1)
            self.send_response(206 if rng else 200)
            self.send_header("Content-Type", "video/mp4")
            self.send_header("Accept-Ranges", "bytes")
            self.send_header("Content-Length", str(len(data)))
            if rng:
                self.send_header("Content-Range", f"bytes {start}-{end}/{size}")
            self.end_headers()
            self.wfile.write(data)
            return
        return super().do_GET()

    def do_POST(self):
        if extra_handle(self, "POST"):
            return
        body = self._body()
        if self._try_design("POST"):
            return
        q = self._args()
        if self.path.startswith("/api/opts"):
            print("opts", q)
            return self._send(200, json.dumps({"m": int(q.get("m", 0)), "set": 0, "v": [0] * 12}), "application/json")
        if self.path.startswith("/api/fav/save"):
            H.FAVS.append({"i": len(H.FAVS), "m": int(q["m"]), "name": q.get("name", "fav"), "show": False})
            return self._send(200, json.dumps(H.FAVS), "application/json")
        if self.path.startswith("/api/fav/"):
            return self._send(200, json.dumps(H.FAVS), "application/json")
        if self.path.startswith("/api/map/start"):
            return self._send(200, "{}", "application/json")
        if self.path.startswith("/api/testpattern"):    # testpatroon (modus 254) tot er iets anders gekozen wordt
            State.mode = 254
            return self._send(200, "ok")
        if self.path.startswith("/api/mode"):
            if "m" in q:
                State.mode = to_int(q["m"], State.mode)
            return self._send(200, "{}", "application/json")
        if self.path.startswith("/api/map"):
            with open(os.path.join(HERE, "received_map.txt"), "wb") as f:
                f.write(body)
            print(f"map ontvangen: {body.count(b'\n')} regels")
            return self._send(200, "ok")
        return self._send(404, "niet gevonden")


if __name__ == "__main__":
    print(f"http://localhost:{PORT}/")
    http.server.ThreadingHTTPServer(("127.0.0.1", PORT), H).serve_forever()
