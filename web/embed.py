"""Pak web/*.html in (gzip) als C-arrays voor de firmware.

    python web/embed.py      -> firmware/KerstmanLeds/web_pages.h en web_sim.h

Draai dit na elke wijziging aan index.html of scan.html, en upload de sketch opnieuw.
Ook manifest.json en de iconen (tools/make_icons.py) gaan mee, voor "zet op beginscherm".
web_sim.h: de simulatie (web/sim.wasm, eerst bouwen met tools/build_sim.py) gzip in flash,
met setupSimWeb() die /sim.wasm serveert. Zonder sim.wasm wordt het een lege variant.

Minify (tools/minify.py): commentaar en inspringing gaan eruit voor het gzippen (flash is krap).
Strings/templates/regexen blijven byte-identiek, regelovergangen in JS blijven staan (ASI).
    python web/embed.py --no-minify   (of MINIFY=0)  -> ongeminificeerd, om te debuggen
    python web/embed.py --verify      -> controleer elk geminificeerd script met node + vergelijk literals
"""
import gzip
import hashlib
import os
import sys
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
from minify import minify_html, minify_js, js_literals   # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "firmware", "KerstmanLeds", "web_pages.h")
OUT_SIM = os.path.join(HERE, "..", "firmware", "KerstmanLeds", "web_sim.h")
WASM = os.path.join(HERE, "sim.wasm")
PAGES = [("index.html", "PAGE_INDEX"), ("scan.html", "PAGE_SCAN")]
# PWA ("zet op beginscherm"): binair, gzip zoals de rest; geserveerd door firmware/KerstmanLeds/pwa.h
ASSETS = [("manifest.json", "PWA_MANIFEST"), ("icon-192.png", "PWA_ICON_192")]   # één icoon voor alles (flash)
SCRIPTS = ("opts.js", "opts2.js", "opts7.js", "opts8.js", "opts9.js", "image.js", "design.js", "merge.js", "tools.js", "blocks.js", "help.js", "kiosk.js", "sim.js", "simui.js")

MINIFY = "--no-minify" not in sys.argv and os.environ.get("MINIFY", "1") != "0"
VERIFY = "--verify" in sys.argv


def gz(data):
    """Kleinste gzip die pure Python kan maken (level 9, memLevel 9, een paar strategieen)."""
    best = gzip.compress(data, 9, mtime=0)
    for strategy in (zlib.Z_DEFAULT_STRATEGY, zlib.Z_FILTERED):
        c = zlib.compressobj(9, zlib.DEFLATED, 31, 9, strategy)   # wbits 31 = gzip-header, mtime 0
        out = c.compress(data) + c.flush()
        if len(out) < len(best):
            best = out
    return best


def verify_js(label, orig, mini):
    """node --check op het resultaat, new Function() op origineel en resultaat, literals gelijk."""
    import subprocess
    import tempfile
    fails = []
    if js_literals(orig) != js_literals(mini):
        fails.append("strings/templates/regexen verschillen")
    with tempfile.TemporaryDirectory() as tmp:
        for tag, src in (("orig", orig), ("min", mini)):
            fn = os.path.join(tmp, tag + ".js")
            open(fn, "w", encoding="utf-8").write(src)
            if tag == "min":
                r = subprocess.run(["node", "--check", fn], capture_output=True, text=True)
                if r.returncode:
                    fails.append("node --check: " + r.stderr.strip())
            r = subprocess.run(["node", "-e", "new Function(require('fs').readFileSync(process.argv[1],'utf8'))", fn],
                               capture_output=True, text=True)
            if r.returncode:
                fails.append(f"new Function({tag}): " + r.stderr.strip()[-300:])
    print(f"  {'PASS' if not fails else 'FAIL'}  {label}" + "".join("\n        " + x for x in fails))
    return not fails


SIM_GZ = gz(open(WASM, "rb").read()) if os.path.exists(WASM) else b""
SIM_VER = hashlib.sha1(SIM_GZ).hexdigest()[:10] if SIM_GZ else "0"


def c_array(f, var, data):
    f.write(f"static const uint8_t {var}[] PROGMEM = {{\n")
    for i in range(0, len(data), 24):
        f.write("  " + ", ".join(str(b) for b in data[i:i + 24]) + ",\n")
    f.write(f"}};\nstatic const size_t {var}_LEN = {len(data)};\n\n")


verify_ok = True
with open(OUT, "w") as f:
    f.write("// Gegenereerd door web/embed.py - niet met de hand aanpassen\n#pragma once\n#include <Arduino.h>\n\n")
    total_before = total_after = 0
    for name, var in PAGES:
        html = open(os.path.join(HERE, name), encoding="utf-8").read()
        # losse scripts (bv. opts.js) in de pagina zetten: de ESP serveert alleen deze twee pagina's
        for js in SCRIPTS:
            tag = f'<script src="{js}"></script>'
            if tag in html:
                code = open(os.path.join(HERE, js), encoding="utf-8").read()
                if js == "sim.js":           # versie in de url: de browser mag sim.wasm dan lang bewaren
                    code = code.replace('"/sim.wasm"', f'"/sim.wasm?v={SIM_VER}"')
                html = html.replace(tag, "<script>\n" + code + "</script>")
        before = len(gzip.compress(html.encode("utf-8"), 9, mtime=0))
        if VERIFY:                           # elk inline script apart controleren
            scripts = []
            minify_html(html, js=lambda src: scripts.append(src) or src)
            for k, src in enumerate(scripts):
                mini = minify_js(src)
                verify_ok &= verify_js(f"{name} script {k + 1}/{len(scripts)} ({len(src)} -> {len(mini)} tekens)",
                                       src, mini)
        if MINIFY:
            html = minify_html(html)
        data = gz(html.encode("utf-8"))
        total_before += before
        total_after += len(data)
        f.write(f"// {name}: {len(data)} bytes gzip{'' if MINIFY else ' (niet geminificeerd)'}\n")
        c_array(f, var, data)
        print(f"{name} ({var}): {len(data)} bytes gzip (was {before} zonder minify, {before - len(data)} bespaard)")
    print(f"pagina's samen: {total_after} bytes gzip, {total_before - total_after} bytes flash bespaard"
          + ("" if MINIFY else " (minify uit)"))
    for name, var in ASSETS:                 # binair inlezen (png), gzip zoals de pagina's
        data = gz(open(os.path.join(HERE, name), "rb").read())
        f.write(f"// {name}: {len(data)} bytes gzip\n")
        c_array(f, var, data)
        print(f"{name}: {len(data)} bytes gzip")
print(f"geschreven: {os.path.normpath(OUT)}")

with open(OUT_SIM, "w") as f:
    f.write("// Gegenereerd door web/embed.py - niet met de hand aanpassen\n"
            "// De simulatie (firmware als WebAssembly, zie tools/build_sim.py) voor de webpagina.\n"
            "#pragma once\n#include <Arduino.h>\n\n")
    if SIM_GZ:
        f.write(f"// sim.wasm: {len(SIM_GZ)} bytes gzip, versie {SIM_VER}\n")
        c_array(f, "SIM_WASM", SIM_GZ)
        f.write("static void setupSimWeb() {\n"
                "  server.on(\"/sim.wasm\", HTTP_GET, [] {\n"
                "    server.sendHeader(\"Content-Encoding\", \"gzip\");\n"
                "    server.sendHeader(\"Cache-Control\", \"public, max-age=31536000, immutable\");   // url bevat de versie\n"
                "    server.sendBlob(\"application/wasm\", SIM_WASM, SIM_WASM_LEN);   // in stukjes (webpool.h)\n"
                "  });\n"
                "}\n")
        print(f"sim.wasm: {len(SIM_GZ)} bytes gzip (versie {SIM_VER})")
    else:
        f.write("// web/sim.wasm ontbrak: geen simulatie\nstatic void setupSimWeb() {}\n")
        print("sim.wasm ontbreekt: web_sim.h zonder simulatie (eerst python tools/build_sim.py)")
print(f"geschreven: {os.path.normpath(OUT_SIM)}")
if VERIFY:
    print("verify: alles in orde" if verify_ok else "verify: FOUTEN gevonden")
    sys.exit(0 if verify_ok else 1)
