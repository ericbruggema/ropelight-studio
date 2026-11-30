"""Pak web/*.html in (gzip) als C-arrays voor de firmware.

    python web/embed.py      -> firmware/KerstmanLeds/web_pages.h en web_sim.h

Draai dit na elke wijziging aan index.html of scan.html, en upload de sketch opnieuw.
Ook manifest.json en de iconen (tools/make_icons.py) gaan mee, voor "zet op beginscherm".
web_sim.h: de simulatie (web/sim.wasm, eerst bouwen met tools/build_sim.py) gzip in flash,
met setupSimWeb() die /sim.wasm serveert. Zonder sim.wasm wordt het een lege variant.
"""
import gzip
import hashlib
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "firmware", "KerstmanLeds", "web_pages.h")
OUT_SIM = os.path.join(HERE, "..", "firmware", "KerstmanLeds", "web_sim.h")
WASM = os.path.join(HERE, "sim.wasm")
PAGES = [("index.html", "PAGE_INDEX"), ("scan.html", "PAGE_SCAN")]
# PWA ("zet op beginscherm"): binair, gzip zoals de rest; geserveerd door firmware/KerstmanLeds/pwa.h
ASSETS = [("manifest.json", "PWA_MANIFEST"), ("icon-192.png", "PWA_ICON_192")]   # één icoon voor alles (flash)
SCRIPTS = ("opts.js", "opts2.js", "design.js", "tools.js", "blocks.js", "help.js", "sim.js", "simui.js")

SIM_GZ = gzip.compress(open(WASM, "rb").read(), 9, mtime=0) if os.path.exists(WASM) else b""
SIM_VER = hashlib.sha1(SIM_GZ).hexdigest()[:10] if SIM_GZ else "0"


def c_array(f, var, data):
    f.write(f"static const uint8_t {var}[] PROGMEM = {{\n")
    for i in range(0, len(data), 24):
        f.write("  " + ", ".join(str(b) for b in data[i:i + 24]) + ",\n")
    f.write(f"}};\nstatic const size_t {var}_LEN = {len(data)};\n\n")


with open(OUT, "w") as f:
    f.write("// Gegenereerd door web/embed.py - niet met de hand aanpassen\n#pragma once\n#include <Arduino.h>\n\n")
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
        data = gzip.compress(html.encode("utf-8"), 9, mtime=0)
        f.write(f"// {name}: {len(data)} bytes gzip\n")
        c_array(f, var, data)
        print(f"{name}: {len(data)} bytes gzip")
    for name, var in ASSETS:                 # binair inlezen (png), gzip zoals de pagina's
        data = gzip.compress(open(os.path.join(HERE, name), "rb").read(), 9, mtime=0)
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
                "    server.send_P(200, \"application/wasm\", (const char *)SIM_WASM, SIM_WASM_LEN);\n"
                "  });\n"
                "}\n")
        print(f"sim.wasm: {len(SIM_GZ)} bytes gzip (versie {SIM_VER})")
    else:
        f.write("// web/sim.wasm ontbrak: geen simulatie\nstatic void setupSimWeb() {}\n")
        print("sim.wasm ontbreekt: web_sim.h zonder simulatie (eerst python tools/build_sim.py)")
print(f"geschreven: {os.path.normpath(OUT_SIM)}")
