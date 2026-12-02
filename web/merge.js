// Ontwerpen samenvoegen: bv. losse letters die apart gescand zijn tot één ontwerp maken
// (de lichtslang loopt door van deel naar deel). Alles in de browser:
//   GET /api/profiles, GET /api/profile/export?i=N  ->  mergeProfiles()  ->  POST /api/profile/import
// window.mergeProfiles(texts, opts) is puur (geen DOM) en wordt getest in tools/test/merge.js.
// window.openMerge() tekent de kaart in #mergeBox (knop "Samenvoegen" in design.js renderProfiles).
(function () {
  "use strict";
  const MAX_GROUPS = 24, GROUP_LEN = 16, NAME_LEN = 24;

  // ---------------------------------------------------------------- puur: tekst in, tekst uit
  function parseRangesM(s, n) {
    const out = new Set();
    for (const part of String(s || "").split(",")) {
      if (!part.trim()) continue;
      const [a, b] = part.split("-").map(Number);
      if (isNaN(a)) continue;
      for (let i = a; i <= (isNaN(b) ? a : b); i++) if (i >= 0 && i < n) out.add(i);
    }
    return out;
  }
  function toRangesM(set) {
    const a = [...set].sort((x, y) => x - y), out = [];
    for (let k = 0; k < a.length; k++) {
      let j = k;
      while (j + 1 < a.length && a[j + 1] === a[j] + 1) j++;
      out.push(j > k ? `${a[k]}-${a[j]}` : `${a[k]}`);
      k = j;
    }
    return out.join(",");
  }
  const cleanName = (s, max) => String(s || "").replace(/[^A-Za-z0-9 \-_.()]/g, "").replace(/\s+/g, " ").trim().slice(0, max).trim();

  function parseProfile(text) {
    const p = {name: "", leds: 0, pin: 5, sim: false, map: null, groups: []};
    let mapHex = "";
    for (const raw of String(text || "").split(/\r?\n/)) {
      const line = raw.trim();
      if (!line || line[0] === "#") continue;
      const eq = line.indexOf("=");
      if (eq < 0) continue;
      const k = line.slice(0, eq), v = line.slice(eq + 1);
      if (k === "name") p.name = v;
      else if (k === "leds") p.leds = parseInt(v, 10) || 0;
      else if (k === "pin") p.pin = parseInt(v, 10);
      else if (k === "sim") p.sim = v.trim() === "1";
      else if (k === "map") mapHex = v.trim();
      else if (k === "group") {
        const f = v.split("|");
        const parent = f.length > 4 && f[4] !== "" ? parseInt(f[4], 10) : -1;
        p.groups.push({name: f[0] || "", roles: f[1] || "", color: f[2] || "-", leds: f[3] || "", parent: isNaN(parent) ? -1 : parent});
      }
    }
    if (isNaN(p.pin)) p.pin = 5;
    if (p.leds > 0 && /^[0-9a-fA-F]*$/.test(mapHex) && mapHex.length === p.leds * 4) {
      p.map = [];
      for (let i = 0; i < p.leds; i++) p.map.push([parseInt(mapHex.substr(4 * i, 2), 16), parseInt(mapHex.substr(4 * i + 2, 2), 16)]);
    }
    p.groups.forEach(g => g.set = parseRangesM(g.leds, p.leds));
    return p;
  }

  // Punten passend in 0..255 met behoud van verhouding, gecentreerd (zoals fit() in tools/make_examples.py)
  function fit(points, margin = 6) {
    let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity;
    for (const [x, y] of points) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
    const span = Math.max(x1 - x0, y1 - y0, 1e-9), s = (255 - 2 * margin) / span;
    const ox = (255 - (x1 - x0) * s) / 2, oy = (255 - (y1 - y0) * s) / 2;
    const cl = v => Math.max(0, Math.min(255, Math.round(v)));
    return points.map(([x, y]) => [cl(ox + (x - x0) * s), cl(oy + (y - y0) * s)]);
  }

  // Naam van een overgenomen groep: "<deel> <groep>", max 16 tekens; het deel wordt zo nodig ingekort
  function copyName(part, g) {
    g = cleanName(g, GROUP_LEN) || "groep";
    const room = GROUP_LEN - 1 - g.length;
    const pre = room >= 3 ? part.slice(0, room).trim() : part.slice(0, 3).trim();
    return (pre + " " + g).slice(0, GROUP_LEN).trim();
  }
  function unique(name, used) {
    let n = name, k = 2;
    while (used.has(n.toLowerCase())) { const suf = " " + k++; n = name.slice(0, GROUP_LEN - suf.length).trim() + suf; }
    used.add(n.toLowerCase());
    return n;
  }

  // texts: profielteksten in bedradingsvolgorde. opts: {name, layout: "row"|"col", gap (0.15), maxLeds (1000),
  //   names: [naam per deel], nest (true)}. Gooit een Error met een Nederlandse melding als het niet kan.
  // Geeft {text, leds, points:[[x,y]], partOf:[deel per led], parts:[{name, start, n, scanned, nested}],
  //   groups (aantal), dropped:[groepnamen], warnings:[tekst]}
  function mergeProfiles(texts, opts) {
    opts = opts || {};
    const maxLeds = opts.maxLeds || 1000, layout = opts.layout === "col" ? "col" : "row";
    const gap = opts.gap != null ? opts.gap : 0.15, nest = opts.nest !== false;
    if (!texts || texts.length < 2) throw new Error("Kies minstens 2 ontwerpen.");
    const parts = texts.map((t, k) => {
      const p = parseProfile(t);
      if (!(p.leds > 0)) throw new Error(`Deel ${k + 1} is geen geldig ontwerp (geen leds=).`);
      return p;
    });
    const total = parts.reduce((s, p) => s + p.leds, 0);
    if (total > maxLeds) throw new Error(`Samen ${total} leds: dat is meer dan ${maxLeds}.`);
    if (parts.length > MAX_GROUPS) throw new Error(`Maximaal ${MAX_GROUPS} delen.`);
    const warnings = [];

    // namen van de delen (= de groep per deel), uniek
    const used = new Set();
    const pnames = parts.map((p, k) => unique(cleanName((opts.names && opts.names[k]) || p.name, GROUP_LEN) || `Deel ${k + 1}`, used));

    // ---- posities: elk deel genormaliseerd (zelfde hoogte naast elkaar / zelfde breedte onder elkaar), dan schuiven
    const points = [], partOf = [];
    let cursor = 0;
    parts.forEach((p, k) => {
      let pts;
      if (p.map) {
        let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity;
        for (const [x, y] of p.map) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
        const w = x1 - x0, h = y1 - y0;
        const main = layout === "row" ? h : w, other = layout === "row" ? w : h;   // maat die gelijk moet worden
        const s = 1 / (main > 0.05 * other && main > 0 ? main : Math.max(other, 1e-9));
        pts = p.map.map(([x, y]) => [(x - x0) * s, (y - y0) * s]);
      } else {
        warnings.push(`"${pnames[k]}" heeft nog geen gescande posities: de leds staan als een rechte lijn op hun plek. Scan het nieuwe ontwerp later opnieuw.`);
        pts = [];
        for (let i = 0; i < p.leds; i++) pts.push([p.leds > 1 ? i / (p.leds - 1) : 0.5, layout === "row" ? 0.5 : 0]);
      }
      let bw = 0, bh = 0;
      for (const [x, y] of pts) { bw = Math.max(bw, x); bh = Math.max(bh, y); }
      if (layout === "row") {
        const dy = p.map ? (1 - bh) / 2 : 0;   // plat deel in het midden van de hoogte
        pts.forEach(([x, y]) => points.push([x + cursor, y + dy]));
        cursor += bw + gap;
      } else {
        const dx = (1 - bw) / 2;
        pts.forEach(([x, y]) => points.push([x + dx, y + cursor]));
        cursor += bh + gap;
      }
      for (let i = 0; i < p.leds; i++) partOf.push(k);
    });
    const fitted = fit(points);

    // ---- groepen: eerst één per deel, dan de eigen groepen van de delen
    const groups = [], dropped = [], info = [];
    let start = 0;
    parts.forEach((p, k) => {
      info.push({name: pnames[k], start, n: p.leds, scanned: !!p.map, nested: false, src: p.name});
      groups.push({name: pnames[k], roles: "", color: "-", set: new Set(Array.from({length: p.leds}, (_, i) => start + i)), parent: -1});
      start += p.leds;
    });
    const copies = [];
    parts.forEach((p, k) => p.groups.forEach((g, gi) => copies.push({k, gi, g})));
    const room = MAX_GROUPS - groups.length;
    const keep = copies.slice(0, Math.max(0, room)), drop = copies.slice(Math.max(0, room));
    const partComplete = parts.map((p, k) => !drop.some(c => c.k === k));
    const gIndex = new Map();   // "k/gi" -> nieuwe index
    for (const c of keep) {
      const off = info[c.k].start;
      const set = new Set([...c.g.set].map(i => i + off));
      gIndex.set(c.k + "/" + c.gi, groups.length);
      let nm = copyName(pnames[c.k], c.g.name);
      if (used.has(nm.toLowerCase())) nm = copyName("D" + (c.k + 1), c.g.name);   // ingekorte deelnaam botst: "D2 Rij 1"
      groups.push({name: unique(nm, used), roles: c.g.roles, color: c.g.color || "-", set, k: c.k, parentOld: c.g.parent});
    }
    for (const c of drop) dropped.push(`${pnames[c.k]}: ${c.g.name}`);
    if (dropped.length) warnings.push(`Te veel groepen (max ${MAX_GROUPS}). Niet overgenomen: ${dropped.join(", ")}.`);
    // eigen nesting van een deel overnemen als het deel compleet is; anders plat (ledlijst blijft)
    for (const g of groups) {
      if (g.k === undefined) continue;
      g.parent = -1;
      if (g.parentOld >= 0 && partComplete[g.k] && gIndex.has(g.k + "/" + g.parentOld)) {
        const pi = gIndex.get(g.k + "/" + g.parentOld);
        if (groups[pi].parentOld < 0 && pi !== groups.indexOf(g)) g.parent = pi;
      }
    }
    // deelgroep als hoofdgroep van zijn groepen: alleen als dat geldig is (één niveau, ouder = precies de samenvoeging)
    if (nest) parts.forEach((p, k) => {
      if (!partComplete[k] || !p.groups.length) return;
      const own = groups.filter(g => g.k === k);
      if (own.some(g => g.parentOld >= 0)) return;            // het deel heeft zelf al hoofdgroepen: dan zou het 2 niveaus worden
      const uni = new Set(); own.forEach(g => g.set.forEach(i => uni.add(i)));
      if (uni.size !== p.leds) return;                         // groepen dekken niet alle leds: geen hoofdgroep
      own.forEach(g => g.parent = k);
      info[k].nested = true;
    });

    // ---- tekst
    const name = cleanName(opts.name, NAME_LEN) || "Samengevoegd";
    const hx = v => v.toString(16).padStart(2, "0");
    const lines = ["# KerstmanLeds profiel v1", `name=${name}`, `leds=${total}`, `pin=${parts[0].pin}`];
    if (parts.every(p => p.sim)) lines.push("sim=1");
    lines.push("map=" + fitted.map(([x, y]) => hx(x) + hx(y)).join(""));
    for (const g of groups) {
      const leds = toRangesM(g.set);
      if (!leds) continue;
      lines.push(`group=${g.name}|${g.roles}|${g.color}|${leds}` + (g.parent >= 0 ? `|${g.parent}` : ""));
    }
    return {text: lines.join("\n") + "\n", name, leds: total, points: fitted, partOf, parts: info, groups: groups.length,
      dropped, warnings};
  }
  window.mergeProfiles = mergeProfiles;
  window.mergeParseProfile = parseProfile;

  // ---------------------------------------------------------------- scherm
  const M = {order: [], checked: new Set(), name: "", layout: "row", texts: {}, list: [], done: null, busy: false};
  const COLORS = ["#ff5a4f", "#4fc3ff", "#7dff6a", "#ffd24f", "#d47dff", "#ff9a3d", "#4fffd2", "#ff6ac8"];
  const el = id => document.getElementById(id);
  const escM = s => String(s).replace(/[&<>"]/g, c => ({"&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;"}[c]));
  const maxLeds = () => (typeof dz !== "undefined" && dz && dz.max_leds) || 1000;

  async function openMerge() {
    M.done = null;
    try { M.list = (await (await fetch("/api/profiles")).json()).list || []; } catch (e) { M.list = []; }
    M.texts = {};                                              // ontwerpen kunnen veranderd zijn: opnieuw ophalen
    const ids = M.list.map(p => p.i);
    M.order = M.order.filter(i => ids.includes(i)).concat(ids.filter(i => !M.order.includes(i)));
    M.checked = new Set([...M.checked].filter(i => ids.includes(i)));
    render();
    el("mergeBox") && el("mergeBox").scrollIntoView({block: "nearest", behavior: "smooth"});
  }
  window.openMerge = openMerge;
  const close = () => { const b = el("mergeBox"); if (b) b.innerHTML = ""; };

  async function textOf(i) {
    if (M.texts[i] === undefined) {
      const r = await fetch("/api/profile/export?i=" + i);
      if (!r.ok) throw new Error(await r.text() || "ontwerp ophalen mislukt");
      M.texts[i] = await r.text();
    }
    return M.texts[i];
  }
  const chosen = () => M.order.filter(i => M.checked.has(i));
  const prof = i => M.list.find(p => p.i === i) || {name: "?", leds: 0};

  function render() {
    const box = el("mergeBox"); if (!box) return;
    const x = typeof xBtn === "function" ? xBtn(close) : "";
    if (M.done) {
      box.innerHTML = `<div class="card">${x}<h3>Ontwerpen samenvoegen</h3>
        <p>&#9989; <b>${escM(M.done.name)}</b> is gemaakt (${M.done.leds} leds, ${M.done.groups} groepen).</p>
        ${M.done.warnings.map(w => `<p class="muted">&#9888;&#65039; ${escM(w)}</p>`).join("")}
        <div class="mini"><button class="btn" id="mzOpen" style="background:#b22">Openen</button><button class="btn" id="mzClose">Sluiten</button></div></div>`;
      el("mzOpen").onclick = () => {
        const s = el("pickM"); if (!s) return;
        s.value = M.done.i; s.dispatchEvent(new Event("change")); close();
      };
      el("mzClose").onclick = close;
      return;
    }
    const sel = chosen();
    const rows = M.order.map((i, k) => {
      const p = prof(i), on = M.checked.has(i), nr = on ? sel.indexOf(i) + 1 : 0;
      return `<div class="lrow" data-i="${i}"><label class="nm" style="cursor:pointer"><input type="checkbox" class="mzC" ${on ? "checked" : ""}>
          ${nr ? `<b style="color:${COLORS[(nr - 1) % COLORS.length]}">${nr}.</b> ` : ""}${escM(p.name)} <small>${p.leds} leds</small></label>
        <button class="btn sm mzU" title="eerder op de slang" ${k ? "" : "disabled"}>&#9650;</button>
        <button class="btn sm mzD" title="later op de slang" ${k < M.order.length - 1 ? "" : "disabled"}>&#9660;</button></div>`;
    }).join("");
    box.innerHTML = `<div class="card">${x}<h3>Ontwerpen samenvoegen</h3>
      <p class="muted">Maak van losse ontwerpen (bv. letters die je apart gescand hebt) één ontwerp. Vink ze aan en zet ze in de
        volgorde waarin de lichtslang erdoor loopt: de eerste led van deel 2 komt direct na de laatste led van deel 1.</p>
      <div id="mzList">${rows}</div>
      <div class="row" style="margin-top:6px"><input id="mzName" placeholder="naam van het nieuwe ontwerp" maxlength="${NAME_LEN}" value="${escM(M.name)}" style="flex:2;min-width:140px">
        <select id="mzLay"><option value="row"${M.layout === "row" ? " selected" : ""}>Naast elkaar</option><option value="col"${M.layout === "col" ? " selected" : ""}>Onder elkaar</option></select></div>
      <canvas id="mzCv" width="600" height="220" style="width:100%;height:auto;background:#000;border-radius:6px;margin-top:6px"></canvas>
      <div id="mzInfo" style="font-size:13px"></div>
      <p class="muted" style="font-size:12px">Posities en groepen worden overgenomen (per deel een groep met de naam van het deel). Scènes, shows,
        demo's en paletten <b>niet</b>: die maak je opnieuw in het nieuwe ontwerp. Je huidige ontwerpen blijven zoals ze zijn.</p>
      <div class="mini"><button class="btn" id="mzCancel">Annuleren</button><button class="btn" id="mzGo" style="background:#b22" disabled>Samenvoegen</button></div></div>`;
    box.querySelectorAll("#mzList .lrow").forEach(r => {
      const i = +r.dataset.i, k = M.order.indexOf(i);
      r.querySelector(".mzC").onchange = e => { e.target.checked ? M.checked.add(i) : M.checked.delete(i); render(); };
      r.querySelector(".mzU").onclick = () => { if (k > 0) { [M.order[k - 1], M.order[k]] = [M.order[k], M.order[k - 1]]; render(); } };
      r.querySelector(".mzD").onclick = () => { if (k < M.order.length - 1) { [M.order[k + 1], M.order[k]] = [M.order[k], M.order[k + 1]]; render(); } };
    });
    el("mzName").oninput = e => M.name = e.target.value;
    el("mzLay").onchange = e => { M.layout = e.target.value; preview(); };
    el("mzCancel").onclick = close;
    el("mzGo").onclick = go;
    preview();
  }

  let pvSeq = 0;
  async function build() {
    const sel = chosen();
    const texts = [];
    for (const i of sel) texts.push(await textOf(i));
    return mergeProfiles(texts, {name: M.name || "Samengevoegd", layout: M.layout, maxLeds: maxLeds()});
  }
  async function preview() {
    const seq = ++pvSeq, sel = chosen(), info = el("mzInfo"), go = el("mzGo"), cv = el("mzCv");
    if (!info) return;
    const total = sel.reduce((s, i) => s + prof(i).leds, 0);
    const ctx = cv.getContext("2d");
    ctx.clearRect(0, 0, cv.width, cv.height);
    go.disabled = true;
    if (sel.length < 2) { info.innerHTML = `<small>Kies minstens 2 ontwerpen${sel.length ? ` (nu ${total} leds)` : ""}.</small>`; return; }
    let r;
    try { r = await build(); } catch (e) {
      if (seq !== pvSeq) return;
      info.innerHTML = `<b>Samen ${total} leds</b> &middot; &#9888;&#65039; ${escM(e.message || e)}`; return;
    }
    if (seq !== pvSeq) return;
    // tekenen: posities in 0..255, verhouding houden
    const W = cv.width, H = cv.height, s = Math.min(W, H) / 256;
    let x0 = 255, x1 = 0, y0 = 255, y1 = 0;
    r.points.forEach(([x, y]) => { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); });
    const sc = Math.min((W - 16) / Math.max(x1 - x0, 1), (H - 16) / Math.max(y1 - y0, 1), 4 * s);
    const ox = (W - (x1 - x0) * sc) / 2, oy = (H - (y1 - y0) * sc) / 2;
    const P = ([x, y]) => [ox + (x - x0) * sc, oy + (y - y0) * sc];
    ctx.lineWidth = 1; ctx.strokeStyle = "#333"; ctx.beginPath();
    r.points.forEach((p, i) => { const [a, b] = P(p); i ? ctx.lineTo(a, b) : ctx.moveTo(a, b); });
    ctx.stroke();
    r.points.forEach((p, i) => {
      const [a, b] = P(p);
      ctx.fillStyle = COLORS[r.partOf[i] % COLORS.length];
      ctx.beginPath(); ctx.arc(a, b, i === 0 ? 4 : 2, 0, 7); ctx.fill();
    });
    const parts = r.parts.map((p, k) => `<span style="color:${COLORS[k % COLORS.length]}">&#9679;</span> ${escM(p.name)} (leds ${p.start}-${p.start + p.n - 1})`).join(" &middot; ");
    info.innerHTML = `<b>Samen ${r.leds} leds</b> (max ${maxLeds()}) &middot; ${r.groups} groepen<br><small>${parts}</small>` +
      r.warnings.map(w => `<div>&#9888;&#65039; ${escM(w)}</div>`).join("");
    go.disabled = false;
    M.last = r;
  }

  async function go() {
    if (M.busy) return;
    M.busy = true;
    try {
      const r = await build();
      if (r.warnings.length && !confirm(r.warnings.join("\n\n") + "\n\nToch samenvoegen?")) return;
      const res = await fetch("/api/profile/import", {method: "POST", headers: {"Content-Type": "text/plain"}, body: r.text});
      if (!res.ok) { alert(await res.text() || "Importeren mislukt"); return; }
      let list = [];
      try { list = (await res.json()).list || []; } catch (e) {}
      const old = new Set(M.list.map(p => p.i));
      const nw = list.filter(p => !old.has(p.i));
      const hit = nw.find(p => p.name === r.name) || nw[nw.length - 1] || [...list].reverse().find(p => p.name === r.name) || list[list.length - 1];
      M.done = {i: hit ? hit.i : -1, name: r.name, leds: r.leds, groups: r.groups, warnings: r.warnings};
      M.checked.clear(); M.name = "";
      if (typeof renderProfiles === "function") await renderProfiles();   // tekent #d-profMain opnieuw (ook #mergeBox)
      if (typeof window.loadProfs === "function") await window.loadProfs();   // keuzelijst "Werken in" bijwerken
      render();
    } catch (e) { alert(e.message || e); }
    finally { M.busy = false; }
  }
})();
