// Simulatie in de webpagina (mockups 1-4): een ander ontwerp bekijken, bespelen en bewerken
// terwijl de echte RopeLight gewoon doorspeelt. Gebruikt window.Sim (sim.js).
//
// Hoe het werkt: zolang de simulatie open is, stuurt een kleine "wissel" in fetch() de verzoeken
// van de bestaande pagina (Spelen, Maken) naar de firmware in de browser in plaats van naar de
// kerstman. De editors (groepen, scènes, shows, demo's, paletten) werken daardoor ongewijzigd op het
// gesimuleerde ontwerp; na elke wijziging gaat de nieuwe profieltekst naar RopeLight met
// POST /api/profile/save?i=N (alleen voor een ontwerp dat niet actief is).
//
// Haakjes in de rest van de pagina: Simuleren-knop in de ontwerpenlijst (renderProfiles wordt
// omwikkeld), en de bestaande globale functies loadMap, loadDesign, load, drawLeds, pos, modeName.
// Voor andere scripts: window.SimUI = {open(i), openActive(), close(), active(), target()}.
"use strict";
(function () {
  if (!window.Sim) return;
  const netFetch = window.fetch.bind(window);
  const U = {on: false, idx: -1, name: "", edit: false, target: "sim", real: null, realPos: [], realRgb: null,
    backup: null, saveTimer: 0, saveMsg: "", frames: 0, fps: 0, raf: 0, last: 0, busy: false};

  // ---------------------------------------------------------------- opmaak
  const css = document.createElement("style");
  css.textContent = `
.simBtn{background:#0f6f68!important;color:#fff!important}
#simLabel{position:absolute;left:62px;top:12px;background:#16a89c;color:#fff;font-weight:800;font-size:13px;letter-spacing:.5px;
  border-radius:12px;padding:3px 10px;pointer-events:none;display:none;z-index:3}
#simRealBox{position:absolute;right:8px;bottom:8px;width:31%;max-width:190px;aspect-ratio:1;border:1px solid #555;border-radius:10px;
  background:#000;overflow:hidden;display:none;z-index:3;cursor:pointer}
#simRealBox canvas{width:100%;height:100%;display:block}
#simRealBox small{position:absolute;left:0;right:0;bottom:3px;text-align:center;font-size:11px;color:#ddd;pointer-events:none}
#simSimCap{position:absolute;bottom:8px;font-size:13px;color:#ddd;display:none;pointer-events:none}
body.simOn #simLabel,body.simOn #simRealBox{display:block}
#simBanner{display:none;align-items:center;gap:8px;background:#0a2624;border:1px solid #2a7a73;border-radius:8px;padding:8px 10px;
  margin:0 0 8px;color:#9ff0e8;font-size:14px}
#simBanner .t{flex:1}#simBanner b{color:#fff}
#simBanner .btn{padding:8px 10px;font-size:13px;flex:none;display:inline-block}
#simBanner .go{background:#b8231c;color:#fff}
body.simOn #simBanner{display:flex}
#simSeg{display:none;margin:0 0 8px}body.simOn #simSeg{display:flex}
#simSeg button.sel{background:#0f6f68}
#simSeg button[data-v=both]{display:none}
#simInfo{display:none;font-size:12px;color:#999}#simInfo .g{color:#7c7}
body.simOn #simInfo{display:block}
#simTag{display:none;background:#0f6f68;border-radius:9px;padding:0 7px;margin-left:5px;font-size:11px;color:#fff}
body.simOn #simTag{display:inline-block}
body.simOn #bar .prog i{background:#3cc9bd}
@media (min-width:800px){
  body.simOn #view{gap:0}
  body.simOn #simRealBox{position:relative;right:auto;bottom:auto;width:auto;max-width:50%;height:100%;border:0;border-right:1px solid #333;border-radius:0;cursor:default}
  body.simOn #live{max-width:50%}
  body.simOn #simLabel{left:calc(50% + 16px)}
  body.simOn #simSimCap{display:block;left:calc(50% + 16px)}
  #simRealBox small{text-align:left;left:14px;font-size:13px;bottom:8px}
  #simSeg button[data-v=both]{display:block}
}`;
  document.head.appendChild(css);

  const $ = id => document.getElementById(id);
  const view = $("view"), live = $("live");
  view.insertAdjacentHTML("afterbegin", '<div id="simRealBox" title="De echte RopeLight"><canvas width="300" height="300"></canvas><small>&#128161; RopeLight live</small></div>');
  view.insertAdjacentHTML("beforeend", '<div id="simLabel">SIMULATIE</div><div id="simSimCap"></div>');
  const realCv = document.querySelector("#simRealBox canvas");
  $("panel").insertAdjacentHTML("afterbegin", '<div id="simBanner"><span class="t"></span>' +
    '<button class="btn" id="simStop">Stoppen</button><button class="btn go" id="simGo">Naar RopeLight</button></div>');
  $("t-anim").insertAdjacentHTML("afterbegin", '<div class="seg" id="simSeg"><button data-v="sim">&#128065; Simulatie</button>' +
    '<button data-v="real">&#128161; RopeLight</button><button data-v="both">Beide</button></div>');
  const bar = $("bar");
  if ($("bTags")) $("bTags").insertAdjacentHTML("afterend", '<span id="simTag"></span>');
  bar.insertAdjacentHTML("beforeend", '<div id="simInfo"></div>');
  $("simStop").onclick = () => close();
  $("simGo").onclick = () => toReal();
  document.querySelectorAll("#simSeg button").forEach(b => b.onclick = () => setTarget(b.dataset.v));
  // op de telefoon: tik op het kleine beeld = even de echte RopeLight groot (en terug)
  $("simRealBox").onclick = () => { if (innerWidth < 800) setTarget(U.target === "real" ? "sim" : "real"); };

  // ---------------------------------------------------------------- welke verzoeken gaan naar de simulatie
  const DESIGN = [/^\/api\/design$/, /^\/api\/group/, /^\/api\/scene/, /^\/api\/showdef/, /^\/api\/slots$/, /^\/api\/palette$/,
    /^\/api\/prog/, /^\/api\/highlight$/, /^\/api\/map/, /^\/api\/profile\/edit$/];
  const VIEW = [/^\/api\/pixels$/, /^\/api\/tap$/, /^\/api\/findled$/];
  const PLAY = [/^\/api\/mode$/, /^\/api\/opts$/, /^\/api\/fav\/play$/, /^\/api\/nav$/, /^\/api\/nav\/demo$/, /^\/api\/text$/];   // nav: statusbalk
  const SETTINGS = [/^\/api\/bright$/, /^\/api\/speed$/, /^\/api\/hue$/];
  // alles wat het ontwerp verandert: daarna opslaan op RopeLight
  const SAVES = [/^\/api\/group(\/move)?$/, /^\/api\/scene$/, /^\/api\/scene\/import$/, /^\/api\/showdef$/, /^\/api\/showdef\/import$/,
    /^\/api\/slots$/, /^\/api\/palette$/, /^\/api\/prog$/, /^\/api\/prog\/import$/, /^\/api\/profile\/edit$/, /^\/api\/map(\/transform|\/led)?$/];
  // statusvelden die altijd van de echte RopeLight komen (Instellen-tabblad, wifi, tijd)
  const REAL_KEYS = ["bright", "speed", "hue", "sched", "sched_on", "sched_off", "time", "sleeping", "wifi", "ip", "newyear",
    "cat_off", "max_gap_ms", "amps", "max_ma", "limited", "auth", "uptime_ms", "slot"];
  const is = (list, p) => list.some(r => r.test(p));

  function simResponse(r) {
    return new Response(r.bytes, {status: r.status, headers: {"Content-Type": r.type || "text/plain"}});
  }
  async function bodyOf(init) {
    const b = init && init.body;
    if (b == null) return [null, false];
    if (b instanceof URLSearchParams) return [b.toString(), true];
    if (typeof b === "string") {
      const h = init.headers && (init.headers["Content-Type"] || init.headers["content-type"] ||
        (init.headers.get && init.headers.get("Content-Type")));
      return [b, !!(h && h.includes("x-www-form-urlencoded"))];
    }
    if (b instanceof Blob) return [await b.text(), false];
    return [String(b), false];
  }
  function mergeStatus(s) {
    if (U.real) for (const k of REAL_KEYS) if (k in U.real) s[k] = U.real[k];
    s.sim_view = true;
    return s;
  }

  window.fetch = async function (input, init) {
    if (!U.on || typeof input !== "string") return netFetch(input, init);
    const url = new URL(input, location.href);
    if (url.origin !== location.origin) return netFetch(input, init);
    const p = url.pathname, method = ((init && init.method) || "GET").toUpperCase(), rel = p + url.search;
    const toSim = async () => { const [b, form] = await bodyOf(init); return Sim.request(method, rel, b, form); };

    if (p === "/api/status") {
      if (U.target === "real") return netFetch(input, init).then(async r => {
        if (!r.ok) return r;
        const s = await r.json(); U.real = s; s.profile = U.name; s.roles = U.roles;
        return new Response(JSON.stringify(s), {status: 200, headers: {"Content-Type": "application/json"}});
      });
      const s = mergeStatus(Sim.status());
      return new Response(JSON.stringify(s), {status: 200, headers: {"Content-Type": "application/json"}});
    }
    if (p === "/api/profile/activate" || (p === "/api/profile" && method === "DELETE" && +url.searchParams.get("i") === U.idx)) {
      await flushSave();
      const r = await netFetch(input, init);
      close(true);
      return r;
    }
    if (is(SETTINGS, p)) {                              // helderheid/snelheid/kleur: RopeLight, en de simulatie doet mee
      const r = await netFetch(input, init);
      try { await toSim(); } catch (e) {}
      return r;
    }
    // Favorieten staan op RopeLight. Bewaren in de simulatie: eerst de opties van de simulatie naar RopeLight
    // (de favoriet neemt die mee), daarna ook in de simulatie, zodat afspelen daar ook werkt.
    if (/^\/api\/fav\/(save|del)$/.test(p) && method === "POST" && U.target !== "real") {
      if (p.endsWith("save")) {
        const m = url.searchParams.get("m");
        try {
          const o = JSON.parse(Sim.request("GET", "/api/opts?m=" + m).text);
          await netFetch(`/api/opts?m=${m}&reset=1`, {method: "POST"});
          for (let k = 0; k < (o.v || []).length; k++)
            if ((o.set >> k) & 1) await netFetch(`/api/opts?m=${m}&k=${k}&v=${o.v[k]}`, {method: "POST"});
        } catch (e) {}
      }
      const r = await netFetch(input, init);
      try { await toSim(); } catch (e) {}
      return r;
    }
    // Teksten horen bij het ontwerp: in de simulatie bewaren; ander ontwerp -> ontwerp opslaan, eigen ontwerp -> ook RopeLight
    if (p === "/api/text" && method === "POST" && U.target !== "real") {
      const r = await toSim();
      if (U.edit) { if (r.ok) scheduleSave(); return simResponse(r); }
      return netFetch(input, init);
    }
    if (is(PLAY, p)) {
      if (U.target === "real") return netFetch(input, init);
      const r = await toSim();
      if (U.target === "both") return netFetch(input, init);
      return simResponse(r);
    }
    // Ander ontwerp (edit): alles van het ontwerp naar de simulatie. Het actieve ontwerp gesimuleerd: bewerken
    // gaat gewoon naar RopeLight; scène/show spelen volgt de schakelaar; demo's (▶💡 in de blokken) altijd RopeLight.
    const designHere = U.edit ? is(DESIGN, p) : ((p === "/api/map" && method === "GET") ||
      (U.target === "sim" && /^\/api\/(scene|showdef)\/play$/.test(p)));
    if (designHere || is(VIEW, p)) {
      const r = await toSim();
      if (U.edit && method !== "GET" && r.ok && is(SAVES, p)) scheduleSave();
      if (/\/api\/(scene|showdef|prog)\/play$/.test(p) && U.target === "real") setTarget("sim");
      return simResponse(r);
    }
    return netFetch(input, init);
  };

  // Exporteren (<a download href="/api/.../export">) gaat buiten fetch om. Bij een ander ontwerp in de simulatie:
  // via fetch (dus de simulatie) en als bestand aanbieden.
  document.addEventListener("click", async e => {
    const a = e.target.closest && e.target.closest('a[download][href^="/api/"]');
    if (!a || !U.on || !U.edit) return;
    e.preventDefault();
    try {
      const r = await window.fetch(a.getAttribute("href"));
      if (!r.ok) { alert("Exporteren lukt niet: " + await r.text()); return; }
      const txt = await r.text(), cd = r.headers.get("Content-Disposition") || "", m = /filename="?([^";]+)/.exec(cd);
      // de simulatie geeft geen bestandsnaam mee: zelfde namen als RopeLight (scene-..., show-..., demo-naam)
      const nm = /^(scene|show)=([^|\n]+)/m.exec(txt) || /^(name)=([^\n]+)/m.exec(txt);
      const guess = nm ? (nm[1] === "name" ? "" : nm[1] + "-") + nm[2].trim() + ".txt" : "export.txt";
      const url = URL.createObjectURL(new Blob([txt], {type: "text/plain"})), l = document.createElement("a");
      l.href = url; l.download = (m && m[1]) || a.getAttribute("download") || guess;
      document.body.appendChild(l); l.click(); l.remove();
      setTimeout(() => URL.revokeObjectURL(url), 5000);
    } catch (err) { alert("Exporteren lukt niet: " + err.message); }
  }, true);

  // ---------------------------------------------------------------- opslaan op RopeLight
  function scheduleSave() {
    clearTimeout(U.saveTimer);
    U.saveMsg = "opslaan...";
    renderBanner();
    U.saveTimer = setTimeout(doSave, 700);
  }
  async function doSave() {
    U.saveTimer = 0;
    if (!U.on || !U.edit) return;
    try {
      const r = await netFetch("/api/profile/save?i=" + U.idx, {method: "POST", headers: {"Content-Type": "text/plain"}, body: Sim.profileText()});
      U.saveMsg = r.ok ? "opgeslagen &#10003;" : "opslaan mislukt: " + (await r.text());
    } catch (e) { U.saveMsg = "opslaan mislukt (geen verbinding)"; }
    renderBanner();
  }
  async function flushSave() { if (U.saveTimer) { clearTimeout(U.saveTimer); await doSave(); } }

  // ---------------------------------------------------------------- openen / sluiten
  async function open(i, opts) {
    if (U.busy) return;
    U.busy = true;
    try {
      const [prof, txt] = await Promise.all([netFetch("/api/profiles").then(r => r.json()),
        netFetch("/api/profile/export?i=" + i).then(r => r.ok ? r.text() : Promise.reject(new Error("ontwerp niet gevonden")))]);
      if (U.backup === null) U.backup = await netFetch("/api/backup").then(r => r.ok ? r.text() : "").catch(() => "");
      await Sim.load();
      if (U.on) await flushSave();                    // eerst het vorige ontwerp bewaren (profileText is daarna het nieuwe)
      const o = Sim.open(txt, U.backup);
      if (o.error) { alert("Simuleren lukt niet: " + o.error); return; }
      const real = await netFetch("/api/status").then(r => r.json()).catch(() => null);
      U.real = real;
      if (real) Sim.set({bright: real.bright, speed: real.speed, hue: real.hue});
      U.on = true; U.idx = i; U.name = o.name; U.roles = o.design.roles_present;
      U.edit = i !== prof.active; U.saveMsg = "";
      document.body.classList.add("simOn");
      const rm = await netFetch("/api/map").then(r => r.text()).catch(() => "");
      U.realPos = rm.trim() ? rm.trim().split("\n").map(l => l.split(" ").map(Number)) : [];
      setTarget("sim");
      if (typeof loadMap === "function") await loadMap();
      if (typeof loadDesign === "function") await loadDesign().catch(() => {});
      if (typeof load === "function") load();
      if (!(opts && opts.stay)) { const nb = document.querySelector('nav button[data-t="t-anim"]'); if (nb) nb.click(); }
      startLoops();
    } catch (e) { alert("Simuleren lukt niet: " + e.message); }
    finally { U.busy = false; }
  }
  async function openActive(opts) {
    const prof = await netFetch("/api/profiles").then(r => r.json());
    return open(prof.active, Object.assign({stay: true}, opts));
  }
  async function close(silent) {
    if (!U.on) return;
    await flushSave();
    U.on = false; U.idx = -1;
    cancelAnimationFrame(U.raf);
    document.body.classList.remove("simOn");
    if (typeof loadMap === "function") await loadMap();
    if (typeof loadDesign === "function") await loadDesign().catch(() => {});
    if (typeof load === "function") load();
  }
  async function toReal() {
    const i = U.idx, name = U.name;
    if (!U.edit) { close(); return; }
    if (!confirm(`"${name}" op RopeLight zetten? Dan speelt RopeLight dit ontwerp.`)) return;
    await flushSave();
    const r = await netFetch("/api/profile/activate?i=" + i, {method: "POST"});
    if (!r.ok) { alert(await r.text()); return; }
    await close();
  }
  function setTarget(v) {
    U.target = v;
    document.querySelectorAll("#simSeg button").forEach(b => b.classList.toggle("sel", b.dataset.v === v));
    renderBanner();
    if (typeof load === "function") load();
  }
  function renderBanner() {
    const t = document.querySelector("#simBanner .t");
    if (!t) return;
    const making = $("t-design") && $("t-design").classList.contains("sel");
    if (making && U.edit) t.innerHTML = `Je bewerkt <b>${esc(U.name)}</b>. Wordt bewaard in dat ontwerp.` + (U.saveMsg ? ` <small>${U.saveMsg}</small>` : "");
    else if (U.target === "real") t.innerHTML = `Je kiest nu voor <b>RopeLight</b>; de simulatie (${esc(U.name)}) loopt door.`;
    else if (U.target === "both") t.innerHTML = `Je kiest nu voor <b>beide</b>.`;
    else t.innerHTML = `Je kiest nu voor <b>de simulatie</b>.`;
    $("simGo").textContent = U.edit ? "Naar RopeLight" : "Klaar";
    $("simTag").textContent = "simulatie: " + U.name;
    $("simSimCap").textContent = U.name;
  }
  const esc = s => String(s).replace(/[&<>"]/g, c => ({"&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;"}[c]));
  document.querySelectorAll("nav button").forEach(b => b.addEventListener("click", () => setTimeout(renderBanner, 0)));

  // ---------------------------------------------------------------- beelden
  // Snel tekenen (60 beelden/s): leds als stipjes in een klein beeld, dat vergroot en vervaagd
  // de gloed geeft, met de scherpe stipjes erover. drawLeds() van de pagina is te traag voor elk beeld.
  const off = document.createElement("canvas"); off.width = off.height = 256;
  const offCtx = off.getContext("2d");
  const offImg = offCtx.createImageData(256, 256);
  function drawSim(rgb, P) {
    const cv = live, ctx = cv.getContext("2d"), d = offImg.data;
    d.fill(0);
    for (let i = 0; i < P.length; i++) {
      const r = rgb[3 * i], g = rgb[3 * i + 1], b = rgb[3 * i + 2], x = P[i][0] | 0, y = P[i][1] | 0, lit = r + g + b;
      for (let dy = -2; dy <= 2; dy++) for (let dx = -2; dx <= 2; dx++) {
        const r2 = dx * dx + dy * dy;
        if (r2 > 4) continue;                            // rondje met straal 2
        const xx = x + dx, yy = y + dy;
        if (xx < 0 || yy < 0 || xx > 255 || yy > 255) continue;
        const k = (yy * 256 + xx) * 4;
        if (lit) {
          const f = r2 > 2 ? 0.55 : 1;
          d[k] = Math.max(d[k], r * f); d[k + 1] = Math.max(d[k + 1], g * f); d[k + 2] = Math.max(d[k + 2], b * f); d[k + 3] = 255;
        } else if (r2 <= 1 && !d[k + 3]) { d[k] = d[k + 1] = d[k + 2] = 34; d[k + 3] = 255; }
      }
    }
    offCtx.putImageData(offImg, 0, 0);
    const W = cv.width;
    ctx.globalCompositeOperation = "source-over"; ctx.filter = "none";
    ctx.fillStyle = "#000"; ctx.fillRect(0, 0, W, cv.height);
    ctx.imageSmoothingEnabled = true;
    ctx.globalCompositeOperation = "lighter";
    ctx.filter = `blur(${Math.round(W / 70)}px)`;
    ctx.drawImage(off, 0, 0, W, W); ctx.drawImage(off, 0, 0, W, W);
    ctx.filter = "none";
    ctx.drawImage(off, 0, 0, W, W);
    ctx.globalCompositeOperation = "source-over";
  }
  // drawLeds van de pagina: in de simulatie tekent deze lus zelf (liveLoop en editors laten we met rust)
  const origDrawLeds = window.drawLeds;
  if (typeof origDrawLeds === "function") window.drawLeds = function (rgb) { if (!U.on) return origDrawLeds.apply(this, arguments); };

  function startLoops() {
    cancelAnimationFrame(U.raf);
    U.last = performance.now();
    const step = now => {
      if (!U.on) return;
      const dt = Math.min(200, now - U.last); U.last = now;
      let f = null;
      try { f = Sim.frame(dt); } catch (e) { console.error(e); }
      const busy = (window.toolDraw && toolDraw()) || (window.designDraw && designDraw());   // editors tekenen zelf
      if (f && !busy && typeof pos !== "undefined" && pos.length) drawSim(f, pos);
      U.frames++;
      U.raf = requestAnimationFrame(step);
    };
    U.raf = requestAnimationFrame(step);
    if (!startLoops.slow) { startLoops.slow = true; realLoop(); infoLoop(); }
  }
  // de echte RopeLight klein (of links, op een breed scherm)
  async function realLoop() {
    while (true) {
      if (U.on && !document.hidden && U.realPos.length && !document.body.classList.contains("liveOff")) {   // live uit: alleen simulatie
        try { U.realRgb = new Uint8Array(await (await netFetch("/api/pixels")).arrayBuffer()); drawReal(); } catch (e) {}
      }
      await new Promise(r => setTimeout(r, U.on ? 150 : 1000));
    }
  }
  function drawReal() {
    const cv = realCv, r = cv.getBoundingClientRect(), W = Math.max(60, Math.round(Math.min(r.width, r.height) * (devicePixelRatio || 1)));
    if (cv.width !== W) { cv.width = W; cv.height = W; }
    const ctx = cv.getContext("2d"), S = W / 256, rgb = U.realRgb, R = Math.max(1.5, W / 110);
    ctx.globalCompositeOperation = "source-over"; ctx.fillStyle = "#000"; ctx.fillRect(0, 0, W, W);
    ctx.globalCompositeOperation = "lighter";
    for (let i = 0; i < U.realPos.length; i++) {
      const a = rgb[3 * i], g = rgb[3 * i + 1], b = rgb[3 * i + 2];
      const x = (U.realPos[i][0] + 0.5) * S, y = (U.realPos[i][1] + 0.5) * S;
      ctx.fillStyle = a + g + b ? `rgb(${a},${g},${b})` : "#222";
      ctx.beginPath(); ctx.arc(x, y, a + g + b ? R : R / 2, 0, 6.2832); ctx.fill();
    }
  }
  async function infoLoop() {
    let t0 = performance.now();
    while (true) {
      if (U.on && !document.hidden) {
        if (U.target !== "real") { try { U.real = await netFetch("/api/status").then(r => r.json()); } catch (e) {} }
        const now = performance.now();
        U.fps = Math.round(U.frames * 1000 / (now - t0)); U.frames = 0; t0 = now;
        const s = U.real;
        let what = "?";
        if (s) {
          const nm = typeof modeName === "function" ? modeName(s.play) : s.mode_name;
          what = (s.play === 51 && s.scene_name ? "&#127916; " + s.scene_name : nm) + (s.mode === 22 && s.show_count ? ` &middot; Show ${esc(s.show_name || "")} ${s.show_pos}/${s.show_count}` : "");
        }
        const off = Sim.request("GET", "/api/design").json().groups.filter(g => g.roles.includes("uit")).reduce((n, g) => n + g.n, 0);
        $("simInfo").innerHTML = `<span class="g">&#9679; RopeLight speelt door: ${what}</span><br>simulatie op je ${innerWidth < 800 ? "telefoon" : "computer"} &middot; ${U.fps} beelden/s` +
          (off ? ` &middot; ${off} leds blijven uit (rol Altijd uit)` : "");
      }
      await new Promise(r => setTimeout(r, 2000));
    }
  }

  // ---------------------------------------------------------------- Simuleren-knop in de ontwerpenlijst
  const origRender = window.renderProfiles;
  if (typeof origRender === "function") {
    window.renderProfiles = async function () {
      const r = await origRender.apply(this, arguments);
      try {
        const list = $("pList"), P = typeof dzProfiles !== "undefined" ? dzProfiles : null;
        if (!list || !P) return r;
        [...list.children].forEach((row, k) => {
          const p = P.list[k];
          if (!p || p.i === P.active || row.querySelector(".simBtn")) return;
          const b = document.createElement("button");
          b.className = "btn sm simBtn"; b.innerHTML = U.on && U.idx === p.i ? "&#128065; Bezig" : "&#128065; Simuleren";
          b.onclick = () => open(p.i);
          const use = row.querySelector("button");
          row.insertBefore(b, use || null);
        });
      } catch (e) {}
      return r;
    };
  }

  window.SimUI = {open, openActive, close, active: () => U.on, target: () => U.target, index: () => U.idx, editing: () => U.on && U.edit};
})();
