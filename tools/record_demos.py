"""Neemt twee video's op: stap voor stap een demo bouwen met blokken in RopeLight Studio.

    python tools/record_demos.py [http://ropelight-studio.local]   -> docs/video/*.webm (daarna ffmpeg -> mp4/gif)

Gebruikt Playwright met de Edge die al op de pc staat (pip install playwright). Bewaart de twee demo's
op het apparaat ("Eerste demo" en "Avondshow"); bestaan ze al, dan worden ze eerst verwijderd.
"""
import os, sys, time
from playwright.sync_api import sync_playwright

BASE = sys.argv[1] if len(sys.argv) > 1 else "http://ropelight-studio.local"
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "video")
os.makedirs(OUT, exist_ok=True)
W, H = 390, 844

OVERLAY = """
(() => {
  if (document.getElementById('recCap')) return;
  const s = document.createElement('style');
  s.textContent = `#recCap{position:fixed;left:10px;right:10px;top:10px;z-index:99;background:#0b0b10e8;border:1px solid #ff5a4f;
    border-radius:12px;padding:9px 12px;color:#fff;font:600 15px system-ui;box-shadow:0 6px 20px #000a;transition:opacity .25s}
    #recCap small{display:block;color:#ffb347;font-weight:600;font-size:12px;margin-bottom:2px;letter-spacing:.5px}
    .recTap{position:fixed;z-index:100;width:34px;height:34px;margin:-17px 0 0 -17px;border-radius:50%;
    background:#ffb34755;border:2px solid #ffb347;pointer-events:none;animation:recTap .6s ease-out forwards}
    @keyframes recTap{from{transform:scale(.4);opacity:1}to{transform:scale(1.5);opacity:0}}`;
  document.head.appendChild(s);
  const c = document.createElement('div'); c.id = 'recCap'; c.style.opacity = 0; document.body.appendChild(c);
})();
"""


class Rec:
    def __init__(self, page, title):
        self.p, self.title, self.n = page, title, 0

    def cap(self, text, wait=1.6, step=True):
        if step:
            self.n += 1
        self.p.evaluate(OVERLAY)
        lab = f"{self.title} · stap {self.n}" if step else self.title
        self.p.evaluate("([l,t]) => { const c = document.getElementById('recCap'); c.innerHTML = `<small>${l}</small>${t}`; c.style.opacity = 1; }", [lab, text])
        time.sleep(wait)

    def hide(self):
        self.p.evaluate("() => { const c = document.getElementById('recCap'); if (c) c.style.opacity = 0; }")

    def tap(self, sel, wait=0.9, nth=None):
        loc = self.p.locator(sel)
        loc = loc.nth(nth) if nth is not None else loc.first
        loc.scroll_into_view_if_needed()
        b = loc.bounding_box()
        if b:
            self.p.evaluate("([x,y]) => { const d = document.createElement('div'); d.className = 'recTap'; d.style.left = x + 'px'; d.style.top = y + 'px'; document.body.appendChild(d); setTimeout(() => d.remove(), 700); }",
                            [b["x"] + b["width"] / 2, b["y"] + b["height"] / 2])
            time.sleep(0.25)
        loc.click()
        time.sleep(wait)

    def select(self, sel, value, wait=0.9):
        self.tap(sel, 0.3)
        self.p.select_option(sel, str(value))
        time.sleep(wait)

    def number(self, sel, value, wait=0.8):
        loc = self.p.locator(sel).first
        loc.scroll_into_view_if_needed()
        loc.fill(str(value))
        loc.dispatch_event("change")
        time.sleep(wait)

    def add(self, cat, blk, wait=0.8):
        self.tap(f'#bxDrawer [data-cat="{cat}"]', 0.5)
        self.tap(f'#bxDrawer [data-blk="{blk}"]', wait)

    def last_block(self):
        # het laatst toegevoegde blok = hoogste data-id
        ids = self.p.eval_on_selector_all("#bxWs .bx[data-id]", "els => els.map(e => +e.dataset.id)")
        return f'#bxWs .bx[data-id="{max(ids)}"]'

    def open_last(self):
        self.tap(self.last_block(), 0.9)

    def ok(self):
        self.tap("#bsOk", 0.8)


def setup(page, name):
    page.goto(BASE + "/", wait_until="domcontentloaded")
    time.sleep(3)
    # een oude opname met dezelfde naam opruimen
    if name:
        page.evaluate("""async n => { const d = await (await fetch('/api/design')).json();
            const p = (d.progs || []).find(x => x.name === n);
            if (p) await fetch('/api/prog?i=' + p.i, {method: 'DELETE'}); }""", name)
    page.reload(wait_until="domcontentloaded")
    time.sleep(3)


def to_demos(r):
    r.tap('nav button[data-t="t-design"]', 1.2)
    r.tap('#dSeg button[data-s="prg"]', 1.0)


def simple(page):
    r = Rec(page, "Eerste demo")
    r.cap("Een demo maak je bij <b>Maken &rarr; Demo's</b>", 2.2, step=False)
    to_demos(r)
    r.cap("Tik <b>+ Nieuwe demo</b>")
    r.tap("#prgNew", 1.2)
    r.cap("Geef de demo een naam")
    page.locator("#bxName").fill("Eerste demo"); page.locator("#bxName").dispatch_event("change"); time.sleep(1)
    r.cap("Kies <b>Besturing &rarr; herhaal</b>: alles erin speelt een paar keer")
    r.add("Besturing", "repeat")
    r.open_last()
    r.cap("Zet het op <b>3 keer</b>")
    r.number("#bsCountN", 3)
    r.ok()
    r.cap("Nu <b>Afspelen &rarr; speel</b>: het blok komt in de mond van herhaal")
    r.add("Afspelen", "play")
    r.open_last()
    r.cap("Kies de animatie <b>Sneeuw</b>, 6 seconden")
    r.select("#bsAnim", 18)
    r.number("#bsDurN", 6)
    r.ok()
    r.cap("Daarna <b>Licht &rarr; kleur</b>: de muts wordt rood")
    r.add("Licht", "color")
    r.open_last()
    r.select("#bsGrp", 17)
    r.tap('#bxSheet [data-c="ff0000"]', 0.8)
    r.ok()
    r.cap("<b>wacht</b> 1 seconde")
    r.add("Afspelen", "wait")
    r.open_last()
    r.number("#bsDurN", 1)
    r.ok()
    r.cap("En nog een <b>speel</b>: Regenboog, 5 seconden")
    r.add("Afspelen", "play")
    r.open_last()
    r.select("#bsAnim", 2)
    r.number("#bsDurN", 5)
    r.ok()
    r.cap("<b>Opslaan</b>")
    r.tap("#bxSave", 1.5)
    r.cap("&#9654;&#128065; speelt hem eerst in de <b>simulatie</b>; het blok dat speelt licht op", 1.0)
    r.tap("#bxSim", 7)
    r.cap("&#9654;&#128161; speelt hem op <b>RopeLight</b> zelf", 1.0)
    r.tap("#bxPlay", 8)
    r.cap("Klaar! Je eerste demo staat nu ook bij Spelen &rarr; Demo's", 3, step=False)
    if page.locator("#bxStop").is_visible():
        r.tap("#bxStop", 1)


def advanced(page):
    r = Rec(page, "Avondshow")
    r.cap("Een uitgebreidere demo: herhalen, willekeurig, kans en een tik", 2.6, step=False)
    to_demos(r)
    r.tap("#prgNew", 1.2)
    page.locator("#bxName").fill("Avondshow"); page.locator("#bxName").dispatch_event("change"); time.sleep(0.8)
    r.cap("<b>herhaal altijd</b> als buitenste blok")
    r.add("Besturing", "forever")
    r.cap("<b>overgang</b>: mengen in 2 seconden")
    r.add("Afspelen", "trans")
    r.open_last()
    r.select("#bsTrans", 2)
    r.number("#bsDurN", 2)
    r.ok()
    r.cap("<b>speel</b> Sterrenhemel, 10 seconden")
    r.add("Afspelen", "play")
    r.open_last()
    r.select("#bsAnim", 38)
    r.number("#bsDurN", 10)
    r.ok()
    r.cap("<b>kies willekeurig één</b>: elke ronde een verrassing")
    r.add("Besturing", "random")
    r.add("Afspelen", "play")
    r.open_last(); r.select("#bsAnim", 18); r.number("#bsDurN", 8); r.ok()
    r.add("Afspelen", "play")
    r.open_last(); r.select("#bsAnim", 26); r.number("#bsDurN", 8); r.ok()
    r.add("Afspelen", "play")
    r.open_last(); r.select("#bsAnim", 41); r.number("#bsDurN", 8); r.ok()
    r.cap("Tik op de lijn <b>onder</b> het willekeurig-blok om daar verder te gaan")
    rid = page.eval_on_selector_all('#bxWs .bx[data-t="random"]', "els => +els[0].closest('.bxC').dataset.cid")
    gap = page.evaluate("""cid => { const c = document.querySelector(`#bxWs .bxC[data-cid="${cid}"]`);
        let n = c.nextElementSibling; while (n && !n.classList.contains('bxGap')) n = n.nextElementSibling;
        return n ? [n.dataset.pid, n.dataset.slot, n.dataset.idx] : null; }""", rid)
    r.tap(f'#bxWs .bxGap[data-pid="{gap[0]}"][data-slot="{gap[1]}"][data-idx="{gap[2]}"]', 0.8)
    r.cap("<b>herhaal 3 keer</b>: de muts knippert rood en wit")
    r.add("Besturing", "repeat")
    r.open_last(); r.number("#bsCountN", 3); r.ok()
    r.add("Licht", "color")
    r.open_last(); r.select("#bsGrp", 17); r.tap('#bxSheet [data-c="ff0000"]', 0.5); r.ok()
    r.add("Afspelen", "wait")
    r.open_last(); r.number("#bsDurN", 0.5); r.ok()
    r.add("Licht", "color")
    r.open_last(); r.select("#bsGrp", 17); r.tap('#bxSheet [data-c="ffffff"]', 0.5); r.ok()
    r.add("Afspelen", "wait")
    r.open_last(); r.number("#bsDurN", 0.5); r.ok()
    r.cap("Tik op de lijn onder het herhaal-blok")
    rid = page.eval_on_selector_all('#bxWs .bx[data-t="repeat"]', "els => +els[els.length-1].closest('.bxC').dataset.cid")
    gap = page.evaluate("""cid => { const c = document.querySelector(`#bxWs .bxC[data-cid="${cid}"]`);
        let n = c.nextElementSibling; while (n && !n.classList.contains('bxGap')) n = n.nextElementSibling;
        return n ? [n.dataset.pid, n.dataset.slot, n.dataset.idx] : null; }""", rid)
    r.tap(f'#bxWs .bxGap[data-pid="{gap[0]}"][data-slot="{gap[1]}"][data-idx="{gap[2]}"]', 0.8)
    r.cap("<b>als kans 30% dan</b>: soms een vuurwerkshow")
    r.add("Besturing", "if-chance")
    r.add("Afspelen", "play")
    r.open_last(); r.select("#bsAnim", 13); r.number("#bsDurN", 12); r.ok()
    r.cap("<b>bij tik op RopeLight</b>: tik op de figuur voor een bliksem")
    r.add("Starten", "ontap")
    r.add("Afspelen", "play")
    r.open_last(); r.select("#bsAnim", 25); r.number("#bsDurN", 3); r.ok()
    r.cap("<b>Opslaan</b> en kijken in de tekstweergave")
    r.tap("#bxSave", 1.2)
    if page.locator("#bxText").count():
        r.tap("#bxText", 3.0)
        r.tap("#bxText", 0.8)
    r.cap("&#9654;&#128065; in de simulatie: je ziet welk blok speelt", 1.0)
    r.tap("#bxSim", 9)
    r.cap("&#9654;&#128161; en op RopeLight zelf", 1.0)
    r.tap("#bxPlay", 10)
    r.cap("Zet hem in een show of laat hem elke avond spelen via Instellen &rarr; Tijdvakken", 3.5, step=False)
    if page.locator("#bxStop").is_visible():
        r.tap("#bxStop", 1)


def run(name, fn):
    with sync_playwright() as pw:
        b = pw.chromium.launch(channel="msedge", headless=True)
        ctx = b.new_context(viewport={"width": W, "height": H}, device_scale_factor=2, is_mobile=True, has_touch=True,
                            record_video_dir=OUT, record_video_size={"width": W, "height": H})
        page = ctx.new_page()
        setup(page, {'demo-1-eerste-demo': 'Eerste demo', 'demo-2-avondshow': 'Avondshow'}.get(name))
        fn(page)
        time.sleep(0.5)
        v = page.video
        ctx.close(); b.close()
        dst = os.path.join(OUT, name + ".webm")
        if os.path.exists(dst):
            os.remove(dst)
        os.replace(v.path(), dst)
        print("video:", dst)


if __name__ == "__main__":
    which = sys.argv[2] if len(sys.argv) > 2 else "both"
    if which in ("both", "simple"):
        run("demo-1-eerste-demo", simple)
    if which in ("both", "advanced"):
        run("demo-2-avondshow", advanced)
