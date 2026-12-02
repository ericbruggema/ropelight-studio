"""Maakt de README-screenshots opnieuw, rechtstreeks van RopeLight (alleen kijken; editors worden geannuleerd).

    python tools/make_screenshots.py [URL] [nummers] [--device mobiel,tablet,desktop]

    mobiel  (375x812)   -> docs/screenshots/*.jpg
    tablet  (768x1024)  -> docs/screenshots/tablet/*.jpg
    desktop (1440x900)  -> docs/screenshots/desktop/*.jpg
    nummers: bv. 07,08 om alleen die opnieuw te maken

Andere ontwerpen worden in de simulatie in de browser geopend, dus RopeLight speelt gewoon door.
Een demo wordt alleen in de simulatie afgespeeld.
"""
import os, sys, time
from playwright.sync_api import sync_playwright

ARGS = [a for a in sys.argv[1:] if not a.startswith("--")]
DEVS = next((a.split("=", 1)[1] for a in sys.argv[1:] if a.startswith("--device=")), "mobiel,tablet,desktop").split(",")
BASE = ARGS[0] if ARGS else "http://ropelight-studio.local"
ROOT_OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "screenshots")
ONLY = set(ARGS[1].split(",")) if len(ARGS) > 1 else None
DEVICES = {   # viewport, schaal, mobiel, map
    "mobiel": ((375, 812), 2, True, ""),
    "tablet": ((768, 1024), 2, True, "tablet"),
    "desktop": ((1440, 900), 1.5, False, "desktop"),
}


class S:
    def __init__(self, page, out):
        self.p = page
        self.out = out
        os.makedirs(out, exist_ok=True)

    def fresh(self):
        self.p.goto(BASE + "/", wait_until="domcontentloaded")
        time.sleep(3.5)

    def js(self, code, arg=None):
        return self.p.evaluate(code, arg)

    def click(self, sel, wait=0.8, nth=0):
        loc = self.p.locator(sel)
        loc = loc.nth(min(nth, max(0, loc.count() - 1)))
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

    def sub(self, k):
        """Instellingen-tabje: alg, klok, weer, wifi, sys, stat"""
        self.js("k => setSub(k)", k)
        time.sleep(1.0)

    def groups(self):
        """Groepen staan onder het ontwerp waarin je werkt: openklappen en wachten tot de lijst er staat."""
        self.js("""async () => { openSub('grp'); for (let k = 0; k < 40; k++) { await new Promise(r => setTimeout(r, 250));
            const b = document.getElementById('d-grpBox'); if (b && b.closest('.pSub') && b.querySelector('#gList')) {
            b.scrollIntoView({block: 'start'}); return; } } }""")
        time.sleep(0.8)

    def top(self):
        self.js("() => { document.getElementById('panel').scrollTop = 0; }")
        time.sleep(0.3)

    def shot(self, name):
        if ONLY and name.split("-")[0] not in ONLY:
            return
        path = os.path.join(self.out, name + ".jpg")
        self.p.screenshot(path=path, type="jpeg", quality=82)
        print("ok", name)

    def prof_index(self, name):
        return self.js("async n => { const d = await (await fetch('/api/profiles')).json(); const l = d.list || d; return (l.find(p => p.name === n) || {}).i; }", name)


def phone(s):
    # ---------------- Spelen
    s.fresh(); s.tab("t-anim"); s.shot("01-spelen")
    s.chip("Winter"); s.mode("Sneeuw"); s.scroll("#opts"); s.shot("02-opties")
    s.tab("t-live"); s.top(); s.shot("03-spelen-shows")          # shows kies je bij Live
    s.tab("t-anim"); s.top(); s.chip("Demo"); s.shot("25-spelen-demos")

    # ---------------- Maken: ontwerpen
    s.tab("t-design"); s.seg("prof"); s.top(); s.shot("04-maken-ontwerp")
    s.scroll("#pList"); s.shot("05-ontwerpen")
    s.click("#pWiz", 1.0); s.p.select_option("#wKind", "grid"); time.sleep(0.6); s.scroll("#wKind", "center"); s.shot("06-wizard-raster")
    s.click("#wCancel", 0.6)

    # ---------------- groepen
    s.seg("prof"); s.groups(); s.shot("07-groepen")
    s.js("() => { const r = [...document.querySelectorAll('#gList .lrow')].find(x => x.textContent.includes('Muts')); (r.querySelector('.nm') || r).click(); }"); time.sleep(1.5); s.scroll("#d-grpBox", "start"); s.shot("08-groep-bewerken")
    s.scroll("#eRoles", "center"); s.shot("09-rollen")
    s.click("#eCancel", 0.8)

    # ---------------- scènes, paletten, sjablonen, editor
    s.seg("scn"); s.top(); s.shot("10-scenes")
    s.scroll("#palOwn", "center"); s.shot("11-paletten")
    s.top(); s.click("#sNew", 1.0)
    if s.p.locator('#wtm button[data-k="scn"]').count(): s.click('#wtm button[data-k="scn"]', 1.0)   # "Wat wil je maken?"
    s.top(); s.shot("15-sjablonen")
    s.click("#tplCancel", 0.8)
    s.click('#sList button[title="bewerken"]', 2.0, nth=6); s.top(); s.shot("12-scene-editor")
    s.scroll(".tl", "center"); s.shot("13-stappen-tijdlijn")
    s.click(".dzL .dzH", 1.0); s.scroll(".dzL.open", "start"); s.shot("14-laag")
    s.click("#sCancel", 1.5)

    # ---------------- shows
    s.seg("shw"); s.click('#shList button[title="bewerken"]', 1.5); s.top(); s.shot("16-show-editor")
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
    s.fresh(); s.tab("t-set"); s.sub("alg"); s.top(); s.shot("17-instellen")
    s.sub("klok"); s.scroll("#schedOn", "start"); s.shot("18-tijdschema")
    s.sub("sys"); s.scroll("#pwPsu", "center"); s.shot("19-stroomlimiet")
    s.scroll("#bkFull", "start"); s.shot("20-backup-firmware")
    s.scroll("#about", "start"); s.shot("31-over-logo")
    s.sub("stat"); s.scroll("#cRssi", "center"); s.shot("21-systeem-live")
    s.tab("t-anim"); s.js("() => document.getElementById('hlpQ').click()"); time.sleep(1.0); s.shot("32-handleiding")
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
    for dev in DEVS:
        (w, h), dpr, mob, sub = DEVICES[dev]
        ctx = b.new_context(viewport={"width": w, "height": h}, device_scale_factor=dpr, is_mobile=mob, has_touch=mob)
        print("==", dev)
        phone(S(ctx.new_page(), os.path.join(ROOT_OUT, sub))); ctx.close()
    if "mobiel" in DEVS:
        ctx = b.new_context(viewport={"width": 1100, "height": 640}, device_scale_factor=1.5)
        wide(S(ctx.new_page(), ROOT_OUT)); ctx.close()
    b.close()

# RopeLight terugzetten naar wat er speelde
if before.get("mode") == 22 and before.get("show", -1) >= 0:
    api(f"/api/showdef/play?i={before['show']}", post=True)
elif isinstance(before.get("mode"), int) and before["mode"] < 200:
    api(f"/api/mode?m={before['mode']}", post=True)
print("teruggezet:", before.get("mode_name"), before.get("show_name", ""))
