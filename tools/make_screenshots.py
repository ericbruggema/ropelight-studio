"""Maakt de README-screenshots opnieuw, rechtstreeks van RopeLight (alleen kijken; editors worden geannuleerd).

    python tools/make_screenshots.py [http://ropelight-studio.local]   -> docs/screenshots/*.jpg

Andere ontwerpen worden in de simulatie in de browser geopend, dus RopeLight speelt gewoon door.
Een demo wordt alleen in de simulatie afgespeeld.
"""
import os, sys, time
from playwright.sync_api import sync_playwright

BASE = sys.argv[1] if len(sys.argv) > 1 else "http://ropelight-studio.local"
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "screenshots")
ONLY = set(sys.argv[2].split(",")) if len(sys.argv) > 2 else None
os.makedirs(OUT, exist_ok=True)


class S:
    def __init__(self, page):
        self.p = page

    def fresh(self):
        self.p.goto(BASE + "/", wait_until="domcontentloaded")
        time.sleep(3.5)

    def js(self, code, arg=None):
        return self.p.evaluate(code, arg)

    def click(self, sel, wait=0.8, nth=0):
        loc = self.p.locator(sel).nth(nth)
        loc.scroll_into_view_if_needed()
        loc.click()
        time.sleep(wait)

    def tab(self, t):
        self.click(f'nav button[data-t="{t}"]', 1.2)

    def seg(self, s):
        self.click(f'#dSeg button[data-s="{s}"]', 1.2)

    def chip(self, text):
        self.js("t => [...document.querySelectorAll('#chips button')].find(b => b.textContent.includes(t)).click()", text)
        time.sleep(0.6)

    def mode(self, text):
        self.js("t => [...document.querySelectorAll('#modes button')].find(b => b.textContent.includes(t)).click()", text)
        time.sleep(1.2)

    def scroll(self, sel, block="start"):
        self.js("([s, b]) => { const e = document.querySelector(s); if (e) e.scrollIntoView({block: b}); }", [sel, block])
        time.sleep(0.6)

    def top(self):
        self.js("() => { document.getElementById('panel').scrollTop = 0; }")
        time.sleep(0.3)

    def shot(self, name):
        if ONLY and name.split("-")[0] not in ONLY:
            return
        path = os.path.join(OUT, name + ".jpg")
        self.p.screenshot(path=path, type="jpeg", quality=82)
        print("ok", name)

    def prof_index(self, name):
        return self.js("async n => { const d = await (await fetch('/api/profiles')).json(); const l = d.list || d; return (l.find(p => p.name === n) || {}).i; }", name)


def phone(s):
    # ---------------- Spelen
    s.fresh(); s.shot("01-spelen")
    s.chip("Winter"); s.mode("Sneeuw"); s.scroll("#opts"); s.shot("02-opties")
    s.top(); s.chip("Shows"); s.shot("03-spelen-shows")
    s.chip("Demo"); s.shot("25-spelen-demos")

    # ---------------- Maken: ontwerpen
    s.tab("t-design"); s.seg("prof"); s.top(); s.shot("04-maken-ontwerp")
    s.scroll("#pList"); s.shot("05-ontwerpen")
    s.click("#pWiz", 1.0); s.p.select_option("#wKind", "grid"); time.sleep(0.6); s.scroll("#wKind", "center"); s.shot("06-wizard-raster")
    s.click("#wCancel", 0.6)

    # ---------------- groepen
    s.seg("grp"); s.top(); s.shot("07-groepen")
    s.click("#gList .lrow", 1.5, nth=17); s.top(); s.shot("08-groep-bewerken")
    s.scroll("#eRoles", "center"); s.shot("09-rollen")
    s.click("#eCancel", 0.8)

    # ---------------- scènes, paletten, sjablonen, editor
    s.seg("scn"); s.top(); s.shot("10-scenes")
    s.scroll("#palOwn", "center"); s.shot("11-paletten")
    s.top(); s.click("#sNew", 1.0); s.top(); s.shot("15-sjablonen")
    s.click("#tplCancel", 0.8)
    s.click('#sList button[title="bewerken"]', 2.0, nth=6); s.top(); s.shot("12-scene-editor")
    s.scroll(".tl", "center"); s.shot("13-stappen-tijdlijn")
    s.click(".dzL .dzH", 1.0); s.scroll(".dzL.open", "start"); s.shot("14-laag")
    s.click("#sCancel", 1.5)

    # ---------------- shows
    s.seg("shw"); s.click('#shList .lrow button', 1.5, nth=1); s.top(); s.shot("16-show-editor")
    s.click("#hCancel", 0.8)

    # ---------------- demo's
    s.seg("prg"); s.top(); s.shot("26-demos")
    s.js("() => { const r = [...document.querySelectorAll('#prgList .lrow')].find(x => x.textContent.includes('Avondshow')); r.querySelector('[data-act=\"edit\"]').click(); }")
    time.sleep(1.5); s.top(); s.shot("27-blokken-editor")
    s.click('#bxDrawer [data-cat="Besturing"]', 0.6); s.click("#bxGrab", 0.8); s.shot("28-blokken-lade")
    s.click("#bxGrab", 0.6)
    s.js("() => document.querySelector('#bxWs .bx[data-t=\"play\"]').click()"); time.sleep(1.0); s.shot("29-blok-instellen")
    s.click("#bsOk", 0.8)
    s.click("#bxSim", 7.0); s.shot("30-demo-speelt")
    s.js("() => { if (window.Sim && Sim.stop) Sim.stop(); if (window.SimUI) SimUI.close(); }"); time.sleep(0.8)

    # ---------------- Instellen en Systeem
    s.fresh(); s.tab("t-set"); s.top(); s.shot("17-instellen")
    s.scroll("#schedOn", "start"); s.shot("18-tijdschema")
    s.tab("t-debug"); s.scroll("#pwPsu", "center"); s.shot("19-stroomlimiet")
    s.scroll("#bkFull", "start"); s.shot("20-backup-firmware")
    s.scroll("#about", "start"); s.shot("31-over-logo")
    s.scroll("#cRssi", "center"); s.shot("21-systeem-live")
    s.tab("t-anim"); s.click("#hlpQ", 1.0); s.shot("32-handleiding")
    s.js("() => openDoc('demos') || 0"); time.sleep(0.4)

    # ---------------- simulatie van andere ontwerpen (in de browser)
    for name, prof, anim in [("22-simulatie-eric", "Tekst Eric", 2), ("23-raster-25x25", "Raster 25x25", 60), ("24-raster-100x10", "Raster 100x10", 88)]:
        s.fresh()
        i = s.prof_index(prof)
        s.js("async i => { await SimUI.open(i); }", i); time.sleep(2.0)
        s.js("async m => { await Sim.play({mode: m}); }", anim); time.sleep(3.0)
        s.top(); s.shot(name)
        s.js("() => SimUI.close()")


def wide(s):
    s.fresh()
    i = s.prof_index("Tekst Eric")
    s.js("async i => { await SimUI.open(i); }", i); time.sleep(2.0)
    s.js("() => { const b = document.querySelector('[data-v=\"both\"]'); if (b) b.click(); }"); time.sleep(0.6)
    s.js("async () => { await Sim.play({mode: 2}); }"); time.sleep(3.0)
    s.shot("33-naast-elkaar")
    s.js("() => SimUI.close()")


import json, urllib.request
def api(path, post=False):
    req = urllib.request.Request(BASE + path, method="POST" if post else "GET")
    return json.loads(urllib.request.urlopen(req, timeout=10).read() or b"{}")

before = api("/api/status")   # wat RopeLight speelde; aan het eind terugzetten (02-opties kiest Sneeuw)

with sync_playwright() as pw:
    b = pw.chromium.launch(channel="msedge", headless=True)
    ctx = b.new_context(viewport={"width": 375, "height": 812}, device_scale_factor=2, is_mobile=True, has_touch=True)
    phone(S(ctx.new_page())); ctx.close()
    ctx = b.new_context(viewport={"width": 1100, "height": 640}, device_scale_factor=1.5)
    wide(S(ctx.new_page())); ctx.close()
    b.close()

# RopeLight terugzetten naar wat er speelde
if before.get("mode") == 22 and before.get("show", -1) >= 0:
    api(f"/api/showdef/play?i={before['show']}", post=True)
elif isinstance(before.get("mode"), int) and before["mode"] < 200:
    api(f"/api/mode?m={before['mode']}", post=True)
print("teruggezet:", before.get("mode_name"), before.get("show_name", ""))
