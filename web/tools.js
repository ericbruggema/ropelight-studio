// Systeem-tabblad (stroomlimiet, back-up, firmware, wachtwoord) en kaart aanpassen (spiegelen, draaien,
// leds met de hand verslepen). Gebruikt uit index.html: $, pos, loadMap, st; uit design.js: loadDesign, stopEdit.
// Hooks die index.html aanroept: toolStatus(s), toolPointer(type, x, y), toolDraw(), toolOff().
"use strict";
(() => {
  const POST = (u, opt) => fetch(u, Object.assign({method: "POST"}, opt || {}));
  const form = o => ({headers: {"Content-Type": "application/x-www-form-urlencoded"}, body: new URLSearchParams(o).toString()});
  const say = (id, txt, cls) => { const e = $(id); e.textContent = txt; e.className = cls || ""; };

  // ---------------- stroom en voeding + wachtwoord: bijwerken met de status (elke seconde uit statusLoop)
  // De limiet wordt in mA bewaard (max_ma); op de pagina reken je in watt: W = A x V.
  let pwDirty = false, pwLast = null;
  const num = id => { const v = parseFloat(String($(id).value).replace(",", ".")); return isNaN(v) ? 0 : v; };
  const fmt = (v, d = 1) => v.toLocaleString("nl-NL", {maximumFractionDigits: d});
  function pwCalc() {
    const s = pwLast || {}, leds = s.leds || pos.length || 0;
    const psu = num("pwPsu"), V = num("pwVolt") || 5, W = num("pwW"), mA = num("pwLed") || 60;
    const perLed = mA / 1000 * V, full = leds * perLed, nowW = (s.amps || 0) * V;
    const safe = psu * 0.8, lim = W > 0 ? W : 0;
    const rows = [];
    rows.push(`${leds} leds op vol wit: <b>${fmt(full)} W</b> (${fmt(full / V)} A). Eén led: ${fmt(perLed, 2)} W.`);
    if (psu) rows.push(`Voeding ${fmt(psu, 0)} W = ${fmt(psu / V)} A. Veilig continu (80%): <b>${fmt(safe, 0)} W</b>.`);
    if (lim) {
      const n = Math.floor(lim / perLed);
      rows.push(n >= leds ? `Met ${fmt(lim, 0)} W kunnen alle leds tegelijk vol wit; de limiet grijpt nooit in.`
        : `Met ${fmt(lim, 0)} W kunnen ongeveer <b>${n} leds</b> tegelijk vol wit (${Math.round(lim / full * 100)}% van alles). Meer dan dat: het beeld wordt vanzelf wat donkerder. De meeste animaties gebruiken 10&ndash;30%.`);
    }
    if (psu && lim > psu) rows.push(`<span class="bad">De limiet is hoger dan wat de voeding kan leveren.</span>`);
    else if (psu && lim > safe) rows.push(`<span class="warn">Boven 80% van de voeding: die wordt warm. Liever maximaal ${fmt(safe, 0)} W.</span>`);
    if (!lim && psu && full > safe) rows.push(`<span class="warn">Zonder limiet kan RopeLight ${fmt(full, 0)} W vragen; meer dan de voeding veilig levert. Kies een limiet.</span>`);
    if (Math.max(lim || full, 0) / V > 10) rows.push(`Bij meer dan 10 A: voed de strip elke 150&ndash;300 leds bij en gebruik dikke draden, anders worden de leds aan het eind oranje.`);
    const top = Math.max(full, psu, lim, nowW, 1), pc = v => Math.min(100, v / top * 100).toFixed(1) + "%";
    const bar = `<div class="bar" title="nu / limiet / voeding / alles vol wit">
      ${psu ? `<i style="width:${pc(psu)};background:#2d3a3a"></i><i style="width:${pc(safe)};background:#24524f"></i>` : ""}
      ${lim ? `<i style="width:${pc(lim)};background:#7a5a20"></i>` : ""}<i style="width:${pc(nowW)};background:#5adcd2"></i></div>`;
    $("pwCalc").innerHTML = bar + rows.map(r => `<div>${r}</div>`).join("");
  }
  window.toolStatus = s => {
    if (!s || !$("t-debug").classList.contains("sel")) return;
    pwLast = s;
    const V = s.volt || 5;
    if (typeof s.amps === "number") $("pwNow").textContent = `${fmt(s.amps * V)} W (${s.amps.toFixed(2)} A)`;
    if (s.max_ma !== undefined) {
      $("pwMax").textContent = s.max_ma > 0 ? `${fmt(s.max_ma / 1000 * V)} W (${fmt(s.max_ma / 1000, 2)} A)` : "geen limiet";
      const typing = ["pwPsu", "pwVolt", "pwW", "pwLed"].includes(document.activeElement && document.activeElement.id);
      if (!pwDirty && !typing) {
        $("pwPsu").value = s.psu_w || ""; $("pwVolt").value = V; $("pwLed").value = s.led_ma || 60;
        $("pwW").value = s.max_ma ? +(s.max_ma / 1000 * V).toFixed(1) : 0;
      }
    }
    $("pwLim").hidden = !s.limited;
    pwCalc();
    if (s.auth !== undefined) {
      $("pwState").innerHTML = s.auth ? '<span class="ok">aan</span>' : '<span class="muted">uit</span>';
      $("pwSave").textContent = s.auth ? "Wachtwoord wijzigen" : "Wachtwoord instellen";
      $("pwOff").hidden = !s.auth;
    }
  };
  ["pwPsu", "pwVolt", "pwW", "pwLed"].forEach(id => { $(id).oninput = () => { pwDirty = true; pwCalc(); }; });
  $("pw80").onclick = () => {
    if (!num("pwPsu")) return say("pwInfo", "Vul eerst het vermogen van je voeding in.", "bad");
    $("pwW").value = Math.floor(num("pwPsu") * 0.8); pwDirty = true; pwCalc();
  };
  $("pwNone").onclick = () => { $("pwW").value = 0; pwDirty = true; pwCalc(); };
  $("pwSet").onclick = async () => {
    const V = num("pwVolt"), W = num("pwW"), psu = num("pwPsu"), mA = num("pwLed");
    if (V < 3 || V > 24) return say("pwInfo", "Spanning: 3 tot 24 V (WS2812B: 5 V).", "bad");
    if (psu < 0 || psu > 2000) return say("pwInfo", "Voeding: 0 tot 2000 W (0 = weet ik niet).", "bad");
    if (mA < 5 || mA > 200) return say("pwInfo", "Per led: 5 tot 200 mA.", "bad");
    const maxMa = Math.round(W / V * 1000);
    if (W < 0 || maxMa > 60000) return say("pwInfo", `Limiet: 0 tot ${fmt(60 * V, 0)} W (0 = geen limiet).`, "bad");
    if (psu && W > psu && !confirm("De limiet is hoger dan de voeding kan leveren. Toch opslaan?")) return;
    const r = await POST(`/api/power?max_ma=${maxMa}&psu_w=${Math.round(psu)}&volt=${Math.round(V)}&led_ma=${Math.round(mA)}`);
    pwDirty = false;
    if (!r.ok) return say("pwInfo", await r.text(), "bad");
    const s = await r.json().catch(() => null);
    say("pwInfo", W ? `Opgeslagen: maximaal ${fmt(W)} W (${fmt(maxMa / 1000, 2)} A).` : "Opgeslagen: geen limiet.", "ok");
    if (s) window.toolStatus(s);
  };

  // ---------------- wachtwoord
  $("pwSave").onclick = async () => {
    const a = $("pw1").value, b = $("pw2").value;
    if (!a) return say("pwdInfo", "Vul een wachtwoord in.", "bad");
    if (a.length > 32) return say("pwdInfo", "Maximaal 32 tekens.", "bad");
    if (a !== b) return say("pwdInfo", "De twee wachtwoorden zijn niet gelijk.", "bad");
    const r = await POST("/api/password", form({new: a}));
    if (!r.ok) return say("pwdInfo", await r.text(), "bad");
    $("pw1").value = $("pw2").value = "";
    say("pwdInfo", 'Ingesteld. Je browser vraagt nu om in te loggen: gebruiker "ropelight" met dit wachtwoord.', "ok");
  };
  $("pwOff").onclick = async () => {
    if (!confirm("Wachtwoord uit zetten? Daarna kan iedereen op je wifi RopeLight bedienen.")) return;
    const r = await POST("/api/password", form({new: ""}));
    say("pwdInfo", r.ok ? "Wachtwoord staat uit." : await r.text(), r.ok ? "ok" : "bad");
  };

  // ---------------- volledige back-up
  $("bkFull").onclick = async () => {
    say("bkInfo", "Back-up maken...");
    try {
      const r = await fetch("/api/backup/full");
      if (!r.ok) throw new Error(await r.text());
      const d = new Date(), p2 = n => String(n).padStart(2, "0");
      const a = document.createElement("a");
      a.href = URL.createObjectURL(new Blob([await r.text()], {type: "text/plain"}));
      a.download = `ropelight-backup-${d.getFullYear()}${p2(d.getMonth() + 1)}${p2(d.getDate())}.txt`;
      document.body.appendChild(a); a.click(); a.remove();
      setTimeout(() => URL.revokeObjectURL(a.href), 5000);
      say("bkInfo", "Back-up gedownload: " + a.download, "ok");
    } catch (e) { say("bkInfo", "Mislukt: " + e.message, "bad"); }
  };
  $("bkRestore").onchange = async e => {
    const f = e.target.files[0]; e.target.value = "";
    if (!f) return;
    if (!confirm(`Volledige back-up "${f.name}" terugzetten? Alle instellingen en ontwerpen worden vervangen.`)) return;
    say("bkInfo", "Terugzetten...");
    const r = await POST("/api/backup/full", {headers: {"Content-Type": "text/plain"}, body: await f.text()});
    const t = await r.text();
    if (!r.ok) return say("bkInfo", t, "bad");
    say("bkInfo", "Teruggezet, de pagina wordt opnieuw geladen...", "ok");
    setTimeout(() => location.reload(), 1500);
  };

  // ---------------- firmware bijwerken
  let fwBusy = false;
  window.addEventListener("beforeunload", e => { if (fwBusy) { e.preventDefault(); e.returnValue = ""; } });
  const fwBar = p => { $("fwProg").hidden = false; $("fwProg").firstChild.style.width = p + "%"; };
  async function waitBack() {
    await new Promise(r => setTimeout(r, 3000));
    for (let n = 0; n < 120; n++) {
      try {
        const c = new AbortController(), t = setTimeout(() => c.abort(), 2000);
        const r = await fetch("/api/status", {signal: c.signal, cache: "no-store"});
        clearTimeout(t);
        if (r.ok || r.status === 401) { fwBusy = false; say("fwInfo", "Klaar, de pagina wordt opnieuw geladen...", "ok"); setTimeout(() => location.reload(), 800); return; }
      } catch (e) {}
      await new Promise(r => setTimeout(r, 1500));
    }
    fwBusy = false;
    say("fwInfo", "RopeLight antwoordt nog niet. Herlaad de pagina later zelf.", "warn");
  }
  $("fwFile").onchange = e => {
    const f = e.target.files[0]; e.target.value = "";
    if (!f) return;
    if (!/\.bin$/i.test(f.name)) return say("fwInfo", "Kies een .bin-bestand.", "bad");
    if (!confirm(`Firmware "${f.name}" (${(f.size / 1024).toFixed(0)} KB) installeren? Sluit de pagina niet tot het klaar is.`)) return;
    const fd = new FormData(); fd.append("firmware", f, f.name);
    const x = new XMLHttpRequest();
    fwBusy = true; $("fwPick").hidden = true; fwBar(0);
    say("fwInfo", "Uploaden... sluit deze pagina niet.", "warn");
    x.upload.onprogress = ev => { if (ev.lengthComputable) { const p = Math.round(ev.loaded / ev.total * 100); fwBar(p); say("fwInfo", `Uploaden ${p}%... sluit deze pagina niet.`, "warn"); } };
    x.onload = () => {
      if (x.status !== 200 || /fout|mislukt|fail/i.test(x.responseText)) {
        fwBusy = false; $("fwPick").hidden = false;
        return say("fwInfo", "Update mislukt: " + (x.responseText || x.status), "bad");
      }
      fwBar(100); say("fwInfo", "Herstarten... even wachten, sluit deze pagina niet.", "warn");
      waitBack();
    };
    x.onerror = () => {               // verbinding weg kan ook betekenen: al aan het herstarten
      fwBar(100); say("fwInfo", "Verbinding verbroken; herstarten?... even wachten.", "warn");
      waitBack();
    };
    x.open("POST", "/api/update"); x.send(fd);
  };

  // ---------------- kaart: spiegelen en draaien
  document.querySelectorAll("#mapOps button").forEach(b => b.onclick = async () => {
    say("mapOpInfo", "Bezig...");
    const r = await POST("/api/map/transform?op=" + b.dataset.op);
    if (!r.ok) return say("mapOpInfo", await r.text(), "bad");
    await loadMap();
    if (typeof loadDesign === "function") loadDesign();
    say("mapOpInfo", b.textContent + ": klaar en opgeslagen.", "ok");
  });

  // ---------------- kaart: leds met de hand verslepen
  let edOn = false, drag = -1, hover = -1, moved = false;
  const nearest = (x, y, maxD) => {
    let best = -1, bd = maxD * maxD;
    pos.forEach(([px, py], i) => { const d = (px - x) ** 2 + (py - y) ** 2; if (d < bd) { bd = d; best = i; } });
    return best;
  };
  function setOn(on) {
    if (on === edOn) return;
    edOn = on; drag = hover = -1;
    $("mEdit").checked = on; $("mEditBox").hidden = !on;
    if (on && typeof stopEdit === "function") stopEdit();        // nooit tegelijk met de groep-editor
    $("live").style.touchAction = on ? "none" : "";
    $("hint").textContent = on ? "sleep een led naar de juiste plek" : "tik voor een rimpeling";
    if (!on) loadMap();                                          // gelijk trekken met wat RopeLight heeft
  }
  window.toolOff = () => setOn(false);
  $("mEdit").onchange = () => setOn($("mEdit").checked);
  $("mEditDone").onclick = () => { setOn(false); if (typeof loadDesign === "function") loadDesign(); };
  // ander deel van Maken gekozen: hulpmiddel uit (design.js zet eigen onclick, wij luisteren ernaast)
  document.querySelectorAll("#dSeg button").forEach(b => b.addEventListener("click", () => setOn(false)));

  const info = i => { if (i >= 0 && pos[i]) $("mEditInfo").textContent = `Led ${i}: x ${pos[i][0]}, y ${pos[i][1]}`; };
  window.toolPointer = (type, x, y) => {
    if (!edOn) return false;
    const cx = Math.max(0, Math.min(255, Math.round(x))), cy = Math.max(0, Math.min(255, Math.round(y)));
    if (type === "down") {
      drag = nearest(x, y, 10); moved = false;
      if (drag >= 0) { hover = drag; info(drag); }
    } else if (type === "move") {
      if (drag >= 0) { pos[drag] = [cx, cy]; moved = true; info(drag); }
      else { const h = nearest(x, y, 6); if (h >= 0 && h !== hover) info(h); hover = h; }
    } else if (type === "up" && drag >= 0) {
      const i = drag; drag = -1;
      if (moved) {
        pos[i] = [cx, cy]; info(i);
        POST(`/api/map/led?i=${i}&x=${cx}&y=${cy}`).then(async r => {
          if (!r.ok) $("mEditInfo").textContent = "Opslaan mislukt: " + await r.text();
        });
      }
    }
    return true;
  };
  window.toolDraw = () => {
    if (!edOn) return false;
    const cv = $("live"), ctx = cv.getContext("2d"), S = cv.width / 256, P = i => [(pos[i][0] + 0.5) * S, (pos[i][1] + 0.5) * S];
    ctx.globalCompositeOperation = "source-over";
    ctx.fillStyle = "#000"; ctx.fillRect(0, 0, cv.width, cv.height);
    ctx.strokeStyle = "rgba(255,255,255,0.12)"; ctx.lineWidth = 1; ctx.beginPath();   // volgorde van de strip
    for (let i = 0; i < pos.length; i++) { const [x, y] = P(i); i ? ctx.lineTo(x, y) : ctx.moveTo(x, y); }
    ctx.stroke();
    ctx.fillStyle = "#bbb";
    for (let i = 0; i < pos.length; i++) { const [x, y] = P(i); ctx.beginPath(); ctx.arc(x, y, 2.5, 0, 7); ctx.fill(); }
    const sel = drag >= 0 ? drag : hover;
    if (sel >= 0 && pos[sel]) {
      for (const [k, c] of [[sel - 1, "#f55"], [sel + 1, "#59f"]]) {       // buren in de strip
        if (!pos[k]) continue;
        const [x, y] = P(k); ctx.fillStyle = c; ctx.beginPath(); ctx.arc(x, y, 4, 0, 7); ctx.fill();
      }
      const [x, y] = P(sel);
      ctx.fillStyle = "#ff0"; ctx.beginPath(); ctx.arc(x, y, 6, 0, 7); ctx.fill();
      ctx.font = "bold 22px system-ui,sans-serif"; ctx.textBaseline = "bottom";
      ctx.textAlign = x > cv.width - 70 ? "right" : "left";
      const tx = x + (ctx.textAlign === "left" ? 10 : -10), ty = Math.max(26, y - 6);
      ctx.lineWidth = 4; ctx.strokeStyle = "#000"; ctx.strokeText(String(sel), tx, ty);
      ctx.fillStyle = "#ff0"; ctx.fillText(String(sel), tx, ty);
      ctx.textAlign = "left";
    }
    return true;
  };
})();
