// Maken-tabblad: profielen, groepen (editor op het voorbeeld bovenaan), scènes met lagen en shows.
// Ook de tijdvakken (Instellen) staan hier, omdat ze bij het ontwerp horen.
// Wordt door web/embed.py in index.html gezet. Gebruikt uit index.html: $, OPTS,
// optDefaultByte, groups (animatielijst), ROLE_ANIMS, modeName, keyName, st, loadMap, pos, load.
"use strict";

const ROLES = [
  ["wiel", "Wiel", "draait rond (Wielen, Fietsen)"],
  ["midden", "Midden", "middelpunt voor rimpels en golven"],
  ["focus", "Focus", "tweede middelpunt (bv. een hart of logo)"],
  ["top", "Top", "bovenkant / punt (Ruitenwisser, Ho-ho-ho)"],
  ["zwaai", "Zwaaien", "deel dat zwaait (Zwaaien, Fietsen)"],
  ["trap", "Trappen", "twee delen om de beurt (Fietsen)"],
  ["puls", "Pulseren", "pulseert mee bij Ho-ho-ho"],
  ["uit", "Altijd uit", "blijft donker (verborgen stukjes slang)"],
];
const ROLE_BIT = Object.fromEntries(ROLES.map(([id], k) => [id, 1 << k]));
const MODE_NEEDS = {7: ROLE_BIT.zwaai, 8: ROLE_BIT.wiel, 9: ROLE_BIT.wiel, 23: ROLE_BIT.puls};
const modeOff = (m, roles) => MODE_NEEDS[m] !== undefined && (roles & MODE_NEEDS[m]) !== MODE_NEEDS[m];

// Effecten (src bij kind 0): naam, instellingen (k=kleur, 2=tweede kleur val[7]/val[8], s=snelheid val[2],
// g=grootte val[3]), naam van de grootte, richtingen (val[4]), naam van de snelheid
const DIRS6 = ["Naar rechts", "Naar links", "Omlaag", "Omhoog", "Naar buiten", "Naar binnen"];
const FX = [
  ["Vaste kleur", "k"], ["Pulseren", "ks"], ["Looplicht langs de slang", "ksg", "Staartlengte", ["Normaal", "Andersom"]],
  ["Golf", "ksg", "Golflengte", DIRS6],
  ["Twinkelen", "ksg", "Hoeveelheid"], ["Flikkeren (kaars)", "ks"], ["Knipperen", "ksg", "Aan-tijd"],
  ["Uit (zwart)", ""], ["Regenboog langs de slang", "sg", "Aantal kleuren"],
  ["Vullen en leeglopen", "ks", null, ["Normaal", "Andersom"]],
  ["Verloop", "k2s", null, [...DIRS6, "Langs de slang", "Langs de slang (andersom)"], "Beweging (links = stil)"],
  ["Vonken langs de slang", "ksg", "Hoeveelheid"],
  ["Druppels", "ksg", "Hoeveelheid"],
  ["Rijder", "ksg", "Staartlengte", ["1 rijder", "2 rijders", "3 rijders", "4 rijders"]],
  ["Stroboscoop", "ksg", "Flitsduur", ["Kleur 1", "Om en om kleur 1 en 2", "Willekeurige helft", "Willekeurige helft, om en om"], "Flitstempo"],
  ["Ademen tussen twee kleuren", "k2s"],
];
const BLENDS = [["Bedekken", "De laag komt bovenop en bedekt wat eronder zit."],
  ["Optellen", "Kleuren tellen op en worden lichter: mooi voor sneeuw, vonken en twinkels."],
  ["Lichtste", "Per led blijft de felste kleur over; zwart laat de laag eronder zien."],
  ["Dimmen", "Werkt als dimmer: zwart maakt eronder uit, wit laat het zoals het is."]];

// Eigen opmaak voor de scène-editor (index.html blijft ongemoeid)
(() => {
  const s = document.createElement("style");
  s.textContent = `
.dzL{border:1px solid #2c2c2c;border-radius:8px;margin:6px 0;background:#1c1c1c}
.dzL.open{border-color:#5a2a27}
.dzH{display:flex;align-items:center;gap:6px;padding:9px 8px;cursor:pointer;font-size:14px}
.dzH .nm{flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.dzH .dzC{color:#888}
.dzBody{padding:0 8px 4px}.dzL:not(.open) .dzBody{display:none}
.dzSw{display:inline-flex;flex:none;border-radius:4px;overflow:hidden}.dzSw i{width:12px;height:14px;display:block}
.dzSeg{margin:0}.dzSeg button{font-size:12px;padding:7px 2px}
.dzStep{border:1px solid #2a2a2a;border-radius:8px;padding:6px 8px;margin:8px 0;background:#151515}
.dzStep.sel{border-color:#b22}
.dzSt{cursor:pointer;font-size:14px}
.dzTl{position:relative;background:#222;border-radius:6px;margin:8px 0 2px;overflow:hidden;touch-action:none;user-select:none}
.dzB{position:absolute;background:#6a2420;border-right:2px solid #111;color:#fff;font-size:11px;padding:3px 16px 0 5px;
  overflow:hidden;white-space:nowrap;cursor:pointer;box-sizing:border-box;border-radius:4px}
.dzB.sel{background:#c33}
.dzB .h{position:absolute;right:0;top:0;bottom:0;width:14px;cursor:ew-resize;background:rgba(255,255,255,.18);touch-action:none}
.dzB .h::after{content:"";position:absolute;left:6px;top:30%;bottom:30%;border-left:2px solid rgba(255,255,255,.6)}
.dzPh{position:absolute;top:0;bottom:0;width:2px;background:#ff0;pointer-events:none;display:none;box-shadow:0 0 4px #ff0}
.dzTs{display:flex;justify-content:space-between}
.dzPals{display:flex;flex-wrap:wrap;gap:6px;margin:6px 0}
.dzPal{display:flex;flex-direction:column;align-items:flex-start;gap:2px;background:#1c1c1c;border:1px solid #333;border-radius:6px;padding:5px 6px;color:#ddd;cursor:pointer}
.dzPal.sel{border-color:#ff5a4f;background:#3a1715}
.dzPalEd{border:1px solid #333;border-radius:8px;padding:6px;margin:6px 0}
.dzCi{display:inline-flex;align-items:center}.dzCi input{width:40px;height:34px;padding:2px;margin:2px}
.dzCi button{border:0;background:#333;color:#eee;border-radius:4px;padding:2px 6px}`;
  document.head.appendChild(s);
})();
const NO_LAYER = new Set([1, 22, 25, 51]);     // kunnen geen laag zijn

let dz = {name: "", leds: 0, pin: 5, have_map: false, roles_present: 0, groups: [], scenes: [], shows: [], slots: []};
let dzProfiles = {active: 0, list: []};
let dzSub = "prof";
window.dzSceneName = i => (dz.scenes[i] || {}).name || "scène";

async function dzFetch(url, params, method = "POST") {
  const opt = {method};
  if (params) opt.body = new URLSearchParams(params);
  const r = await fetch(url, opt);
  if (!r.ok) { const t = await r.text(); alert(t || "Mislukt"); throw new Error(t); }
  return r.headers.get("content-type")?.includes("json") ? r.json() : r.text();
}
let dzSig = "";
async function loadDesign() {
  dz = await (await fetch("/api/design")).json();
  dz.groups.forEach(g => g.set = parseRanges(g.leds));
  const sig = dz.name + "|" + dz.leds;                 // ander ontwerp: een open groep-editor hoort bij het vorige
  if (sig !== dzSig) { dzSig = sig; ed = null; edA = -1; gHover = -1; }
  dz.shows = dz.shows || []; dz.slots = dz.slots || []; dz.progs = dz.progs || [];
  dz.slots.forEach(x => { if (x.prog >= 0) x.show = "p" + x.prog; });   // tijdvak met een demo: "p3"
  window.dzRoles = dz.roles_present;
  renderDesign(); renderSlots();
  if (typeof renderChips === "function") { renderChips(); if (curGroup <= SCNG) showGroup(curGroup); }   // Scènes, Shows, Demo's
}
function parseRanges(s) {
  const set = new Set();
  for (const part of (s || "").split(",")) {
    if (!part.trim()) continue;
    const [a, b] = part.split("-").map(Number);
    for (let i = a; i <= (isNaN(b) ? a : b); i++) set.add(i);
  }
  return set;
}
function toRanges(set) {
  const a = [...set].sort((x, y) => x - y), out = [];
  for (let k = 0; k < a.length; k++) {
    let j = k;
    while (j + 1 < a.length && a[j + 1] === a[j] + 1) j++;
    out.push(j > k ? `${a[k]}-${a[j]}` : `${a[k]}`);
    k = j;
  }
  return out.join(",");
}
const esc = s => String(s).replace(/[&<>"]/g, c => ({"&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;"}[c]));
const hex2rgb = h => h ? [parseInt(h.slice(0, 2), 16), parseInt(h.slice(2, 4), 16), parseInt(h.slice(4, 6), 16)] : [255, 255, 255];

// ---------------------------------------------------------------- opbouw tabblad
document.querySelectorAll("#dSeg button").forEach(b => b.onclick = () => {
  dzSub = b.dataset.s;
  document.querySelectorAll("#dSeg button").forEach(x => x.classList.toggle("sel", x === b));
  ["prof", "scn", "shw", "prg", "when"].forEach(s => $("d-" + s) && ($("d-" + s).hidden = s !== dzSub));
  if (dzSub !== "prof") stopEditGroup();
  if (dzSub !== "scn") { stopPick(); stopPreview(); }
  renderDesign();
});
function renderDesign() {
  if (dzSub === "prof") { renderProfiles(); renderGroups(); }   // groepen staan in het tabblad Ontwerp
  if (dzSub === "scn") renderScenes();
  if (dzSub === "shw") renderShows();
  if (dzSub === "prg" && typeof renderProgs === "function") renderProgs();   // blocks.js
  if (dzSub === "when") renderSlots();
}

// ---------------------------------------------------------------- profielen
let profActOpen = false;
let profWorkOpen = true;   // ontwerp waarin je werkt: instellingen en groepen uitgeklapt
// groepenkaart in- en uitklappen en de uitleg verbergen (onthouden in deze browser)
(() => {
  const gb = $("d-grpBox"), b = $("grpHelpB"), help = gb && gb.querySelector(".grpHelp");
  if (!gb) return;
  if (localStorage.getItem("rl_grpClosed")) gb.open = false;
  gb.ontoggle = () => gb.open ? localStorage.removeItem("rl_grpClosed") : localStorage.setItem("rl_grpClosed", "1");
  b.onclick = e => {                                    // uitleg achter de i (rechts van het aantal groepen)
    e.preventDefault(); e.stopPropagation();
    help.hidden = !help.hidden; b.classList.toggle("on", !help.hidden);
    if (!help.hidden) gb.open = true;
  };
})();   // instellingen van het ontwerp ingeklapt tot je ze opent
let profRenderSeq = 0;
async function renderProfiles() {
  const seq = ++profRenderSeq;
  const gb = $("d-grpBox"); if (gb) $("d-prof").appendChild(gb);   // groepenkaart veilig stellen tijdens het opnieuw tekenen
  try { dzProfiles = await (await fetch("/api/profiles")).json(); } catch (e) {}
  if (seq !== profRenderSeq) return;   // er is al een nieuwere aanroep bezig: die tekent (anders verdwijnt de groepenkaart)
  const box = $("d-profMain");
  const work = typeof viewIdx !== "undefined" && viewIdx >= 0 ? viewIdx : dzProfiles.active;   // ontwerp waarin je werkt
  const fs = dzProfiles.fs_total ? ` &middot; opslag ${Math.round(dzProfiles.fs_used / 1024)} van ${Math.round(dzProfiles.fs_total / 1024)} kB` : "";
  box.innerHTML = `
  <p class="muted" style="font-size:13px;margin:8px 2px">Een <b>ontwerp</b> is één lichtslang in een vorm: hoeveel leds, op welke pin,
    waar elke led hangt (posities) en de groepen, scènes, shows en demo's die erbij horen. Elk ontwerp heeft zijn eigen groepen.
    Tik <b>Openen</b> om in een ander ontwerp te werken; <b>Gebruiken</b> zet het op RopeLight.</p>
  <div class="card"><h3>Ontwerpen</h3><div id="pList"></div>
    <div class="mini"><button class="btn" id="pWiz" style="background:#b22">+ Nieuw ontwerp</button>
      <label class="btn" style="flex:1;padding:8px 4px;font-size:13px">Importeren<input type="file" id="pImp" accept=".txt,text/plain" hidden></label>
      <button class="btn" id="pMerge" title="bv. losse letters die je apart gescand hebt tot één ontwerp maken">Samenvoegen</button></div>
  </div>
  <div id="mergeBox"></div>
  <div id="wiz"></div>`;
  const list = $("pList");
  for (const p of dzProfiles.list) {
    const on = p.i === dzProfiles.active, mine = p.i === work, r = document.createElement("div");
    r.className = "lrow" + (mine ? " pWork" : "");
    r.innerHTML = `<span class="nm">${mine && profWorkOpen ? "&#9660; " : "&#9654; "}<b>${esc(p.name)}</b> <small>${p.leds} leds${on ? " &middot; op RopeLight" : ""}</small></span>
      ${mine ? "" : '<button class="btn sm pOpen">Openen</button>'}${on ? "" : '<button class="btn sm pUse">Gebruiken</button>'}
      <a class="btn sm" title="exporteren" href="/api/profile/export?i=${p.i}">&#8681;</a>${on ? "" : '<button class="btn sm del" title="verwijderen">&times;</button>'}`;
    const op = r.querySelector(".pOpen"), use = r.querySelector(".pUse"), del = r.querySelector(".del");
    if (op) op.onclick = () => { profWorkOpen = true; const s = $("pickM"); s.value = p.i; s.dispatchEvent(new Event("change")); };   // meteen uitgeklapt
    if (use) use.onclick = () => activateProfile(p.i);
    if (del) del.onclick = async () => {
      if (!confirm(`Ontwerp "${p.name}" verwijderen? Dit kan niet ongedaan worden (exporteer het eerst als je het wilt bewaren).`)) return;
      await dzFetch("/api/profile?i=" + p.i, null, "DELETE"); renderProfiles();
    };
    if (!mine) r.querySelector(".nm").onclick = () => op && op.click();
    else r.querySelector(".nm").onclick = () => { profWorkOpen = !profWorkOpen; renderProfiles(); };
    list.appendChild(r);
    if (!mine) continue;
    // het ontwerp waarin je werkt: instellingen en groepen eronder
    const sub = document.createElement("div"); sub.className = "pSub"; sub.hidden = !profWorkOpen;
    sub.innerHTML = `<details class="card" id="pActCard"${profActOpen ? " open" : ""}><summary class="cardSum"><span class="chev">&#9654;</span>
      <h3>Instellingen</h3><small>${dz.leds} leds, pin ${dz.pin}</small></summary>
      <div class="row"><input id="pName" value="${esc(dz.name)}" style="flex:2;min-width:140px">
        <label class="row" style="gap:4px">leds <input id="pLeds" type="number" min="1" max="${dz.max_leds || 1000}" value="${dz.leds}" style="width:80px"></label>
        <label class="row" style="gap:4px">pin <input id="pPin" type="number" min="0" max="21" value="${dz.pin}" style="width:60px"></label></div>
      <label class="sw"><input type="checkbox" id="pSim" ${dz.sim ? "checked" : ""}> Simulatie: alleen in het voorbeeld, niets naar de leds</label>
      <div class="mini"><button class="btn" id="pSave">Opslaan</button></div>
      <small>${dz.have_map ? "&#9989; posities gescand" : "&#9888;&#65039; nog geen posities: scan ze hieronder"} &middot;
        ${dz.groups.length} groepen &middot; ${dz.scenes.length} scènes &middot; ${dz.shows.length} shows${fs}</small>
      <p class="muted" style="font-size:12px;margin:6px 0 0">Ander aantal leds? Dan vervallen de gescande posities (opnieuw scannen) en
        vallen leds voorbij het einde uit de groepen.</p>
    </details>`;
    list.appendChild(sub);
    if (gb) { gb.querySelector("h3").innerHTML = `Groepen van ${esc(dz.name)}`; gb.querySelector("#grpN").textContent = dz.groups.length + " groepen"; sub.appendChild(gb); }
  }
  $("pActCard").ontoggle = e => profActOpen = e.target.open;
  $("pSave").onclick = async () => {
    const leds = +$("pLeds").value;
    if (leds !== dz.leds && !confirm(`Aantal leds veranderen van ${dz.leds} naar ${leds}? De gescande posities vervallen.`)) return;
    await dzFetch("/api/profile/edit", {name: $("pName").value, leds, pin: $("pPin").value, sim: $("pSim").checked ? 1 : 0});
    await afterProfileChange();
  };
  $("pImp").onchange = async e => {
    const f = e.target.files[0]; if (!f) return;
    const r = await fetch("/api/profile/import", {method: "POST", headers: {"Content-Type": "text/plain"}, body: await f.text()});
    alert(r.ok ? "Geïmporteerd. Kies 'Gebruiken' om het actief te maken." : await r.text());
    renderProfiles();
  };
  $("pWiz").onclick = () => wizard(1);
  $("pMerge").onclick = () => { if (window.openMerge) openMerge(); };
  if (dzProfiles.list.length < 2) $("pMerge").disabled = true;
  $("pSim").onchange = async e => { await dzFetch("/api/profile/edit", {sim: e.target.checked ? 1 : 0}); await loadDesign(); };
}

// ---- raster (ledmatrix) als ontwerp: posities en groepen uitrekenen, als profiel importeren
function gridProfileText(name, w, h, serpentine, fromBottom, sim, pin) {
  const pts = [];
  for (let r = 0; r < h; r++) {
    const row = fromBottom ? h - 1 - r : r;
    for (let k = 0; k < w; k++) pts.push([serpentine && r % 2 ? w - 1 - k : k, row]);
  }
  const span = Math.max(w - 1, h - 1, 1), sc = 243 / span;
  const ox = (255 - (w - 1) * sc) / 2, oy = (255 - (h - 1) * sc) / 2;
  const hx = v => Math.round(v).toString(16).padStart(2, "0");
  const map = pts.map(([x, y]) => hx(ox + x * sc) + hx(oy + y * sc)).join("");
  const idx = f => pts.map((p, i) => f(p) ? i : -1).filter(i => i >= 0);
  const groups = [];
  if (h <= 20) for (let r = 0; r < h; r++) groups.push([`Rij ${r + 1}`, "", idx(([x, y]) => y === r)]);
  else { groups.push(["Bovenste helft", "", idx(([x, y]) => y < h / 2)]); groups.push(["Onderste helft", "", idx(([x, y]) => y >= h / 2)]); }
  groups.push(["Rand", "", idx(([x, y]) => x === 0 || y === 0 || x === w - 1 || y === h - 1)]);
  const cw = Math.max(1, Math.floor(w / 5)), ch = Math.max(1, Math.floor(h / 5));
  groups.push(["Midden", "midden", idx(([x, y]) => Math.abs(x - (w - 1) / 2) <= cw && Math.abs(y - (h - 1) / 2) <= ch)]);
  groups.push(["Bovenrand", "top", idx(([x, y]) => y === 0)]);
  const lines = ["# KerstmanLeds profiel v1", `name=${name}`, `leds=${w * h}`, `pin=${pin}`];
  if (sim) lines.push("sim=1");
  lines.push("map=" + map);
  for (const [n, roles, list] of groups.slice(0, 32)) lines.push(`group=${n}|${roles}|-|${toRanges(new Set(list))}`);
  return lines.join("\n") + "\n";
}
async function activateProfile(i) {
  await dzFetch("/api/profile/activate?i=" + i);
  await afterProfileChange();
}
async function afterProfileChange() {
  await loadMap(); await loadDesign(); load();
}

// ---- wizard voor een nieuw ontwerp
let wizData = {};
function wizard(step) {
  const box = $("wiz");
  const steps = ["Basis", "Scannen", "Groepen", "Klaar"];
  const head = `<div class="steps">${steps.map((s, k) => `<span class="${k + 1 === step ? "sel" : k + 1 < step ? "done" : ""}">${k + 1}. ${s}</span>`).join("")}</div>`;
  if (step === 1) {
    const copy = dzProfiles.list.map(p => `<option value="${p.i}">${esc(p.name)} (${p.leds} leds)</option>`).join("");
    box.innerHTML = `<div class="card">${xBtn("wCancel")}${head}<h3>Nieuw ontwerp</h3>
      <input id="wName" placeholder="naam, bv. Ster">
      <div class="opt"><div class="lab"><span>Soort</span></div><select id="wKind"><option value="free">Lichtslang in een eigen vorm (posities scannen)</option><option value="grid">Raster / ledmatrix (posities worden uitgerekend)</option></select></div>
      <div id="wGrid" hidden>
        <div class="row"><label class="row" style="gap:4px">breed <input id="wW" type="number" min="1" max="100" value="10" style="width:70px"></label>
          <label class="row" style="gap:4px">hoog <input id="wH" type="number" min="1" max="100" value="10" style="width:70px"></label> <small id="wGn"></small></div>
        <label class="sw"><input type="checkbox" id="wSerp" checked> slangsgewijs bedraad (rij 2 loopt terug)</label>
        <label class="sw"><input type="checkbox" id="wBottom"> eerste led linksonder (anders linksboven)</label>
      </div>
      <label class="sw"><input type="checkbox" id="wSim"> Simulatie: alleen in het voorbeeld, niets naar de leds</label>
      <div class="row" id="wFree"><label class="row" style="gap:4px">aantal leds <input id="wLeds" type="number" min="1" max="${dz.max_leds || 1000}" value="${dz.leds}" style="width:90px"></label>
        <label class="row" style="gap:4px">datapin <input id="wPin" type="number" min="0" max="21" value="${dz.pin}" style="width:60px"></label></div>
      <div class="opt"><div class="lab"><span>Beginnen met</span></div><select id="wCopy"><option value="">leeg (nog geen posities en groepen)</option>${copy}</select></div>
      <small>Kopiëren neemt posities, groepen en scènes over, alleen bij hetzelfde aantal leds.</small>
      <div class="mini"><button class="btn" id="wCancel">Annuleren</button><button class="btn" id="wNext" style="background:#b22">Maken en gebruiken</button></div></div>`;
    $("wCancel").onclick = () => box.innerHTML = "";
    const gridN = () => { const n = (+$("wW").value || 0) * (+$("wH").value || 0); $("wGn").textContent = `= ${n} leds` + (n > (dz.max_leds || 1000) ? " (te veel)" : ""); return n; };
    $("wKind").onchange = () => { const g = $("wKind").value === "grid"; $("wGrid").hidden = !g; $("wFree").querySelector("label").hidden = g; if (g) { $("wSim").checked = true; gridN(); } };
    $("wW").oninput = gridN; $("wH").oninput = gridN;
    $("wNext").onclick = async () => {
      if ($("wKind").value === "grid") {
        const w = +$("wW").value, h = +$("wH").value;
        if (!(w >= 1 && h >= 1) || gridN() > (dz.max_leds || 1000)) { alert(`Maximaal ${dz.max_leds || 1000} leds.`); return; }
        const text = gridProfileText(($("wName").value || `Raster ${w}x${h}`).replace(/[|;,=]/g, " "), w, h, $("wSerp").checked, $("wBottom").checked, $("wSim").checked, $("wPin").value);
        const r = await fetch("/api/profile/import", {method: "POST", headers: {"Content-Type": "text/plain"}, body: text});
        if (!r.ok) { alert(await r.text()); return; }
        const list = (await r.json()).list;
        await activateProfile(list[list.length - 1].i);
        wizData = {};
        wizard(3);
        return;
      }
      const p = {name: $("wName").value || "Nieuw ontwerp", leds: $("wLeds").value, pin: $("wPin").value, activate: 1};
      if ($("wSim").checked) p.sim = 1;
      if ($("wCopy").value !== "") p.copy = $("wCopy").value;
      await dzFetch("/api/profile/new", p);
      await afterProfileChange();
      wizData = {};
      wizard(dz.have_map ? 3 : 2);
    };
  } else if (step === 2) {
    box.innerHTML = `<div class="card">${xBtn(() => box.innerHTML = "")}${head}<h3>Posities scannen</h3>
      <p class="muted" style="font-size:13px">Hang de lichtslang in zijn vorm, open de scanner en film het knipperpatroon (zie Maken &rarr; Ontwerp &rarr; Posities scannen).
        De scanner stuurt de posities naar dit ontwerp.</p>
      <div class="mini"><a class="btn" href="/scan" target="_blank" style="flex:1;padding:8px 4px;font-size:13px;background:#b22">Scanner openen</a>
        <button class="btn" id="wCheck">Ik heb gescand</button></div>
      <div class="mini"><button class="btn" id="wSkip">Later scannen</button></div><small id="wMsg"></small></div>`;
    $("wCheck").onclick = async () => {
      await loadDesign(); await loadMap();
      if (dz.have_map) wizard(3); else $("wMsg").textContent = "Nog geen posities ontvangen.";
    };
    $("wSkip").onclick = () => wizard(3);
  } else if (step === 3) {
    box.innerHTML = `<div class="card">${xBtn(() => box.innerHTML = "")}${head}<h3>Groepen maken</h3>
      <p class="muted" style="font-size:13px">Groepen zijn de onderdelen van je ontwerp (bv. de rand, het midden, de letters). Geef ze een kleur en,
        waar het past, een rol: dan werken ook de speciale animaties.</p>
      <div class="mini"><button class="btn" id="wSug">Voorstellen zoeken</button><button class="btn" id="wGrp">Zelf tekenen</button></div>
      <div class="mini"><button class="btn" id="wDone" style="background:#b22">Verder</button></div></div>`;
    $("wSug").onclick = () => { openSub("grp"); suggest(); };
    $("wGrp").onclick = () => { openSub("grp"); startEdit(-1); };
    $("wDone").onclick = () => wizard(4);
  } else {
    const off = Object.keys(MODE_NEEDS).filter(m => modeOff(+m, dz.roles_present)).map(m => modeName(+m)).join(", ");
    box.innerHTML = `<div class="card">${xBtn("wClose")}${head}<h3>Klaar</h3>
      <p style="font-size:13px">Alle algemene animaties werken nu op "${esc(dz.name)}". ${off ? `Nog verborgen (rol ontbreekt): ${off}.` : "Alle speciale animaties zijn beschikbaar."}</p>
      <p class="muted" style="font-size:13px">Maak bij Scènes je eigen combinaties per groep en zet ze bij Shows achter elkaar.</p>
      <div class="mini"><button class="btn" id="wScn">Naar scènes</button><button class="btn" id="wClose">Sluiten</button></div></div>`;
    $("wScn").onclick = () => { box.innerHTML = ""; openSub("scn"); };
    $("wClose").onclick = () => box.innerHTML = "";
  }
}
// ---- "Wat wil je maken?" bij + Nieuw: scène, show of demo (één keer kiezen, of uitzetten)
const WTM = [["scn", "&#127916; Scène", "Lagen <b>tegelijk</b>: bv. sneeuw op de achtergrond en één groep rood-wit.", "sNew"],
  ["shw", "&#128203; Show", "Dingen <b>na elkaar</b>: 2 min Sneeuw, dan je scène, dan een demo.", "shNew"],
  ["prg", "&#129513; Demo", "Met <b>regels</b>: herhaal, kies willekeurig, als het weekend is, reageer op een tik.", "prgNew"]];
let wtmSkip = false;
function whatToMake(cur, go) {
  if (wtmSkip || localStorage.getItem("rl_noWtm")) { wtmSkip = false; go(); return; }
  const box = $("d-" + cur), old = $("wtm"); if (old) old.remove();
  const c = document.createElement("div"); c.className = "card"; c.id = "wtm";
  c.innerHTML = `<h3>Wat wil je maken?${xBtn(() => c.remove())}</h3>` +
    WTM.map(([k, t, d]) => `<button class="btn" data-k="${k}" style="display:block;width:100%;text-align:left;margin:6px 0;${k === cur ? "background:#b22" : ""}">
      <b>${t}</b><br><small>${d}</small></button>`).join("") +
    `<label class="sw"><input type="checkbox" id="wtmNo"> Niet meer vragen</label>`;
  c.querySelectorAll("button[data-k]").forEach(b => b.onclick = () => {
    if ($("wtmNo").checked) localStorage.setItem("rl_noWtm", "1");
    c.remove();
    const k = b.dataset.k;
    if (k === cur) { go(); return; }
    openSub(k);
    const id = WTM.find(x => x[0] === k)[3];
    setTimeout(() => { const nb = $(id); if (nb) { wtmSkip = true; nb.click(); wtmSkip = false; } }, 300);
  });
  box.prepend(c); c.scrollIntoView({block: "nearest"});
}
window.whatToMake = whatToMake;
function openSub(s) {
  const grp = s === "grp";                      // groepen staan sinds 12-2026 in het tabblad Ontwerp
  if (grp) { profWorkOpen = true; if ($("d-grpBox")) $("d-grpBox").open = true; }
  document.querySelector(`#dSeg button[data-s="${grp ? "prof" : s}"]`).click();
  if (grp && $("d-grpBox")) $("d-grpBox").scrollIntoView({block: "start"});
}

// ---------------------------------------------------------------- groepen
let ed = null;          // bewerken: {i, name, color, hasColor, roles:Set, sel:Set}
let edTool = "tap", edErase = false, edA = -1, drag = null, hlTimer = 0;
let gCollapsed = new Set();   // ingeklapte oudergroepen (op naam)
let gHover = -1;              // groep die in het voorbeeld oplicht (muis erboven of lang ingedrukt)

function renderGroups() {
  const box = $("d-grp");
  if (ed) { renderEditor(); return; }
  box.innerHTML = `<div id="gList"></div>
    <div class="mini"><button class="btn" id="gNew" style="background:#b22">+ Nieuwe groep</button><button class="btn" id="gSug">Voorstellen zoeken</button></div>
    <div id="sug"></div>`;
  gHover = -1;
  const row = (g, i) => {
    const r = document.createElement("div"); r.className = "lrow";
    const kids = gKids(i), child = gParent(i) >= 0, sib = gSiblings(i), k = sib.indexOf(i);
    const roles = g.roles ? g.roles.split("+").map(id => (ROLES.find(x => x[0] === id) || [, id])[1]).join(", ") : "";
    const info = kids.length ? `${kids.length} onderdel${kids.length === 1 ? "" : "en"} &middot; ${g.n} leds` : `${g.n} leds`;
    if (child) r.style.paddingLeft = "26px";
    r.innerHTML = (kids.length ? `<button class="btn sm" title="onderdelen tonen/verbergen" style="min-width:26px">${gCollapsed.has(g.name) ? "&#9656;" : "&#9662;"}</button>` : "") +
      `<canvas style="width:44px;height:44px;flex:none;border-radius:6px;background:#0c0c0c"></canvas>
      <span class="nm"><b>${esc(g.name)}</b> <small>${info}${roles ? " &middot; " + roles : ""}</small></span>
      <button class="btn sm" title="laten knipperen op RopeLight">&#128161;</button>
      <button class="btn sm" ${k > 0 ? "" : "disabled"}>&#9650;</button><button class="btn sm" ${k < sib.length - 1 ? "" : "disabled"}>&#9660;</button>`;
    const btns = [...r.querySelectorAll("button")];
    if (kids.length) {
      const tg = btns.shift();
      tg.onclick = e => { e.stopPropagation(); gCollapsed.has(g.name) ? gCollapsed.delete(g.name) : gCollapsed.add(g.name); renderGroups(); };
    }
    const [bulb, up, down] = btns;
    bulb.onclick = e => { e.stopPropagation(); fetch("/api/highlight", {method: "POST", body: new URLSearchParams({leds: g.leds || "", s: 5})}); };
    up.onclick = e => { e.stopPropagation(); moveGroup(i, sib[k - 1] - i); };
    down.onclick = e => { e.stopPropagation(); moveGroup(i, sib[k + 1] - i); };
    groupThumb(r.querySelector("canvas"), i);
    hoverRow(r, i);
    r.onclick = () => { if (r._held) { r._held = false; return; } startEdit(i); };
    $("gList").appendChild(r);
  };
  dz.groups.forEach((g, i) => {                         // bovenste niveau in volgorde, onderdelen onder hun groep
    if (gParent(i) >= 0) return;
    row(g, i);
    if (!gCollapsed.has(g.name)) gKids(i).forEach(c => row(dz.groups[c], c));
  });
  if (!dz.groups.length) $("gList").innerHTML = '<p class="muted">Nog geen groepen.</p>';
  $("gNew").onclick = () => startEdit(-1);
  $("gSug").onclick = suggest;
  renderLoose();
}
// Nesten (één niveau): parent = nummer van de groep waar hij onder valt (-1 = nergens onder).
// Een groep met onderdelen heeft precies de leds van zijn onderdelen samen (de firmware rekent dat uit).
const gParent = i => { const p = (dz.groups[i] || {}).parent; return p >= 0 && p < dz.groups.length && p !== i ? p : -1; };
const gKids = i => dz.groups.map((g, c) => c).filter(c => gParent(c) === i);
const gSiblings = i => dz.groups.map((g, c) => c).filter(c => gParent(c) === gParent(i));
// Klein plaatje van het ontwerp: leds van groep i in zijn kleur, de rest vaag grijs. Zonder posities: een balk.
// Stipgrootte past zich aan de ledafstand aan (dichte ontwerpen: kleine stipjes), en een breed ontwerp krijgt
// een breder plaatje (tot 2x), zodat bv. rand en binnenkant van letters te onderscheiden zijn.
let thumbGeo = null;
function thumbGeom() {
  const maxW = window.innerWidth < 600 ? 50 : 88;        // telefoon: smal houden, anders past de naam niet
  if (thumbGeo && thumbGeo.pos === pos && thumbGeo.maxW === maxW) return thumbGeo;
  let x0 = 255, y0 = 255, x1 = 0, y1 = 0;
  pos.forEach(([x, y]) => { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); });
  const step = Math.max(1, Math.floor(pos.length / 150)), dists = [];   // ledafstand: mediaan van de dichtstbijzijnde buur
  for (let i = 0; i < pos.length; i += step) {
    let best = 1e9;
    for (let j = 0; j < pos.length; j++) if (j !== i) {
      const dx = pos[i][0] - pos[j][0], dy = pos[i][1] - pos[j][1], d = dx * dx + dy * dy;
      if (d > 0 && d < best) best = d;
    }
    if (best < 1e9) dists.push(Math.sqrt(best));
  }
  dists.sort((a, b) => a - b);
  const H = 44, w = x1 - x0, h = y1 - y0;
  const W = Math.round(Math.min(maxW, Math.max(H, H * (w + 1) / (h + 1))));
  const s = Math.min((W - 6) / Math.max(1, w), (H - 6) / Math.max(1, h));
  return thumbGeo = {pos, maxW, x0, y0, W, H, s, ox: (W - w * s) / 2, oy: (H - h * s) / 2, gap: (dists[dists.length >> 1] || 8) * s};
}
function groupThumb(cv, gi) {
  const dpr = window.devicePixelRatio || 1, g = dz.groups[gi];
  const [r, gg, b] = groupRGB(gi), col = `rgb(${r},${gg},${b})`, n = pos.length || dz.leds || 0;
  if (!n) return;
  if (!dz.have_map || !pos.length) {                    // balk: led 0 links, de laatste rechts
    const W = 44;
    cv.width = Math.round(W * dpr); cv.height = Math.round(W * dpr);
    const ctx = cv.getContext("2d"); ctx.scale(dpr, dpr);
    ctx.fillStyle = "#333"; ctx.fillRect(3, 18, W - 6, 8);
    ctx.fillStyle = col;
    g.set.forEach(i => ctx.fillRect(3 + i * (W - 6) / n, 18, Math.max(1, (W - 6) / n), 8));
    return;
  }
  const T = thumbGeom();
  cv.style.width = T.W + "px";
  cv.width = Math.round(T.W * dpr); cv.height = Math.round(T.H * dpr);
  const ctx = cv.getContext("2d"); ctx.scale(dpr, dpr);
  const on = Math.max(0.35, Math.min(1.4, T.gap * 0.5)), off = Math.max(0.3, Math.min(0.9, T.gap * 0.35));
  const dot = (i, rad) => { ctx.beginPath(); ctx.arc(T.ox + (pos[i][0] - T.x0) * T.s, T.oy + (pos[i][1] - T.y0) * T.s, rad, 0, 7); ctx.fill(); };
  ctx.fillStyle = "rgba(150,150,150,0.25)";
  for (let i = 0; i < pos.length; i++) if (!g.set.has(i)) dot(i, off);
  ctx.fillStyle = col;
  g.set.forEach(i => { if (pos[i]) dot(i, on); });
}
// Muis boven een rij (of lang indrukken op een telefoon): groep oplichten in het voorbeeld bovenaan
function hoverRow(r, i) {
  let t = 0;
  r.onmouseenter = () => { gHover = i; };
  r.onmouseleave = () => { if (gHover === i) gHover = -1; };
  r.onpointerdown = e => {
    if (e.pointerType === "mouse") return;
    clearTimeout(t); r._held = false;
    t = setTimeout(() => { gHover = i; r._held = true; }, 350);
  };
  const end = () => { clearTimeout(t); if (r._held && gHover === i) gHover = -1; };
  r.onpointerup = end; r.onpointercancel = end;
  r.oncontextmenu = e => { if (r._held) e.preventDefault(); };
}
function hoverDraw() {
  const g = dz.groups[gHover];
  if (!g) { gHover = -1; return false; }
  const cv = $("live"), ctx = cv.getContext("2d"), S = cv.width / 256, [r, gg, b] = groupRGB(gHover);
  ctx.globalCompositeOperation = "source-over";
  ctx.fillStyle = "#000"; ctx.fillRect(0, 0, cv.width, cv.height);
  for (let i = 0; i < pos.length; i++) {
    const x = (pos[i][0] + 0.5) * S, y = (pos[i][1] + 0.5) * S;
    if (g.set.has(i)) {
      ctx.fillStyle = `rgb(${r},${gg},${b})`; ctx.beginPath(); ctx.arc(x, y, 5, 0, 7); ctx.fill();
      ctx.strokeStyle = "#fff"; ctx.lineWidth = 1.5; ctx.stroke();
    } else { ctx.fillStyle = "rgba(160,160,160,0.3)"; ctx.beginPath(); ctx.arc(x, y, 2.5, 0, 7); ctx.fill(); }
  }
  return true;
}

// Leds die in geen enkele groep zitten: laten knipperen, er een groep van maken of ze altijd uit zetten
function looseLeds() {
  const inAny = new Set();
  dz.groups.forEach(g => (g.set || []).forEach(i => inAny.add(i)));
  const out = [];
  for (let i = 0; i < pos.length; i++) if (!inAny.has(i)) out.push(i);
  return out;
}
function renderLoose() {
  const box = document.createElement("div"); box.className = "card"; box.id = "gLoose";
  $("d-grp").insertBefore(box, $("sug"));
  const loose = looseLeds();
  if (!loose.length || !dz.groups.length) {
    box.innerHTML = dz.groups.length ? `<p style="font-size:13px;margin:0">&#10003; Alle ${pos.length} leds zitten in een groep.</p>` : "";
    if (!box.innerHTML) box.remove();
    return;
  }
  const offG = dz.groups.findIndex(g => (g.roles || "").split("+").includes("uit"));
  box.innerHTML = `<h3>Niet in een groep <small>${loose.length} van ${pos.length} leds</small></h3>
    <p class="muted" style="font-size:13px;margin:2px 0 6px">Vergeten, of stukjes die donker moeten blijven? Led-nummers: ${esc(toRanges(new Set(loose)))}</p>
    <div class="mini"><button class="btn" id="lShow">Laten knipperen</button><button class="btn" id="lGroup">Groep maken</button>
      <button class="btn" id="lOff" style="background:#5a1a17">${offG >= 0 ? `Bij "${esc(dz.groups[offG].name)}" (uit)` : "Altijd uit"}</button></div>`;
  $("lShow").onclick = () => fetch("/api/highlight", {method: "POST", body: new URLSearchParams({leds: toRanges(new Set(loose)), s: 10})});
  $("lGroup").onclick = () => { startEdit(-1); ed.name = "Los"; ed.sel = new Set(loose); renderEditor(); highlight(); };
  $("lOff").onclick = async () => {
    if (!confirm(`${loose.length} leds die in geen groep zitten altijd uit zetten?`)) return;
    if (offG >= 0) {                                    // aanvullen: de bestaande groep met de rol "uit"
      const g = dz.groups[offG], all = new Set([...g.set, ...loose]);
      await dzFetch("/api/group", {i: offG, name: g.name, roles: g.roles, color: g.color || "", leds: toRanges(all)});
    } else await dzFetch("/api/group", {i: -1, name: "Altijd uit", roles: "uit", color: "", leds: toRanges(new Set(loose))});
    await loadDesign();
  };
}
async function moveGroup(i, d) { dz = await dzFetch("/api/group/move", {i, d}); dz.groups.forEach(g => g.set = parseRanges(g.leds)); renderGroups(); }

function startEdit(i) {
  const g = dz.groups[i];
  gHover = -1;
  ed = g ? {i, name: g.name, color: g.color || "ffffff", hasColor: !!g.color, roles: new Set(g.roles ? g.roles.split("+") : []), sel: new Set(g.set),
            parent: gParent(i), isParent: gKids(i).length > 0}
         : {i: -1, name: "", color: "ffffff", hasColor: true, roles: new Set(), sel: new Set(), parent: -1, isParent: false};
  edA = -1;
  stopPick();
  $("live").style.touchAction = "none";
  $("hint").textContent = "tik of sleep om leds te kiezen";
  renderEditor();
  highlight();
}
// index.html roept stopEdit() aan bij het verlaten van het tabblad Maken
function stopEdit() { stopEditGroup(); stopPick(); }
function stopEditGroup() {
  gHover = -1;
  if (!ed) return;
  ed = null; edA = -1;
  $("live").style.touchAction = "";
  $("hint").textContent = "tik voor een rimpeling";
  fetch("/api/highlight?stop=1", {method: "POST"});
}
function renderEditor() {
  const box = $("d-grp");
  box.innerHTML = `<div class="card"><h3>${ed.i < 0 ? "Nieuwe groep" : "Groep bewerken"}${xBtn("eCancel")}</h3>
    <input id="eName" placeholder="naam, bv. Rand" value="${esc(ed.name)}">
    <label style="display:block;margin:6px 0;font-size:14px">Valt onder <select id="ePar" ${ed.isParent ? "disabled" : ""}>
      <option value="-1">&mdash; nergens onder &mdash;</option>${dz.groups.map((g, gi) => gi !== ed.i && gParent(gi) < 0
        ? `<option value="${gi}" ${gi === ed.parent ? "selected" : ""}>${esc(g.name)}</option>` : "").join("")}</select></label>
    ${ed.isParent ? `<p class="muted" style="font-size:13px;margin:2px 0 6px">Deze groep heeft ${gKids(ed.i).length} onderdelen: zijn leds zijn
      de leds van de onderdelen samen. Kleur en leds kies je bij de onderdelen. Rollen, scènes en demo's werken met de hele groep.</p>` : ""}
    <div ${ed.isParent ? "hidden" : ""}>
    <div class="row"><label class="sw" style="margin:4px 0"><input type="checkbox" id="eHasC" ${ed.hasColor ? "checked" : ""}> eigen kleur</label>
      <input type="color" id="eCol" value="#${ed.color}" style="width:60px;height:34px;padding:2px"></div>
    <h3>Leds <small id="eCount"></small></h3>
    <div class="seg" id="eTools"><button data-t="tap">Tikken</button><button data-t="rect">Rechthoek</button><button data-t="chain">Van&ndash;tot</button></div>
    <label class="sw"><input type="checkbox" id="eErase" ${edErase ? "checked" : ""}> weghalen in plaats van toevoegen</label>
    <small id="eHint"></small>
    <div class="mini"><button class="btn" id="eGrow">Groeien</button><button class="btn" id="eAll">Alles</button><button class="btn" id="eNone">Niets</button><button class="btn" id="eInv">Omkeren</button></div>
    <input id="eRanges" placeholder="led-nummers, bv. 0-104,120-135" style="font-size:14px">
    </div>
    <h3>Rollen</h3><div class="pick" id="eRoles"></div>
    <div class="mini"><button class="btn" id="eCancel">Annuleren</button>${ed.i >= 0 ? '<button class="btn" id="eDel" style="background:#5a1a17">Verwijderen</button>' : ""}
      <button class="btn" id="eSave" style="background:#b22">Opslaan</button></div>
    <small>De gekozen leds knipperen op het echte ontwerp.</small></div>`;
  document.querySelectorAll("#eTools button").forEach(b => {
    b.classList.toggle("sel", b.dataset.t === edTool);
    b.onclick = () => { edTool = b.dataset.t; edA = -1; renderEditor(); };
  });
  ROLES.forEach(([id, name, info]) => {
    const l = document.createElement("label");
    l.innerHTML = `<input type="checkbox" ${ed.roles.has(id) ? "checked" : ""}> <span>${name}<br><small>${info}</small></span>`;
    l.querySelector("input").onchange = e => { e.target.checked ? ed.roles.add(id) : ed.roles.delete(id); };
    $("eRoles").appendChild(l);
  });
  $("eName").oninput = e => ed.name = e.target.value;
  $("ePar").onchange = e => { ed.parent = +e.target.value; };
  $("eHasC").onchange = e => ed.hasColor = e.target.checked;
  $("eCol").oninput = e => { ed.color = e.target.value.slice(1); ed.hasColor = true; $("eHasC").checked = true; };
  $("eErase").onchange = e => edErase = e.target.checked;
  $("eGrow").onclick = () => { grow(); selChanged(); };
  $("eAll").onclick = () => { for (let i = 0; i < pos.length; i++) ed.sel.add(i); selChanged(); };
  $("eNone").onclick = () => { ed.sel.clear(); selChanged(); };
  $("eInv").onclick = () => { const n = new Set(); for (let i = 0; i < pos.length; i++) if (!ed.sel.has(i)) n.add(i); ed.sel = n; selChanged(); };
  $("eRanges").onchange = e => { ed.sel = parseRanges(e.target.value); selChanged(); };
  $("eCancel").onclick = () => { stopEdit(); renderGroups(); };
  if ($("eDel")) $("eDel").onclick = async () => {
    if (!confirm(`Groep "${ed.name}" verwijderen? Lagen in scènes die hem gebruikten gaan naar "alle leds".` +
      (ed.isParent ? " De onderdelen blijven bestaan." : ""))) return;
    const i = ed.i; stopEdit();
    dz = await dzFetch("/api/group?i=" + i, null, "DELETE"); await loadDesign();
  };
  $("eSave").onclick = async () => {
    if (!ed.isParent && !ed.sel.size && !confirm("Deze groep heeft geen leds. Toch opslaan?")) return;
    const np = dz.groups[ed.parent];                   // wordt die groep nu pas een oudergroep? Dan vervallen zijn eigen leds
    if (np && ed.parent !== gParent(ed.i) && !gKids(ed.parent).length && np.n &&
        !confirm(`"${np.name}" krijgt hiermee onderdelen. Zijn leds worden dan de leds van zijn onderdelen samen (nu ${np.n} eigen leds). Doorgaan?`)) return;
    const p = {i: ed.i, name: ed.name || "Groep", roles: [...ed.roles].join("+"), parent: ed.parent};
    if (!ed.isParent) { p.color = ed.hasColor ? ed.color : ""; p.leds = toRanges(ed.sel); }
    stopEdit();
    await dzFetch("/api/group", p); await loadDesign();
  };
  selChanged(false);
}
function selChanged(send = true) {
  if (!ed) return;
  $("eCount").textContent = `(${ed.sel.size} gekozen)`;
  $("eRanges").value = toRanges(ed.sel);
  $("eHint").textContent = edTool === "tap" ? "Tik op een led om hem aan of uit te zetten."
    : edTool === "rect" ? "Sleep een rechthoek over het voorbeeld."
    : edA < 0 ? "Tik de eerste led van een stuk slang." : `Eerste led: ${edA}. Tik nu de laatste.`;
  if (send) { clearTimeout(hlTimer); hlTimer = setTimeout(highlight, 250); }
}
function highlight() {
  if (!ed) return;
  fetch("/api/highlight", {method: "POST", body: new URLSearchParams({leds: toRanges(ed.sel), s: 60})});
}
// Afstand tussen buren langs de slang (mediaan): maat voor "dichtbij"
function ledStep() {
  const d = [];
  for (let i = 0; i + 1 < pos.length; i++) d.push(Math.hypot(pos[i][0] - pos[i + 1][0], pos[i][1] - pos[i + 1][1]));
  d.sort((a, b) => a - b);
  return Math.max(2, d[Math.floor(d.length / 2)] || 4);
}
function grow() {
  const r = ledStep() * 1.6, add = [];
  for (let i = 0; i < pos.length; i++) {
    if (ed.sel.has(i)) continue;
    for (const j of ed.sel) if (Math.hypot(pos[i][0] - pos[j][0], pos[i][1] - pos[j][1]) <= r) { add.push(i); break; }
  }
  add.forEach(i => ed.sel.add(i));
}
function nearest(x, y, maxD = 12) {
  let best = -1, bd = maxD * maxD;
  pos.forEach(([px, py], i) => { const d = (px - x) ** 2 + (py - y) ** 2; if (d < bd) { bd = d; best = i; } });
  return best;
}
const setSel = (i, on) => on ? ed.sel.add(i) : ed.sel.delete(i);

// Aanroepen vanuit index.html (pointer op het voorbeeld). true = afgehandeld.
window.designPointer = (type, x, y) => {
  if (!ed) return pick ? pickPointer(type, x, y) : false;
  if (ed.isParent) return true;                         // oudergroep: leds komen van de onderdelen
  if (type === "down") {
    if (edTool === "tap") { const i = nearest(x, y); if (i >= 0) { setSel(i, edErase ? false : !ed.sel.has(i)); selChanged(); } }
    else if (edTool === "rect") drag = {x0: x, y0: y, x, y};
    else {
      const i = nearest(x, y);
      if (i >= 0) {
        if (edA < 0) edA = i;
        else { for (let k = Math.min(edA, i); k <= Math.max(edA, i); k++) setSel(k, !edErase); edA = -1; }
        selChanged();
      }
    }
  } else if (type === "move" && drag) { drag.x = x; drag.y = y; }
  else if (type === "up" && drag) {
    const [x0, x1] = [Math.min(drag.x0, drag.x), Math.max(drag.x0, drag.x)], [y0, y1] = [Math.min(drag.y0, drag.y), Math.max(drag.y0, drag.y)];
    pos.forEach(([px, py], i) => { if (px >= x0 && px <= x1 && py >= y0 && py <= y1) setSel(i, !edErase); });
    drag = null; selChanged();
  }
  return true;
};
// Tekenen van de editor in het voorbeeld (in plaats van de live kleuren). true = getekend.
window.designDraw = () => {
  if (!ed && gHover >= 0 && dzSub === "prof") return hoverDraw();
  if (!ed) return pick && pos.length ? pickDraw() : false;
  const cv = $("live"), ctx = cv.getContext("2d"), S = cv.width / 256;
  ctx.globalCompositeOperation = "source-over";
  ctx.fillStyle = "#000"; ctx.fillRect(0, 0, cv.width, cv.height);
  const base = pos.map(() => [255, 255, 255]);
  dz.groups.forEach((g, gi) => { if (gi === ed.i || !g.color || gKids(gi).length) return; const c = hex2rgb(g.color); g.set.forEach(i => { if (base[i]) base[i] = c; }); });
  const ec = hex2rgb(ed.color);
  for (let i = 0; i < pos.length; i++) {
    const x = (pos[i][0] + 0.5) * S, y = (pos[i][1] + 0.5) * S;
    if (ed.sel.has(i)) {
      ctx.fillStyle = ed.hasColor ? `rgb(${ec})` : "#fff";
      ctx.beginPath(); ctx.arc(x, y, 5, 0, 7); ctx.fill();
      ctx.strokeStyle = "#fff"; ctx.lineWidth = 1.5; ctx.stroke();
    } else {
      const [r, g, b] = base[i];
      ctx.fillStyle = `rgba(${r},${g},${b},0.35)`;
      ctx.beginPath(); ctx.arc(x, y, 2.5, 0, 7); ctx.fill();
    }
    if (i === edA) { ctx.strokeStyle = "#ff0"; ctx.lineWidth = 2; ctx.beginPath(); ctx.arc(x, y, 8, 0, 7); ctx.stroke(); }
  }
  if (drag) {
    ctx.strokeStyle = edErase ? "#f66" : "#6cf"; ctx.lineWidth = 2; ctx.setLineDash([6, 4]);
    ctx.strokeRect(Math.min(drag.x0, drag.x) * S, Math.min(drag.y0, drag.y) * S, Math.abs(drag.x - drag.x0) * S, Math.abs(drag.y - drag.y0) * S);
    ctx.setLineDash([]);
  }
  return true;
};

// ---- voorstellen: losse stukken slang en cirkels (wielen)
function suggest() {
  if (!pos.length || !dz.have_map) { alert("Scan eerst de posities: zonder posities zijn er geen voorstellen."); return; }
  const step = ledStep(), out = [];
  // 1. stukken: waar de slang een grote sprong maakt begint een nieuw stuk
  let start = 0;
  for (let i = 1; i <= pos.length; i++) {
    const jump = i === pos.length || Math.hypot(pos[i][0] - pos[i - 1][0], pos[i][1] - pos[i - 1][1]) > step * 3.5;
    if (jump) { if (i - start >= 5) out.push({name: `Stuk ${start}-${i - 1}`, set: range(start, i - 1), roles: ""}); start = i; }
  }
  // 2. cirkels: RANSAC over alle leds, steeds de beste cirkel en die leds eruit
  const left = new Set(pos.map((_, i) => i));
  for (let c = 0; c < 4; c++) {
    const idx = [...left]; if (idx.length < 20) break;
    let best = null;
    for (let it = 0; it < 3000; it++) {
      const [a, b, d] = [0, 0, 0].map(() => pos[idx[Math.floor(Math.random() * idx.length)]]);
      const c3 = circle3(a, b, d); if (!c3 || c3.r < 12 || c3.r > 100) continue;
      let n = 0; for (const i of idx) if (Math.abs(Math.hypot(pos[i][0] - c3.x, pos[i][1] - c3.y) - c3.r) < 3) n++;
      if (!best || n > best.n) best = {...c3, n};
    }
    if (!best || best.n < Math.max(16, best.r * 0.5)) break;
    const set = new Set(idx.filter(i => Math.hypot(pos[i][0] - best.x, pos[i][1] - best.y) <= best.r + 4));
    set.forEach(i => left.delete(i));
    out.push({name: `Cirkel ${c + 1}`, set, roles: "wiel"});
  }
  const box = $("sug") || (openSub("grp"), $("sug"));
  if (!out.length) { box.innerHTML = '<p class="muted">Geen duidelijke stukken of cirkels gevonden.</p>'; return; }
  box.innerHTML = `<div class="card"><h3>Voorstellen${xBtn(() => box.innerHTML = "")}</h3><div id="sugList"></div>
    <div class="mini"><button class="btn" id="sugAdd" style="background:#b22">Gekozen toevoegen</button></div>
    <small>Je kunt ze daarna nog hernoemen, kleuren en bijwerken.</small></div>`;
  out.forEach((s, k) => {
    const l = document.createElement("label"); l.className = "sw";
    l.innerHTML = `<input type="checkbox" checked data-k="${k}"> ${s.name} <small>(${s.set.size} leds${s.roles ? ", rol wiel" : ""})</small>`;
    l.onmouseenter = () => fetch("/api/highlight", {method: "POST", body: new URLSearchParams({leds: toRanges(s.set), s: 8})});
    $("sugList").appendChild(l);
  });
  $("sugAdd").onclick = async () => {
    for (const b of document.querySelectorAll("#sugList input:checked")) {
      const s = out[+b.dataset.k];
      await dzFetch("/api/group", {i: -1, name: s.name, roles: s.roles, color: "", leds: toRanges(s.set)});
    }
    await loadDesign();
  };
}
const range = (a, b) => { const s = new Set(); for (let i = a; i <= b; i++) s.add(i); return s; };
function circle3([ax, ay], [bx, by], [cx, cy]) {
  const d = 2 * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by));
  if (Math.abs(d) < 1e-6) return null;
  const x = ((ax * ax + ay * ay) * (by - cy) + (bx * bx + by * by) * (cy - ay) + (cx * cx + cy * cy) * (ay - by)) / d;
  const y = ((ax * ax + ay * ay) * (cx - bx) + (bx * bx + by * by) * (ax - cx) + (cx * cx + cy * cy) * (bx - ax)) / d;
  return {x, y, r: Math.hypot(ax - x, ay - y)};
}

// ---------------------------------------------------------------- scènes
// Editor: "Altijd aan" (lagen met duur 0) en "Stappen" (na elkaar, elk met een duur; de cyclus is
// de som). Het bestandsformaat blijft gelijk: lagen "kind,src,group,blend,bright,stretch,start,len,fade,mask,v0..v11".
const MAX_LAYERS = 6, MAX_SCENES = 16;
const BUILTIN_PAL = [["Kerst", "ff0000,00a000,ffffff"], ["IJs", "ffffff,a0e0ff,2060ff"], ["Vuur", "ff2000,ff8000,ffd000"],
  ["Goud", "ffb000,ffd870,a06000"], ["Pastel", "ffb0c0,b0ffd0,b0c0ff,fff0a0"], ["Regenboog", "ff0000,ffff00,00ff00,00ffff,0000ff,ff00ff"],
  ["Oceaan", "003080,0080c0,00c0c0,80ffff"], ["Snoepstok", "ff0000,ffffff"]];
const pals = () => Array.isArray(dz.palettes) && dz.palettes.length ? dz.palettes
  : BUILTIN_PAL.map(([name, colors], i) => ({i, name, colors, builtin: true}));
const palName = i => (pals().find(p => p.i === i) || {}).name || "palet " + i;
const swatch = colors => (colors || "").split(",").filter(c => /^[0-9a-f]{6}$/i.test(c)).map(c => `<i style="background:#${c}"></i>`).join("");
const fmtS = s => (Math.round(s * 10) / 10).toString().replace(".", ",") + " s";
const round1 = v => Math.round(v * 10) / 10;

let lid = 0;
const withId = L => { L._id = ++lid; return L; };
// ---- laag kopiëren en plakken, ook naar een andere scène of een ander ontwerp (klembord in de browser)
const CLIP_KEY = "rl_layerClip";
function toast(t) {   // korte melding onderaan, verdwijnt vanzelf
  let e = document.getElementById("rlToast");
  if (!e) { e = document.createElement("div"); e.id = "rlToast"; e.style.cssText = "position:fixed;left:50%;bottom:90px;transform:translateX(-50%);max-width:min(92vw,520px);background:#222;border:1px solid #b22;color:#fff;padding:10px 14px;border-radius:10px;z-index:9998;font-size:14px;box-shadow:0 4px 16px #000a;transition:opacity .3s"; document.body.appendChild(e); }
  e.textContent = t; e.style.opacity = 1; clearTimeout(e._t); e._t = setTimeout(() => e.style.opacity = 0, 3500);
}
const clipGet = () => { try { return JSON.parse(localStorage.getItem(CLIP_KEY) || "null"); } catch (e) { return null; } };
function clipPut(L, where) {
  const c = JSON.parse(JSON.stringify(L)); delete c._id;
  localStorage.setItem(CLIP_KEY, JSON.stringify({L: c, gname: L.group === 255 ? "" : (dz.groups[L.group] || {}).name || "",
    design: dz.name, from: where, text: layerSummary(L).text}));
}
// laag uit het klembord voor dit ontwerp: groep opzoeken op naam (ander ontwerp = andere nummers), anders alle leds
function clipLayer() {
  const c = clipGet(); if (!c) return null;
  const L = withId(JSON.parse(JSON.stringify(c.L)));
  if (L.group !== 255) {
    const byName = c.gname ? dz.groups.findIndex(g => g.name.toLowerCase() === c.gname.toLowerCase()) : -1;
    L.group = byName >= 0 ? byName : 255;
    if (byName < 0) toast(`Groep "${c.gname}" bestaat niet in ${dz.name}: de laag werkt nu op alle leds.`);
  }
  return L;
}
const pasteBtn = cls => { const c = clipGet(); return c ? `<button class="btn ${cls}" title="laag uit ${esc(c.from || "een scène")} (${esc(c.design)})">&#128203; Plakken: ${esc(c.text)}</button>` : ""; };
const parseLayer = t => { const v = t.split(",").map(Number); return {kind: v[0], src: v[1], group: v[2], blend: v[3], bright: v[4], stretch: v[5], start: v[6] / 10, len: v[7] / 10, fade: v[8] / 10, mask: v[9], val: v.slice(10, 22).concat(Array(12).fill(0)).slice(0, 12)}; };
const layerStr = L => [L.kind, L.src, L.group, L.blend, L.bright, L.stretch ? 1 : 0, Math.round(L.start * 10), Math.round(L.len * 10), Math.round(Math.min(25.5, L.fade) * 10), L.mask, ...L.val].join(",");
const FX_VAL = () => [0, 255, 100, 80, 0, 1, 0, 85, 255, 0, 0, 0];
const newLayer = () => ({kind: 0, src: 0, group: 255, blend: 0, bright: 255, stretch: 1, start: 0, len: 0, fade: 0, mask: 0, val: FX_VAL()});
const fxL = (src, o = {}) => { const L = {...newLayer(), src, ...o}; L.val = Object.assign(FX_VAL(), o.val || {}); return withId(L); };
const anL = (src, o = {}) => withId({...newLayer(), kind: 1, src, stretch: 0, val: Array(12).fill(0), ...o});
const mkStep = (dur, fade, layers) => ({id: ++lid, start: 0, dur, fade, layers});
const groupsWith = id => dz.groups.map((g, i) => [g, i]).filter(([g]) => g.n > 0 && (g.roles || "").split("+").includes(id)).map(([, i]) => i);

let sc = null;          // editor: {i, name, show, manual, cycle (s, alleen bij manual), always:[L], steps:[{id,start,dur,fade,layers}]}
let scTpl = false;      // sjablonen kiezen voor een nieuwe scène
let scOpen = new Set(), scSel = 0, pick = null, tlDrag = null, tlTotal = 1;
let undo = [], undoKey = "", undoT = 0;
// live voorbeeld in de editor. where: "sim" (alleen op dit scherm) of "dev" (op RopeLight); onSim: waar het nu speelt
const pv = {on: false, t: 0, note: "", where: "sim", onSim: false, paused: false};

// ---- omzetten: scène <-> editor
function sceneToEditor(i, s) {
  const cyc = (s.cycle || 0) / 10;
  const Ls = (s.layers ? s.layers.split(";").filter(x => x.trim()) : []).map(t => withId(parseLayer(t)));
  const timed = cyc ? Ls.filter(L => L.len > 0) : [];
  const firstTimed = timed.length ? Ls.indexOf(timed[0]) : Infinity;
  const always = Ls.filter(L => !timed.includes(L)).map(L => { L.onTop = Ls.indexOf(L) > firstTimed; L.start = 0; L.len = 0; return L; });
  const map = new Map();
  for (const L of timed) {
    const key = L.start + "/" + L.len;
    if (!map.has(key)) map.set(key, {id: ++lid, start: L.start, dur: L.len, fade: L.fade, layers: []});
    map.get(key).layers.push(L);
  }
  const steps = [...map.values()].sort((a, b) => a.start - b.start);
  let t = 0, clean = true;
  for (const p of steps) { if (Math.abs(p.start - t) > 0.05) clean = false; t = p.start + p.dur; }
  if (steps.length && Math.abs(t - cyc) > 0.05) clean = false;
  return {i, name: s.name, show: s.show, manual: !clean, cycle: cyc, always, steps};
}
const maxEnd = () => sc.steps.reduce((m, p) => Math.max(m, p.start + p.dur), 0);
function computeStarts() { if (sc.manual) return; let t = 0; for (const p of sc.steps) { p.start = round1(t); t += p.dur; } }
function cycleSec() {
  computeStarts();
  if (!sc.steps.length) return sc.manual ? sc.cycle : 0;
  return sc.manual ? Math.max(sc.cycle, maxEnd()) : round1(sc.steps.reduce((a, p) => a + p.dur, 0));
}
function sceneOut() {
  const out = [], cyc = cycleSec();
  const put = (L, start, len, fade) => out.push(layerStr({...L, start, len, fade}));
  sc.always.filter(L => !L.onTop || !sc.steps.length).forEach(L => put(L, 0, 0, L.fade || 0));
  sc.steps.forEach(p => p.layers.forEach(L => put(L, p.start, p.dur, p.fade)));
  sc.always.filter(L => L.onTop && sc.steps.length).forEach(L => put(L, 0, 0, L.fade || 0));
  return {cycle: Math.min(36000, Math.round(cyc * 10)), layers: out.join(";")};
}
const totalLayers = () => sc.always.length + sc.steps.reduce((a, p) => a + p.layers.length, 0);
const roomFor = n => { if (totalLayers() + n <= MAX_LAYERS) return true; alert(`Maximaal ${MAX_LAYERS} lagen per scène.`); return false; };

// ---- ongedaan maken
const snap = () => JSON.stringify({name: sc.name, manual: sc.manual, cycle: sc.cycle, always: sc.always, steps: sc.steps});
function pushUndo(key) {
  const now = Date.now();
  if (key && key === undoKey && now - undoT < 1500) { undoT = now; return; }
  undoKey = key || ""; undoT = now;
  undo.push(snap()); if (undo.length > 60) undo.shift();
}
function doUndo() {
  if (!sc || !undo.length) return;
  stopPick(); Object.assign(sc, JSON.parse(undo.pop())); undoKey = "";
  renderSceneEditor(); schedulePreview();
}
// elke wijziging loopt hierlangs: eerst de oude toestand bewaren, dan wijzigen, voorbeeld bijwerken
function edit(key, fn, rerender = true) {
  pushUndo(key); fn();
  if (rerender) renderSceneEditor();
  else { const u = $("sUndo"); if (u) { u.disabled = false; u.innerHTML = `&#8630; Ongedaan (${undo.length})`; } }
  schedulePreview();
}
document.addEventListener("keydown", e => {
  if (!editorVisible() || !(e.ctrlKey || e.metaKey) || e.shiftKey || e.key.toLowerCase() !== "z") return;
  const t = document.activeElement;
  if (t && (t.tagName === "TEXTAREA" || (t.tagName === "INPUT" && /^(text|number|search)$/.test(t.type)))) return;
  e.preventDefault(); doUndo();
});

// ---- simuleren (&#9654;&#128065;): een scène of show alleen in de simulatie op dit scherm; RopeLight merkt niets.
// Het voorbeeld bij Maken gaat daarvoor even op de simulatie (simShow in index.html) en daarna terug (simHide).
const simOK = () => typeof SIM_OK === "function" && SIM_OK() && typeof window.Sim.play === "function";
const simOther = () => simOK() && SimUI.editing();     // ander ontwerp: alles speelt toch al in de simulatie
const dzSim = {kind: "", i: -1, prev: null};           // wat nu met ▶👁 speelt: kind "scn" of "shw"
let simSyncedFor = "";
const simSig = d => JSON.stringify({g: (d.groups || []).map(g => [g.name, g.leds]),
  s: (d.scenes || []).map(s => [s.name, s.cycle, s.layers]), h: (d.shows || []).map(s => [s.name, s.secs, s.items, s.rand, s.trans, s.fade])});
// Simulatie aan en met dezelfde groepen, scènes en shows als RopeLight (anders het ontwerp opnieuw laden)
async function simReady() {
  if (!SimUI.active() && window.simShow) await window.simShow();
  if (!SimUI.active()) throw new Error("de simulatie start niet");
  if (SimUI.editing()) return;                         // ander ontwerp: de simulatie ís het ontwerp
  const want = simSig(dz);
  if (want === simSyncedFor) return;
  simSyncedFor = want;                                 // één keer per versie: geen herlaad-lus als er toch verschil blijft
  if (simSig(Sim.request("GET", "/api/design").json()) !== want) await SimUI.openActive();
}
const simRunning = (kind, i) => dzSim.kind === kind && dzSim.i === i && simOK() && SimUI.active();
async function simPlay(kind, i) {
  if (!simOK()) return;
  try {
    await simStop(true);
    await stopPreview(true);
    await simReady();
    const prev = Sim.status();
    await Sim.play(kind === "scn" ? {scene: i} : {show: i});
    Object.assign(dzSim, {kind, i, prev});
  } catch (e) { dzSim.kind = ""; alert("Simulatie lukt niet: " + (e.message || e)); }
  if (typeof load === "function") load();
  renderDesign();
}
// Stoppen: in de simulatie terug naar wat er speelde, en het voorbeeld terug naar de echte RopeLight
async function simStop(keepView) {
  if (!dzSim.kind) return;
  const p = dzSim.prev;
  dzSim.kind = ""; dzSim.i = -1; dzSim.prev = null;
  if (p && simOK() && SimUI.active()) {
    try {
      Sim.request("POST", p.mode === 22 && p.show >= 0 ? "/api/showdef/play?i=" + p.show
        : p.mode === 51 && p.scene >= 0 && p.scene < dz.scenes.length ? "/api/scene/play?i=" + p.scene
        : p.prog >= 0 ? "/api/prog/play?i=" + p.prog : "/api/mode?m=" + p.mode);
    } catch (e) {}
  }
  if (!keepView && window.simHide) await window.simHide();
  if (typeof load === "function") load();
}
// ▶👁 / ■ / ▶💡 in een rij van de lijst
function playBtns(kind, i) {
  const run = simRunning(kind, i), sim = simOK(), dev = !simOther();
  return (sim ? `<button class="btn sm simPl" title="${run ? "simulatie stoppen" : "simuleren: alleen op dit scherm"}"${run ? ' style="background:#0f6f68"' : ""}>${run ? "&#9632;" : "&#9654;&#128065;"}</button>` : "")
    + (dev ? `<button class="btn sm devPl" title="op RopeLight afspelen">&#9654;${sim ? "&#128161;" : ""}</button>` : "");
}
function wirePlayBtns(r, kind, i, devPlay) {
  const s = r.querySelector(".simPl"), d = r.querySelector(".devPl");
  if (s) s.onclick = async e => { e.stopPropagation(); if (simRunning(kind, i)) { await simStop(); renderDesign(); } else simPlay(kind, i); };
  if (d) d.onclick = e => { e.stopPropagation(); devPlay(i); };
}
// ander deel van Maken: simulatie stoppen
document.querySelectorAll("#dSeg button").forEach(b => b.addEventListener("click", () => { if (dzSim.kind && dzSim.kind !== dzSub) simStop(); }));

// ---- live voorbeeld van de scène in de editor: in de simulatie (standaard) of op RopeLight
const editorVisible = () => !!sc && dzSub === "scn" && $("t-design").classList.contains("sel");
const pvSim = () => simOK() && (pv.where === "sim" || simOther());
function schedulePreview() { if (!editorVisible() || pv.paused) return; clearTimeout(pv.t); pv.t = setTimeout(sendPreview, 300); }
async function sendPreview() {
  if (!editorVisible() || pv.paused) return;
  const sim = pvSim();
  try {
    if (pv.on && pv.onSim !== sim) await stopPreview(sim);   // net van plek gewisseld
    let r;
    if (sim) {
      if (!pv.on || !SimUI.active()) { await simStop(true); await simReady(); }
      r = Sim.request("POST", "/api/scene/preview", sceneOut());
    } else {
      if (simOK() && SimUI.active() && !SimUI.editing() && window.simHide) await window.simHide();   // beeld: echte RopeLight
      r = await fetch("/api/scene/preview", {method: "POST", body: new URLSearchParams(sceneOut())});
    }
    pv.on = r.ok; pv.onSim = sim; pv.note = r.ok ? "" : "voorbeeld niet beschikbaar (" + r.status + ")";
  } catch (e) { pv.note = "voorbeeld niet bereikbaar" + (e && e.message ? ": " + e.message : ""); }
  if (pv.on && !editorVisible()) stopPreview();       // intussen gesloten
  pvShow();
}
// keepView: het beeld op de simulatie laten (bv. omdat er meteen weer iets in de simulatie speelt)
async function stopPreview(keepView) {
  clearTimeout(pv.t);
  if (!pv.on) return;
  pv.on = false;
  if (pv.onSim) {
    try { if (window.Sim && Sim.opened) Sim.request("POST", "/api/scene/preview?stop=1"); } catch (e) {}
    if (!keepView && window.simHide) await window.simHide();
  } else {
    try { await fetch("/api/scene/preview?stop=1", {method: "POST"}); } catch (e) {}
  }
}
const pvText = () => pv.note || (!pv.on ? (pv.paused ? "voorbeeld staat stil" : "")
  : pv.onSim ? "speelt in de simulatie op dit scherm (RopeLight merkt niets)" : "speelt live op RopeLight (nog niet opgeslagen)");
// knoppen boven in de editor: waar speelt het voorbeeld
function pvBar() {
  if (!simOK()) return `<small class="ok" id="sPv">${pvText()}</small>`;
  const sim = pvSim(), b = (id, on, t, tip) => `<button class="btn sm" id="${id}" title="${tip}"${on ? ' style="background:#0f6f68"' : ""}>${t}</button>`;
  return `<div class="row" style="gap:6px;margin-top:6px;align-items:center"><small>Voorbeeld:</small>
    ${b("sPvSim", sim && !pv.paused, "&#128065; Simulatie", "alleen op dit scherm")}
    ${simOther() ? "" : b("sPvDev", !sim && !pv.paused, "&#128161; Op RopeLight", "live op de echte RopeLight")}
    ${b("sPvStop", false, pv.paused ? "&#9654;" : "&#9632;", pv.paused ? "voorbeeld weer laten spelen" : "voorbeeld stoppen")}</div>
    <small class="ok" id="sPv">${pvText()}</small>`;
}
function pvWire() {
  const go = async where => { const was = pvSim(); pv.where = where; pv.paused = false; if (pv.on && was !== pvSim()) await stopPreview(pvSim()); pvShow(); sendPreview(); };
  if ($("sPvSim")) $("sPvSim").onclick = () => go("sim");
  if ($("sPvDev")) $("sPvDev").onclick = () => go("dev");
  if ($("sPvStop")) $("sPvStop").onclick = async () => {
    if (pv.paused) { pv.paused = false; pvShow(); sendPreview(); return; }
    pv.paused = true; await stopPreview(); pvShow();
  };
}
function pvShow() {                                   // alleen de voorbeeldregel opnieuw tekenen
  const box = $("sPvBox"); if (!box) return;
  box.innerHTML = pvBar(); pvWire();
}
addEventListener("pagehide", () => { if (pv.on && !pv.onSim) navigator.sendBeacon("/api/scene/preview?stop=1"); });
document.querySelectorAll("nav button[data-t]").forEach(b => b.addEventListener("click", () => {
  if (b.dataset.t !== "t-design") { stopPick(); stopPreview(); simStop(); }
}));

// ---- lijst met scènes
function renderScenes() {
  const box = $("d-scn");
  if (sc) { renderSceneEditor(); if (!pv.on) schedulePreview(); return; }
  if (scTpl) { renderTemplates(); return; }
  box.innerHTML = `<p class="muted" style="font-size:13px;margin:4px 0 8px">Een scène stapelt lagen: per groep een effect of een animatie.
    Lagen kunnen altijd aan staan of in stappen na elkaar spelen.</p><div id="sList"></div>
    <div class="mini"><button class="btn" id="sNew" style="background:#b22">+ Nieuwe scène</button>
      <label class="btn" style="flex:1;padding:8px 4px;font-size:13px">Importeren<input type="file" id="sImp" accept=".txt,text/plain" hidden></label></div>
    <div id="palCard"></div>`;
  dz.scenes.forEach((s, i) => {
    const n = s.layers ? s.layers.split(";").filter(x => x.trim()).length : 0, r = document.createElement("div"); r.className = "lrow";
    r.innerHTML = `<span class="nm"><b>${esc(s.name)}</b> <small>${n} lagen${s.cycle ? ` &middot; herhaalt na ${fmtS(s.cycle / 10)}` : ""}</small></span>
      ${playBtns("scn", i)}<button class="btn sm ed" title="bewerken">&#9998;</button>
      <button class="btn sm dup" title="dupliceren">&#10697;</button><a class="btn sm" title="exporteren" download href="/api/scene/export?i=${i}">&#8681;</a>
      <button class="btn sm del" title="verwijderen">&times;</button>`;
    const ed2 = r.querySelector(".ed"), dup = r.querySelector(".dup"), del = r.querySelector(".del");
    wirePlayBtns(r, "scn", i, playScene);
    ed2.onclick = () => editScene(i);
    dup.onclick = () => dupScene(i);
    del.onclick = async () => { if (!confirm(`Scène "${s.name}" verwijderen?`)) return; await dzFetch("/api/scene?i=" + i, null, "DELETE"); await loadDesign(); };
    $("sList").appendChild(r);
  });
  if (!dz.scenes.length) $("sList").innerHTML = '<p class="muted">Nog geen scènes.</p>';
  $("sNew").onclick = () => whatToMake("scn", () => {
    if (dz.scenes.length >= MAX_SCENES) { alert(`Maximaal ${MAX_SCENES} scènes.`); return; }
    scTpl = true; renderScenes();
  });
  $("sImp").onchange = e => importFile("/api/scene/import", e.target);
  renderPalettes();
}
async function importFile(url, input) {
  const f = input.files[0]; if (!f) return;
  const r = await fetch(url, {method: "POST", headers: {"Content-Type": "text/plain"}, body: await f.text()});
  input.value = "";
  if (!r.ok) { alert((await r.text()) || "Importeren mislukt"); return; }
  await loadDesign();
}
async function playScene(i) { await simStop(); await dzFetch("/api/scene/play?i=" + i); load(); renderDesign(); }
async function dupScene(i) {
  if (dz.scenes.length >= MAX_SCENES) { alert(`Maximaal ${MAX_SCENES} scènes.`); return; }
  const s = dz.scenes[i];
  await dzFetch("/api/scene", {i: -1, name: (s.name.slice(0, 10) + " kopie").trim(), cycle: s.cycle, show: s.show ? 1 : 0, layers: s.layers});
  await loadDesign();
}
function openEditor(obj) {
  sc = obj; scTpl = false; undo = []; undoKey = ""; scOpen = new Set(); scSel = 0; stopPick(); pv.paused = false; simStop(true);
  const first = sc.always[0] || (sc.steps[0] && sc.steps[0].layers[0]);
  if (first && totalLayers() === 1) scOpen.add(first._id);
  renderScenes();
}
function closeEditor() { stopPick(); sc = null; scTpl = false; undo = []; }
function editScene(i) { openEditor(sceneToEditor(i, dz.scenes[i])); }

// ---- sjablonen
const TEMPLATES = [
  ["Leeg", "begin met één laag in de groepskleuren", () => ({always: [fxL(0)], steps: []})],
  ["Wielen draaien", "looplicht rond in elke groep met rol Wiel",
    () => ({always: [fxL(0, {bright: 90}), ...groupsWith("wiel").slice(0, 5).map(g => fxL(2, {group: g, val: {2: 170, 3: 120, 5: 2}}))], steps: []}),
    () => groupsWith("wiel").length ? "" : "geen groep met rol Wiel"],
  ["Om de beurt pulseren", "elke groep is een stap: ze pulseren na elkaar",
    () => ({always: [fxL(0, {bright: 40})], steps: dz.groups.slice(0, 5).map((g, i) => mkStep(2, 0.5, [fxL(1, {group: i, val: {2: 150}})]))}),
    () => dz.groups.length >= 2 ? "" : "maak eerst minstens 2 groepen"],
  ["Kleurgolf over alles", "golf in het palet Kerst over alle leds",
    () => ({always: [fxL(3, {val: {2: 110, 3: 90, 4: 0, 5: 3, 6: 0}})], steps: []})],
  ["Twinkel overal", "zachte groepskleuren met twinkels erbovenop",
    () => ({always: [fxL(0, {bright: 70}), fxL(4, {blend: 1, val: {0: 40, 1: 60, 2: 150, 3: 110, 5: 0}})], steps: []})],
  ["Verhaaltje in 3 stappen", "zwaaien, dan een golf vanuit het midden, dan alles in regenboog", () => {
    const z = groupsWith("zwaai")[0], m = groupsWith("midden")[0];
    const s1 = z !== undefined && !modeOff(7, dz.roles_present) ? anL(7, {group: z}) : fxL(1, {group: z ?? 255, val: {2: 160}});
    return {always: [fxL(0, {bright: 50})], steps: [mkStep(4, 0.5, [s1]),
      mkStep(4, 0.5, [fxL(3, {group: m ?? 255, val: {2: 140, 4: 4, 5: 3, 6: 0}})]),
      mkStep(4, 0.5, [fxL(8, {val: {2: 160, 3: 120}})])]};
  }],
  ["Feest", "regenboog met vonken, de top flitst als een stroboscoop", () => {
    const tops = groupsWith("top").slice(0, 3);
    return {always: [fxL(8, {val: {2: 200, 3: 160}}), fxL(11, {blend: 1, val: {0: 40, 1: 80, 2: 180, 3: 120, 5: 0}}),
      ...tops.map(g => fxL(14, {group: g, val: {0: 0, 1: 0, 2: 200, 3: 60, 5: 0}}))], steps: []};
  }],
];
function renderTemplates() {
  const box = $("d-scn");
  box.innerHTML = `<div class="card"><h3>Nieuwe scène: kies een begin${xBtn("tplCancel")}</h3>
    <small class="muted">Daarna kun je alles nog aanpassen. Het voorbeeld speelt meteen ${simOK() ? "in de simulatie op dit scherm" : "op RopeLight"}.</small>
    <div id="tplList"></div><div class="mini"><button class="btn" id="tplCancel">Annuleren</button></div></div>`;
  TEMPLATES.forEach(([name, info, make, need]) => {
    const why = need ? need() : "", r = document.createElement("div"); r.className = "lrow";
    r.innerHTML = `<span class="nm"><b>${name}</b><br><small>${why ? "&#9888;&#65039; " + why : info}</small></span><button class="btn sm" ${why ? "disabled" : ""}>Kies</button>`;
    r.style.whiteSpace = "normal";
    const go = () => { if (!why) openEditor({i: -1, name: name.slice(0, 16), show: false, manual: false, cycle: 0, ...make()}); };
    r.querySelector("button").onclick = e => { e.stopPropagation(); go(); };
    r.onclick = go;
    $("tplList").appendChild(r);
  });
  $("tplCancel").onclick = () => { scTpl = false; renderScenes(); };
}

// ---- de editor
function renderSceneEditor() {
  const box = $("d-scn"), cyc = cycleSec();
  box.innerHTML = `<div class="card"><div class="row" style="justify-content:space-between;flex-wrap:nowrap">
      <h3 style="margin:2px 0">${sc.i < 0 ? "Nieuwe scène" : "Scène bewerken"}</h3>${xBtn("sCancel")}</div>
    <input id="sName" placeholder="naam" maxlength="16" value="${esc(sc.name)}">
    <small>${totalLayers()} van ${MAX_LAYERS} lagen${cyc ? ` &middot; herhaalt na ${fmtS(cyc)}` : ""}</small><div id="sPvBox">${pvBar()}</div></div>
  <div class="card"><h3>Altijd aan</h3><small class="muted">Lagen die de hele tijd spelen, bijvoorbeeld een achtergrond.</small>
    <div id="sAlw"></div><div class="mini"><button class="btn" id="sAddA">+ Laag</button>${pasteBtn("sPasteA")}</div></div>
  <div class="card"><h3>Stappen <small>${sc.steps.length ? `samen ${fmtS(cyc)}, daarna opnieuw` : ""}</small></h3>
    ${sc.manual ? `<small class="warn">De lagen van deze scène lopen niet netjes na elkaar. Je kiest hier per stap zelf het begin.</small>
      <div class="row"><label class="row" style="gap:4px">herhalen na <input id="sCyc" type="number" min="0" max="3600" step="0.5" value="${sc.cycle}" style="width:80px"> s</label>
      <button class="btn sm" id="sSeq">Netjes achter elkaar zetten</button></div>` : ""}
    <div id="sTl"></div><div id="sSteps"></div>
    <div class="mini"><button class="btn" id="sAddS">+ Stap</button></div></div>
  <div class="mini"><button class="btn" id="sUndo" title="Ongedaan maken (Ctrl+Z)" ${undo.length ? "" : "disabled"}>&#8630; Ongedaan${undo.length ? " (" + undo.length + ")" : ""}</button></div>
  <div class="mini"><button class="btn" id="sCancel">Annuleren</button><button class="btn" id="sSave">Opslaan</button>
    ${simOK() ? `<button class="btn" id="sSim" style="background:#0f6f68" title="alleen op dit scherm">Opslaan en simuleren</button>` : ""}
    ${simOther() ? "" : `<button class="btn" id="sPlay" style="background:#b22">Opslaan en ${simOK() ? "op RopeLight" : "afspelen"}</button>`}</div>`;
  pvWire();
  $("sUndo").onclick = doUndo;
  $("sName").oninput = e => edit("name", () => sc.name = e.target.value, false);
  if ($("sCyc")) $("sCyc").onchange = e => edit(null, () => sc.cycle = Math.min(3600, Math.max(0, round1(+e.target.value || 0))));
  if ($("sSeq")) $("sSeq").onclick = () => edit(null, () => { sc.steps.sort((a, b) => a.start - b.start); sc.manual = false; });
  $("sAddA").onclick = () => { if (!roomFor(1)) return; const L = fxL(0); edit(null, () => { sc.always.push(L); scOpen.add(L._id); }); };
  box.querySelectorAll(".sPasteA").forEach(b => b.onclick = () => { if (!roomFor(1)) return; const L = clipLayer(); if (L) edit(null, () => { sc.always.push(L); scOpen.add(L._id); }); });
  $("sAddS").onclick = () => {
    if (!roomFor(1)) return;
    const p = mkStep(3, 0.3, [fxL(1)]);
    if (sc.manual) p.start = round1(maxEnd());
    edit(null, () => { sc.steps.push(p); scSel = p.id; scOpen.add(p.layers[0]._id); });
  };
  $("sCancel").onclick = async () => { await stopPreview(); closeEditor(); renderScenes(); };
  const save = async play => {
    if (!totalLayers() && !confirm("Deze scène heeft geen lagen. Toch opslaan?")) return;
    await stopPreview(play === "sim");
    const o = sceneOut();
    const r = await dzFetch("/api/scene", {i: sc.i, name: sc.name || "Scene", cycle: o.cycle, show: sc.show ? 1 : 0, layers: o.layers});
    const i = sc.i >= 0 ? sc.i : r.scenes.length - 1;
    closeEditor(); await loadDesign();
    if (play === "sim") simPlay("scn", i);
    else if (play) playScene(i);
    else if (simOK() && SimUI.active() && !SimUI.editing() && window.simHide) window.simHide();
  };
  $("sSave").onclick = () => save(false);
  if ($("sSim")) $("sSim").onclick = () => save("sim");
  if ($("sPlay")) $("sPlay").onclick = () => save("dev");
  sc.always.forEach((L, k) => $("sAlw").appendChild(layerCard(L, sc.always, k, null)));
  if (!sc.always.length) $("sAlw").innerHTML = '<p class="muted" style="font-size:13px">Geen.</p>';
  sc.steps.forEach((p, k) => $("sSteps").appendChild(stepCard(p, k)));
  renderTimeline();
}

// Tijdlijn: blokjes zo breed als de duur; sleep de rechterrand om de duur te veranderen
function renderTimeline() {
  const box = $("sTl");
  if (!box) return;
  if (!sc.steps.length) { box.innerHTML = '<small class="muted">Nog geen stappen. Stappen spelen na elkaar; na de laatste begint de scène opnieuw.</small>'; return; }
  const rh = sc.manual ? 24 : 40, rows = sc.manual ? sc.steps.length : 1;
  box.innerHTML = `<div class="dzTl" id="sTlBar" style="height:${rows * rh + 2}px">${sc.steps.map((p, k) =>
      `<div class="dzB${p.id === scSel ? " sel" : ""}" style="top:${sc.manual ? k * rh : 0}px;height:${rh - 2}px"><span></span><i class="h" title="sleep om de duur te veranderen"></i></div>`).join("")}
      <div class="dzPh" id="sPh"></div></div><div class="dzTs"><small>0 s</small><small id="sTlEnd"></small></div>`;
  box.querySelectorAll(".dzB").forEach((b, k) => {
    const p = sc.steps[k], h = b.querySelector(".h");
    b.onclick = () => selectStep(p.id);
    h.onpointerdown = e => {
      e.stopPropagation(); e.preventDefault(); h.setPointerCapture(e.pointerId);
      pushUndo(null);
      tlDrag = {p, x0: e.clientX, d0: p.dur, tot: tlTotal, sp: tlTotal / $("sTlBar").getBoundingClientRect().width};
    };
    h.onpointermove = e => {
      if (!tlDrag) return;
      tlDrag.p.dur = Math.min(3600, Math.max(0.2, round1(tlDrag.d0 + (e.clientX - tlDrag.x0) * tlDrag.sp)));
      layoutTimeline(Math.max(tlDrag.tot, cycleSec()));
    };
    h.onpointerup = h.onpointercancel = e => {
      if (!tlDrag) return;
      e.stopPropagation(); tlDrag = null; scSel = p.id;
      renderSceneEditor(); schedulePreview();
    };
    h.onclick = e => e.stopPropagation();
  });
  layoutTimeline();
}
function layoutTimeline(fixed) {
  const bar = $("sTlBar"); if (!bar) return;
  computeStarts();
  tlTotal = Math.max(0.1, fixed || cycleSec());
  bar.querySelectorAll(".dzB").forEach((b, k) => {
    const p = sc.steps[k];
    b.style.left = p.start / tlTotal * 100 + "%"; b.style.width = p.dur / tlTotal * 100 + "%";
    b.querySelector("span").textContent = `${k + 1} · ${fmtS(p.dur)}`;
  });
  $("sTlEnd").textContent = fmtS(cycleSec());
}
function selectStep(id) {
  scSel = id;
  document.querySelectorAll("#sTl .dzB").forEach((b, k) => b.classList.toggle("sel", sc.steps[k].id === id));
  document.querySelectorAll("#sSteps .dzStep").forEach(c => c.classList.toggle("sel", +c.dataset.id === id));
  const c = document.querySelector(`#sSteps .dzStep[data-id="${id}"]`);
  if (c) c.scrollIntoView({block: "nearest", behavior: "smooth"});
}
// speelkop: plek in de cyclus volgens status.scene_pos (0..1000) terwijl het voorbeeld speelt
(function phLoop() {
  const ph = $("sPh");
  if (ph) {
    const s = typeof st !== "undefined" ? st : null;
    if (sc && pv.on && !tlDrag && s && s.preview && s.scene_pos >= 0 && s.scene_cycle_ms > 0) {
      const since = performance.now() - (typeof stAt !== "undefined" ? stAt : performance.now());
      const p = ((s.scene_pos + since / s.scene_cycle_ms * 1000) % 1000) / 1000;
      ph.style.display = "block"; ph.style.left = Math.min(100, p * s.scene_cycle_ms / 1000 / tlTotal * 100) + "%";
    } else ph.style.display = "none";
  }
  requestAnimationFrame(phLoop);
})();

function stepCard(p, k) {
  const d = document.createElement("div");
  d.className = "dzStep" + (p.id === scSel ? " sel" : ""); d.dataset.id = p.id;
  d.innerHTML = `<div class="row" style="justify-content:space-between;flex-wrap:nowrap">
      <b class="dzSt">Stap ${k + 1} <small>${fmtS(p.start)} &ndash; ${fmtS(p.start + p.dur)}</small></b>
      <span style="white-space:nowrap"><button class="btn sm">&#9650;</button><button class="btn sm">&#9660;</button><button class="btn sm" title="dupliceren">&#10697;</button><button class="btn sm del">&times;</button></span></div>
    <div class="row">${sc.manual ? `<label class="row" style="gap:4px">begin <input type="number" class="pSt" min="0" max="3600" step="0.5" value="${p.start}" style="width:70px"></label>` : ""}
      <span class="row" style="gap:4px;flex-wrap:nowrap">duur <span class="pDurBox"></span></span>
      <label class="row" style="gap:4px">in-/uitfaden <input type="number" class="pFd" min="0" max="10" step="0.1" value="${p.fade}" style="width:64px"></label><small>s</small></div>
    <div class="pL"></div><div class="mini"><button class="btn pAdd">+ Laag in deze stap</button>${pasteBtn("pPaste")}</div>`;
  const [up, down, dup, del] = d.querySelectorAll(".row button");
  up.disabled = k === 0; down.disabled = k === sc.steps.length - 1;
  up.onclick = () => edit(null, () => [sc.steps[k - 1], sc.steps[k]] = [sc.steps[k], sc.steps[k - 1]]);
  down.onclick = () => edit(null, () => [sc.steps[k + 1], sc.steps[k]] = [sc.steps[k], sc.steps[k + 1]]);
  dup.onclick = () => {
    if (!roomFor(p.layers.length)) return;
    const c = JSON.parse(JSON.stringify(p)); c.id = ++lid; c.layers.forEach(withId);
    if (sc.manual) c.start = round1(maxEnd());
    edit(null, () => { sc.steps.splice(k + 1, 0, c); scSel = c.id; });
  };
  del.onclick = () => edit(null, () => sc.steps.splice(k, 1));
  d.querySelector(".dzSt").onclick = () => selectStep(p.id);
  const num = (cls, fn) => { const el = d.querySelector(cls); if (el) el.onchange = () => edit(null, () => fn(+el.value || 0)); };
  num(".pSt", v => p.start = Math.min(3600, Math.max(0, round1(v))));
  d.querySelector(".pDurBox").replaceWith(durField(p.dur, {min: 0.2, step: 0.1, onChange: v => edit(null, () => p.dur = v)}));
  num(".pFd", v => p.fade = Math.min(10, Math.max(0, round1(v))));
  d.querySelectorAll(".pPaste").forEach(b => b.onclick = () => { if (!roomFor(1)) return; const L = clipLayer(); if (L) edit(null, () => { p.layers.push(L); scOpen.add(L._id); scSel = p.id; }); });
  d.querySelector(".pAdd").onclick = () => { if (!roomFor(1)) return; const L = fxL(1); edit(null, () => { p.layers.push(L); scOpen.add(L._id); scSel = p.id; }); };
  p.layers.forEach((L, j) => d.querySelector(".pL").appendChild(layerCard(L, p.layers, j, p)));
  if (!p.layers.length) d.querySelector(".pL").innerHTML = '<small class="muted">Lege stap: dan is het even donker (of alleen "Altijd aan").</small>';
  return d;
}

const animOptions = () => groups.flatMap(([title, items]) => items.filter(([m]) => !NO_LAYER.has(m)).map(([m, n]) => [m, n.replace(/&[^;]+;/g, "").trim(), title]));
const unent = h => { const t = document.createElement("textarea"); t.innerHTML = h; return t.value; };
const groupName = g => g === 255 ? "Alle leds" : dz.groups[g] ? dz.groups[g].name : "groep " + g + " (bestaat niet)";
const hsvCss = (h, s) => `hsl(${Math.round(h / 255 * 360)},${Math.round(s / 2.55)}%,${Math.round(100 - s / 255 * 50)}%)`;
function layerSummary(L) {
  const f = FX[L.src] || FX[0];
  const what = L.kind ? unent(modeName(L.src)) : f[0];
  let col = "", sw = "";
  if (!L.kind && f[1].includes("k")) {
    const c = L.val[5];
    col = ["eigen kleur", "kleur van de groep", "regenboog", "palet " + palName(L.val[6])][c] || "";
    if (c === 0) sw = `<i style="background:${hsvCss(L.val[0], L.val[1])}"></i>` + (f[1].includes("2") ? `<i style="background:${hsvCss(L.val[7], L.val[8])}"></i>` : "");
    if (c === 3) sw = swatch((pals().find(p => p.i === L.val[6]) || {}).colors);
  }
  return {text: [what, groupName(L.group), col].filter(Boolean).join(" · "), sw};
}
// Laag als ingeklapte kaart; tik om open te klappen
function layerCard(L, list, k, step) {
  const d = document.createElement("div"), open = scOpen.has(L._id), sm = layerSummary(L);
  d.className = "dzL" + (open ? " open" : "");
  d.innerHTML = `<div class="dzH"><span class="dzSw">${sm.sw}</span><span class="nm">${esc(sm.text)}${L.bright < 255 ? ` <small>${Math.round(L.bright / 2.55)}%</small>` : ""}</span><span class="dzC">${open ? "&#9652;" : "&#9662;"}</span></div><div class="dzBody"></div>`;
  d.querySelector(".dzH").onclick = () => { open ? scOpen.delete(L._id) : scOpen.add(L._id); if (step) scSel = step.id; renderSceneEditor(); };
  if (open) layerBody(L, list, k, step, d.querySelector(".dzBody"));
  return d;
}
function layerBody(L, list, k, step, box) {
  const fxOpts = FX.map(([n], i) => `<option value="0:${i}" ${L.kind === 0 && L.src === i ? "selected" : ""}>${n}</option>`).join("");
  const anOpts = animOptions().map(([m, n]) => `<option value="1:${m}" ${L.kind === 1 && L.src === m ? "selected" : ""}>${n}</option>`).join("");
  const roOpts = ROLE_ANIMS.map(([m, n]) => `<option value="1:${m}" ${L.kind === 1 && L.src === m ? "selected" : ""}>${n}${modeOff(m, dz.roles_present) ? " (rol ontbreekt)" : ""}</option>`).join("");
  const grOpts = `<option value="255">Alle leds</option>` + dz.groups.map((g, i) => `<option value="${i}" ${L.group === i ? "selected" : ""}>${esc(g.name)} (${g.n})</option>`).join("")
    + (L.group !== 255 && !dz.groups[L.group] ? `<option value="${L.group}" selected>groep ${L.group} (bestaat niet)</option>` : "");
  const picking = pick && pick.L === L;
  box.innerHTML = `<div class="opt"><div class="lab"><span>Wat</span></div><select class="lSrc"><optgroup label="Effecten">${fxOpts}</optgroup><optgroup label="Animaties">${anOpts}</optgroup><optgroup label="Rol-animaties (groepen met een rol)">${roOpts}</optgroup></select></div>
    <div class="opt"><div class="lab"><span>Waar</span></div><div class="row" style="flex-wrap:nowrap"><select class="lGrp" style="flex:1">${grOpts}</select>
      <button class="btn sm lPick" style="white-space:nowrap${picking ? ";background:#b22" : ""}">${picking ? "Tik op het voorbeeld&hellip;" : "Kies op het voorbeeld"}</button></div></div>
    <div class="lPar"></div>
    <div class="opt"><div class="lab"><span>Helderheid</span><span class="lBv">${Math.round(L.bright / 2.55)}%</span></div><input type="range" class="lBr" min="0" max="255" value="${L.bright}"></div>
    <div class="opt"><div class="lab"><span>Mengen met de lagen eronder</span></div><div class="seg dzSeg lBl">${BLENDS.map(([n], i) => `<button data-b="${i}" class="${L.blend === i ? "sel" : ""}">${n}</button>`).join("")}</div>
      <small class="muted">${(BLENDS[L.blend] || BLENDS[0])[1]}</small></div>
    <label class="sw"><input type="checkbox" class="lStr" ${L.stretch ? "checked" : ""}> uitrekken: het effect vult de hele groep</label>
    ${!step && sc.steps.length ? `<label class="sw"><input type="checkbox" class="lTop" ${L.onTop ? "checked" : ""}> bovenop de stappen (anders eronder)</label>` : ""}
    <div class="mini"><button class="btn lUp">&#9650;</button><button class="btn lDn">&#9660;</button><button class="btn lDup">Dupliceren</button><button class="btn lCopy" title="kopiëren om in een andere scène (of ander ontwerp) te plakken">Kopiëren</button><button class="btn lDel" style="background:#5a1a17">Verwijderen</button></div>`;
  const q = s => box.querySelector(s);
  q(".lSrc").onchange = e => {
    const [kind, src] = e.target.value.split(":").map(Number);
    edit(null, () => {
      if (kind !== L.kind) { L.val = kind ? Array(12).fill(0) : FX_VAL(); L.mask = 0; L.stretch = kind ? 0 : 1; }
      L.kind = kind; L.src = src;
    });
  };
  q(".lGrp").onchange = e => edit(null, () => L.group = +e.target.value);
  q(".lPick").onclick = () => { if (picking) { stopPick(); renderSceneEditor(); } else startPick(L); };
  q(".lBr").oninput = e => { edit("br" + L._id, () => L.bright = +e.target.value, false); q(".lBv").textContent = Math.round(L.bright / 2.55) + "%"; };
  box.querySelectorAll(".lBl button").forEach(b => b.onclick = () => edit(null, () => L.blend = +b.dataset.b));
  q(".lStr").onchange = e => edit(null, () => L.stretch = e.target.checked ? 1 : 0, false);
  if (q(".lTop")) q(".lTop").onchange = e => edit(null, () => L.onTop = e.target.checked, false);
  q(".lUp").disabled = k === 0; q(".lDn").disabled = k === list.length - 1;
  q(".lUp").onclick = () => edit(null, () => [list[k - 1], list[k]] = [list[k], list[k - 1]]);
  q(".lDn").onclick = () => edit(null, () => [list[k + 1], list[k]] = [list[k], list[k + 1]]);
  q(".lDup").onclick = () => {
    if (!roomFor(1)) return;
    const c = withId(JSON.parse(JSON.stringify(L)));
    edit(null, () => { list.splice(k + 1, 0, c); scOpen.add(c._id); });
  };
  q(".lCopy").onclick = () => { clipPut(L, sc.name || "nieuwe scène"); toast("Laag gekopieerd: plak hem met Plakken bij een andere scène, ook in een ander ontwerp."); renderSceneEditor(); };
  q(".lDel").onclick = () => edit(null, () => { list.splice(k, 1); if (pick && pick.L === L) stopPick(); });
  const par = q(".lPar");
  if (L.kind === 0) fxParams(L, par); else animParams(L, par);
}
function fxParams(L, box) {
  const [, has, sizeName, dirs, speedName] = FX[L.src] || FX[0];
  const add = html => { const o = document.createElement("div"); o.className = "opt"; o.innerHTML = html; box.appendChild(o); return o; };
  const slider = (name, k, cls = "") => {
    const o = add(`<div class="lab"><span>${name}</span></div><input type="range" class="${cls}" min="0" max="255" value="${L.val[k]}">`);
    o.querySelector("input").oninput = e => edit(`v${L._id}:${k}`, () => L.val[k] = +e.target.value, false);
  };
  const select = (name, k, items) => {
    const o = add(`<div class="lab"><span>${name}</span></div><select>${items.map((x, i) => `<option value="${i}" ${L.val[k] === i ? "selected" : ""}>${x}</option>`).join("")}</select>`);
    o.querySelector("select").onchange = e => edit(null, () => L.val[k] = +e.target.value, false);
  };
  if (has.includes("k")) {
    const c = L.val[5] > 3 ? 0 : L.val[5];
    const o = add(`<div class="lab"><span>Kleur</span></div><div class="seg dzSeg">${["Eigen kleur", "Van de groep", "Regenboog", "Palet"].map((n, i) =>
      `<button data-c="${i}" class="${i === c ? "sel" : ""}">${n}</button>`).join("")}</div>`);
    o.querySelectorAll("button").forEach(b => b.onclick = () => edit(null, () => L.val[5] = +b.dataset.c));
    if (c === 0) { slider(has.includes("2") ? "Kleur 1" : "Tint", 0, "hue"); slider("Verzadiging (links = wit)", 1); }
    if (c === 3) palPicker(L, box);
    if (has.includes("2") && (c === 0 || c === 1)) { slider("Kleur 2", 7, "hue"); slider("Verzadiging kleur 2", 8); }
  }
  if (has.includes("s")) slider(speedName || "Snelheid", 2);
  if (has.includes("g") && sizeName) slider(sizeName, 3);
  if (dirs) select("Richting", 4, dirs);
  if (!has) add('<small class="muted">Dit effect heeft geen instellingen.</small>');
}
function palPicker(L, box) {
  const o = document.createElement("div"); o.className = "dzPals";
  pals().filter(p => p.colors).forEach(p => {
    const b = document.createElement("button");
    b.className = "dzPal" + (L.val[6] === p.i ? " sel" : "");
    b.innerHTML = `<span class="dzSw">${swatch(p.colors)}</span><small>${esc(p.name)}</small>`;
    b.onclick = () => edit(null, () => L.val[6] = p.i);
    o.appendChild(b);
  });
  box.appendChild(o);
}
// Opties van een animatie als laag: dezelfde besturing als bij Animaties, maar bewaard in de laag
function animParams(L, box) {
  const defs = OPTS[L.src];
  if (!defs) { box.innerHTML = '<small class="muted">Deze animatie heeft geen opties.</small>'; return; }
  const det = document.createElement("details"); det.innerHTML = "<summary>Opties van de animatie</summary>"; box.appendChild(det);
  const val = k => (L.mask >> k) & 1 ? L.val[k] : optDefaultByte(defs[k]);
  const set = (k, v) => edit(`a${L._id}:${k}`, () => { L.val[k] = +v; L.mask |= 1 << k; }, false);
  defs.forEach((o, k) => {
    const [name, type, , extra] = o, v = val(k), d = document.createElement("div"); d.className = "opt";
    if (type === "S" || type === "C") {
      d.innerHTML = `<div class="lab"><span>${name}</span></div><input type="range" ${type === "C" ? 'class="hue"' : ""} min="0" max="255" value="${v}">`;
      d.querySelector("input").oninput = e => set(k, e.target.value);
    } else if (type === "A") {
      d.innerHTML = `<label class="sw"><input type="checkbox" ${v ? "checked" : ""}> ${name}</label>`;
      d.querySelector("input").onchange = e => set(k, e.target.checked ? 1 : 0);
    } else if (type === "K") {
      d.innerHTML = `<div class="lab"><span>${name}</span></div><select>${extra.map((x, i) => `<option value="${i}" ${i === v ? "selected" : ""}>${x}</option>`).join("")}</select>`;
      d.querySelector("select").onchange = e => set(k, e.target.value);
    } else if (type === "N") {
      d.innerHTML = `<div class="lab"><span>${name} (${extra[0]}&ndash;${extra[1]})</span></div><input type="number" min="${extra[0]}" max="${extra[1]}" value="${v}" style="width:90px">`;
      d.querySelector("input").onchange = e => set(k, Math.min(extra[1], Math.max(extra[0], +e.target.value || extra[0])));
    }
    det.appendChild(d);
  });
}

// ---- groep kiezen door op het voorbeeld te tikken
function startPick(L) {
  stopEditGroup();
  const own = pos.map((_, i) => smallestGroup(i));
  pick = {L, hover: -1, own};
  $("live").style.touchAction = "none";
  $("hint").textContent = "tik op een led: de kleinste groep eromheen wordt gekozen";
  renderSceneEditor();
}
function stopPick() {
  if (!pick) return;
  pick = null;
  $("live").style.touchAction = "";
  $("hint").textContent = "tik voor een rimpeling";
}
function smallestGroup(i) {
  let best = 255, n = Infinity;
  dz.groups.forEach((g, gi) => { if (g.set.has(i) && g.set.size < n) { n = g.set.size; best = gi; } });
  return best;
}
function groupRGB(gi) {
  const g = dz.groups[gi];
  if (g && g.color) return hex2rgb(g.color);
  const h = (gi * 47) % 360 / 60, x = 1 - Math.abs(h % 2 - 1);
  const c = [[1, x, 0], [x, 1, 0], [0, 1, x], [0, x, 1], [x, 0, 1], [1, 0, x]][Math.floor(h) % 6];
  return c.map(v => Math.round(60 + v * 195));
}
function pickPointer(type, x, y) {
  const i = nearest(x, y, 14), g = i >= 0 ? pick.own[i] : -1;
  if (type === "move") pick.hover = g;
  if (type === "down" && i >= 0) {
    const L = pick.L;
    stopPick();
    edit(null, () => L.group = g);
  }
  return true;
}
function pickDraw() {
  const cv = $("live"), ctx = cv.getContext("2d"), S = cv.width / 256;
  ctx.globalCompositeOperation = "source-over";
  ctx.fillStyle = "#000"; ctx.fillRect(0, 0, cv.width, cv.height);
  const hv = pick.hover, cur = pick.L.group;
  const inG = (g, i) => g === 255 ? pick.own[i] === 255 || hv === 255 : !!(dz.groups[g] && dz.groups[g].set.has(i));
  for (let i = 0; i < pos.length; i++) {
    const x = (pos[i][0] + 0.5) * S, y = (pos[i][1] + 0.5) * S, gi = pick.own[i];
    const [r, g, b] = gi === 255 ? [200, 200, 200] : groupRGB(gi);
    if (hv >= 0 && inG(hv, i)) {
      ctx.fillStyle = `rgb(${r},${g},${b})`; ctx.beginPath(); ctx.arc(x, y, 5, 0, 7); ctx.fill();
      ctx.strokeStyle = "#fff"; ctx.lineWidth = 1.5; ctx.stroke();
    } else {
      ctx.fillStyle = `rgba(${r},${g},${b},0.3)`; ctx.beginPath(); ctx.arc(x, y, 2.5, 0, 7); ctx.fill();
      if (cur !== 255 && inG(cur, i)) { ctx.strokeStyle = "rgba(255,220,0,.7)"; ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(x, y, 4.5, 0, 7); ctx.stroke(); }
    }
  }
  ctx.fillStyle = "#fff"; ctx.font = `${Math.round(cv.width / 26)}px system-ui,sans-serif`;
  ctx.fillText(hv >= 0 ? groupName(hv) : "Tik op een groep", 10, cv.width / 20);
  return true;
}

// ---- paletten (Maken → Scènes)
let palEd = null;       // {i, name, colors:[rrggbb]}
let palOpen = false;    // paletkaart ingeklapt tot je hem opent
function renderPalettes() {
  const box = $("palCard"); if (!box) return;
  const P = pals(), known = Array.isArray(dz.palettes) && dz.palettes.length;
  // welke scènes gebruiken welk palet (effectlaag met Kleur = Palet)
  const used = {};
  dz.scenes.forEach(s => (s.layers || "").split(";").filter(x => x.trim()).map(parseLayer).forEach(L => {
    const f = FX[L.src];
    if (!L.kind && f && f[1].includes("k") && L.val[5] === 3) (used[L.val[6]] ||= new Set()).add(s.name);
  }));
  const usedTxt = i => used[i] ? `<small class="muted">in: ${[...used[i]].map(esc).join(", ")}</small>` : "";
  const nUsed = Object.keys(used).length;
  box.innerHTML = `<details class="card" id="palDet"${palOpen ? " open" : ""}><summary class="cardSum"><span class="chev">&#9654;</span><h3>Paletten</h3>
      <small>${nUsed ? `${nUsed} in gebruik` : "nog niet gebruikt"}</small></summary>
    <p class="muted">Een palet is een rijtje kleuren dat een effect in een scène kan gebruiken, in plaats van één kleur of de regenboog.
      Zo gebruik je het: open een scène, kies een laag met een effect (bv. Golf, Twinkel of Looplicht), en zet bij
      <b>Kleur</b> de knop op <b>Palet</b>. Kies daar het palet. Het effect loopt dan door die kleuren heen.</p>
    <p class="muted">Hieronder de vaste paletten en 4 vakken voor je eigen palet (2 tot 8 kleuren). Animaties hebben hun eigen
      kleurkeuze en gebruiken deze paletten niet.</p>
    <div class="dzPals">${P.filter(p => p.builtin).map(p => `<div class="dzPal"><span class="dzSw">${swatch(p.colors)}</span><small>${esc(p.name)}</small>${used[p.i] ? "<small>&#10003;</small>" : ""}</div>`).join("")}</div>
    ${nUsed ? `<p class="muted" style="margin-top:6px">${Object.keys(used).map(i => `<b>${esc(palName(+i))}</b> ${usedTxt(i)}`).join("<br>")}</p>` : ""}
    <h3>Eigen paletten</h3><div id="palOwn"></div>
    ${known ? "" : '<small class="warn">Deze firmware kent nog geen paletten.</small>'}</details>`;
  $("palDet").ontoggle = e => palOpen = e.target.open;
  if (!known) return;
  for (let i = 8; i < 12; i++) {
    const p = P.find(x => x.i === i) || {i, name: "", colors: ""}, r = document.createElement("div");
    if (palEd && palEd.i === i) {
      r.className = "dzPalEd";
      r.innerHTML = `<div class="row" style="flex-wrap:nowrap"><input class="pN" maxlength="16" placeholder="naam" value="${esc(palEd.name)}" style="flex:1">${xBtn(() => r.querySelector(".pCan").click())}</div>
        <div class="row">${palEd.colors.map((c, k) => `<span class="dzCi"><input type="color" value="#${c}" data-k="${k}">${palEd.colors.length > 2 ? `<button data-k="${k}">&times;</button>` : ""}</span>`).join("")}
        ${palEd.colors.length < 8 ? '<button class="btn sm pAddC">+</button>' : ""}</div>
        <div class="mini"><button class="btn pCan">Annuleren</button>${p.colors ? '<button class="btn pDel" style="background:#5a1a17">Wissen</button>' : ""}<button class="btn pSave" style="background:#b22">Opslaan</button></div>`;
      r.querySelector(".pN").oninput = e => palEd.name = e.target.value;
      r.querySelectorAll("input[type=color]").forEach(inp => inp.oninput = () => palEd.colors[+inp.dataset.k] = inp.value.slice(1));
      r.querySelectorAll(".dzCi button").forEach(b => b.onclick = () => { palEd.colors.splice(+b.dataset.k, 1); renderPalettes(); });
      if (r.querySelector(".pAddC")) r.querySelector(".pAddC").onclick = () => { palEd.colors.push(palEd.colors[palEd.colors.length - 1] || "ffffff"); renderPalettes(); };
      r.querySelector(".pCan").onclick = () => { palEd = null; renderPalettes(); };
      if (r.querySelector(".pDel")) r.querySelector(".pDel").onclick = () => savePalette(i, "", "");
      r.querySelector(".pSave").onclick = () => savePalette(i, palEd.name || "Palet " + (i - 7), palEd.colors.join(","));
    } else {
      r.className = "lrow";
      r.innerHTML = `<span class="dzSw">${swatch(p.colors)}</span><span class="nm">${p.colors ? `<b>${esc(p.name)}</b> ${usedTxt(i)}` : `<small>leeg vak ${i - 7}</small>`}</span><button class="btn sm">&#9998;</button>`;
      r.onclick = () => {
        const cols = (p.colors || "").split(",").filter(c => /^[0-9a-f]{6}$/i.test(c));
        palEd = {i, name: p.name || "", colors: cols.length >= 2 ? cols : ["ff0000", "ffffff"]}; renderPalettes();
      };
    }
    $("palOwn").appendChild(r);
  }
}
async function savePalette(i, name, colors) {
  await dzFetch("/api/palette", {i, name, colors});
  palEd = null; await loadDesign();
}

// ---------------------------------------------------------------- shows
// Een show is een lijst onderdelen (sleutels): 0..139 animatie, 140+ scène, 160+ demo. Zie SHOWS_API.md.
const SHOW_MAX = 8, SHOW_ITEMS_MAX = 64, SLOTS_MAX = 6;
const NOT_IN_SHOW = new Set([1, 22, 51, 7, 8, 9, 23]);
const TRANS = ["Hard wisselen", "Via zwart (uit- en opkomen)", "Mengen (in elkaar overvloeien)"];
const TRANS_TXT = ["", " &middot; via zwart", " &middot; mengen"];
let sh = null;          // bewerken: {i, name, secs, rand, trans, fade (tienden s), items:[{k, s}]}
const parseItems = t => (t || "").split(",").filter(x => x.trim()).map(x => { const [k, v] = x.split(":").map(Number); return {k, s: v || 0}; }).filter(x => !isNaN(x.k));
const itemsStr = items => items.map(x => `${x.k}:${Math.max(0, Math.round(x.s || 0))}`).join(",");
const showAnimKeys = () => groups.filter(([t]) => typeof catOn !== "function" || catOn(t)).flatMap(([, items]) => items.map(([m]) => m)).filter(m => !NOT_IN_SHOW.has(m) && !modeOff(m, dz.roles_present));

function renderShows() {
  const box = $("d-shw");
  if (sh) { renderShowEditor(); return; }
  box.innerHTML = `<p class="muted" style="font-size:13px;margin:4px 0 8px">Een show speelt animaties, scènes en demo's na elkaar af.
    Kies een show bij Live, of laat hem op vaste tijden spelen (Maken &rarr; Wanneer). Vanuit Spelen voeg je ook iets toe.</p><div id="shList"></div>
    <div class="mini"><button class="btn" id="shNew" style="background:#b22">+ Nieuwe show</button>
      <label class="btn" style="flex:1;padding:8px 4px;font-size:13px">Importeren<input type="file" id="shImp" accept=".txt,text/plain" hidden></label></div>`;
  $("shImp").onchange = e => importFile("/api/showdef/import", e.target);
  const playing = typeof st !== "undefined" && st && st.mode === 22 ? st.show : -1;
  dz.shows.forEach((s, i) => {
    const n = parseItems(s.items).length, r = document.createElement("div"); r.className = "lrow";
    r.innerHTML = `<span class="nm">${i === playing ? "&#9654; " : ""}<b>${esc(s.name)}</b> <small>${n} onderdelen &middot; ${s.secs} s${s.rand ? " &middot; willekeurig" : ""}${TRANS_TXT[s.trans] || ""}</small></span>
      ${playBtns("shw", i)}<button class="btn sm ed" title="bewerken">&#9998;</button>
      <a class="btn sm" title="exporteren" download href="/api/showdef/export?i=${i}">&#8681;</a><button class="btn sm del">&times;</button>`;
    r.querySelector("a").onclick = e => e.stopPropagation();
    const edit = r.querySelector(".ed"), del = r.querySelector(".del");
    wirePlayBtns(r, "shw", i, playShow);
    edit.onclick = e => { e.stopPropagation(); editShow(i); };
    del.onclick = async e => {
      e.stopPropagation();
      if (!confirm(`Show "${s.name}" verwijderen?${dz.slots.some(x => x.show === i) ? " Tijdvakken met deze show vervallen ook." : ""}`)) return;
      await dzFetch("/api/showdef?i=" + i, null, "DELETE"); await loadDesign(); load();
    };
    r.onclick = () => editShow(i);
    $("shList").appendChild(r);
  });
  if (!dz.shows.length) $("shList").innerHTML = '<p class="muted">Nog geen shows.</p>';
  $("shNew").onclick = () => whatToMake("shw", () => {
    if (dz.shows.length >= SHOW_MAX) { alert(`Maximaal ${SHOW_MAX} shows.`); return; }
    sh = {i: -1, name: "", secs: 60, rand: false, trans: 1, fade: 10, items: []}; renderShows();
  });
}
async function playShow(i) { await simStop(); await dzFetch("/api/showdef/play?i=" + i); load(); renderDesign(); }
function editShow(i) {
  const s = dz.shows[i];
  sh = {i, name: s.name, secs: s.secs, rand: !!s.rand, trans: Math.min(2, Math.max(0, s.trans | 0)), fade: s.fade || 10, items: parseItems(s.items)};
  renderShows();
}
function renderShowEditor() {
  const box = $("d-shw");
  const anOpts = showAnimKeys().map(m => `<option value="${m}">${modeName(m)}</option>`).join("");
  const scOpts = dz.scenes.map((s, i) => `<option value="${140 + i}">&#127916; ${esc(s.name)}</option>`).join("");
  const prOpts = (dz.progs || []).map((p, i) => `<option value="${160 + i}">&#129513; ${esc(p.name)}</option>`).join("");   // demo's: 160+
  box.innerHTML = `<div class="card"><h3>${sh.i < 0 ? "Nieuwe show" : "Show bewerken"}${xBtn("hCancel")}</h3>
    <input id="hName" placeholder="naam, bv. Avond" value="${esc(sh.name)}">
    <div class="opt"><div class="lab"><span>Standaard per onderdeel</span></div><span id="hSecsBox"></span></div>
    <label class="sw"><input type="checkbox" id="hRand" ${sh.rand ? "checked" : ""}> willekeurige volgorde</label>
    <div class="row"><div class="opt" style="flex:1;min-width:150px"><div class="lab"><span>Overgang</span></div>
      <select id="hTrans">${TRANS.map((t, k) => `<option value="${k}" ${sh.trans === k ? "selected" : ""}>${t}</option>`).join("")}</select></div>
      ${sh.trans ? `<label class="row" style="gap:4px">fadeduur <input id="hFade" type="number" min="0.1" max="10" step="0.1" value="${sh.fade / 10}" style="width:70px"> s</label>` : ""}</div>
  </div>
  <div class="card"><h3>Onderdelen <small>(${sh.items.length} van ${SHOW_ITEMS_MAX})</small></h3>
    <div class="ord" id="hItems"></div>
    <div class="opt"><select id="hAdd"><option value="">Onderdeel toevoegen&hellip;</option>
      <optgroup label="Animaties">${anOpts}</optgroup>${scOpts ? `<optgroup label="Scènes">${scOpts}</optgroup>` : ""}${prOpts ? `<optgroup label="Demo's">${prOpts}</optgroup>` : ""}</select></div>
    <div class="mini"><button class="btn" id="hAllA">Alle animaties</button><button class="btn" id="hAllS">Alle scènes</button><button class="btn" id="hAllP">Alle demo's</button><button class="btn" id="hClr">Leegmaken</button></div>
  </div>
  <div class="mini"><button class="btn" id="hCancel">Annuleren</button><button class="btn" id="hSave">Opslaan</button>
    ${simOK() ? `<button class="btn" id="hSim" style="background:#0f6f68" title="alleen op dit scherm">Opslaan en simuleren</button>` : ""}
    ${simOther() ? "" : `<button class="btn" id="hPlay" style="background:#b22">Opslaan en ${simOK() ? "op RopeLight" : "afspelen"}</button>`}</div>`;
  $("hName").oninput = e => sh.name = e.target.value;
  $("hSecsBox").replaceWith(durField(sh.secs, {min: 5, onChange: v => { sh.secs = v; renderShowItems(); }}));
  $("hRand").onchange = e => sh.rand = e.target.checked;
  $("hTrans").onchange = e => { sh.trans = +e.target.value; renderShowEditor(); };
  if ($("hFade")) $("hFade").onchange = e => { sh.fade = Math.min(100, Math.max(1, Math.round(+e.target.value * 10) || 10)); e.target.value = sh.fade / 10; };
  const addKeys = keys => {
    for (const k of keys) {
      if (sh.items.length >= SHOW_ITEMS_MAX) { alert(`Maximaal ${SHOW_ITEMS_MAX} onderdelen.`); break; }
      sh.items.push({k, s: 0});
    }
    renderShowEditor();
  };
  $("hAdd").onchange = e => { if (e.target.value !== "") addKeys([+e.target.value]); };
  $("hAllA").onclick = () => { const have = new Set(sh.items.map(x => x.k)); addKeys(showAnimKeys().filter(k => !have.has(k))); };
  $("hAllS").onclick = () => { const have = new Set(sh.items.map(x => x.k)); addKeys(dz.scenes.map((_, i) => 140 + i).filter(k => !have.has(k))); };
  $("hAllP").onclick = () => { const have = new Set(sh.items.map(x => x.k)); addKeys((dz.progs || []).map((_, i) => 160 + i).filter(k => !have.has(k))); };
  if (!(dz.progs || []).length) $("hAllP").disabled = true;
  if (!dz.scenes.length) $("hAllS").disabled = true;
  $("hClr").onclick = () => { sh.items = []; renderShowEditor(); };
  $("hCancel").onclick = () => { sh = null; renderShows(); };
  const save = async play => {
    if (!sh.items.length && !confirm("Deze show heeft nog geen onderdelen. Toch opslaan?")) return;
    const r = await dzFetch("/api/showdef", {i: sh.i, name: sh.name || "Show", secs: sh.secs, rand: sh.rand ? 1 : 0,
      trans: sh.trans, fade: sh.fade, items: itemsStr(sh.items)});
    const i = sh.i >= 0 ? sh.i : (r.shows || []).length - 1;
    sh = null; await loadDesign();
    if (play === "sim" && i >= 0) simPlay("shw", i);
    else if (play && i >= 0) playShow(i);
  };
  $("hSave").onclick = () => save(false);
  if ($("hSim")) $("hSim").onclick = () => save("sim");
  if ($("hPlay")) $("hPlay").onclick = () => save("dev");
  renderShowItems();
}
// soort onderdeel en hoe lang het echt speelt
function showItemInfo(it) {
  const kind = it.k >= 160 ? "demo" : it.k >= 140 ? "scène" : "animatie";
  let dur;
  if (it.s) dur = fmtS(it.s) + " (eigen duur)";
  else if (it.k >= 160) dur = "tot de demo klaar is";
  else dur = fmtS(sh.secs) + " (standaard)";
  const scn = it.k >= 140 && it.k < 160 ? dz.scenes[it.k - 140] : null;
  const cyc = scn && scn.cycle ? ` &middot; 1 rondje = ${fmtS(scn.cycle / 10)}` : "";
  return `${kind} &middot; ${dur}${cyc}`;
}
function renderShowItems() {
  const box = $("hItems");
  if (!box) return;
  box.innerHTML = sh.items.length ? "" : '<p class="muted" style="font-size:13px">Nog leeg. Voeg hieronder onderdelen toe.</p>';
  sh.items.forEach((it, i) => {
    const r = document.createElement("div"); r.className = "row2";
    r.innerHTML = `<span class="nr">${i + 1}</span><span class="nm">${keyName(it.k)}<br><small class="muted">${showItemInfo(it)}</small></span>
      <span class="durSlot"></span>
      <button>&#9650;</button><button>&#9660;</button><button>&times;</button>`;
    const [up, down, del] = r.querySelectorAll("button");
    up.disabled = i === 0; down.disabled = i === sh.items.length - 1;
    const setDur = v => { it.s = v; const inf = r.querySelector(".nm small"); if (inf) inf.innerHTML = showItemInfo(it); };
    r.querySelector(".durSlot").replaceWith(window.durField ? durField(it.s || 0, it.k >= 160 ? {untilDone: true, onChange: setDur}
      : {std: `standaard`, onChange: setDur}) : document.createTextNode(""));
    up.onclick = () => { [sh.items[i - 1], sh.items[i]] = [sh.items[i], sh.items[i - 1]]; renderShowItems(); };
    down.onclick = () => { [sh.items[i + 1], sh.items[i]] = [sh.items[i], sh.items[i + 1]]; renderShowItems(); };
    del.onclick = () => { sh.items.splice(i, 1); renderShowEditor(); };
    box.appendChild(r);
  });
}

// ---------------------------------------------------------------- tijdvakken (Maken → Wanneer)

let slotEdit = null;    // lokale kopie terwijl je wijzigt: [{from, to, show}]
function renderSlots() {
  const box = $("slots");
  if (!box) return;
  const list = slotEdit || dz.slots.map(x => ({...x}));
  $("slotn").textContent = list.length ? `(${list.length} van ${SLOTS_MAX})` : "";
  const noTime = typeof st !== "undefined" && st && st.time_ok === false;
  if ($("slotSched")) {
    $("slotSched").innerHTML = (noTime
      ? '&#9888;&#65039; <b>De tijd is nog niet bekend.</b> RopeLight haalt de tijd via internet: controleer de wifi bij <a href="#" id="toKlok">Instellingen &rarr; Klok</a>. Tot dan kun je geen tijdvakken maken of wijzigen. '
      : "") + ($("schedOn") && $("schedOn").checked ? "Buiten de aan-tijden van het tijdschema (Instellingen &rarr; Klok) blijven de leds uit." : "");
    if ($("toKlok")) $("toKlok").onclick = async e => { e.preventDefault(); await goTab("t-set"); setSub("klok"); };
  }
  box.innerHTML = "";
  const prs = dz.progs || [];
  if (!dz.shows.length && !prs.length) { box.innerHTML = '<p class="muted" style="font-size:13px">Maak eerst een show of demo (Maken &rarr; Shows of Demo\'s).</p>'; return; }
  const slotOpts = cur => dz.shows.map((s, k) => `<option value="${k}" ${k === cur ? "selected" : ""}>${esc(s.name)}</option>`).join("") +
    prs.map((p, k) => `<option value="p${k}" ${"p" + k === cur ? "selected" : ""}>&#129513; ${esc(p.name)}</option>`).join("");   // demo: "p3"
  const curSlot = typeof st !== "undefined" && st ? st.slot : -1;
  list.forEach((sl, i) => {
    const r = document.createElement("div"); r.className = "slot" + (i === curSlot ? " act" : "");
    r.innerHTML = `<input type="time" value="${sl.from}"> tot <input type="time" value="${sl.to}">
      <select>${slotOpts(sl.show)}</select>
      <button class="btn sm del">&times;</button>`;
    const [t1, t2] = r.querySelectorAll("input");
    t1.onchange = () => { sl.from = t1.value; saveSlots(list); };
    t2.onchange = () => { sl.to = t2.value; saveSlots(list); };
    r.querySelector("select").onchange = e => { sl.show = /^p/.test(e.target.value) ? e.target.value : +e.target.value; saveSlots(list); };
    r.querySelector("button").onclick = () => { list.splice(i, 1); saveSlots(list); };
    if (noTime) r.querySelectorAll("input,select,button").forEach(x => x.disabled = true);
    box.appendChild(r);
  });
  if (list.length < SLOTS_MAX) {
    const add = document.createElement("div"); add.className = "mini";
    add.innerHTML = '<button class="btn">+ Tijdvak</button>';
    add.querySelector("button").onclick = () => {
      const last = list[list.length - 1];
      list.push({from: last ? last.to : "17:00", to: last ? last.to.replace(/^\d\d/, h => String((+h + 2) % 24).padStart(2, "0")) : "20:00", show: dz.shows.length ? 0 : "p0"});
      saveSlots(list);
    };
    if (noTime) add.querySelector("button").disabled = true;
    box.appendChild(add);
  }
}
async function saveSlots(list) {
  const bad = list.find(x => !/^\d\d:\d\d$/.test(x.from) || !/^\d\d:\d\d$/.test(x.to));
  if (bad) { slotEdit = list; renderSlots(); return; }      // eerst beide tijden invullen
  slotEdit = null;
  try { await dzFetch("/api/slots", {slots: list.map(x => `${x.from}-${x.to}-${x.show}`).join(";")}); }
  catch (e) {}
  await loadDesign();
}

loadDesign().catch(() => {});
