"""Neemt de 4 uitlegvideo's van RopeLight Studio op, per apparaat (desktop / tablet / mobiel). Zie docs/VIDEO_PLAN.md.

    python tools/record_demos.py [--base URL] [--device desktop,tablet,mobiel] [--video 1,2,3,4] [--no-mp4]

    --base    standaard http://ropelight-studio.local; test eerst tegen de devserver:
              python web/devserver.py --port 8797  ->  --base http://localhost:8797
    --device  welke formaten (standaard alle drie)
    --video   welke video's (standaard alle vier)
                1 promo            korte rondleiding (niets wordt bewaard)
                2 eerste demo      simpele demo met blokken op de kerstman      (bewaart demo "Mijn eerste demo")
                3 oud en nieuw     uitgebreide demo op de kerstman              (bewaart demo "Oud en nieuw")
                4 raster 25x25     scène met lagen + demo, alleen in de simulatie van "Raster 25x25"
                                   (bewaart daar scène "Nieuwjaar" en demo "Nieuwjaarsshow")

Uitvoer: docs/video/<apparaat>/<n>-<naam>.webm en (met ffmpeg in PATH) .mp4 in het eindformaat:
desktop 1920x1080, tablet 1536x2048, mobiel 1080x1920.

Gebruikt Playwright met de Edge die al op de pc staat (pip install playwright). Afspelen gebeurt alleen in de
simulatie in de browser (de knop met het oog); aan het eind wordt teruggezet wat RopeLight speelde.
Bestaan de demo's/scène al (zelfde naam), dan worden ze eerst verwijderd.
"""
import argparse, json, os, shutil, subprocess, time, urllib.request
from playwright.sync_api import sync_playwright

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
OUT = os.path.join(ROOT, "docs", "video")

# viewport (opname), schaal (scherpte), mobiel?, eindformaat (mp4)
DEVICES = {
    "desktop": dict(vp=(1440, 810), dpr=4 / 3, mobile=False, final=(1920, 1080)),
    "tablet":  dict(vp=(768, 1024), dpr=2, mobile=True, final=(1536, 2048)),
    "mobiel":  dict(vp=(390, 693), dpr=3, mobile=True, final=(1080, 1920)),
}

OVERLAY = """
(() => {
  if (document.getElementById('recCap')) return;
  const s = document.createElement('style');
  s.textContent = `#recCap{position:fixed;left:50%;transform:translateX(-50%);width:min(calc(100% - 20px),720px);top:10px;z-index:9999;
    background:#0b0b10e8;border:1px solid #ff5a4f;border-radius:12px;padding:9px 12px;color:#fff;font:600 var(--recF,15px) system-ui;
    box-shadow:0 6px 20px #000a;transition:opacity .25s;box-sizing:border-box;pointer-events:none}
    #recCap small{display:block;color:#ffb347;font-weight:600;font-size:.8em;margin-bottom:2px;letter-spacing:.5px}
    #recCap.big{top:40%;text-align:center;font-size:calc(var(--recF,15px) * 1.6);padding:18px 20px}
    .recTap{position:fixed;z-index:10000;width:34px;height:34px;margin:-17px 0 0 -17px;border-radius:50%;
    background:#ffb34755;border:2px solid #ffb347;pointer-events:none;animation:recTap .6s ease-out forwards}
    @keyframes recTap{from{transform:scale(.4);opacity:1}to{transform:scale(1.5);opacity:0}}`;
  document.head.appendChild(s);
  const c = document.createElement('div'); c.id = 'recCap'; c.style.opacity = 0; document.body.appendChild(c);
})();
"""


class Rec:
    def __init__(self, page, title, device):
        self.p, self.title, self.n, self.dev = page, title, 0, device

    # ---------------------------------------------------------------- uitleg
    def cap(self, text, wait=1.8, step=True, big=False):
        if step:
            self.n += 1
        self.p.evaluate(OVERLAY)
        lab = f"{self.title} · stap {self.n}" if step else self.title
        font = "22px" if self.dev == "desktop" else "15px"
        self.p.evaluate("""([l, t, big, f]) => { const c = document.getElementById('recCap');
            c.style.setProperty('--recF', f); c.classList.toggle('big', big);
            c.innerHTML = `<small>${l}</small>${t}`; c.style.opacity = 1; }""", [lab, text, big, font])
        time.sleep(wait)

    def hide(self, wait=0.3):
        self.p.evaluate("() => { const c = document.getElementById('recCap'); if (c) c.style.opacity = 0; }")
        time.sleep(wait)

    def js(self, code, arg=None, wait=0.0):
        r = self.p.evaluate(code, arg)
        time.sleep(wait)
        return r

    # ---------------------------------------------------------------- bediening
    def _ripple(self, loc):
        b = loc.bounding_box()
        if b:
            self.p.evaluate("""([x, y]) => { const d = document.createElement('div'); d.className = 'recTap';
                d.style.left = x + 'px'; d.style.top = y + 'px'; document.body.appendChild(d); setTimeout(() => d.remove(), 700); }""",
                            [b["x"] + b["width"] / 2, b["y"] + b["height"] / 2])
            time.sleep(0.25)

    def tap(self, sel, wait=0.9, nth=None):
        loc = self.p.locator(sel)
        loc = loc.nth(nth) if nth is not None else loc.first
        loc.scroll_into_view_if_needed()
        self._ripple(loc)
        loc.click()
        time.sleep(wait)

    def tap_text(self, sel, text, wait=0.9):
        self.tap(f'{sel} >> text="{text}"', wait)

    def select(self, sel, value, wait=0.9):
        loc = self.p.locator(sel).last
        loc.scroll_into_view_if_needed()
        self._ripple(loc)
        loc.select_option(str(value))
        time.sleep(wait)

    def select_text(self, sel, text, wait=0.9):
        """Kies de optie waarvan de tekst begint met text (groepen staan er als "Muts (23)")."""
        loc = self.p.locator(sel).last
        loc.scroll_into_view_if_needed()
        self._ripple(loc)
        v = loc.evaluate("(s, t) => ([...s.options].find(o => o.textContent.trim().startsWith(t)) || {}).value", text)
        if v is None:
            raise RuntimeError(f"optie '{text}' niet gevonden in {sel}")
        loc.select_option(v)
        time.sleep(wait)

    def number(self, sel, value, wait=0.8):
        loc = self.p.locator(sel).last
        loc.scroll_into_view_if_needed()
        loc.fill(str(value))
        loc.dispatch_event("change")
        time.sleep(wait)

    def dur(self, secs, wait=0.8):
        """Duurveld (durField #bsDur): eerst eenheid "sec" als er "1 rondje"/"tot klaar" staat, dan het getal."""
        u = self.p.locator("#bsDurU").last
        if u.count() and u.input_value() not in ("s", "min"):
            self.select("#bsDurU", "s", 0.5)
        self.number("#bsDur", secs, wait)

    def type(self, sel, text, wait=0.8, delay=70):
        loc = self.p.locator(sel).first
        loc.scroll_into_view_if_needed()
        self._ripple(loc)
        loc.fill("")
        loc.press_sequentially(text, delay=delay)
        loc.dispatch_event("change")
        time.sleep(wait)

    def scroll(self, sel, block="center", wait=0.6):
        self.js("([s, b]) => { const e = [...document.querySelectorAll(s)].pop(); if (e) e.scrollIntoView({block: b, behavior: 'smooth'}); }",
                [sel, block], wait)

    def tab(self, t, wait=1.2):
        self.tap(f'nav button[data-t="{t}"]', wait)

    def seg(self, s, wait=1.0):
        self.tap(f'#dSeg button[data-s="{s}"]', wait)

    def chip(self, text, wait=0.7):
        self.tap(f'#chips button:has-text("{text}")', wait)

    def mode(self, text, wait=1.2):
        self.tap(f'#modes button:has-text("{text}")', wait)

    # ---------------------------------------------------------------- blokken
    def add(self, cat, blk, wait=0.8):
        self.tap(f'#bxDrawer [data-cat="{cat}"]', 0.5)
        self.tap(f'#bxDrawer [data-blk="{blk}"]', wait)

    def last_block(self):
        ids = self.p.eval_on_selector_all("#bxWs .bx[data-id]", "els => els.map(e => +e.dataset.id)")
        return f'#bxWs .bx[data-id="{max(ids)}"]'

    def open_last(self):
        self.tap(self.last_block(), 0.9)

    def ok(self):
        self.tap("#bsOk", 0.8)

    def play(self, anim, secs, ok=True):
        """speel-blok toevoegen en instellen"""
        self.add("Afspelen", "play")
        self.open_last()
        self.select("#bsAnim", anim)
        self.dur(secs)
        if ok:
            self.ok()

    def color(self, group, hexcol):
        self.add("Licht", "color")
        self.open_last()
        self.select_text("#bsGrp", group)
        self.tap(f'#bxSheet [data-c="{hexcol}"]', 0.5)
        self.ok()

    def wait_blk(self, secs):
        self.add("Afspelen", "wait")
        self.open_last()
        self.dur(secs)
        self.ok()

    def after(self, blk_type):
        """Tik op de lijn onder het laatste blok van dit soort: daar gaan de volgende blokken heen."""
        cid = self.p.eval_on_selector_all(f'#bxWs .bx[data-t="{blk_type}"]',
                                          "els => +els[els.length - 1].closest('.bxC').dataset.cid")
        gap = self.p.evaluate("""cid => { const c = document.querySelector(`#bxWs .bxC[data-cid="${cid}"]`);
            let n = c.nextElementSibling; while (n && !n.classList.contains('bxGap')) n = n.nextElementSibling;
            return n ? [n.dataset.pid, n.dataset.slot, n.dataset.idx] : null; }""", cid)
        self.tap(f'#bxWs .bxGap[data-pid="{gap[0]}"][data-slot="{gap[1]}"][data-idx="{gap[2]}"]', 0.8)

    def pick_kind(self, k, wait=1.2):
        """Kieskaart "Wat wil je maken?" (verschijnt bij + Nieuw, tenzij uitgezet): kies k = scn / shw / prg."""
        b = self.p.locator(f'#wtm button[data-k="{k}"]')
        if b.count() and b.first.is_visible():
            self.tap(f'#wtm button[data-k="{k}"]', wait)

    def new_demo(self, name):
        self.seg("prg")
        self.tap("#prgNew", 1.2)
        self.pick_kind("prg")
        loc = self.p.locator("#bxName")
        loc.fill(""); loc.press_sequentially(name, delay=60); loc.dispatch_event("change")
        time.sleep(0.8)

    def sim_demo(self, secs):
        self.tap("#bxSim", secs)
        if self.p.locator("#bxStop").is_visible():
            self.tap("#bxStop", 0.8)

    # ---------------------------------------------------------------- scène-lagen
    def layer_src(self, value):
        self.select(".dzL.open .lSrc", value, 1.0)

    def layer_blend(self, b):
        self.tap(f'.dzL.open .lBl button[data-b="{b}"]', 0.8, nth=None)

    def layer_bright(self, pct):
        self.js("""p => { const r = [...document.querySelectorAll('.dzL.open .lBr')].pop();
            r.value = Math.round(p * 2.55); r.dispatchEvent(new Event('input', {bubbles: true})); }""", pct, 0.6)

    def close_layers(self):
        """alle open lagen dichtklappen (houdt de editor overzichtelijk)"""
        while self.p.locator(".dzL.open .dzH").count():
            self.p.locator(".dzL.open .dzH").first.click()
            time.sleep(0.3)


# ==================================================================== API-hulpjes (buiten de browser)
def api(base, path, method="GET", body=None):
    req = urllib.request.Request(base + path, data=body, method=method)
    raw = urllib.request.urlopen(req, timeout=10).read()
    try:
        return json.loads(raw or b"{}")
    except ValueError:
        return {}


def profiles(base):
    d = api(base, "/api/profiles")
    return d.get("list", d) if isinstance(d, dict) else d


def raster_index(base):
    """Index van het ontwerp "Raster 25x25"; bestaat het niet, dan importeren uit examples/."""
    for p in profiles(base):
        if p["name"] == "Raster 25x25":
            return p["i"]
    with open(os.path.join(ROOT, "examples", "raster-25x25.txt"), "rb") as f:
        api(base, "/api/profile/import", "POST", f.read())
    return next(p["i"] for p in profiles(base) if p["name"] == "Raster 25x25")


# in de pagina: demo / scène met deze naam verwijderen (werkt ook in de simulatie, via de fetch-wissel)
JS_CLEAN = """async ([progs, scenes]) => {
  const d = await (await fetch('/api/design')).json();
  // alle met deze naam (ook dubbele), van achter naar voren zodat de nummers kloppen
  const del = (d.progs || []).filter(x => progs.includes(x.name)).map(x => x.i).sort((a, b) => b - a);
  for (const i of del) await fetch('/api/prog?i=' + i, {method: 'DELETE'});
  for (const n of scenes) { const i = (d.scenes || []).findIndex(x => x.name === n); if (i >= 0) await fetch('/api/scene?i=' + i, {method: 'DELETE'}); }
}"""


def fresh(page, base):
    page.goto(base + "/", wait_until="domcontentloaded")
    time.sleep(3)


# ==================================================================== video 1: promo
def v1_promo(page, r, base, ctx):
    r.cap("RopeLight Studio", 2.2, step=False, big=True)
    r.cap("516 leds, één ESP32 &mdash; alles bedien je vanuit je browser", 2.6, step=False, big=True)
    r.hide()
    r.tab("t-anim")
    r.cap("Meer dan 100 animaties, die weten <b>waar</b> elke led zit", 1.6, step=False)
    r.chip("Winter"); r.mode("Sneeuw", 3.2)
    r.chip("Vuur"); r.mode("Vuurwerkshow", 3.2)
    r.chip("Kleur"); r.mode("Plasma", 3.0)
    r.chip("Beweging"); r.mode("Boven", 3.0)
    r.cap("Zelf maken: groepen, scènes met lagen, shows en demo's met blokken", 1.4, step=False)
    r.tab("t-design")
    r.seg("prof", 0.6)
    # groepen staan onder het ontwerp; wachten tot de lijst er staat (de ontwerpen laden async)
    ok = r.js("""async () => { openSub('grp'); for (let k = 0; k < 40; k++) { await new Promise(r => setTimeout(r, 250));
        const b = document.getElementById('d-grpBox'); if (b && b.closest('.pSub') && b.querySelector('#d-grp').children.length) {
        b.scrollIntoView({block: 'start', behavior: 'smooth'}); return true; } } const b = document.getElementById('d-grpBox'); return b ? 'ouder: ' + (b.parentElement && (b.parentElement.id + '.' + b.parentElement.className)) + ', groepen: ' + b.querySelector('#d-grp').children.length : 'geen d-grpBox'; }""", None, 2.4)
    if ok is not True:
        print("let op: groepen niet in beeld:", ok)
    r.seg("scn", 1.8)
    r.seg("prg", 1.8)
    r.cap("Werkt op elke vorm: ook rasters, letters en ledmatrixen", 1.2, step=False)
    r.tab("t-anim")
    r.select("#pickA", ctx["raster"], 2.0)
    r.chip("Kleur"); r.mode("Plasma", 3.0)
    r.chip("Ruimte"); r.mode("Caleidoscoop", 3.0)
    r.select("#pickA", ctx["active"], 1.5)
    r.cap("Geen app, geen cloud: open <b>ropelight-studio.local</b> en begin", 3.0, step=False, big=True)


# ==================================================================== video 2: eerste demo
def v2_simple(page, r, base, ctx):
    r.cap("Een demo maak je bij <b>Maken &rarr; Demo's</b>", 2.2, step=False)
    r.tab("t-design")
    r.cap("Tik <b>+ Nieuwe demo</b> en geef hem een naam")
    r.new_demo("Mijn eerste demo")
    r.cap("<b>Besturing &rarr; herhaal</b>: alles erin speelt een paar keer")
    r.add("Besturing", "repeat")
    r.open_last()
    r.cap("Zet het op <b>3 keer</b>")
    r.number("#bsCountN", 3)
    r.ok()
    r.cap("<b>Afspelen &rarr; speel</b>: Sneeuw, 6 seconden")
    r.play(18, 6)
    r.cap("<b>Licht &rarr; kleur</b>: de muts wordt rood")
    r.color("Muts", "ff0000")
    r.cap("<b>wacht</b> 1 seconde")
    r.wait_blk(1)
    r.cap("Nog een <b>speel</b>: Regenboog, 5 seconden")
    r.play(2, 5)
    r.cap("<b>Opslaan</b>")
    r.tap("#bxSave", 1.5)
    r.cap("&#9654;&#128065; speelt hem in de <b>simulatie</b>; het blok dat speelt licht op", 1.0)
    r.sim_demo(14)
    r.cap("Met &#9654;&#128161; speelt hij op de kerstman zelf. Klaar!", 3, step=False)


# ==================================================================== video 3: oud en nieuw
def v3_newyear(page, r, base, ctx):
    r.cap("Een demo voor oud en nieuw: aftellen, vuurwerk en een knipperende muts", 2.6, step=False)
    r.tab("t-design")
    r.new_demo("Oud en nieuw")
    r.cap("<b>herhaal altijd</b> als buitenste blok")
    r.add("Besturing", "forever")
    r.cap("<b>overgang</b>: mengen in 1 seconde")
    r.add("Afspelen", "trans")
    r.open_last(); r.select("#bsTrans", 2); r.number("#bsDurN", 1); r.ok()
    r.cap("Rustig begin: <b>Sterrenhemel</b>, 8 seconden")
    r.play(38, 8)
    r.cap("<b>Aftellen</b>: aftelbalk met vuurwerk (25 s)")
    r.play(32, 25)
    r.cap("<b>tegelijk</b>: vuurwerkpijl en een gouden muts")
    r.add("Besturing", "together")
    r.play(11, 6)
    r.color("Muts", "ffb000")
    r.after("together")
    r.cap("<b>herhaal 4 keer</b>: de muts knippert goud en wit")
    r.add("Besturing", "repeat")
    r.open_last(); r.number("#bsCountN", 4); r.ok()
    r.color("Muts", "ffb000")
    r.wait_blk(0.4)
    r.color("Muts", "ffffff")
    r.wait_blk(0.4)
    r.after("repeat")
    r.cap("<b>eigen kleur terug</b> voor de muts")
    r.add("Licht", "uncolor")
    r.open_last(); r.select_text("#bsGrp", "Muts"); r.ok()
    r.cap("<b>kies willekeurig één</b>: elke ronde ander vuurwerk")
    r.add("Besturing", "random")
    r.play(13, 10)
    r.play(66, 8)
    r.play(67, 8)
    r.after("random")
    r.cap("<b>als kans 30% dan</b>: een bliksemflits als toegift")
    r.add("Besturing", "if-chance")
    r.play(25, 3)
    r.cap("<b>Opslaan</b> en kijken in de tekstweergave")
    r.tap("#bxSave", 1.2)
    if page.locator("#bxText").count():
        r.tap("#bxText", 3.0)
        r.tap("#bxText", 0.8)
    r.cap("&#9654;&#128065; in de simulatie: je ziet welk blok speelt", 1.0)
    r.sim_demo(40)
    r.cap("Laat hem op 31 december spelen via <b>Maken &rarr; Wanneer</b>", 3.5, step=False)


# ==================================================================== video 4: raster 25x25
def v4_raster(page, r, base, ctx):
    r.cap("Op een raster van 25&times;25 leds combineer je achtergrond, tekst en effecten", 2.6, step=False)
    r.tab("t-design")
    r.seg("prof", 1.0)
    r.scroll("#pList")
    r.cap("Kies bij <b>Werken in</b> het ontwerp <b>Raster 25x25</b>: RopeLight zelf speelt gewoon door")
    r.select("#pickM", ctx["raster"], 2.5)
    r.js(JS_CLEAN, [["Nieuwjaarsshow"], ["Nieuwjaar"]], 1.0)

    # --- tekst
    r.tab("t-anim")
    r.cap("Eerst de tekst: <b>Tekst &rarr; Tekstscroller</b>")
    r.chip("Tekst"); r.mode("Tekstscroller", 1.5)
    r.scroll("#txtIn")
    r.cap("Typ je tekst; <b>%ster%</b> wordt een ster")
    r.type("#txtIn", "Gelukkig nieuwjaar! %ster%", 3.5)

    # --- scène met lagen
    r.tab("t-design")
    r.seg("scn")
    r.cap("Nu een <b>scène</b>: lagen die over elkaar heen spelen. Kies <b>Leeg</b>")
    r.tap("#sNew", 1.0)
    r.pick_kind("scn", 1.0)
    r.tap('#tplList .lrow:has-text("Leeg") button', 1.5)
    loc = page.locator("#sName"); loc.fill(""); loc.press_sequentially("Nieuwjaar", delay=60); time.sleep(0.6)
    r.cap("Laag 1, de achtergrond: animatie <b>Plasma</b> op 35%")
    r.layer_src("1:41")
    r.layer_bright(35)
    r.close_layers()
    r.cap("Laag 2: <b>+ Laag</b> &rarr; <b>Tekstscroller</b>, mengen: <b>optellen</b>")
    r.tap("#sAddA", 1.0)
    r.layer_src("1:89")
    r.layer_blend(1)
    r.close_layers()
    r.cap("Laag 3: <b>Twinkelen</b> erbovenop, ook optellen")
    r.tap("#sAddA", 1.0)
    r.layer_src("0:4")
    r.layer_blend(1)
    r.close_layers()
    r.scroll("#sSave")
    r.cap("<b>Opslaan en simuleren</b>: alleen op dit scherm")
    r.tap("#sSim" if page.locator("#sSim").count() else "#sPlay", 6)

    # --- demo die alles combineert
    r.cap("Tot slot een <b>demo</b> die alles achter elkaar zet")
    r.new_demo("Nieuwjaarsshow")
    r.add("Besturing", "forever")
    r.cap("<b>overgang</b> mengen, 1 seconde")
    r.add("Afspelen", "trans")
    r.open_last(); r.select("#bsTrans", 2); r.number("#bsDurN", 1); r.ok()
    r.cap("<b>speel scène</b> Nieuwjaar, 15 seconden")
    r.add("Afspelen", "scene")
    r.open_last(); r.select_text("#bsScene", "Nieuwjaar"); r.dur(15); r.ok()
    r.cap("<b>Aftellen</b> met vuurwerk")
    r.play(32, 25)
    r.cap("En een <b>Vuurwerkshow</b> als slot")
    r.play(13, 10)
    r.tap("#bxSave", 1.2)
    r.cap("&#9654;&#128065; afspelen in de simulatie", 1.0)
    r.sim_demo(30)
    r.cap("Zo maak je van losse onderdelen één show", 3.0, step=False, big=True)
    r.select("#pickM", ctx["active"], 0.5)


VIDEOS = {
    "1": ("1-promo", "RopeLight Studio", v1_promo, None),
    "2": ("2-eerste-demo", "Mijn eerste demo", v2_simple, ["Mijn eerste demo"]),
    "3": ("3-oud-en-nieuw", "Oud en nieuw", v3_newyear, ["Oud en nieuw"]),
    "4": ("4-raster-25x25", "Raster 25x25", v4_raster, None),
}


def mp4(src, dev):
    if not shutil.which("ffmpeg"):
        return
    w, h = DEVICES[dev]["final"]
    dst = src[:-5] + ".mp4"
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", src,
                    "-vf", f"scale={w}:{h}:flags=lanczos,fps=30", "-c:v", "libx264", "-crf", "20", "-pix_fmt", "yuv420p",
                    "-movflags", "+faststart", dst], check=True)
    print("mp4:", dst)


def record(pw, base, dev, key, ctx_info, make_mp4):
    name, title, fn, demos = VIDEOS[key]
    d = DEVICES[dev]
    w, h = d["vp"]
    out = os.path.join(OUT, dev)
    os.makedirs(out, exist_ok=True)
    b = pw.chromium.launch(channel="msedge", headless=True)
    ctx = b.new_context(viewport={"width": w, "height": h}, device_scale_factor=d["dpr"], is_mobile=d["mobile"],
                        has_touch=d["mobile"], record_video_dir=out, record_video_size={"width": w, "height": h})
    page = ctx.new_page()
    fresh(page, base)
    if demos:
        page.evaluate(JS_CLEAN, [demos, []])
        fresh(page, base)
    try:
        fn(page, Rec(page, title, dev), base, ctx_info)
        time.sleep(0.5)
    finally:
        v = page.video
        ctx.close(); b.close()
    dst = os.path.join(out, name + ".webm")
    if os.path.exists(dst):
        os.remove(dst)
    os.replace(v.path(), dst)
    print("video:", dst)
    if make_mp4:
        mp4(dst, dev)


def start_proxy(target, port=8798):
    """Lokale proxy naar RopeLight die verzoeken één voor één doorstuurt (elk op een eigen, gesloten verbinding).

    De ESP32-WebServer handelt één verbinding tegelijk af; de lege verbindingen die Chromium/Edge alvast opent
    (preconnect) houden hem dan vast en de pagina laadt niet. Via de proxy ziet RopeLight alleen nette verzoeken.
    """
    import http.client, http.server, threading
    from urllib.parse import urlparse
    host = urlparse(target).hostname
    import socket
    ip = socket.gethostbyname(host)           # .local één keer opzoeken (mDNS is traag)
    lock = threading.Lock()
    HOP = {"connection", "keep-alive", "transfer-encoding", "content-length", "host", "accept-encoding"}

    class H(http.server.BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, *a):
            pass

        def _go(self):
            n = int(self.headers.get("Content-Length") or 0)
            body = self.rfile.read(n) if n else None
            hdr = {k: v for k, v in self.headers.items() if k.lower() not in HOP}
            hdr["Connection"] = "close"
            for attempt in range(3):
                try:
                    with lock:
                        c = http.client.HTTPConnection(ip, 80, timeout=20)
                        c.request(self.command, self.path, body=body, headers=hdr)
                        r = c.getresponse()
                        data, status, rh = r.read(), r.status, r.getheaders()
                        c.close()
                    break
                except OSError:
                    if attempt == 2:
                        self.send_error(504)
                        return
                    time.sleep(1)
            self.send_response(status)
            for k, v in rh:
                if k.lower() not in HOP:
                    self.send_header(k, v)
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        do_GET = do_POST = do_DELETE = do_PUT = _go

    srv = http.server.ThreadingHTTPServer(("127.0.0.1", port), H)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return f"http://127.0.0.1:{port}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", default="http://ropelight-studio.local")
    ap.add_argument("--device", default="desktop,tablet,mobiel")
    ap.add_argument("--video", default="1,2,3,4")
    ap.add_argument("--no-mp4", action="store_true")
    ap.add_argument("--no-proxy", action="store_true", help="Edge rechtstreeks met --base laten praten")
    a = ap.parse_args()
    base = a.base.rstrip("/")
    if not a.no_proxy and "localhost" not in base and "127.0.0.1" not in base:
        base = start_proxy(base)
        print("via proxy:", base, "->", a.base)
    before = api(base, "/api/status")      # wat RopeLight speelde; aan het eind terugzetten
    info = {"raster": raster_index(base), "active": api(base, "/api/profiles").get("active", 0)}
    try:
        with sync_playwright() as pw:
            for dev in a.device.split(","):
                for key in a.video.split(","):
                    record(pw, base, dev.strip(), key.strip(), info, not a.no_mp4)
    finally:
        if (before.get("show") if before.get("show") is not None else -1) >= 0:
            api(base, f"/api/showdef/play?i={before['show']}", "POST")
        elif (before.get("prog") if before.get("prog") is not None else -1) >= 0:
            api(base, f"/api/prog/play?i={before['prog']}", "POST")
        elif before.get("mode") == 51 and (before.get("scene") if before.get("scene") is not None else -1) >= 0:
            api(base, f"/api/scene/play?i={before['scene']}", "POST")
        elif isinstance(before.get("mode"), int) and before["mode"] < 200:
            api(base, f"/api/mode?m={before['mode']}", "POST")
        print("teruggezet:", before.get("mode_name", before.get("mode")), before.get("show_name", ""))


if __name__ == "__main__":
    main()
