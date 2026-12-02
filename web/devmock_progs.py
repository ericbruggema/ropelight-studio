"""Nep-demo's (blokken) voor web/devserver.py, aangeroepen vanuit devmock_extra.py.

- GET /api/design krijgt "progs" (design_json wordt omwikkeld, dus ook alle andere design-antwoorden)
- POST /api/prog (i, name, code) · DELETE /api/prog?i= · POST /api/prog/play (?i= of code=) · POST /api/prog/stop
- GET /api/prog/export?i= · POST /api/prog/import (body tekst)
- POST /api/slots accepteert HH:MM-HH:MM-p3 (in JSON: {"show": -1, "prog": 3})
- showonderdelen 160+i blijven bewaard (items_clean wordt omwikkeld)
- /api/status: prog, prog_name, prog_at (pre-order nummers), prog_info met een nep-voortgang (2 s per blok)
De toestand staat op de devserver-module zelf, zodat hij een herlaadbeurt van dit bestand overleeft.
"""
import json
import time

PROG_KEY = 160
MAX_PROGS = 12
MAX_STMTS = 160
C_WORDS = {"repeat", "forever", "together", "random", "do", "if", "ontap"}
ARGS = {"play": 2, "scene": 2, "fav": 2, "show": 2, "wait": 1, "trans": 1, "color": 2, "uncolor": 1, "fx": 3,
        "bright": 1, "off": 0, "clear": 0, "stop": 0, "set": 2, "add": 2}
PATCH_VER = 2

SEED = ("forever {\nscene 0 20\ntrans 2 1\nrepeat 3 {\ncolor 9 ff0000\nwait 0.5\ncolor 9 ffffff\nwait 0.5\n}\n"
        "clear\nrandom {\nplay 18 30\nplay 26 30\n}\n}")


def parse(code):
    """Vereenvoudigde programs.h-parser: lijst [woord, is_blok] in pre-order, of ValueError('regel N: ...')."""
    toks = []
    for ln, line in enumerate(code.replace("\r", "").split("\n"), 1):
        line = line.split("#", 1)[0]
        for part in line.split(";"):
            toks += [(t, ln) for t in part.replace("{", " { ").replace("}", " } ").split()]
            toks.append((";", ln))
    pos = [0]
    out = []

    def err(ln, msg):
        raise ValueError(f"regel {ln}: {msg}")

    def skip():
        while pos[0] < len(toks) and toks[pos[0]][0] == ";":
            pos[0] += 1

    def block(depth, closing):
        while True:
            skip()
            if pos[0] >= len(toks):
                if closing:
                    err(toks[-1][1] if toks else 1, "'}' ontbreekt")
                return
            t, ln = toks[pos[0]]
            if t == "}":
                if not closing:
                    err(ln, "'}' te veel")
                pos[0] += 1
                return
            stmt(depth)

    def expect_open(t, ln):
        if pos[0] >= len(toks) or toks[pos[0]][0] != "{":
            err(ln, f"na '{t}' hoort een '{{'")
        pos[0] += 1

    def stmt(depth):
        t, ln = toks[pos[0]]
        pos[0] += 1
        w = t.lower()
        if depth > 8:
            err(ln, "te diep genest (max. 8)")
        args = []
        while pos[0] < len(toks) and toks[pos[0]][0] not in (";", "{", "}"):
            args.append(toks[pos[0]][0])
            pos[0] += 1
        out.append([w, w in C_WORDS])
        if w in C_WORDS:
            if w == "ontap" and depth != 1:
                err(ln, "'ontap' mag alleen bovenaan staan")
            expect_open(t, ln)
            block(depth + 1, True)
            if w == "if":
                save = pos[0]
                skip()
                if pos[0] < len(toks) and toks[pos[0]][0].lower() == "else":
                    pos[0] += 1
                    expect_open("else", ln)
                    block(depth + 1, True)
                else:
                    pos[0] = save
        elif w in ARGS:
            plain = [a for a in args if not (w == "play" and "=" in a)]
            if len(plain) < ARGS[w]:
                err(ln, f"'{t}' mist een waarde")
        elif w == "else":
            err(ln, "'else' zonder 'if' ervoor")
        else:
            err(ln, f"onbekend blok '{t}'")

    block(1, False)
    if len(out) > MAX_STMTS:
        raise ValueError(f"te veel blokken (max. {MAX_STMTS})")
    return out


def _store(dev):
    if not hasattr(dev, "_PROGS"):
        dev._PROGS = {0: [{"name": "Kerstverhaal", "code": SEED}]}
        dev._PROGRUN = [None]
    return dev._PROGS.setdefault(dev.State.active, [])


def _patch(dev):
    if getattr(dev, "_prog_patch", 0) == PATCH_VER:
        return
    if not hasattr(dev, "_prog_orig"):
        dev._prog_orig = {"design_json": dev.design_json, "items_clean": dev.items_clean}
    orig = dev._prog_orig

    def design_json():
        d = orig["design_json"]()
        d["progs"] = [{"i": i, "name": x["name"], "code": x["code"]} for i, x in enumerate(_store(dev))]
        return d

    def items_clean(t, p, favs):
        keep = []
        for part in (t or "").split(","):
            k, _, sec = part.partition(":")
            kk = dev.to_int(k, -1)
            if kk >= PROG_KEY:
                if kk - PROG_KEY < len(_store(dev)):
                    keep.append(f"{kk}:{dev.clamp(dev.to_int(sec), 0, 3600)}")
            elif part.strip():
                r = orig["items_clean"](part, p, favs)
                if r:
                    keep.append(r)
        return ",".join(keep[:64])

    dev.design_json = design_json
    dev.items_clean = items_clean
    dev._prog_patch = PATCH_VER


def _name_ok(name):
    return 0 < len(name) <= 16 and "|" not in name and ";" not in name


def _run(dev, i, name, code):
    stm = parse(code)
    leaves = [k for k, (w, c) in enumerate(stm) if not c]
    dev._PROGRUN[0] = {"i": i, "name": name, "leaves": leaves or [0], "t0": time.time(),
                       "loop": any(w == "forever" for w, _ in stm), "n": len(stm)}
    print(f"demo speelt: {name} ({len(stm)} blokken)")


def status_fields(dev):
    _patch(dev)
    _store(dev)
    r = dev._PROGRUN[0]
    if r is None:
        return {"prog": -1, "prog_name": "", "prog_at": [], "prog_info": ""}
    step = int((time.time() - r["t0"]) / 2)
    n = len(r["leaves"])
    if step >= n and not r["loop"]:
        dev._PROGRUN[0] = None
        return {"prog": -1, "prog_name": "", "prog_at": [], "prog_info": ""}
    k = step % n
    return {"prog": r["i"], "prog_name": r["name"], "prog_at": [r["leaves"][k]],
            "prog_info": f"herhaal {step // n % 3 + 1} van 3 · blok {k + 1} van {n}" if r["loop"] else f"blok {k + 1} van {n}"}


def handle(dev, handler, method, path, params, text):
    _patch(dev)
    P = _store(dev)
    send = handler._send

    def design():
        with dev.State.lock:
            return dev.design_json()

    # iets anders kiezen stopt de demo (en laat devserver het verder afhandelen)
    if method == "POST" and path in ("/api/mode", "/api/scene/play", "/api/showdef/play", "/api/fav/play"):
        dev._PROGRUN[0] = None
        return False

    if method == "POST" and path == "/api/prog":
        i = dev.to_int(params.get("i"), -1)
        name, code = (params.get("name") or "").strip(), params.get("code") or ""
        if not _name_ok(name):
            send(400, "naam: 1 tot 16 tekens, zonder | of ;")
            return True
        try:
            parse(code)
        except ValueError as e:
            send(400, str(e))
            return True
        if len(code.replace("\n", ";")) > 2000:
            send(400, "demo te lang (max. 2000 tekens)")
            return True
        if i < 0:
            if len(P) >= MAX_PROGS:
                send(400, f"maximaal {MAX_PROGS} demo's")
                return True
            P.append({"name": name, "code": code})
        elif i < len(P):
            P[i] = {"name": name, "code": code}
        else:
            send(400, "die demo bestaat niet")
            return True
        print(f"demo opgeslagen: {name} ({len(code)} tekens)")
        send(200, design())
        return True

    if method == "DELETE" and path == "/api/prog":
        i = dev.to_int(params.get("i"), -1)
        if not 0 <= i < len(P):
            send(400, "die demo bestaat niet")
            return True
        del P[i]
        with dev.State.lock:
            p = dev.State.p()
            for sh in p.get("shows", []):
                its = []
                for part in filter(None, sh["items"].split(",")):
                    k, _, s = part.partition(":")
                    k = dev.to_int(k, -1)
                    if k == PROG_KEY + i:
                        continue
                    its.append(f"{k - 1 if k > PROG_KEY + i else k}:{s}")
                sh["items"] = ",".join(its)
            sl = []
            for x in p.get("slots", []):
                pr = x.get("prog", -1)
                if pr == i:
                    continue
                sl.append(dict(x, prog=pr - 1) if pr > i else x)
            p["slots"] = sl
            if hasattr(dev, "startup_removed"):
                dev.startup_removed(p, PROG_KEY, 12, i)    # bij opstarten: demo weg of opschuiven
        r = dev._PROGRUN[0]
        if r and r["i"] == i:
            dev._PROGRUN[0] = None
        send(200, design())
        return True

    if method == "POST" and path == "/api/prog/play":
        try:
            if "code" in params:
                _run(dev, -2, "test", params["code"])
            else:
                i = dev.to_int(params.get("i"), -1)
                if not 0 <= i < len(P):
                    send(400, "die demo bestaat niet")
                    return True
                _run(dev, i, P[i]["name"], P[i]["code"])
        except ValueError as e:
            send(400, str(e))
            return True
        send(200, {"ok": True})
        return True

    if method == "POST" and path == "/api/prog/stop":
        dev._PROGRUN[0] = None
        print("demo gestopt")
        send(200, {"ok": True})
        return True

    if method == "GET" and path == "/api/prog/export":
        i = dev.to_int(params.get("i"), -1)
        if not 0 <= i < len(P):
            send(400, "die demo bestaat niet")
            return True
        x = P[i]
        send(200, f"# KerstmanLeds demo v1\nname={x['name']}\n{x['code']}\n", "text/plain; charset=utf-8",
             {"Content-Disposition": f'attachment; filename="demo-{x["name"]}.txt"'})
        return True

    if method == "POST" and path == "/api/prog/import":
        name, lines = "", []
        for l in text.replace("\r", "").split("\n"):
            if l.startswith("# KerstmanLeds"):
                continue
            if l.startswith("name=") and not name:
                name = l[5:].strip()[:16]
                continue
            lines.append(l)
        code = "\n".join(lines).strip()
        name = name.replace("|", "").replace(";", "") or "Import"
        try:
            parse(code)
        except ValueError as e:
            send(400, "geen geldige demo: " + str(e))
            return True
        if len(P) >= MAX_PROGS:
            send(400, f"maximaal {MAX_PROGS} demo's")
            return True
        P.append({"name": name, "code": code})
        send(200, design())
        return True

    if method == "POST" and path == "/api/slots" and "-p" in (params.get("slots") or ""):
        out = []
        with dev.State.lock:
            p = dev.State.p()
            for n, part in enumerate(filter(None, (x.strip() for x in params["slots"].split(";"))), 1):
                f = part.split("-")
                if len(f) != 3 or len(f[0]) != 5 or len(f[1]) != 5 or f[0] == f[1]:
                    send(400, f"tijdvak {n}: ongeldig")
                    return True
                if f[2].startswith("p"):
                    k = dev.to_int(f[2][1:], -1)
                    if not 0 <= k < len(P):
                        send(400, f"tijdvak {n}: die demo bestaat niet")
                        return True
                    out.append({"from": f[0], "to": f[1], "show": -1, "prog": k})
                else:
                    k = dev.to_int(f[2], -1)
                    if not 0 <= k < len(p.get("shows", [])):
                        send(400, f"tijdvak {n}: die show bestaat niet")
                        return True
                    out.append({"from": f[0], "to": f[1], "show": k})
            p["slots"] = out[:6]
        print("slots:", params["slots"])
        send(200, design())
        return True

    return False


if __name__ == "__main__":       # snelle zelftest: python web/devmock_progs.py
    print(json.dumps(parse(SEED)))
