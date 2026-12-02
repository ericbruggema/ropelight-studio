"""Bouw de simulatie (firmware in de browser) met emscripten.

    python tools/build_sim.py            -> web/sim.wasm (daarna: python web/embed.py)

De echte firmware (firmware/KerstmanLeds/KerstmanLeds.ino + headers) wordt meegecompileerd.
Het .ino-bestand wordt eerst naar firmware/sim/.build/ gekopieerd, zodat leddriver.h, web_pages.h
en web_sim.h daar door de varianten uit firmware/sim/override/ vervangen worden (een #include "x.h"
zoekt eerst naast het bestand zelf). Arduino/ESP-functies komen uit firmware/sim/shim/.

emsdk: standaard %USERPROFILE%/emsdk (of de omgevingsvariabele EMSDK).
Geen JS-lijm: STANDALONE_WASM, web/sim.js laadt het bestand zelf met WebAssembly.instantiate.
"""
import gzip
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, ".."))
FW = os.path.join(ROOT, "firmware", "KerstmanLeds")
SIM = os.path.join(ROOT, "firmware", "sim")
BUILD = os.environ.get("SIM_BUILD") or os.path.join(SIM, ".build")   # eigen map: meerdere bouwers tegelijk
OUT = os.environ.get("SIM_OUT") or os.path.join(ROOT, "web", "sim.wasm")

EMSDK = os.environ.get("EMSDK") or os.path.join(os.path.expanduser("~"), "emsdk")
EMXX = os.path.join(EMSDK, "upstream", "emscripten", "em++" + (".bat" if os.name == "nt" else ""))
if os.name == "nt" and not os.path.exists(EMXX):
    EMXX = EMXX[:-4] + ".exe"

EXPORTS = ["sim_alloc", "sim_free", "sim_console", "sim_leds", "sim_text", "sim_text_len", "sim_init", "sim_open",
           "sim_resp_body", "sim_resp_len", "sim_resp_type", "sim_resp_headers", "sim_request", "sim_frame",
           "sim_profile_text", "sim_millis", "sim_apply_opts", "sim_boot"]


def main():
    if not os.path.exists(EMXX):
        sys.exit(f"em++ niet gevonden: {EMXX} (emsdk installeren: emsdk install latest && emsdk activate latest)")
    os.makedirs(BUILD, exist_ok=True)
    shutil.copyfile(os.path.join(FW, "KerstmanLeds.ino"), os.path.join(BUILD, "KerstmanLeds.ino"))
    for f in os.listdir(os.path.join(SIM, "override")):
        shutil.copyfile(os.path.join(SIM, "override", f), os.path.join(BUILD, f))
    if os.path.exists(os.path.join(FW, "programs.h")):
        print("programs.h gevonden: demo's zitten in de simulatie")
    env = dict(os.environ, EM_CONFIG=os.path.join(EMSDK, ".emscripten"))
    cmd = [EMXX, os.path.join(SIM, "sim_main.cpp"), "-o", OUT,
           "-iquote", BUILD, "-iquote", FW, "-I", os.path.join(SIM, "shim"),
           "-std=gnu++17", "-Os", "-flto", "-fno-exceptions", "-fno-rtti", "-DSIM_BUILD=1", "-DARDUINO=10819", "-DESP32=1",
           "-Wno-unused-function", "-Wno-unused-variable", "-Wno-unused-but-set-variable", "-Wno-c++11-narrowing",
           "-Wno-deprecated-declarations",
           "-sSTANDALONE_WASM=1", "--no-entry", "-sALLOW_MEMORY_GROWTH=1", "-sINITIAL_MEMORY=4194304",
           "-sSTACK_SIZE=262144", "-sFILESYSTEM=0", "-sERROR_ON_UNDEFINED_SYMBOLS=1",
           "-sEXPORTED_FUNCTIONS=" + ",".join("_" + e for e in EXPORTS)]
    if "--debug" in sys.argv:
        cmd = [c for c in cmd if c not in ("-Os", "-flto")] + ["-O1", "-g"]
    print("bouwen...")
    r = subprocess.run(cmd, env=env, cwd=ROOT)
    if r.returncode:
        sys.exit("bouwen mislukt")
    data = open(OUT, "rb").read()
    gz = gzip.compress(data, 9, mtime=0)
    print(f"web/sim.wasm: {len(data)} bytes, gzip {len(gz)} bytes ({len(gz) / 1024:.1f} kB)")


if __name__ == "__main__":
    main()
