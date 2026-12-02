"""Extra nep-endpoints voor web/devserver.py (stroomlimiet, volledige back-up, wachtwoord, kaart aanpassen,
firmware-update). devserver.py roept handle(...) aan voor zijn eigen routes; True = afgehandeld.

handler is de BaseHTTPRequestHandler (devserver.H) en heeft _send(code, body, ctype). Waar het kan, pakken
we de staat van devserver zelf (module __main__: State, map_points), zodat ook GET /api/status en GET /api/map
de nieuwe velden en de verplaatste/gedraaide leds laten zien. Lukt dat niet, dan vallen we terug (False).
"""
import random
import sys
import time
from urllib.parse import urlparse, parse_qs

POWER = {"max_ma": 0}
AUTH = {"pass": ""}
BACKUP = {"text": None}
MAP = {"ops": [], "led": {}}          # transformaties in volgorde, daarna losse leds {i: (x, y)}
DOWN_UNTIL = [0.0]
LIVE = {"flash": False, "flash_hz": 8, "blackout": False, "xf_mix": -1, "xf_to": -1}   # live-knoppen (live.h)
IMAGES = {}                           # afbeelding per ontwerp (/api/image)
RAW = {}                            # ruwe profieltekst per ontwerp (simulatie)                    # nep-herstart na een firmware-update


def _dev():
    m = sys.modules.get("__main__")
    return m if m is not None and hasattr(m, "State") and hasattr(m, "map_points") else None


def _power_fields(leds):
    raw = round(0.6 * leds / 1000 + 1.2 + random.random(), 2)     # rust + wat animatie
    lim = POWER["max_ma"] > 0 and raw * 1000 > POWER["max_ma"]
    return {"amps": round(POWER["max_ma"] / 1000, 2) if lim else raw, "max_ma": POWER["max_ma"], "limited": lim,
            "auth": bool(AUTH["pass"]), "preview": False}


def _status(handler):
    dev = _dev()
    if dev is not None:
        try:
            with dev.State.lock:
                s = handler._status()
            s.update(_power_fields(s.get("leds", 516)))
            s.update(_progmock().status_fields(dev))      # demo's (devmock_progs.py)
            _peek_fields(dev, s)
            s.update(LIVE)
            return s
        except Exception:
            pass
    s = {"leds": 516}
    s.update(_power_fields(516))
    return s


def _transform(x, y, op):
    if op == "flipx":
        return 255 - x, y
    if op == "flipy":
        return x, 255 - y
    if op == "rot90":            # rechtsom (y omlaag): (x, y) -> (255 - y, x)
        return 255 - y, x
    return y, 255 - x            # rot270


def _points(dev):
    pts = [tuple(p) for p in dev.map_points(dev.State.p()["leds"])]
    for op in MAP["ops"]:
        pts = [_transform(x, y, op) for x, y in pts]
    for i, xy in MAP["led"].items():
        if 0 <= i < len(pts):
            pts[i] = xy
    return pts


def _progmock():
    """devmock_progs.py, herladen als het bestand wijzigt (net als dit bestand)."""
    import importlib
    import os
    fn = os.path.join(os.path.dirname(os.path.abspath(__file__)), "devmock_progs.py")
    mt = os.path.getmtime(fn)
    mod = sys.modules.get("devmock_progs")
    if mod is None:
        mod = importlib.import_module("devmock_progs")
    elif getattr(mod, "_MTIME", None) != mt:
        mod = importlib.reload(mod)
    mod._MTIME = mt
    return mod


def _int(v, lo, hi):
    try:
        n = int(v)
    except (TypeError, ValueError):
        return None
    return n if lo <= n <= hi else None


# "even tonen" (?peek=sec op mode/scene/showdef/prog-play): na de tijd of /api/peek/stop terug naar wat er was
PEEK = {}


def _peek_restore(dev):
    if not PEEK:
        return
    dev.State.mode, dev.State.cur_show = PEEK["mode"], PEEK["show"]
    PEEK.clear()


def _peek_fields(dev, s):
    if not PEEK:
        return
    if PEEK["until"] and time.time() > PEEK["until"]:
        _peek_restore(dev)
        return
    s.update(peek_left=int(PEEK["until"] - time.time()) if PEEK["until"] else -1, peek_back=PEEK["back"], peek_pos=PEEK["pos"],
             peek_what=PEEK["what"])


def handle(handler, method, path, params, body):
    path = urlparse(path).path
    params = dict(params or {})
    if not params:                                   # voor de zekerheid zelf query + form-body lezen
        params = {k: v[0] for k, v in parse_qs(urlparse(handler.path).query, keep_blank_values=True).items()}
        if isinstance(body, (bytes, str)) and "x-www-form-urlencoded" in (handler.headers.get("Content-Type") or ""):
            raw = body.decode("utf-8", "replace") if isinstance(body, bytes) else body
            params.update({k: v[0] for k, v in parse_qs(raw, keep_blank_values=True).items()})
    text = body.decode("utf-8", "replace") if isinstance(body, bytes) else (body or "")

    # nep-herstart: even onbereikbaar
    if time.time() < DOWN_UNTIL[0]:
        handler._send(503, "herstarten")
        return True

    if method == "GET" and path == "/api/status":
        handler._send(200, _status(handler))
        return True

    if path == "/api/image":                         # afbeelding per ontwerp (firmware: image.h), in het geheugen
        i = params.get("i", "a")
        if method == "DELETE":
            IMAGES.pop(i, None)
        elif method == "POST":
            off, size = _int(params.get("off"), 0, 1 << 20) or 0, _int(params.get("size"), 0, 1 << 20) or 0
            part = bytes.fromhex(text.strip())
            if not off and size > 24576:
                handler._send(413, "te groot: max 24576 bytes")
                return True
            buf = (b"" if not off else IMAGES.get(i + ".tmp", b"")) + part
            IMAGES[i + ".tmp"] = buf
            if len(buf) < size:
                handler._send(200, {"got": len(buf)})
                return True
            IMAGES[i] = IMAGES.pop(i + ".tmp")
        elif "raw" in params:
            if i not in IMAGES:
                handler._send(404, "geen afbeelding")
            else:
                handler._send(200, IMAGES[i], "application/octet-stream")
            return True
        b = IMAGES.get(i)
        j = {"has": b is not None, "max": 24576}
        if b:
            j.update(size=len(b), leds=b[4] | b[5] << 8, frames=b[6] | b[7] << 8, colors=b[8] | b[9] << 8)
        handler._send(200, j)
        return True

    if method == "POST" and path == "/api/live":           # flitsen / zwart (live.h)
        if "hz" in params:
            LIVE["flash_hz"] = _int(params.get("hz"), 1, 25) or 8
        if "flash" in params:
            LIVE["flash"] = params.get("flash") not in ("0", "")
        if "blackout" in params:
            LIVE["blackout"] = (not LIVE["blackout"]) if params.get("blackout") == "t" else params.get("blackout") not in ("0", "")
        handler._send(200, _status(handler))
        return True
    if method == "POST" and path == "/api/xfade":          # crossfader (live.h), zonder echt mengen
        mix = _int(params.get("mix", "255"), 0, 255)
        mix = 255 if mix is None else mix
        if LIVE["xf_mix"] < 0 and 0 < mix < 255:
            LIVE["xf_to"] = _int(params.get("to"), 0, 255)
        LIVE["xf_mix"] = mix if 0 < mix < 255 else -1
        if mix in (0, 255):
            LIVE["xf_to"] = -1
        handler._send(200, _status(handler))
        return True
    dev = _dev()
    if dev is not None and method == "POST" and path == "/api/peek/stop":
        _peek_restore(dev)
        handler._send(200, "ok")
        return True
    if dev is not None and method == "POST" and path in ("/api/mode", "/api/scene/play", "/api/showdef/play", "/api/prog/play"):
        if "peek" in params:
            secs = _int(params.get("peek"), 0, 36000) or 0
            if not PEEK:
                with dev.State.lock:
                    s = handler._status()
                PEEK.update(mode=dev.State.mode, show=dev.State.cur_show,
                            back=("Show " + s.get("show_name", "")) if s.get("mode") == 22 else "animatie " + str(s.get("play")),
                            pos=s.get("show_pos", 0) if s.get("mode") == 22 else 0)
            PEEK.update(until=time.time() + secs if secs else 0,
                        what=("animatie " + params.get("m", "")) if path == "/api/mode" else path.split("/")[2] + " " + params.get("i", ""))
        elif PEEK:
            PEEK.clear()                                 # gewoon iets kiezen: even tonen is klaar

    # demo's (blokken): /api/prog*, progs in /api/design, tijdvakken met p<i>, showonderdelen 160+
    if _dev() is not None and _progmock().handle(_dev(), handler, method, path, params, text):
        return True

    if method == "GET" and path == "/api/map" and (MAP["ops"] or MAP["led"]):
        dev = _dev()
        if dev is None:
            return False
        handler._send(200, "".join(f"{x} {y}\n" for x, y in _points(dev)))
        return True

    if method == "POST" and path == "/api/power":
        n = _int(params.get("max_ma"), 0, 60000)
        if n is None:
            handler._send(400, "max_ma moet 0..60000 zijn")
            return True
        POWER["max_ma"] = n
        print(f"stroomlimiet: {n} mA")
        handler._send(200, _status(handler))
        return True

    if path == "/api/backup/full":
        if method == "GET":
            t = BACKUP["text"] or ("bright=115\nspeed=100\nhue=0\nmaxma=%d\n"
                                   "### profiel 0\nname=Kerstman\nleds=516\ngroup=Voorwiel|ff0000|wiel|0-104\n"
                                   "### profiel 1\nname=Test\nleds=100\n" % POWER["max_ma"])
            handler._send(200, t)
        else:
            if "### profiel" not in text:
                handler._send(400, "geen volledige back-up")
                return True
            BACKUP["text"] = text
            print(f"volledige back-up ontvangen: {len(text)} tekens")
            handler._send(200, "ok")
        return True

    # simulatie: instellingen van de kerstman (opties, favorieten) en een niet-actief ontwerp terugschrijven
    if method == "GET" and path == "/api/backup":
        handler._send(200, "# Kerstman back-up devserver\nu8 bright 115\nu16 speed 100\nu16 hue 0\n")
        return True
    # de nep-kerstman bewaart kaart/scènes/demo's niet volledig: ruwe tekst van geïmporteerde/opgeslagen
    # (niet-actieve) ontwerpen apart houden, zodat de simulatie precies het bestand krijgt
    if method == "POST" and path == "/api/profile/import":
        dev = _dev()
        if dev is None:
            return False
        before = set(dev.State.profiles)
        handler._try_design("POST")
        new = set(dev.State.profiles) - before
        if new:
            RAW[min(new)] = text
        return True
    if method == "GET" and path == "/api/profile/export":
        dev = _dev()
        i = _int(params.get("i"), 0, 7)
        if dev is not None and i in RAW and i in dev.State.profiles and i != dev.State.active:
            handler._send(200, RAW[i])
            return True
        return False
    if method == "POST" and path == "/api/profile/save":
        dev = _dev()
        if dev is None:
            return False
        i = _int(params.get("i"), 0, 7)
        with dev.State.lock:
            if i is None or i not in dev.State.profiles:
                handler._send(404, "bestaat niet")
                return True
            if i == dev.State.active:
                handler._send(400, "het actieve ontwerp bewerk je gewoon (niet via save)")
                return True
            try:
                dev.State.profiles[i] = dev.parse_profile(text)
            except Exception as e:
                handler._send(400, f"geen geldig profiel: {e}")
                return True
            RAW[i] = text
            print(f"profiel {i} opgeslagen vanuit de simulatie ({len(text)} tekens)")
            handler._send(200, dev.profiles_json())
        return True

    if method == "POST" and path == "/api/password":
        new = params.get("new", "")
        if len(new) > 32:
            handler._send(400, "wachtwoord te lang (max. 32)")
            return True
        AUTH["pass"] = new
        print("wachtwoord:", "aan" if new else "uit", "(de devserver vraagt er niet om)")
        handler._send(200, "ok")
        return True

    if method == "POST" and path == "/api/map/transform":
        op = params.get("op")
        if op not in ("flipx", "flipy", "rot90", "rot270"):
            handler._send(400, "onbekende op")
            return True
        # Geen design-JSON: die staat in devserver. De pagina laadt daarna zelf /api/map en /api/design.
        MAP["ops"].append(op)
        MAP["led"] = {i: _transform(x, y, op) for i, (x, y) in MAP["led"].items()}
        handler._send(200, {"ok": True})
        return True

    if method == "POST" and path == "/api/map/led":
        i, x, y = _int(params.get("i"), 0, 999), _int(params.get("x"), 0, 255), _int(params.get("y"), 0, 255)
        if None in (i, x, y):
            handler._send(400, "i, x of y klopt niet")
            return True
        MAP["led"][i] = (x, y)
        print(f"led {i} -> {x},{y}")
        handler._send(200, "ok")
        return True

    if method == "POST" and path == "/api/update":
        ctype = handler.headers.get("Content-Type") or ""
        raw = body if isinstance(body, bytes) else text.encode()
        if "multipart/form-data" not in ctype or b'name="firmware"' not in raw:
            handler._send(400, "geen firmware-bestand")
            return True
        print(f"firmware ontvangen: {len(raw)} bytes (nep), 5 s herstarten")
        handler._send(200, "ok, herstarten")
        DOWN_UNTIL[0] = time.time() + 5
        return True

    return False
