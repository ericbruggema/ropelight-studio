// Live-knoppen (Flits, Zwart, crossfader) op het tabblad Live, en het bedieningsscherm: een scherm vol grote
// tegels voor een tablet aan de muur of op een feest (ook via http://ropelight-studio.local/#bediening).
// Firmware: live.h (POST /api/live, /api/xfade; status: flash, flash_hz, blackout, xf_mix, xf_to).
// Gebruikt uit index.html: $, escH, groups, modeName, isOff, dzShows/dzScenes/dzProgs, realFetch, liveSt, st,
// pollLive, load, pos (ledposities), nowText.
"use strict";
(() => {
  const css = document.createElement("style");
  css.textContent = `
.lvKeys{display:flex;gap:8px;margin:2px 0 8px}
.lvKeys button{flex:1;min-height:52px;border-radius:10px;border:1px solid #3a3a46;background:#22222b;color:#eee;font-size:16px;font-weight:600;cursor:pointer;touch-action:none;user-select:none;-webkit-user-select:none}
.lvKeys button.on{background:#f4f4f4;color:#111;border-color:#fff}
.lvKeys button.blk.on{background:#b3261e;color:#fff;border-color:#ff6b62;box-shadow:0 0 0 2px #ff6b6255}
.lvKeys button small{display:block;font-size:11px;font-weight:400;opacity:.75}
.lvRow{display:flex;align-items:center;gap:8px;font-size:13px;color:#aaa}.lvRow input{flex:1;min-width:0}
.xfBox{display:flex;align-items:center;gap:8px;margin:4px 0}.xfBox b{flex:none;width:18px;text-align:center;color:#ff8ec4}
.xfBox input{flex:1;min-width:0;height:34px}
#xfTo{width:100%;font-size:15px;padding:8px;border-radius:8px;border:1px solid #333;background:#1c1c1c;color:#eee;margin:2px 0 4px}
#xfInfo{font-size:12px;color:#999;min-height:16px}
#kioskGo{width:100%;margin-top:10px;padding:13px;font-size:16px;background:#2a1a26;border:1px solid #6a3a58}
#kiosk{position:fixed;inset:0;z-index:70;background:#08080b;color:#eee;display:flex;flex-direction:column;overflow:hidden;
 padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)}
#kiosk[hidden]{display:none}
.kTop{flex:none;display:flex;align-items:center;gap:10px;padding:8px 12px;background:#111116;border-bottom:1px solid #24242c}
.kTop canvas{flex:none;height:110px;width:110px;background:#000;border-radius:10px}
.kNow{flex:1;min-width:0}.kNow b{display:block;font-size:20px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.kNow small{display:block;color:#999;font-size:13px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.kTop .kx{flex:none;width:54px;height:54px;border-radius:12px;border:1px solid #3a3a46;background:#1c1c24;color:#eee;font-size:26px;cursor:pointer}
.kTop .kfs{font-size:20px}
.kCtl{flex:none;display:flex;flex-wrap:wrap;gap:8px;padding:10px 12px 4px}
.kCtl button{flex:1 1 120px;min-height:64px;border-radius:14px;border:1px solid #3a3a46;background:#1c1c24;color:#eee;font-size:19px;font-weight:700;cursor:pointer;touch-action:none;user-select:none;-webkit-user-select:none}
.kCtl button.on{background:#f4f4f4;color:#111}
.kCtl button.blk.on{background:#b3261e;color:#fff;border-color:#ff6b62;animation:kBlk 1.2s ease-in-out infinite}
@keyframes kBlk{50%{box-shadow:0 0 0 4px #ff6b6266}}
.kCtl button.pw.off{background:#3a1715;border-color:#7a2a26}
.kBr{flex:none;display:flex;align-items:center;gap:12px;padding:4px 16px 8px;font-size:15px;color:#bbb}.kBr input{flex:1;min-width:0;height:40px}
.kBody{flex:1;overflow-y:auto;padding:0 12px 24px;-webkit-overflow-scrolling:touch}
.kBody h4{margin:14px 2px 8px;font-size:14px;color:#999;text-transform:uppercase;letter-spacing:.08em;display:flex;align-items:center;gap:8px}
.kBody h4 button{margin-left:auto;background:none;border:1px solid #3a3a46;color:#bbb;border-radius:8px;padding:4px 10px;font-size:12px;cursor:pointer;text-transform:none;letter-spacing:0}
.kGrid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:10px}
.kGrid button{min-height:86px;border-radius:16px;border:2px solid #2a2a34;background:#16161d;color:#eee;font-size:18px;font-weight:600;cursor:pointer;padding:10px;line-height:1.2;word-break:break-word}
.kGrid button i{display:block;font-style:normal;font-size:22px;margin-bottom:4px}
.kGrid button.play{border-color:#ff6b62;background:#2d1517;box-shadow:0 0 14px #ff6b6244}
.kGrid button.fav{border-style:dashed}.kGrid button.fav.sel{border-style:solid;border-color:#ffb347}
@media (max-width:520px){.kGrid{grid-template-columns:repeat(2,1fr)}.kTop canvas{height:76px;width:76px}.kNow b{font-size:16px}
 .kCtl button{min-height:56px;font-size:16px;flex-basis:30%}.kGrid button{min-height:72px;font-size:15px}}
`;
  document.head.appendChild(css);

  const S = () => liveSt || st || {};
  const setSt = j => { if (!simOn()) { st = j; stSeq++; } liveSt = j; };   // ook de statusbalk: geen ouder antwoord eroverheen
  const post = async u => {
    try { const r = await realFetch(u, {method: "POST"}); if (r.ok && /json/.test(r.headers.get("Content-Type") || "")) setSt(await r.json()); }
    catch (e) {}
    sync();
  };

  // ------------------------------------------------------------------ flitsen en zwart (gedeeld door Live en het scherm)
  let hz = 8; try { hz = +localStorage.getItem("flashHz") || 8; } catch (e) {}
  let flashSrc = 0, flashT = 0;                            // flashSrc: 1 = vastgehouden, 2 = vast aan
  function flashSet(on, src) {
    if (on) flashSrc |= src; else flashSrc &= ~src;
    clearInterval(flashT);
    post(`/api/live?flash=${flashSrc ? 1 : 0}&hz=${hz}`);
    if (flashSrc) flashT = setInterval(() => post(`/api/live?flash=1&hz=${hz}`), 3000);   // firmware: 10 s niets = uit
  }
  function holdBtn(b) {                                     // ingedrukt = flitsen, loslaten = stoppen
    const up = e => { if (b._held) { b._held = false; flashSet(false, 1); } };
    b.addEventListener("pointerdown", e => { e.preventDefault(); b._held = true; try { b.setPointerCapture(e.pointerId); } catch (x) {} flashSet(true, 1); });
    ["pointerup", "pointercancel", "lostpointercapture"].forEach(t => b.addEventListener(t, up));
    b.addEventListener("contextmenu", e => e.preventDefault());
  }
  const blackToggle = () => post("/api/live?blackout=t");

  // ------------------------------------------------------------------ kaartje op Live
  const live = $("t-live"), first = live && live.querySelector(".card");
  if (!first) return;
  first.insertAdjacentHTML("afterend", `<div class="card" id="lvKeysCard"><h3>Live-knoppen</h3>
<div class="lvKeys"><button type="button" id="lvFlash">Flits<small>vasthouden</small></button>
<button type="button" id="lvFlashLock">Flits vast<small>aan/uit</small></button>
<button type="button" class="blk" id="lvBlack">Zwart<small>aan/uit</small></button></div>
<div class="lvRow">Flitstempo <input type="range" min="1" max="25" id="lvHz"><span id="lvHzV"></span></div>
<h3 style="margin-top:12px">Crossfader</h3>
<select id="xfTo"></select>
<div class="xfBox"><b>A</b><input type="range" min="0" max="255" value="0" id="xfMix"><b>B</b></div>
<div id="xfInfo"></div>
<button type="button" class="btn" id="kioskGo">&#9638; Bedieningsscherm</button></div>`);
  holdBtn($("lvFlash"));
  $("lvFlashLock").onclick = () => flashSet(!(flashSrc & 2), 2);
  $("lvBlack").onclick = blackToggle;
  $("lvHz").value = hz; $("lvHzV").textContent = hz + "/s";
  $("lvHz").oninput = e => { hz = +e.target.value; $("lvHzV").textContent = hz + "/s"; };
  $("lvHz").onchange = () => { try { localStorage.setItem("flashHz", hz); } catch (e) {} if (flashSrc) post(`/api/live?flash=1&hz=${hz}`); };

  // Crossfader: sleutels zoals "bij opstarten" (0..109 animatie, 140+ scène, 160+ demo, 180+ show)
  const keyLabel = k => k >= 180 ? "Show " + ((dzShows()[k - 180] || {}).name || "")
    : k >= 160 ? "Demo " + ((dzProgs()[k - 160] || {}).name || "") : k >= 140 ? "Scène " + ((dzScenes()[k - 140] || {}).name || "")
    : modeName(k).replace(/&[a-z]+;/g, "→");
  let xfSig = "";
  function fillXf() {
    const sh = dzShows(), sc = dzScenes(), pr = dzProgs();
    const sig = [sh, sc, pr].map(l => l.map(x => x.name).join("|")).join("#") + window.dzRoles;
    if (sig === xfSig || document.activeElement === $("xfTo")) return;
    xfSig = sig;
    const og = (lbl, items) => items.length ? `<optgroup label="${lbl}">${items.map(([k, n]) => `<option value="${k}">${escH(n)}</option>`).join("")}</optgroup>` : "";
    const anims = groups.flatMap(g => g[1]).filter(([m]) => m !== 1 && !isOff(m)).map(([m, n]) => [m, n.replace(/&[a-z]+;/g, "→")])
      .sort((a, b) => a[1].localeCompare(b[1], "nl"));
    const keep = $("xfTo").value;
    $("xfTo").innerHTML = og("Shows", sh.map((x, i) => [180 + i, x.name])) + og("Scènes", sc.map((x, i) => [140 + i, x.name]))
      + og("Demo's", pr.map((x, i) => [160 + i, x.name])) + og("Animaties", anims);
    if (keep && $("xfTo").querySelector(`option[value="${keep}"]`)) $("xfTo").value = keep;
  }
  let xfWant = null, xfBusy = false, xfDrag = false;
  async function xfPump() {
    if (xfBusy) return;
    xfBusy = true;
    while (xfWant !== null) {
      const m = xfWant; xfWant = null;
      try {
        const r = await realFetch(`/api/xfade?to=${$("xfTo").value}&mix=${m}`, {method: "POST"});
        if (r.ok) setSt(await r.json()); else { $("xfInfo").textContent = await r.text(); xfDrag = false; $("xfMix").value = 0; }
      } catch (e) {}
    }
    xfBusy = false; sync();
  }
  const xfSend = m => { xfWant = m; xfPump(); };
  $("xfMix").addEventListener("input", e => { xfDrag = true; const m = +e.target.value; if (m > 0 && m < 255) xfSend(m); });
  $("xfMix").addEventListener("change", e => {
    let m = +e.target.value;
    if (m >= 235) m = 255; else if (m <= 20) m = 0;        // bijna aan een kant: helemaal
    xfDrag = false;
    if (m === 255 || m === 0) { if (S().xf_mix >= 0 || m === 255) xfSend(m); e.target.value = 0; }
    else xfSend(m);
  });

  // ------------------------------------------------------------------ bedieningsscherm
  document.body.insertAdjacentHTML("beforeend", `<div id="kiosk" hidden>
<div class="kTop"><canvas id="kCv" width="220" height="220"></canvas><div class="kNow"><b id="kNow"></b><small id="kSub"></small></div>
<button type="button" class="kx kfs" id="kFs" title="Volledig scherm">&#x26F6;</button><button type="button" class="kx" id="kX" title="Sluiten" aria-label="sluiten">&times;</button></div>
<div class="kCtl"><button type="button" id="kFlash">Flits</button><button type="button" class="blk" id="kBlack">Zwart</button><button type="button" class="pw" id="kPow"></button></div>
<div class="kBr">&#9728; <input type="range" min="1" max="255" id="kBr"><span id="kBrV"></span></div>
<div class="kBody" id="kBody"></div></div>`);
  holdBtn($("kFlash"));
  $("kBlack").onclick = blackToggle;
  $("kPow").onclick = () => $("lvPower").click();
  $("kBr").oninput = e => { $("kBrV").textContent = Math.round(e.target.value / 2.55) + "%"; };
  $("kBr").onchange = e => { $("br").value = e.target.value; post("/api/bright?b=" + e.target.value); };
  $("kFs").onclick = () => { const d = document; if (d.fullscreenElement) d.exitFullscreen(); else fsOn(); };
  $("kX").onclick = () => kiosk(false);
  $("kioskGo").onclick = () => kiosk(true);

  let favEdit = false;
  const favKey = () => "kioskFav:" + (S().profile || "");
  function favs() {
    try { const v = localStorage.getItem(favKey()); if (v) return JSON.parse(v); } catch (e) {}
    const f = new Set();                                    // standaard: de animaties uit de shows van het ontwerp
    for (const sh of dzShows()) for (const p of String(sh.items || "").split(",")) { const k = parseInt(p, 10); if (k >= 0 && k < 140) f.add(k); }
    return (f.size ? [...f] : [6, 2, 18, 24, 13, 43, 41, 20]).filter(m => !isOff(m)).slice(0, 24);
  }
  const fsOn = () => { const e = document.documentElement; try { const p = e.requestFullscreen && e.requestFullscreen(); if (p && p.catch) p.catch(() => {}); } catch (x) {} };
  let kOpen = false, kSig = "", hadOff = false;
  function kiosk(on) {
    if (on === kOpen) return;
    kOpen = on; $("kiosk").hidden = !on;
    if (on) {
      hadOff = document.body.classList.contains("liveOff");
      document.body.classList.add("liveOff");               // het gewone voorbeeld rust; het scherm haalt zelf beelden
      fsOn(); kSig = ""; renderKiosk(); kLoop();
      if (location.hash !== "#bediening") history.replaceState(null, "", "#bediening");
    } else {
      if (!hadOff) document.body.classList.remove("liveOff");
      if (document.fullscreenElement) document.exitFullscreen().catch(() => {});
      if (location.hash === "#bediening") history.replaceState(null, "", location.pathname + location.search);
    }
  }
  window.addEventListener("hashchange", () => kiosk(location.hash === "#bediening"));

  function renderKiosk() {
    const sh = dzShows(), sc = dzScenes(), pr = dzProgs(), fv = favs();
    const sig = JSON.stringify([sh.map(x => x.name), sc.map(x => x.name), pr.map(x => x.name), fv, favEdit, window.dzRoles]);
    if (sig === kSig) return;
    kSig = sig;
    const tile = (kind, i, icon, name, extra) => `<button type="button" data-k="${kind}" data-i="${i}"${extra || ""}><i>${icon}</i>${escH(name)}</button>`;
    let h = "";
    if (sh.length) h += `<h4>Shows</h4><div class="kGrid">${sh.map((x, i) => tile("show", i, "&#127916;", x.name)).join("")}</div>`;
    if (sc.length) h += `<h4>Scènes</h4><div class="kGrid">${sc.map((x, i) => tile("scene", i, "&#127912;", x.name)).join("")}</div>`;
    if (pr.length) h += `<h4>Demo's</h4><div class="kGrid">${pr.map((x, i) => tile("prog", i, "&#129513;", x.name)).join("")}</div>`;
    const all = groups.flatMap(g => g[1]).filter(([m]) => m !== 1 && !isOff(m));
    const list = favEdit ? all : fv.map(m => all.find(a => a[0] === m)).filter(Boolean);
    h += `<h4>Animaties<button type="button" id="kFav">${favEdit ? "Klaar" : "Aanpassen"}</button></h4><div class="kGrid">` +
      list.map(([m, n]) => tile("mode", m, "&#10024;", n.replace(/&[a-z]+;/g, "→"), favEdit ? ` class="fav${fv.includes(m) ? " sel" : ""}"` : "")).join("") + "</div>";
    if (favEdit) h += '<p style="color:#999;font-size:13px">Tik animaties aan of uit; alleen de gekozen staan op het scherm (onthouden in deze browser, per ontwerp).</p>';
    $("kBody").innerHTML = h;
    $("kFav").onclick = () => { favEdit = !favEdit; kSig = ""; renderKiosk(); };
    kMark();
  }
  $("kBody").addEventListener("click", e => {
    const b = e.target.closest("button[data-k]"); if (!b) return;
    const k = b.dataset.k, i = +b.dataset.i;
    if (favEdit && k === "mode") {
      const f = favs(), at = f.indexOf(i);
      if (at >= 0) f.splice(at, 1); else f.push(i);
      try { localStorage.setItem(favKey(), JSON.stringify(f)); } catch (x) {}
      kSig = ""; renderKiosk(); return;
    }
    post(k === "show" ? "/api/showdef/play?i=" + i : k === "scene" ? "/api/scene/play?i=" + i : k === "prog" ? "/api/prog/play?i=" + i : "/api/mode?m=" + i);
  });
  function kMark() {                                        // wat speelt er: tegel oplichten
    const s = S();
    document.querySelectorAll("#kBody button[data-k]").forEach(b => {
      const k = b.dataset.k, i = +b.dataset.i;
      const on = s.mode !== 255 && (k === "show" ? s.mode === 22 && s.show === i : k === "scene" ? s.play === 51 && s.scene === i
        : k === "prog" ? s.prog === i : s.play === i && !(s.prog >= 0));
      b.classList.toggle("play", !!on);
    });
  }

  // eigen voorbeeld bovenin (klein)
  async function kLoop() {
    while (kOpen) {
      if (!document.hidden && pos.length) {
        try { kDraw(new Uint8Array(await (await realFetch("/api/pixels")).arrayBuffer())); } catch (e) { await new Promise(r => setTimeout(r, 1000)); }
      }
      await new Promise(r => setTimeout(r, 120));
    }
  }
  function kDraw(rgb) {
    const cv = $("kCv"), c = cv.getContext("2d"), F = cv.width / 256;
    c.globalCompositeOperation = "source-over"; c.fillStyle = "#000"; c.fillRect(0, 0, cv.width, cv.height);
    c.globalCompositeOperation = "lighter";
    for (let i = 0; i < pos.length; i++) {
      const r = rgb[3 * i], g = rgb[3 * i + 1], b = rgb[3 * i + 2];
      if (r + g + b === 0) continue;
      c.fillStyle = `rgb(${r},${g},${b})`;
      c.beginPath(); c.arc((pos[i][0] + 0.5) * F, (pos[i][1] + 0.5) * F, 3, 0, 7); c.fill();
    }
  }

  // ------------------------------------------------------------------ toestand bijwerken (na elk statusbericht)
  function sync() {
    const s = S();
    const fl = !!s.flash, bl = !!s.blackout;
    $("lvFlash").classList.toggle("on", fl && !!(flashSrc & 1)); $("lvFlashLock").classList.toggle("on", fl && !!(flashSrc & 2));
    $("kFlash").classList.toggle("on", fl);
    for (const id of ["lvBlack", "kBlack"]) { $(id).classList.toggle("on", bl); }
    $("lvBlack").firstChild.textContent = bl ? "Zwart AAN" : "Zwart";
    $("kBlack").textContent = bl ? "Zwart AAN" : "Zwart";
    if (!fl && flashSrc && !$("lvFlash")._held && !$("kFlash")._held && !(flashSrc & 2)) { flashSrc = 0; clearInterval(flashT); }
    fillXf();
    const xf = s.xf_mix !== undefined && s.xf_mix >= 0;
    $("xfTo").disabled = xf;
    if (!xfDrag) $("xfMix").value = xf ? s.xf_mix : 0;
    if (xf && String(s.xf_to) !== $("xfTo").value && $("xfTo").querySelector(`option[value="${s.xf_to}"]`)) $("xfTo").value = s.xf_to;
    $("xfInfo").textContent = xf ? `Mengen naar ${keyLabel(s.xf_to)}: ${Math.round(s.xf_mix / 2.55)}% · helemaal naar B = dat speelt verder, terug naar A = zoals het was`
      : "Schuif naar B om te mengen naar wat je hierboven kiest.";
    if (kOpen) {
      $("kNow").textContent = typeof nowText === "function" ? nowText(s) : "";
      $("kSub").textContent = (s.profile ? s.profile : "RopeLight") + (bl ? " · ZWART" : "") + (xf ? ` · mengen ${Math.round(s.xf_mix / 2.55)}%` : "");
      $("kPow").textContent = s.mode === 255 ? "Aanzetten" : "Uitzetten";
      $("kPow").classList.toggle("off", s.mode === 255);
      if (document.activeElement !== $("kBr") && s.bright) { $("kBr").value = s.bright; $("kBrV").textContent = Math.round(s.bright / 2.55) + "%"; }
      renderKiosk(); kMark();
    }
  }
  // Na elke statusronde van index.html (pollLive, elke 1,5 s; drawMini draait op elk tabblad) bijwerken
  if (typeof window.drawMini === "function") {
    const orig = window.drawMini;
    window.drawMini = function () { orig.apply(this, arguments); sync(); };
  }
  sync();
  if (location.hash === "#bediening") setTimeout(() => kiosk(true), 300);
})();
