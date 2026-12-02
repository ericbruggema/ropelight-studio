// Demo's: een blokkeneditor (zoals Scratch) voor demo-programma's (firmware: programs.h).
// Eén bron van waarheid is het tekstformaat (play 18 30, wait 0.5, repeat 3 { ... }, ...): parse() maakt er
// blokken van, print() weer tekst. Statements worden pre-order genummerd (zoals de firmware), zodat
// prog_at uit /api/status (of Sim.status()) de juiste blokken laat oplichten.
// Gebruikt uit index.html: $, groups, ROLE_ANIMS, modeName, OPTS, optDefaultByte, post, load;
// uit design.js: dz, dzSub, dzFetch, loadDesign, importFile, modeOff, FX. Help-teksten: window.BLOCK_HELP (help.js).
// Voor automatische opnames hebben knoppen vaste id's (#bxSave ...) en data-attributen (data-blk, data-cat, data-sid).
"use strict";
(() => {
  const MAX_PROGS = 12, PROG_KEY = 160, MAX_STMTS = 160, MAX_DEPTH = 8, MAX_TEXT = 2000;
  const CAT = {Starten: "#b8930a", Afspelen: "#7d4fcc", Licht: "#c8443a", Besturing: "#d47a12", Tellen: "#2f8f50"};
  const CTYPES = new Set(["repeat", "forever", "together", "random", "do", "if", "ontap"]);
  const VARS = ["a", "b", "c", "d"];
  const TRANS_N = ["hard", "via zwart", "mengen"];
  const MONTHS = ["januari", "februari", "maart", "april", "mei", "juni", "juli", "augustus", "september", "oktober", "november", "december"];
  const VAR_CONDS = new Set(["eq", "gt", "lt", "every"]);
  const progs = () => (typeof dz !== "undefined" && dz.progs) || [];
  const hasSim = () => !!(window.Sim && typeof window.Sim.play === "function");

  // ------------------------------------------------------------------ opmaak
  const css = document.createElement("style");
  css.textContent = `
#d-prg .bxHead{display:flex;align-items:center;gap:6px;margin:2px 0 8px}
.bxHead .bxT{flex:1;display:flex;align-items:center;gap:4px;min-width:0;font-size:18px}
.bxHead input{margin:0;padding:5px 6px;font-size:16px;font-weight:600;background:transparent;border:1px solid transparent;min-width:0}
.bxHead input:focus{border-color:#444;background:#1c1c1c}
.bxB{border:0;border-radius:8px;background:#2a2a2a;color:#eee;min-width:44px;padding:8px 9px;font-size:15px;cursor:pointer;flex:none;white-space:nowrap}
.bxB.or{background:#8a4a00}.bxB.red{background:#b22}.bxB:disabled{opacity:.35}
.bx{--c:#555;display:flex;align-items:center;gap:5px;flex-wrap:wrap;background:var(--c);color:#fff;font-size:15px;line-height:1.55;
 padding:6px 10px 6px 0;border-radius:7px;box-shadow:inset 0 -3px rgba(0,0,0,.22);cursor:pointer;position:relative;
 user-select:none;-webkit-user-select:none;-webkit-tap-highlight-color:transparent}
.bxG{color:#fff9;font-size:13px;letter-spacing:-3px;padding:2px 9px 2px 7px;cursor:grab;touch-action:none;align-self:stretch;display:flex;align-items:center}
.bx .f{background:rgba(0,0,0,.28);border-radius:11px;padding:0 9px;font-weight:600}
.bx .w{background:#fff;color:#222;border-radius:11px;padding:0 9px;font-weight:600}
.bx .sw{display:inline-block;width:34px;height:21px;border-radius:11px;border:1px solid #0005;vertical-align:middle}
.bx .bxTag{font-size:11px;background:#0004;border-radius:8px;padding:0 6px}
.bx .bxBadge{font-size:12px;background:#000a;border-radius:9px;padding:0 7px;margin-left:4px}
.bx.hat{border-radius:16px 16px 7px 7px;padding-left:12px;font-weight:500}
.bxC>.bx{border-radius:7px 7px 0 0}.bxC>.bx.hat{border-radius:16px 16px 0 0}
.bxIn{border-left:16px solid var(--c);padding:0 0 0 6px}
.bxEnd{height:12px;background:var(--c);border-radius:0 0 7px 7px}
.bxElse{background:var(--c);color:#fff;padding:2px 12px;font-size:14px;box-shadow:inset 0 -2px rgba(0,0,0,.2)}
.bxGap{height:9px;position:relative}
.bxGap.empty{height:22px}
.bxGap.cur::after,.bxGap.drop::after{content:"";position:absolute;left:0;right:52px;top:50%;height:4px;margin-top:-2px;background:#fff;border-radius:2px;box-shadow:0 0 8px #fff}
.bxGap.cur::before,.bxGap.drop::before{content:"+ hier";position:absolute;right:0;top:50%;transform:translateY(-50%);font-size:12px;color:#fff;white-space:nowrap}
.bxGap.drop::after{background:#ffd54a;box-shadow:0 0 8px #ffd54a}.bxGap.drop::before{content:"hier";color:#ffd54a}
.bx.run{outline:3px solid #fff;outline-offset:1px;box-shadow:0 0 14px #fff9;z-index:1}
.bx.done{opacity:.5}
.bx.flash{animation:bxFl .45s}@keyframes bxFl{from{filter:brightness(1.8)}to{filter:none}}
.bxSrc{opacity:.3}
.bxGhost{position:fixed;pointer-events:none;z-index:70;opacity:.92;box-shadow:0 8px 24px #000c;margin:0!important}
#bxWs{padding:2px 0 8px}
#bxDrawer{position:sticky;bottom:-16px;z-index:5;margin:8px -12px -16px;background:#1a1a1a;border-top:1px solid #333;border-radius:14px 14px 0 0;
 padding:6px 10px 10px;box-shadow:0 -8px 20px #000a}
#bxDrawer.bin{background:#3a1715;border-color:#b22}
#bxDrawer.bin::after{content:"loslaten = blok weg";position:absolute;left:0;right:0;top:-24px;text-align:center;color:#f88;font-size:13px}
.bxGrab{width:44px;height:5px;border-radius:3px;background:#555;margin:0 auto 7px;cursor:pointer;touch-action:none;position:relative}
.bxGrab::before{content:"";position:absolute;left:-30px;right:-30px;top:-10px;bottom:-10px}
.bxCats{display:flex;gap:4px;margin-bottom:7px}
.bxCats button{flex:1;min-width:0;font-size:12px;color:#aaa;padding:6px 0;border:0;border-radius:6px;background:#242424;white-space:nowrap;overflow:hidden;cursor:pointer}
.bxCats button i{display:inline-block;width:9px;height:9px;border-radius:5px;margin-right:3px;vertical-align:-1px}
.bxCats button.sel{color:#fff;background:#383838}
.bxPal{display:flex;gap:6px;overflow-x:auto;padding-bottom:2px;scrollbar-width:thin}
.bxPal>*{flex:none}.bxPal .bx{padding-left:10px;white-space:nowrap;flex-wrap:nowrap}
#bxDrawer:not(.open) .bxPal .bxIn,#bxDrawer:not(.open) .bxPal .bxEnd{display:none}
#bxDrawer:not(.open) .bxPal .bxC>.bx{border-radius:7px}
#bxDrawer.open .bxPal{flex-direction:column;max-height:52dvh;overflow-y:auto;overflow-x:hidden}
#bxDrawer.open .bxPal .bxIn{min-height:12px}
.bxPal .off{opacity:.4}
.bxRunRow{display:flex;gap:6px;align-items:center;margin:6px 0;font-size:13px;color:#fc9}
.bxRunRow .btn{flex:none;padding:8px 12px}
#bxDim{position:fixed;inset:0;background:#0008;z-index:40}
#bxSheet{position:fixed;left:0;right:0;bottom:0;max-height:80dvh;overflow-y:auto;background:#1a1a1a;border-top:1px solid #444;border-radius:14px 14px 0 0;
 padding:8px 14px calc(14px + env(safe-area-inset-bottom));z-index:41;box-shadow:0 -10px 30px #000c}
#bxSheet h3{margin:14px 0 4px}
#bxSheet .opt input[type=number]{width:90px;margin:0}
#bxSheet .opt .row{flex-wrap:nowrap}
#bxSheet .opt input[type=range]{flex:1;min-width:0}
#bxSheet .bxSwatches{display:flex;gap:6px;flex-wrap:wrap;align-items:center}
#bxSheet .bxSwatches button{width:34px;height:30px;border-radius:8px;border:2px solid #333;cursor:pointer;padding:0}
#bxSheet .bxSwatches button.sel{border-color:#fff}
#bxSheet input[type=color]{width:60px;height:36px;padding:2px;margin:0}
.bxMenu{display:flex;gap:6px;padding:6px 0 8px;border-bottom:1px solid #222}
.bxMenu .btn{flex:1;padding:8px 4px;font-size:13px}
#bxTxt{width:100%;min-height:220px;font:12.5px/1.4 ui-monospace,monospace;background:#0c0c0c;color:#9c9;border:1px solid #333;border-radius:6px;padding:8px;resize:vertical}
.bxEx{border-bottom:1px solid #222;padding:6px 0;display:flex;gap:8px;align-items:center}
.bxEx div{flex:1;font-size:13px;color:#aaa}.bxEx b{color:#eee;font-size:14px}
@media (max-width:799px){
 body.bxEditing #view{height:27dvh}
 body.bxEditing:not(.bxRun) #bar{display:none}
}
@media (min-width:800px){#bxSheet{left:auto;width:420px}}
`;
  document.head.appendChild(css);

  // ------------------------------------------------------------------ kleine hulpjes
  const H = s => String(s).replace(/[&<>"]/g, c => ({"&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;"}[c]));
  const plain = h => { const t = document.createElement("textarea"); t.innerHTML = h; return t.value; };
  const r1 = v => Math.round(v * 10) / 10;
  const numStr = v => String(r1(v));
  const secTxt = s => {
    s = r1(s);
    if (s < 60) return String(s).replace(".", ",") + " s";
    const m = Math.floor(s / 60), r = Math.round(s - m * 60);
    return m + " min" + (r ? " " + r + " s" : "");
  };
  const hex2 = b => (b & 255).toString(16).padStart(2, "0");
  const pad2 = n => String(n).padStart(2, "0");
  const animName = m => plain(typeof modeName === "function" ? modeName(m) : "animatie " + m);
  const grpName = g => g === 255 ? "alles" : (dz.groups[g] ? dz.groups[g].name : "groep " + g);
  const sceneName = i => (dz.scenes[i] || {}).name || "scène " + i;
  const showName = i => (dz.shows[i] || {}).name || "show " + i;
  const fxDef = e => (typeof FX !== "undefined" && FX[e]) || ["effect " + e, "ksg"];
  const blockHelp = k => (window.BLOCK_HELP || {})[k] || "";

  // ------------------------------------------------------------------ tekst -> blokken
  // namen van de animaties zoals in de firmware (MODE_NAMES in KerstmanLeds.ino; zelfde volgorde)
  const MODE_KEYS = ["chase", "map", "rainbow", "sweepx", "sweepy", "center", "kleuren", "zwaai", "wielen", "fietsen", "glans",
    "vuurwerkpijl", "vuurrad", "vuurwerkshow", "stuiterlijnen", "radar", "scanner", "stuiterbal", "sneeuw", "ademgolf", "twinkel",
    "kleurverf", "show", "hohoho", "vuur", "bliksem", "noorderlicht", "kaarsjes", "pacman", "meteoren", "ruitenwisser", "explosie",
    "aftellen", "klok", "hartslag", "snoepstok", "kerstboom", "rijp", "sterrenhemel", "cadeautjes", "lavalamp", "plasma",
    "kleurenwiel", "discobal", "spotlicht", "vijver", "snake", "tetris", "pingpong", "wind", "matrix", "scene", "vuurvliegjes",
    "zeegolven", "zonsopkomst", "herfstbladeren", "onweer", "warp", "zwartgat", "pulsar", "caleidoscoop", "mieren", "botsautos",
    "vuurtoren", "stadionwave", "domino", "confetti", "glitterbal", "neonbord", "waterval", "bloei", "zandloper", "getijden",
    "radarecho", "hartmonitor", "laserscan", "glitch", "laadbalk", "hologram", "tikkertje", "schilder", "doolhof",
    "kettingreactie", "memory", "parade", "valentijn", "halloween", "pasen", "koningsdag", "tekst",
    "kerstslinger", "stroboscoop", "praten", "mozaiek",
    "sneeuwbol", "kerstlampen", "oplossen", "ogen", "zeepbellen", "wolken", "schaduwen", "popcorn", "gameoflife", "verkeerslicht", "julia", "lissajous", "dna", "tartan", "zonnestralen", "tvlicht", "afbeelding"];
  let nid = 0;
  const mk = o => { o._id = ++nid; return o; };
  function reid(list) { list.forEach(n => { n._id = ++nid; if (n.kids) reid(n.kids); if (n.els) reid(n.els); }); return list; }
  const cloneNode = n => reid([JSON.parse(JSON.stringify(n))])[0];

  function tokenize(text) {
    const toks = [];
    String(text).replace(/\r/g, "").split("\n").forEach((ln, li) => {
      const h = ln.indexOf("#"); if (h >= 0) ln = ln.slice(0, h);
      ln.split(";").forEach(part => {
        part.replace(/[{}]/g, m => ` ${m} `).split(/\s+/).filter(Boolean).forEach(v => toks.push({v, line: li + 1}));
        toks.push({v: ";", line: li + 1});
      });
    });
    return toks;
  }

  // Geeft {main:[...], tap:[...]|null} of gooit Error("regel 3: ...").
  function parse(text) {
    const T = tokenize(text);
    let p = 0, count = 0;
    const last = () => T.length ? T[T.length - 1].line : 1;
    const err = (t, msg) => { throw new Error(`regel ${t ? t.line : last()}: ${msg}`); };
    const skip = () => { while (T[p] && T[p].v === ";") p++; };
    const args = () => { const a = []; while (T[p] && !/^[;{}]$/.test(T[p].v)) a.push(T[p++]); return a; };
    const num = (a, i, t, lo, hi, what) => {
      const tok = a[i], v = tok ? Number(tok.v.replace(",", ".")) : NaN;
      if (!tok || !isFinite(v)) err(t, `bij '${t.v}' ontbreekt ${what}`);
      if (v < lo || v > hi) err(tok, `${what} moet tussen ${lo} en ${hi} liggen`);
      return v;
    };
    const int = (...x) => Math.round(num(...x));
    // nummer of naam (zoals de firmware: hoofdletters tellen niet, '_' = spatie; groep ook all/alles/alle)
    const nameEq = (a, b) => String(a || "").toLowerCase() === String(b).replace(/_/g, " ").toLowerCase();
    const ref = (kind, a, i, t, what) => {
      const tok = a[i];
      if (tok && !/^-?\d/.test(tok.v)) {
        const v = tok.v;
        if (kind === "group" && /^(all|alles|alle)$/i.test(v)) return 255;
        const list = kind === "mode" ? MODE_KEYS.map(name => ({name})) : kind === "group" ? dz.groups : kind === "scene" ? dz.scenes
          : kind === "show" ? dz.shows : null;
        { const k = (list || []).findIndex(x => x && nameEq(x.name, v)); if (k >= 0) return k; }
        err(tok, `onbekende ${what} '${v}'`);
      }
      return int(a, i, t, 0, 255, "een " + what);
    };
    const hex6 = (a, i, t) => {
      const tok = a[i];
      if (!tok || !/^[0-9a-f]{6}$/i.test(tok.v)) err(tok || t, `bij '${t.v}' hoort een kleur als rrggbb (bv. ff0000)`);
      return tok.v.toLowerCase();
    };
    const vr = (tok, t) => { if (!tok || !VARS.includes(tok.v.toLowerCase())) err(tok || t, "kies een teller: a, b, c of d"); return tok.v.toLowerCase(); };
    const noArgs = (a, t) => { if (a.length) err(a[0], `'${t.v}' heeft geen waarden`); };
    const tm = (tok, t) => {
      const m = tok && /^(\d{1,2}):(\d\d)$/.exec(tok.v);
      if (!m || +m[1] > 23 || +m[2] > 59) err(tok || t, "tijd als uu:mm, bv. 17:00");
      return pad2(+m[1]) + ":" + m[2];
    };
    function cond(a, t) {
      const w = a.map(x => x.v.toLowerCase());
      if (!w.length) err(t, "'if' mist een voorwaarde");
      w[0] = {werkdag: "weekday", kans: "chance", maand: "month", tijd: "time", elke: "every"}[w[0]] || w[0];
      if (w[0] === "weekend" || w[0] === "weekday") { if (w.length > 1) err(a[1], "te veel waarden"); return {k: w[0]}; }
      if (w[0] === "chance") return {k: "chance", n: int(a, 1, a[0], 0, 100, "een kans (0-100)")};
      if (w[0] === "month") {
        const c = {k: "month", n: int(a, 1, a[0], 1, 12, "een maand (1-12)")};
        if (a[2]) { const n2 = int(a, 2, a[0], 1, 12, "een maand (1-12)"); if (n2 !== c.n) c.n2 = n2; }   // bereik: month 11 12
        return c;
      }
      if (w[0] === "time") return {k: "time", from: tm(a[1], a[0]), to: tm(a[2], a[0])};
      if (w[0] === "every") return {k: "every", v: vr(a[1], a[0]), n: int(a, 2, a[0], 1, 32767, "een getal")};
      const m = /^([abcd])(==|[=<>])(-?\d+)$/.exec(w.join(""));
      if (m) return {k: {"=": "eq", "==": "eq", ">": "gt", "<": "lt"}[m[2]], v: m[1], n: Math.max(-32768, Math.min(32767, +m[3]))};
      err(a[0], `onbekende voorwaarde '${a.map(x => x.v).join(" ")}'`);
    }
    function open(t) { skip(); if (T[p] && T[p].v === "{") p++; }   // '{' is niet verplicht (dan sluit 'end' of '}')
    function block(depth) {             // na '{': lees tot de bijbehorende '}'
      const list = [];
      for (;;) {
        skip();
        if (!T[p]) err(null, "'}' of 'end' ontbreekt");
        if (T[p].v === "}" || T[p].v.toLowerCase() === "end") { p++; return list; }
        list.push(stmt(depth));
      }
    }
    function stmt(depth) {
      const t = T[p++], w = t.v.toLowerCase();
      if (++count > MAX_STMTS) err(t, `te veel blokken (max. ${MAX_STMTS})`);
      if (depth > MAX_DEPTH) err(t, `te diep genest (max. ${MAX_DEPTH})`);
      const a = args();
      if (CTYPES.has(w)) {
        const n = mk({t: w});
        if (w === "repeat") n.n = int(a, 0, t, 1, 9999, "hoe vaak");
        else if (w === "if") n.c = cond(a, t);
        else noArgs(a, t);
        if (w === "ontap" && depth !== 1) err(t, "'ontap' mag alleen bovenaan staan");
        open(t); n.kids = block(depth + 1);
        if (w === "if") {
          n.els = null;
          const save = p; skip();
          if (T[p] && T[p].v.toLowerCase() === "else") {
            const e = T[p++];
            if (T[p] && T[p].v.toLowerCase() === "if") n.els = [stmt(depth + 1)];    // else if ...
            else { noArgs(args(), e); open(e); n.els = block(depth + 1); }
          }
          else p = save;
        }
        return n;
      }
      switch (w) {
        case "play": {
          const n = mk({t: "play", m: ref("mode", a, 0, t, "animatie"), s: r1(num(a, 1, t, 0, 3600, "het aantal seconden")), o: null, g: 255});
          for (const x of a.slice(2)) {
            const [k, v = ""] = x.v.split("=");
            if (k === "o" && /^[0-9a-f]{24}$/i.test(v)) n.o = v.match(/../g).map(h => parseInt(h, 16));
            else if (k === "m" && /^[0-9a-f]{1,4}$/i.test(v)) n.mk = v.toLowerCase();       // welke opties (bij o=)
            else if (k === "g" && v) n.g = ref("group", [{v, line: x.line}], 0, x, "groep");
            else err(x, `onbekende waarde '${x.v}' (o=24 hex-tekens of g=groep)`);
          }
          return n;
        }
        case "fav":                                     // vervallen (favorieten bestaan niet meer): wordt "wacht"
          return mk({t: "wait", s: r1(num(a, 1, t, 0, 3600, "het aantal seconden"))});
        case "scene": case "show":
          return mk({t: w, i: ref(w, a, 0, t, {scene: "scène", show: "show"}[w]), s: r1(num(a, 1, t, 0, 3600, "het aantal seconden"))});
        case "wait": return mk({t: w, s: r1(num(a, 0, t, 0, 3600, "het aantal seconden"))});
        case "trans": return mk({t: w, k: a[0] && /^(hard|zwart|mengen)$/i.test(a[0].v) ? ["hard", "zwart", "mengen"].indexOf(a[0].v.toLowerCase()) : int(a, 0, t, 0, 2, "de soort (0, 1 of 2)"), s: r1(a[1] ? num(a, 1, t, 0, 30, "de duur") : 1)});
        case "color": return mk({t: w, g: ref("group", a, 0, t, "groep"), c: hex6(a, 1, t)});
        case "uncolor": return mk({t: w, g: ref("group", a, 0, t, "groep")});
        case "fx": return mk({t: w, e: int(a, 0, t, 0, 15, "een effectnummer"), g: ref("group", a, 1, t, "groep"), c: hex6(a, 2, t),
          sp: a[3] ? int(a, 3, t, 0, 100, "de snelheid") : 50, sz: a[4] ? int(a, 4, t, 0, 100, "de grootte") : 50,
          dir: a[5] ? int(a, 5, t, 0, 7, "de richting") : 0, src: a[6] ? int(a, 6, t, 0, 3, "de kleurbron") : 0});
        case "bright": return mk({t: w, p: int(a, 0, t, 0, 100, "een percentage")});
        case "off": case "clear": case "stop": noArgs(a, t); return mk({t: w});
        case "set": case "add": return mk({t: w, v: vr(a[0], t), n: int(a, 1, t, -32768, 32767, "een getal")});
        case "else": err(t, "'else' zonder 'if' ervoor");
        case "}": err(t, "'}' te veel");
        default: err(t, `onbekend blok '${t.v}'`);
      }
    }
    const main = []; let tap = null;
    for (;;) {
      skip();
      if (p >= T.length) break;
      if (T[p].v === "}" || T[p].v.toLowerCase() === "end") err(T[p], `'${T[p].v}' te veel`);
      if (T[p].v.toLowerCase() === "start") {            // hoed "bij start": hoort bij de hoofdstapel
        const st = T[p++]; noArgs(args(), st); skip();
        if (T[p] && T[p].v === "{") { p++; main.push(...block(2)); }
        continue;
      }
      const t = T[p], s = stmt(1);
      if (s.t === "ontap") { if (tap) err(t, "maar één 'ontap' per demo"); tap = s.kids; }
      else main.push(s);
    }
    return {main, tap};
  }

  // ------------------------------------------------------------------ blokken -> tekst
  const condStr = c => ({weekend: "weekend", weekday: "weekday", chance: `chance ${c.n}`, month: `month ${c.n}` + (c.n2 ? " " + c.n2 : ""), time: `time ${c.from} ${c.to}`,
    every: `every ${c.v} ${c.n}`, eq: `${c.v} = ${c.n}`, gt: `${c.v} > ${c.n}`, lt: `${c.v} < ${c.n}`})[c.k];
  function line(n) {
    switch (n.t) {
      case "play": return `play ${n.m} ${numStr(n.s)}` + (n.o ? " o=" + n.o.map(hex2).join("") + (n.mk ? " m=" + n.mk : "") : "") + (n.g !== 255 ? " g=" + n.g : "");
      case "scene": case "show": return `${n.t} ${n.i} ${numStr(n.s)}`;
      case "wait": return `wait ${numStr(n.s)}`;
      case "trans": return `trans ${n.k} ${numStr(n.s)}`;
      case "color": return `color ${n.g} ${n.c}`;
      case "uncolor": return `uncolor ${n.g}`;
      case "fx": return `fx ${n.e} ${n.g} ${n.c} ${n.sp} ${n.sz}` + (n.dir || n.src ? ` ${n.dir || 0}` + (n.src ? ` ${n.src}` : "") : "");
      case "bright": return `bright ${n.p}`;
      case "set": case "add": return `${n.t} ${n.v} ${n.n}`;
      case "repeat": return `repeat ${n.n}`;
      case "if": return `if ${condStr(n.c)}`;
      default: return n.t;
    }
  }
  // ind = inspringen per niveau ("  " voor lezen, "" voor opslaan: telt mee voor de 2000 tekens)
  function print(prog, ind = "  ") {
    const out = [];
    const put = (list, d) => list.forEach(n => {
      const pad = ind.repeat(d);
      if (!n.kids) { out.push(pad + line(n)); return; }
      out.push(`${pad}${line(n)} {`); put(n.kids, d + 1);
      if (n.t === "if" && n.els) { out.push(`${pad}} else {`); put(n.els, d + 1); }
      out.push(pad + "}");
    });
    put(prog.main, 0);
    if (prog.tap) { out.push("ontap {"); put(prog.tap, 1); out.push("}"); }
    return out.join("\n");
  }
  const compact = prog => print(prog, "");
  // tellen en geschatte duur (voor de lijst)
  function countList(list) { return list.reduce((a, n) => a + 1 + (n.kids ? countList(n.kids) : 0) + (n.els ? countList(n.els) : 0), 0); }
  const countAll = prog => countList(prog.main) + (prog.tap ? 1 + countList(prog.tap) : 0);
  function est(list) {
    let s = 0, inf = false;
    for (const n of list) {
      const k = n.kids ? est(n.kids) : null;
      if (k && k.inf) inf = true;
      switch (n.t) {
        case "play": case "show": case "wait": s += n.s; break;
        case "scene": s += n.s || ((dz.scenes[n.i] || {}).cycle || 100) / 10; break;
        case "repeat": s += k.s * n.n; break;
        case "forever": s += k.s; inf = true; break;
        case "do": s += k.s; break;
        case "together": s += Math.max(0, ...n.kids.map(c => est([c]).s)); break;
        case "random": s += n.kids.length ? n.kids.reduce((a, c) => a + est([c]).s, 0) / n.kids.length : 0; break;
        case "if": { const e = n.els ? est(n.els) : {s: 0}; s += Math.max(k.s, e.s); if (e.inf) inf = true; break; }
        case "stop": return {s, inf};
      }
    }
    return {s, inf};
  }
  function summary(code) {
    let pr;
    try { pr = parse(code); } catch (e) { return '<span class="bad">fout in de tekst</span>'; }
    const n = countAll(pr), e = est(pr.main);
    const dur = e.inf && e.s < 1 ? "altijd" : (e.s ? "&plusmn; " + secTxt(e.s) : "");
    return [n + (n === 1 ? " blok" : " blokken"), dur, e.inf && e.s >= 1 ? "herhaalt" : "", pr.tap ? "tik" : ""].filter(Boolean).join(" &middot; ");
  }

  // ------------------------------------------------------------------ soorten blokken
  const CAT_OF = {play: "Afspelen", scene: "Afspelen", show: "Afspelen", wait: "Afspelen", trans: "Afspelen",
    color: "Licht", uncolor: "Licht", fx: "Licht", bright: "Licht", off: "Licht", clear: "Licht",
    set: "Tellen", add: "Tellen", ontap: "Starten"};
  const colorOf = n => CAT[n.t === "if" && VAR_CONDS.has(n.c.k) ? "Tellen" : CAT_OF[n.t] || "Besturing"];
  const condLabel = (c, f, w) => ({weekend: f("het weekend is"), weekday: f("het doordeweeks is"), chance: `${f("kans")} ${w(c.n + "%")}`,
    month: c.n2 ? `het ${f(MONTHS[c.n - 1] || c.n)} t/m ${f(MONTHS[c.n2 - 1] || c.n2)} is` : `het ${f(MONTHS[c.n - 1] || c.n)} is`, time: `het tussen ${w(c.from)} en ${w(c.to)} is`,
    eq: `${f(c.v)} = ${w(c.n)}`, gt: `${f(c.v)} &gt; ${w(c.n)}`, lt: `${f(c.v)} &lt; ${w(c.n)}`,
    every: `elke ${w(c.n + "e")} keer van ${f(c.v)}`})[c.k];
  function label(n) {
    const f = t => `<span class="f">${H(t)}</span>`, w = t => `<span class="w">${H(t)}</span>`;
    const sw = c => `<span class="sw" style="background:#${c}"></span>`;
    switch (n.t) {
      case "play": return `speel ${f(animName(n.m))} ${w(secTxt(n.s))}` + (n.g !== 255 ? ` op ${f(grpName(n.g))}` : "") + (n.o ? ' <span class="bxTag">eigen opties</span>' : "");
      case "scene": return `speel sc&egrave;ne ${f(sceneName(n.i))} ${w(n.s ? secTxt(n.s) : "1 rondje")}`;
      case "show": return `speel show ${f(showName(n.i))} ${w(secTxt(n.s))}`;
      case "wait": return `wacht ${w(secTxt(n.s))}`;
      case "trans": return `overgang ${f(TRANS_N[n.k] || n.k)}` + (n.k ? ` ${w(secTxt(n.s))}` : "");
      case "color": return `groep ${f(grpName(n.g))} kleur ${sw(n.c)}`;
      case "uncolor": return `groep ${f(grpName(n.g))} eigen kleur terug`;
      case "fx": return `effect ${f(fxDef(n.e)[0])} op ${f(grpName(n.g))}` + (fxDef(n.e)[1].includes("k") ? " " + sw(n.c) : "");
      case "bright": return `helderheid ${w(n.p + "%")}`;
      case "off": return "alles uit";
      case "clear": return "alles weer normaal";
      case "stop": return "stop de demo";
      case "set": return `zet ${f(n.v)} op ${w(n.n)}`;
      case "add": return `verhoog ${f(n.v)} met ${w(n.n)}`;
      case "repeat": return `herhaal ${w(n.n)} keer`;
      case "forever": return "herhaal altijd";
      case "together": return "tegelijk";
      case "random": return "kies willekeurig &eacute;&eacute;n";
      case "do": return "na elkaar";
      case "if": return `als ${condLabel(n.c, f, w)} dan`;
      case "ontap": return "bij tik op RopeLight";
    }
    return H(n.t);
  }
  const TITLE = {play: "speel animatie", scene: "speel scène", show: "speel show", wait: "wacht", trans: "overgang",
    color: "groep kleur", uncolor: "eigen kleur terug", fx: "effect", bright: "helderheid", off: "alles uit", clear: "alles weer normaal",
    stop: "stop de demo", set: "zet teller", add: "verhoog teller", repeat: "herhaal … keer", forever: "herhaal altijd", together: "tegelijk",
    random: "kies willekeurig één", do: "na elkaar", if: "als … dan", main: "bij start", tap: "bij tik op RopeLight"};

  const firstGroup = () => dz.groups.length ? 0 : 255;
  // de lade: [sleutel, maak-functie, beschikbaar?]
  const PAL = {
    Starten: [["ontap", () => ({t: "ontap", kids: []})]],
    Afspelen: [
      ["play", () => ({t: "play", m: 18, s: 30, o: null, g: 255})],
      ["scene", () => ({t: "scene", i: 0, s: 0}), () => dz.scenes.length ? "" : "nog geen scènes"],
      ["show", () => ({t: "show", i: 0, s: 120}), () => dz.shows.length ? "" : "nog geen shows"],
      ["wait", () => ({t: "wait", s: 1})],
      ["trans", () => ({t: "trans", k: 2, s: 1})]],
    Licht: [
      ["color", () => ({t: "color", g: firstGroup(), c: "ff0000"})],
      ["uncolor", () => ({t: "uncolor", g: firstGroup()})],
      ["fx", () => ({t: "fx", e: 4, g: firstGroup(), c: "ffffff", sp: 50, sz: 50})],
      ["bright", () => ({t: "bright", p: 50})],
      ["off", () => ({t: "off"})], ["clear", () => ({t: "clear"})]],
    Besturing: [
      ["repeat", () => ({t: "repeat", n: 3, kids: []})],
      ["forever", () => ({t: "forever", kids: []})],
      ["together", () => ({t: "together", kids: []})],
      ["random", () => ({t: "random", kids: []})],
      ["if-weekend", () => ({t: "if", c: {k: "weekend"}, kids: [], els: null})],
      ["if-chance", () => ({t: "if", c: {k: "chance", n: 30}, kids: [], els: null})],
      ["if-time", () => ({t: "if", c: {k: "time", from: "17:00", to: "23:00"}, kids: [], els: []})],
      ["do", () => ({t: "do", kids: []})],
      ["stop", () => ({t: "stop"})]],
    Tellen: [
      ["set", () => ({t: "set", v: "a", n: 0})],
      ["add", () => ({t: "add", v: "a", n: 1})],
      ["if-var", () => ({t: "if", c: {k: "eq", v: "a", n: 5}, kids: [], els: null})],
      ["if-every", () => ({t: "if", c: {k: "every", v: "a", n: 3}, kids: [], els: null})]],
  };
  const PAL_BY_KEY = Object.fromEntries(Object.values(PAL).flat().map(x => [x[0], x]));

  // ------------------------------------------------------------------ voorbeelden (werken bij elk ontwerp: geen groepen/scènes nodig)
  const EXAMPLES = [
    ["Kerstverhaal", "Sterrenhemel, sneeuw, drie keer rood-wit knipperen en daarna willekeurig noorderlicht, kaarsjes of een kerstboom.",
      "trans 2 2\nforever {\n  play 38 20\n  play 18 30\n  repeat 3 {\n    color 255 ff0000\n    wait 0.5\n    color 255 ffffff\n    wait 0.5\n  }\n  clear\n  random {\n    play 26 30\n    play 27 30\n    play 36 30\n  }\n}"],
    ["Aftellen finale", "Laadbalk, knipperen, aftellen en een vuurwerkfinale met flitsen en confetti. Stopt vanzelf.",
      "trans 1 1\nplay 77 10\nrepeat 3 {\n  off\n  wait 0.3\n  clear\n  wait 0.3\n}\nplay 32 15\ntrans 2 1\nplay 13 40\ntogether {\n  play 12 20\n  do {\n    wait 5\n    fx 14 255 ffffff 80 20\n    wait 2\n    clear\n  }\n}\nplay 66 20"],
    ["Vrolijk feest", "Kiest steeds iets vrolijks, soms met een stroboscoop. Tik op RopeLight voor een explosie.",
      "trans 2 1\nforever {\n  random {\n    play 43 20\n    play 41 20\n    play 84 20\n    play 67 20\n    play 64 20\n  }\n  if chance 30 {\n    fx 14 255 ffffff 80 30\n    wait 3\n    clear\n  }\n}\nontap {\n  play 31 3\n}"],
    ["Avondverrassing", "Kaarsjes tussen 17 en 22 uur, anders twinkels. Elke 5e ronde vuurwerk en in het weekend confetti.",
      "set a 0\nforever {\n  add a 1\n  if time 17:00 22:00 {\n    play 27 60\n  } else {\n    play 20 60\n  }\n  if every a 5 {\n    play 13 20\n  }\n  if weekend {\n    play 66 15\n  }\n}"],
  ];

  // ------------------------------------------------------------------ toestand
  let ed = null;            // {i, name, prog:{main, tap}, dirty, runCode}
  let cursor = {pid: "main", slot: "kids", idx: 0};
  let undoStack = [];
  let drawerCat = "Afspelen", drawerOpen = false, showText = false;
  let sheet = null;         // {id | hat, snap}
  let lastSt = null, simRun = false, simSt = null, simTimer = 0, curDesc = "";
  let menuOpen = -1, exOpen = false, drag = null, noClickUntil = 0;
  const visible = () => typeof dzSub !== "undefined" && dzSub === "prg" && $("t-design") && $("t-design").classList.contains("sel");
  const devRunning = s => !!s && ((s.prog !== undefined && s.prog !== -1) || (Array.isArray(s.prog_at) && s.prog_at.length > 0));

  const snapshot = () => JSON.stringify({name: ed.name, prog: ed.prog, cursor});
  function pushUndo(s) { undoStack.push(s || snapshot()); if (undoStack.length > 80) undoStack.shift(); }
  function doUndo() {
    if (!ed || !undoStack.length) return;
    closeSheet(false);
    const o = JSON.parse(undoStack.pop());
    ed.name = o.name; ed.prog = o.prog; cursor = o.cursor; ed.dirty = true;
    renderEditor();
  }
  function change(fn) { pushUndo(); fn(); ed.dirty = true; renderWs(); }

  const normPid = x => /^\d+$/.test(String(x)) ? +x : x;
  function find(id) {
    let res = null;
    const walk = (list, pid, slot, depth) => list.some((n, idx) => {
      if (n._id === id) { res = {node: n, list, idx, pid, slot, depth}; return true; }
      return (n.kids && walk(n.kids, n._id, "kids", depth + 1)) || (n.els && walk(n.els, n._id, "els", depth + 1));
    });
    walk(ed.prog.main, "main", "kids", 1) || (ed.prog.tap && walk(ed.prog.tap, "tap", "kids", 2));
    return res;
  }
  function listAt(c) {
    if (c.pid === "main") return ed.prog.main;
    if (c.pid === "tap") return ed.prog.tap;
    const f = find(c.pid);
    return f && f.node[c.slot] ? f.node[c.slot] : null;
  }
  const depthOfList = pid => pid === "main" ? 1 : pid === "tap" ? 2 : ((find(pid) || {depth: 1}).depth + 1);
  const height = n => 1 + Math.max(0, ...(n.kids || []).map(height), ...(n.els || []).map(height));
  const contains = (n, id) => n._id === id || (n.kids || []).some(c => contains(c, id)) || (n.els || []).some(c => contains(c, id));

  // ------------------------------------------------------------------ lijst met demo's
  function renderList() {
    const box = $("d-prg"), P = progs();
    const playing = devRunning(lastSt) ? lastSt.prog : -1;
    box.innerHTML = `<p class="muted" style="font-size:13px;margin:4px 0 8px">Een <b>demo</b> is een programmaatje met regels: speel dit, wacht,
      herhaal, kies willekeurig, reageer op een tik. Voor lagen tegelijk gebruik je een sc&egrave;ne, voor een vaste rij na elkaar een show.</p>
      <h3>Demo's <small>(${P.length} van ${MAX_PROGS})</small></h3><div id="prgList"></div>
      <div class="mini"><button class="btn" id="prgNew" style="background:#b22">+ Nieuwe demo</button><button class="btn" id="prgEx">Voorbeelden</button>
        <label class="btn" style="flex:1;padding:8px 4px;font-size:13px" id="prgImpL">Importeren<input type="file" id="prgImp" accept=".txt,text/plain" hidden></label></div>
      <div id="prgExBox"></div>`;
    const list = $("prgList");
    P.forEach((p, i) => {
      const r = document.createElement("div"); r.className = "lrow"; r.dataset.prg = i;
      r.innerHTML = `<span class="nm">${i === playing ? "&#9654; " : ""}<b>${H(p.name)}</b><br><small>${summary(p.code)}</small></span>
        ${hasSim() ? '<button class="btn sm" data-act="sim" style="background:#8a4a00" title="simuleren">&#9654;&#128065;</button>' : ""}
        <button class="btn sm" data-act="play" style="background:#b22" title="${i === playing ? "stoppen" : "op RopeLight"}">${i === playing ? "&#9632;" : "&#9654;&#128161;"}</button>
        <button class="btn sm" data-act="edit" title="bewerken">&#9998;</button><button class="btn sm" data-act="more" title="meer">&#8942;</button>`;
      r.onclick = e => {
        const b = e.target.closest("[data-act]"), act = b ? b.dataset.act : "edit";
        if (act === "sim") simPlay(p.code, i, p.name);    // bewaarde demo: op nummer, dan klopt de naam
        else if (act === "play") i === playing ? stopDev() : post("/api/prog/play?i=" + i);
        else if (act === "more") { menuOpen = menuOpen === i ? -1 : i; renderList(); }
        else openEditor(i);
      };
      list.appendChild(r);
      if (menuOpen === i) {
        const m = document.createElement("div"); m.className = "bxMenu"; m.dataset.prgMenu = i;
        m.innerHTML = `${xBtn(() => { menuOpen = -1; renderList(); })}<button class="btn" data-act="dup">Dupliceren</button><a class="btn" data-act="export" download href="/api/prog/export?i=${i}">Exporteren</a>
          <button class="btn del" data-act="del">Verwijderen</button>`;
        m.querySelector('[data-act="dup"]').onclick = () => dupProg(i);
        m.querySelector('[data-act="del"]').onclick = () => delProg(i);
        list.appendChild(m);
      }
    });
    if (!P.length) list.innerHTML = '<p class="muted">Nog geen demo\'s. Maak er een of kies een voorbeeld.</p>';
    $("prgNew").onclick = () => (window.whatToMake || ((c, go) => go()))("prg", () => {
      if (P.length >= MAX_PROGS) { alert(`Maximaal ${MAX_PROGS} demo's per ontwerp.`); return; }
      startEditor(-1, "Demo " + (P.length + 1), {main: [], tap: null}, true);
    });
    $("prgEx").onclick = () => { exOpen = !exOpen; renderList(); };
    $("prgImp").onchange = e => importFile("/api/prog/import", e.target);
    if (exOpen) {
      $("prgExBox").innerHTML = `<div class="card" id="prgExCard"><h3>Voorbeelden${xBtn(() => $("prgExBox").innerHTML = "")}</h3>` + EXAMPLES.map(([n, d], k) =>
        `<div class="bxEx"><div><b>${H(n)}</b><br>${H(d)}</div><button class="btn sm" data-ex="${k}">Openen</button></div>`).join("") +
        '<p class="muted" style="font-size:12px">Ze werken bij elk ontwerp. Pas ze aan en tik Opslaan.</p></div>';
      $("prgExBox").querySelectorAll("[data-ex]").forEach(b => b.onclick = () => {
        if (P.length >= MAX_PROGS) { alert(`Maximaal ${MAX_PROGS} demo's per ontwerp.`); return; }
        const [n, , code] = EXAMPLES[+b.dataset.ex];
        startEditor(-1, n, parse(code), true);
      });
    }
  }
  async function dupProg(i) {
    const p = progs()[i];
    if (progs().length >= MAX_PROGS) { alert(`Maximaal ${MAX_PROGS} demo's per ontwerp.`); return; }
    menuOpen = -1;
    await dzFetch("/api/prog", {i: -1, name: (p.name.slice(0, 10) + " kopie").trim(), code: p.code});
    await loadDesign();
  }
  async function delProg(i) {
    const p = progs()[i];
    if (!confirm(`Demo "${p.name}" verwijderen? Shows en tijdvakken met deze demo verliezen hem ook.`)) return;
    menuOpen = -1;
    await dzFetch("/api/prog?i=" + i, null, "DELETE");
    await loadDesign(); load();
  }
  async function stopDev() {
    try { await fetch("/api/prog/stop", {method: "POST"}); } catch (e) {}
    if (ed) ed.runCode = null;
    load();
  }

  // ------------------------------------------------------------------ editor
  function openEditor(i) {
    const p = progs()[i];
    let pr;
    try { pr = parse(p.code); }
    catch (e) { alert(`Deze demo kan niet als blokken worden getoond (${e.message}). Je ziet hem als tekst.`); pr = {main: [], tap: null}; showText = true; }
    startEditor(i, p.name, pr, false);
    if (showText) { const t = $("bxTxt"); if (t) t.value = p.code; }
  }
  function startEditor(i, name, prog, dirty) {
    ed = {i, name, prog, dirty, runCode: null};
    undoStack = []; menuOpen = -1; exOpen = false; drawerOpen = false;
    cursor = {pid: "main", slot: "kids", idx: prog.main.length};
    if (!prog.main.length) drawerCat = "Afspelen";
    renderEditor();
    $("panel").scrollTop = 0;
  }
  function closeEditor() {
    if (ed && ed.dirty && !confirm("De wijzigingen zijn nog niet opgeslagen. Weggooien?")) return;
    closeSheet(false); simStop();
    ed = null; showText = false; undoStack = [];
    renderList(); syncBody();
  }
  function renderEditor() {
    const box = $("d-prg"), keep = $("panel").scrollTop;
    const sim = hasSim();
    box.innerHTML = `<div class="bxHead"><span class="bxT">&#129513;<input id="bxName" maxlength="16" value="${H(ed.name)}" aria-label="naam"></span>
        ${sim ? '<button class="bxB or" id="bxSim" title="speel in de simulatie">&#9654;&#128065;</button>' : ""}
        <button class="bxB red" id="bxPlay" title="speel op RopeLight">&#9654;&#128161;</button>${xBtn("bxClose")}</div>
      <div class="bxRunRow" id="bxRunRow" hidden><button class="btn" id="bxStop">&#9632; Stop</button>
        <button class="btn" id="bxToDev" style="background:#b22" hidden>Naar RopeLight</button><span id="bxRunInfo"></span></div>
      <div id="bxWs"></div>
      <div class="mini"><button class="btn" id="bxUndo" title="ongedaan maken">&#8630; Ongedaan</button></div>
      <div class="mini"><button class="btn" id="bxClose">Sluiten</button><button class="btn" id="bxText">${showText ? "Blokken" : "Als tekst"}</button>
        <button class="btn" id="bxSave" style="background:#b22">Opslaan</button></div>
      <div class="card" id="bxTextCard" ${showText ? "" : "hidden"}><h3>Als tekst</h3>
        <textarea id="bxTxt" spellcheck="false" autocapitalize="off" autocomplete="off"></textarea>
        <div class="mini"><button class="btn" id="bxTxtApply">Tekst overnemen</button><button class="btn" id="bxTxtCopy">Kopi&euml;ren</button></div>
        <small class="bad" id="bxTxtErr"></small></div>
      <div id="bxDrawer" class="${drawerOpen ? "open" : ""}"><div class="bxGrab" id="bxGrab" title="lade groter of kleiner"></div>
        <div class="bxCats">${Object.keys(PAL).map(c => `<button data-cat="${c}" class="${c === drawerCat ? "sel" : ""}"><i style="background:${CAT[c]}"></i>${c}</button>`).join("")}</div>
        <div class="bxPal" id="bxPal"></div></div>`;
    $("bxName").oninput = e => { ed.name = e.target.value.replace(/[|;]/g, ""); ed.dirty = true; };
    $("bxName").onchange = e => { e.target.value = ed.name; };
    $("bxUndo").onclick = doUndo;
    if (sim) $("bxSim").onclick = () => { try { simPlay(compact(checked())); } catch (e) { alert(e.message); } };
    $("bxPlay").onclick = playDev;
    $("bxStop").onclick = () => { if (simRun) simStop(); else stopDev(); };
    $("bxToDev").onclick = () => { simStop(); playDev(); };
    $("bxClose").onclick = closeEditor;
    $("bxSave").onclick = () => save();
    $("bxText").onclick = () => { showText = !showText; renderEditor(); if (showText) $("bxTextCard").scrollIntoView({block: "nearest"}); };
    $("bxTxt").value = print(ed.prog);
    $("bxTxtApply").onclick = () => {
      let pr;
      try { pr = parse($("bxTxt").value); } catch (e) { $("bxTxtErr").textContent = e.message; return; }
      $("bxTxtErr").textContent = "";
      change(() => { ed.prog = pr; cursor = {pid: "main", slot: "kids", idx: pr.main.length}; });
      $("bxTxt").value = print(ed.prog);
    };
    $("bxTxtCopy").onclick = async () => {
      try { await navigator.clipboard.writeText($("bxTxt").value); $("bxTxtErr").textContent = "Gekopieerd."; }
      catch (e) { $("bxTxt").select(); document.execCommand && document.execCommand("copy"); }
    };
    // lade
    const dr = $("bxDrawer");
    dr.querySelectorAll("[data-cat]").forEach(b => b.onclick = () => { drawerCat = b.dataset.cat; renderPal(); dr.querySelectorAll("[data-cat]").forEach(x => x.classList.toggle("sel", x === b)); });
    let gy = null;
    $("bxGrab").onpointerdown = e => { gy = e.clientY; $("bxGrab").setPointerCapture(e.pointerId); };
    $("bxGrab").onpointerup = e => {
      if (gy === null) return;
      const dy = e.clientY - gy; gy = null;
      drawerOpen = Math.abs(dy) < 12 ? !drawerOpen : dy < 0;
      dr.classList.toggle("open", drawerOpen);
    };
    renderPal();
    renderWs();
    $("panel").scrollTop = keep;
    syncBody();
  }
  function renderPal() {
    const pal = $("bxPal"); if (!pal) return;
    pal.innerHTML = PAL[drawerCat].map(([key, fac, avail]) => {
      const n = fac(), why = avail ? avail() : "", col = colorOf(n);
      if (key === "ontap") return `<div class="bx hat" data-blk="ontap" style="--c:${col}${ed.prog.tap ? ";opacity:.4" : ""}" title="${ed.prog.tap ? "staat er al" : ""}">bij tik op RopeLight</div>`;
      const head = `<div class="bx${why ? " off" : ""}" data-blk="${key}" style="--c:${col}" title="${H(why)}">${label(n)}</div>`;
      return n.kids ? `<div class="bxC" style="--c:${col}" data-blkc="${key}">${head}<div class="bxIn"></div>${n.els ? '<div class="bxElse">anders</div><div class="bxIn"></div>' : ""}<div class="bxEnd"></div></div>` : head;
    }).join("");
    pal.querySelectorAll("[data-blk]").forEach(b => b.onclick = () => {
      const [key, , avail] = PAL_BY_KEY[b.dataset.blk], why = avail ? avail() : "";
      if (why) { alert("Kan nog niet: " + why + "."); return; }
      insert(key);
    });
  }

  // de stapels tekenen; nummering = pre-order zoals print() (eerst de hoofdstapel, dan ontap)
  function renderWs() {
    const ws = $("bxWs"); if (!ws || !ed) return;
    let num = 0;
    const gap = (pid, slot, idx, empty) => {
      const cur = cursor.pid === pid && cursor.slot === slot && cursor.idx === idx;
      return `<div class="bxGap${empty ? " empty" : ""}${cur ? " cur" : ""}" data-pid="${pid}" data-slot="${slot}" data-idx="${idx}"></div>`;
    };
    const listH = (list, pid, slot) => {
      let h = gap(pid, slot, 0, !list.length);
      list.forEach((n, i) => { h += nodeH(n) + gap(pid, slot, i + 1); });
      return h;
    };
    const nodeH = n => {
      const sid = num++, col = colorOf(n);
      const head = `<div class="bx" data-id="${n._id}" data-sid="${sid}" data-t="${n.t}" style="--c:${col}"><span class="bxG" data-grip="${n._id}">&#8942;&#8942;</span>${label(n)}</div>`;
      if (!n.kids) return head;
      return `<div class="bxC" data-cid="${n._id}" style="--c:${col}">${head}<div class="bxIn">${listH(n.kids, n._id, "kids")}</div>` +
        (n.t === "if" && n.els ? `<div class="bxElse">anders</div><div class="bxIn">${listH(n.els, n._id, "els")}</div>` : "") + '<div class="bxEnd"></div></div>';
    };
    let h = `<div class="bxC" style="--c:${CAT.Starten}"><div class="bx hat" data-hat="main">bij start</div><div class="bxIn">${listH(ed.prog.main, "main", "kids")}</div><div class="bxEnd"></div></div>`;
    if (ed.prog.tap) {
      const sid = num++;
      h += `<div class="bxC" style="--c:${CAT.Starten};margin-top:16px"><div class="bx hat" data-hat="tap" data-sid="${sid}">bij tik op RopeLight</div><div class="bxIn">${listH(ed.prog.tap, "tap", "kids")}</div><div class="bxEnd"></div></div>`;
    }
    ws.innerHTML = h;
    const u = $("bxUndo"); if (u) { u.disabled = !undoStack.length; u.innerHTML = "&#8630; Ongedaan" + (undoStack.length ? ` (${undoStack.length})` : ""); }
    const t = $("bxTxt"); if (t && showText && document.activeElement !== t) t.value = print(ed.prog);
    applyRun();
  }
  function flash(id) {
    const el = document.querySelector(`#bxWs .bx[data-id="${id}"]`);
    if (!el) return;
    el.classList.add("flash"); setTimeout(() => el.classList.remove("flash"), 500);
    const pr = $("panel").getBoundingClientRect(), r = el.getBoundingClientRect(), dr = $("bxDrawer").getBoundingClientRect();
    if (r.bottom > dr.top - 8) $("panel").scrollTop += r.bottom - dr.top + 40;
    else if (r.top < pr.top) $("panel").scrollTop -= pr.top - r.top + 20;
  }

  function insert(key) {
    if (key === "ontap") {
      if (ed.prog.tap) { cursor = {pid: "tap", slot: "kids", idx: ed.prog.tap.length}; renderWs(); return; }
      if (countAll(ed.prog) + 1 > MAX_STMTS) { alert(`Maximaal ${MAX_STMTS} blokken.`); return; }
      change(() => { ed.prog.tap = []; cursor = {pid: "tap", slot: "kids", idx: 0}; });
      const el = document.querySelector('#bxWs [data-hat="tap"]'); if (el) el.scrollIntoView({block: "center"});
      return;
    }
    const node = mk(PAL_BY_KEY[key][1]());
    if (countAll(ed.prog) + 1 > MAX_STMTS) { alert(`Maximaal ${MAX_STMTS} blokken.`); return; }
    if (!listAt(cursor)) cursor = {pid: "main", slot: "kids", idx: ed.prog.main.length};
    if (depthOfList(cursor.pid) + height(node) - 1 > MAX_DEPTH) { alert(`Zo diep kan niet: maximaal ${MAX_DEPTH} niveaus.`); return; }
    change(() => {
      const list = listAt(cursor), idx = Math.min(cursor.idx, list.length);
      list.splice(idx, 0, node);
      cursor = node.kids ? {pid: node._id, slot: "kids", idx: 0} : {pid: cursor.pid, slot: cursor.slot, idx: idx + 1};
    });
    flash(node._id);
  }
  function removeNode(id) {
    const f = find(id); if (!f) return;
    change(() => {
      f.list.splice(f.idx, 1);
      const inside = cursor.pid !== "main" && cursor.pid !== "tap" && contains(f.node, cursor.pid);
      if (inside || (listAt(cursor) === f.list && cursor.idx > f.idx)) cursor = {pid: f.pid, slot: f.slot, idx: f.idx};
      if (!listAt(cursor)) cursor = {pid: "main", slot: "kids", idx: ed.prog.main.length};
    });
  }
  function moveNode(id, tgt) {
    const f = find(id), to = listAt(tgt);
    if (!f || !to) return;
    if (tgt.pid !== "main" && tgt.pid !== "tap" && contains(f.node, tgt.pid)) return;
    if (depthOfList(tgt.pid) + height(f.node) - 1 > MAX_DEPTH) { alert(`Zo diep kan niet: maximaal ${MAX_DEPTH} niveaus.`); return; }
    let idx = tgt.idx;
    if (f.list === to && f.idx < idx) idx--;
    if (f.list === to && f.idx === idx) return;
    change(() => {
      f.list.splice(f.idx, 1); to.splice(idx, 0, f.node);
      cursor = {pid: tgt.pid, slot: tgt.slot, idx: idx + 1};
    });
    flash(id);
  }

  // klikken in de werkruimte: lijn zetten of instellingen openen
  document.addEventListener("click", e => {
    const ws = $("bxWs");
    if (!ws || !ws.contains(e.target) || Date.now() < noClickUntil) return;
    const g = e.target.closest(".bxGap");
    if (g) { cursor = {pid: normPid(g.dataset.pid), slot: g.dataset.slot, idx: +g.dataset.idx}; renderWs(); return; }
    const b = e.target.closest(".bx");
    if (!b) return;
    if (b.dataset.hat) openSheet({hat: b.dataset.hat});
    else openSheet({id: +b.dataset.id});
  });

  // ------------------------------------------------------------------ slepen met de greep (pointer events: muis en touch)
  document.addEventListener("pointerdown", e => {
    const g = e.target.closest && e.target.closest("#bxWs .bxG");
    if (!g || !ed) return;
    e.preventDefault();
    const id = +g.dataset.grip, el = document.querySelector(`#bxWs .bxC[data-cid="${id}"]`) || g.closest(".bx");
    const r = el.getBoundingClientRect();
    drag = {id, el, x0: e.clientX, y0: e.clientY, x: e.clientX, y: e.clientY, ox: e.clientX - r.left, oy: e.clientY - r.top, on: false, best: null, bin: false};
    try { g.setPointerCapture(e.pointerId); } catch (x) {}
  });
  function dragStart() {
    drag.on = true;
    const r = drag.el.getBoundingClientRect();
    const gh = drag.el.cloneNode(true); gh.classList.add("bxGhost"); gh.style.width = r.width + "px";
    gh.querySelectorAll(".bxGap").forEach(x => x.classList.remove("cur"));
    document.body.appendChild(gh); drag.ghost = gh;
    drag.el.classList.add("bxSrc");
    drag.gaps = [...document.querySelectorAll("#bxWs .bxGap")].filter(x => !drag.el.contains(x));
    const step = () => {
      if (!drag || !drag.on) return;
      const pn = $("panel"), pr = pn.getBoundingClientRect(), dr = $("bxDrawer").getBoundingClientRect();
      if (drag.y < pr.top + 50) pn.scrollTop -= 9;
      else if (drag.y > dr.top - 40 && drag.y < dr.top + 10) pn.scrollTop += 9;
      dragPick();
      requestAnimationFrame(step);
    };
    requestAnimationFrame(step);
  }
  function dragPick() {
    const {x, y} = drag;
    drag.ghost.style.left = (x - drag.ox) + "px"; drag.ghost.style.top = (y - drag.oy) + "px";
    const dr = $("bxDrawer").getBoundingClientRect();
    drag.bin = y > dr.top + 12;
    $("bxDrawer").classList.toggle("bin", drag.bin);
    let best = null, bd = 1e9;
    if (!drag.bin) for (const g of drag.gaps) {
      const r = g.getBoundingClientRect();
      const d = Math.abs(r.top + r.height / 2 - y) + 0.35 * Math.abs(x - drag.ox + 6 - r.left);
      if (d < bd) { bd = d; best = g; }
    }
    if (best !== drag.best) {
      if (drag.best) drag.best.classList.remove("drop");
      if (best) best.classList.add("drop");
      drag.best = best;
    }
  }
  document.addEventListener("pointermove", e => {
    if (!drag) return;
    drag.x = e.clientX; drag.y = e.clientY;
    if (!drag.on) { if (Math.hypot(drag.x - drag.x0, drag.y - drag.y0) < 6) return; dragStart(); }
    e.preventDefault();
    dragPick();
  }, {passive: false});
  function dragEnd(apply) {
    const d = drag; drag = null;
    if (!d || !d.on) return;
    noClickUntil = Date.now() + 350;
    d.ghost.remove(); d.el.classList.remove("bxSrc");
    if (d.best) d.best.classList.remove("drop");
    $("bxDrawer").classList.remove("bin");
    if (!apply) return;
    if (d.bin) removeNode(d.id);
    else if (d.best) moveNode(d.id, {pid: normPid(d.best.dataset.pid), slot: d.best.dataset.slot, idx: +d.best.dataset.idx});
  }
  document.addEventListener("pointerup", () => dragEnd(true));
  document.addEventListener("pointercancel", () => dragEnd(false));

  // ------------------------------------------------------------------ instellingen-venster per blok
  function sheetEls() {
    let dim = $("bxDim"), sh = $("bxSheet");
    if (!sh) {
      dim = document.createElement("div"); dim.id = "bxDim"; dim.onclick = () => closeSheet(true);
      sh = document.createElement("div"); sh.id = "bxSheet";
      document.body.append(dim, sh);
    }
    dim.hidden = sh.hidden = false;
    return sh;
  }
  function openSheet(what) {
    sheet = {...what, snap: snapshot()};
    buildSheet();
  }
  function closeSheet(commit = true) {
    if (!sheet) return;
    if (commit && ed && snapshot() !== sheet.snap) { pushUndo(sheet.snap); renderWs(); }
    sheet = null;
    if ($("bxSheet")) { $("bxSheet").hidden = true; $("bxDim").hidden = true; $("bxSheet").innerHTML = ""; }
  }
  function upd(fn, rebuild) { fn(); ed.dirty = true; renderWs(); if (rebuild) buildSheet(); }

  function buildSheet() {
    if (!sheet || !ed) return;
    const sh = sheetEls(), keepScroll = sh.scrollTop;
    const f = sheet.hat ? null : find(sheet.id);
    if (!sheet.hat && !f) { closeSheet(false); return; }
    const n = f ? f.node : null, key = sheet.hat || n.t;
    const col = n ? colorOf(n) : CAT.Starten;
    sh.innerHTML = `<div class="bxGrab"></div>
      <div class="bx${sheet.hat ? " hat" : ""}" style="--c:${col};margin:0 0 6px;cursor:default;padding-left:10px">${H(TITLE[key] || key)}
        <span style="flex:1"></span><button type="button" class="hlpI" id="bsInfo" title="Uitleg">i</button>${xBtn("bsOk")}</div>
      <div class="hlpBox" id="bsHelp" hidden>${xBtn(() => $("bsInfo").click())}${blockHelp(key) || "<p>Geen uitleg.</p>"}</div>
      <div id="bsBody"></div>
      <div class="mini" style="margin-top:14px">
        ${sheet.hat === "main" ? "" : '<button class="btn" id="bsDel" style="background:#3a1715">Verwijderen</button>'}
        ${sheet.hat ? "" : '<button class="btn" id="bsDup">Dupliceren</button><button class="btn" id="bsHere">Hieronder invoegen</button>'}
        <button class="btn" id="bsOk" style="background:#b22">Klaar</button></div>`;
    $("bsInfo").onclick = () => { $("bsHelp").hidden = !$("bsHelp").hidden; $("bsInfo").classList.toggle("on", !$("bsHelp").hidden); };
    $("bsOk").onclick = () => closeSheet(true);
    if ($("bsDel")) $("bsDel").onclick = () => {
      if (sheet.hat === "tap") {
        if (ed.prog.tap.length && !confirm("De stapel 'bij tik' met alle blokken erin weghalen?")) return;
        closeSheet(true);
        change(() => { ed.prog.tap = null; if (cursor.pid !== "main" && !listAt(cursor)) cursor = {pid: "main", slot: "kids", idx: ed.prog.main.length}; if (cursor.pid === "tap") cursor = {pid: "main", slot: "kids", idx: ed.prog.main.length}; });
        return;
      }
      const id = sheet.id; closeSheet(true); removeNode(id);
    };
    if ($("bsDup")) $("bsDup").onclick = () => {
      const id = sheet.id; closeSheet(true);
      const g = find(id);
      if (countAll(ed.prog) + countList([g.node]) > MAX_STMTS) { alert(`Maximaal ${MAX_STMTS} blokken.`); return; }
      const c = cloneNode(g.node);
      change(() => { g.list.splice(g.idx + 1, 0, c); });
      flash(c._id);
    };
    if ($("bsHere")) $("bsHere").onclick = () => {
      const g = find(sheet.id); closeSheet(true);
      cursor = {pid: g.pid, slot: g.slot, idx: g.idx + 1}; renderWs();
      drawerOpen = true; $("bxDrawer").classList.add("open");
    };
    fields(n, key, $("bsBody"));
    sh.scrollTop = keepScroll;
  }

  // ---- velden
  function fWrap(box, html) { const d = document.createElement("div"); d.className = "opt"; d.innerHTML = html; box.appendChild(d); return d; }
  function fSelect(box, lab, id, opts, val, on) {
    const o = opts.map(x => x.label !== undefined
      ? `<optgroup label="${H(x.label)}">${x.items.map(([v, t]) => `<option value="${v}" ${String(v) === String(val) ? "selected" : ""}>${H(t)}</option>`).join("")}</optgroup>`
      : `<option value="${x[0]}" ${String(x[0]) === String(val) ? "selected" : ""}>${H(x[1])}</option>`).join("");
    const d = fWrap(box, `<div class="lab"><span>${lab}</span></div><select id="${id}">${o}</select>`);
    d.querySelector("select").onchange = e => on(e.target.value);
    return d;
  }
  function fRange(box, lab, id, min, max, step, val, fmt, on) {
    const d = fWrap(box, `<div class="lab"><span>${lab}</span><span class="v">${fmt(val)}</span></div>
      <div class="row"><input type="range" id="${id}" min="${min}" max="${max}" step="${step}" value="${Math.min(max, val)}">
      <input type="number" id="${id}N" min="${min}" max="${max * 10}" step="${step}" value="${val}" inputmode="decimal"></div>`);
    const r = d.querySelector("input[type=range]"), nb = d.querySelector("input[type=number]"), v = d.querySelector(".v");
    const set = x => { x = Math.round(x / step) * step; x = step < 1 ? r1(x) : x; v.textContent = fmt(x); on(x); };
    r.oninput = () => { nb.value = r.value; set(+r.value); };
    nb.onchange = () => { let x = +String(nb.value).replace(",", "."); if (!isFinite(x)) x = min; x = Math.max(min, Math.min(max * 10, x)); nb.value = x; r.value = Math.min(max, x); set(x); };
    return d;
  }
  const QUICK = ["ff0000", "00c000", "ffffff", "ffb000", "0060ff", "ff40c0", "00e0e0"];
  function fColor(box, lab, id, val, on) {
    const d = fWrap(box, `<div class="lab"><span>${lab}</span></div><div class="bxSwatches"><input type="color" id="${id}" value="#${val}">
      ${QUICK.map(c => `<button type="button" data-c="${c}" class="${c === val ? "sel" : ""}" style="background:#${c}" title="#${c}"></button>`).join("")}</div>`);
    const inp = d.querySelector("input");
    const set = c => { d.querySelectorAll("button").forEach(b => b.classList.toggle("sel", b.dataset.c === c)); inp.value = "#" + c; on(c); };
    inp.oninput = () => set(inp.value.slice(1).toLowerCase());
    d.querySelectorAll("button").forEach(b => b.onclick = () => set(b.dataset.c));
  }
  const groupOpts = () => [[255, "Alles"], ...dz.groups.map((g, i) => [i, g.name])];

  // ------------------------------------------------------------------ durField: één duur-keuze voor overal
  // Zelfde look in demo's, scènes en shows: getal + eenheid (sec / min), plus waar zinvol "1 rondje" en "tot klaar".
  // Opgeslagen waarden blijven altijd seconden.
  //
  //   const el = durField(seconden, opts)      -> HTMLDivElement (class "durF"), zelf in de pagina hangen
  //     opts.min = 1, opts.max = 3600, opts.step = 1      grenzen en stapgrootte in seconden (wacht: min 0.1, step 0.1)
  //     opts.once = false       keuze "1 rondje" tonen   (waarde opts.onceValue, standaard 0)
  //     opts.untilDone = false  keuze "tot klaar" tonen  (waarde opts.untilDoneValue, standaard 0;
  //                             geef bij once+untilDone samen twee verschillende waarden op)
  //     opts.std = ""          keuze met deze tekst tonen, bv. "standaard (60 s)" (waarde opts.stdValue, standaard 0)
  //     opts.onChange(sec)      wordt na elke wijziging aangeroepen met de nieuwe waarde in seconden
  //     opts.id                 optioneel: id van het getal-vak (de eenheid-keuze krijgt id + "U")
  //   durRead(el)  of  el.durValue()  -> huidige waarde in seconden (of de waarde van "1 rondje"/"tot klaar")
  //   durField.split(sec) -> {n, unit: "s"|"min"}   hoe een waarde getoond wordt (120 -> 2 min, 90 -> 1,5 min, 45 -> 45 s)
  //   durField.join(n, unit, opts) -> seconden    terugrekenen, afgerond op opts.step en begrensd op min..max
  const DUR_CSS = document.createElement("style");
  DUR_CSS.textContent = `.durF{display:flex;gap:6px;align-items:center;flex-wrap:nowrap}
.durF input{width:90px;margin:0}.durF select{width:auto;flex:1;min-width:0;margin:0}.durF.sp input{display:none}`;
  document.head.appendChild(DUR_CSS);
  function durOpts(o) {
    o = Object.assign({min: 1, max: 3600, step: 1, once: false, untilDone: false, onceValue: 0, untilDoneValue: 0, std: "", stdValue: 0}, o || {});
    o.max = Math.min(3600, o.max); return o;
  }
  function durSplit(sec) {
    sec = +sec || 0;
    if (sec >= 60 && Math.abs(sec / 60 * 100 - Math.round(sec / 60 * 100)) < 1e-6) return {n: Math.round(sec / 60 * 100) / 100, unit: "min"};
    return {n: r1(sec), unit: "s"};
  }
  function durJoin(n, unit, o) {
    o = durOpts(o);
    let s = (+String(n).replace(",", ".") || 0) * (unit === "min" ? 60 : 1);
    s = Math.round(s / o.step) * o.step;
    s = Math.max(o.min, Math.min(o.max, s));
    return o.step < 1 ? r1(s) : s;
  }
  function durField(val, opts) {
    const o = durOpts(opts);
    const special = o.std && val === o.stdValue ? "std" : o.once && val === o.onceValue ? "once" : o.untilDone && val === o.untilDoneValue ? "until" : "";
    const sp = durSplit(special ? 60 : Math.max(o.min, Math.min(o.max, val)));
    const d = document.createElement("div"); d.className = "durF" + (special ? " sp" : "");
    d.innerHTML = `<input type="number" ${o.id ? `id="${o.id}"` : ""} inputmode="decimal" value="${sp.n}">
      <select ${o.id ? `id="${o.id}U"` : ""}><option value="s">sec</option><option value="min">min</option>
      ${o.std ? `<option value="std">${o.std}</option>` : ""}${o.once ? '<option value="once">1 rondje</option>' : ""}${o.untilDone ? '<option value="until">tot klaar</option>' : ""}</select>`;
    const nb = d.querySelector("input"), us = d.querySelector("select");
    us.value = special || sp.unit;
    const lims = () => { const k = us.value === "min" ? 60 : 1; nb.min = o.min / k; nb.max = o.max / k; nb.step = us.value === "min" ? "any" : o.step; };
    let lastUnit = us.value === "min" ? "min" : "s";
    const value = () => us.value === "std" ? o.stdValue : us.value === "once" ? o.onceValue : us.value === "until" ? o.untilDoneValue : durJoin(nb.value, us.value, o);
    const fire = () => { if (o.onChange) o.onChange(value()); };
    nb.onchange = () => { const s = durJoin(nb.value, us.value, o); nb.value = us.value === "min" ? Math.round(s / 60 * 100) / 100 : s; fire(); };
    us.onchange = () => {
      d.classList.toggle("sp", us.value === "once" || us.value === "until" || us.value === "std");
      if (us.value === "s" || us.value === "min") {
        // ander eenheid: dezelfde tijd houden (2 min -> 120 sec), tenzij dat niet past
        const s = durJoin(nb.value, lastUnit, o);
        nb.value = us.value === "min" ? Math.max(o.min / 60, Math.round(s / 60 * 100) / 100) : s;
        lastUnit = us.value; lims();
      }
      fire();
    };
    lims();
    d.durValue = value;
    return d;
  }
  durField.split = durSplit;
  durField.join = durJoin;
  const durRead = el => el && el.durValue ? el.durValue() : NaN;
  window.durField = durField;
  window.durRead = durRead;
  // veld "Hoe lang" in het blok-blad met durField
  const durFmt = x => secTxt(x);
  function fDur(box, lab, id, val, opts, on) {
    const d = fWrap(box, `<div class="lab"><span>${lab}</span></div>`);
    d.appendChild(durField(val, Object.assign({id, onChange: on}, opts)));
    return d;
  }
  function animOptions(cur) {
    const off = m => typeof modeOff === "function" && modeOff(m, dz.roles_present);
    const out = groups.map(([title, items]) => ({label: title, items: items.filter(([m]) => ![1, 22, 51].includes(m) && !off(m)).map(([m, nm]) => [m, plain(nm)])}));
    const role = (typeof ROLE_ANIMS !== "undefined" ? ROLE_ANIMS : []).filter(([m]) => !off(m));
    if (role.length) out.push({label: "Figuur", items: role.map(([m, nm]) => [m, plain(nm)])});
    if (!out.some(g => g.items.some(([m]) => m === cur))) out.push({label: "Overig", items: [[cur, animName(cur)]]});
    return out;
  }

  function fields(n, key, box) {
    const note = t => { const p = document.createElement("div"); p.className = "muted"; p.style.margin = "6px 0"; p.style.fontSize = "13px"; p.innerHTML = t; box.appendChild(p); };
    if (key === "main") { note("Hier begint de demo. Alles wat eronder hangt speelt van boven naar beneden."); return; }
    if (key === "tap") { note("Tikt iemand op RopeLight (of op het voorbeeld), dan speelt deze stapel. Daarna gaat de hoofdstapel verder bij het volgende blok."); return; }
    switch (n.t) {
      case "play":
        fSelect(box, "Animatie", "bsAnim", animOptions(n.m), n.m, v => upd(() => { n.m = +v; n.o = null; }, true));
        fDur(box, "Hoe lang", "bsDur", n.s, {}, v => upd(() => { n.s = v; }));
        fSelect(box, "Op groep", "bsGrp", groupOpts(), n.g, v => upd(() => { n.g = +v; }));
        { const ob = document.createElement("div"); ob.id = "bsOpts"; box.appendChild(ob); animOpts(n, ob); }
        break;
      case "scene":
        fSelect(box, "Scène", "bsScene", dz.scenes.map((s, i) => [i, s.name]).concat(n.i < dz.scenes.length ? [] : [[n.i, sceneName(n.i)]]), n.i, v => upd(() => { n.i = +v; }));
        fDur(box, "Hoe lang", "bsDur", n.s, {once: true}, v => upd(() => { n.s = v; }));
        note("<b>1 rondje</b> = de scène speelt precies één keer rond.");
        break;
      case "show":
        fSelect(box, "Show", "bsShow", dz.shows.map((s, i) => [i, s.name]).concat(n.i < dz.shows.length ? [] : [[n.i, showName(n.i)]]), n.i, v => upd(() => { n.i = +v; }));
        fDur(box, "Hoe lang", "bsDur", n.s, {}, v => upd(() => { n.s = v; }));
        break;
      case "wait":
        fDur(box, "Hoe lang", "bsDur", n.s, {min: 0.1, step: 0.1}, v => upd(() => { n.s = v; }));
        break;
      case "trans":
        fSelect(box, "Soort", "bsTrans", [[0, "Hard wisselen"], [1, "Via zwart (uit- en opkomen)"], [2, "Mengen (in elkaar overvloeien)"]], n.k, v => upd(() => { n.k = +v; }, true));
        if (n.k) fRange(box, "Duur van de overgang", "bsDur", 0.1, 10, 0.1, n.s, durFmt, v => upd(() => { n.s = v; }));
        note("Geldt voor de volgende wissel van animatie, scène of show.");
        break;
      case "color":
        fSelect(box, "Groep", "bsGrp", groupOpts(), n.g, v => upd(() => { n.g = +v; }));
        fColor(box, "Kleur", "bsCol", n.c, c => upd(() => { n.c = c; }));
        note("De kleur ligt bovenop de animatie tot <b>eigen kleur terug</b> of <b>alles weer normaal</b>.");
        break;
      case "uncolor":
        fSelect(box, "Groep", "bsGrp", groupOpts(), n.g, v => upd(() => { n.g = +v; }));
        break;
      case "fx": {
        const fl = typeof FX !== "undefined" ? FX : [];
        fSelect(box, "Effect", "bsFx", fl.map((x, i) => [i, x[0]]), n.e, v => upd(() => { n.e = +v; }, true));
        fSelect(box, "Op groep", "bsGrp", groupOpts(), n.g, v => upd(() => { n.g = +v; }));
        const d = fxDef(n.e);
        if (d[1].includes("k")) fColor(box, "Kleur", "bsCol", n.c, c => upd(() => { n.c = c; }));
        if (d[1].includes("s")) fRange(box, d[4] || "Snelheid", "bsSpd", 0, 100, 1, n.sp, x => x + "%", v => upd(() => { n.sp = Math.min(100, v); }));
        if (d[1].includes("g")) fRange(box, d[2] || "Grootte", "bsSize", 0, 100, 1, n.sz, x => x + "%", v => upd(() => { n.sz = Math.min(100, v); }));
        note("Het effect ligt bovenop de animatie tot <b>alles weer normaal</b>.");
        break;
      }
      case "bright":
        fRange(box, "Helderheid", "bsBright", 0, 100, 1, n.p, x => x + "%", v => upd(() => { n.p = Math.min(100, v); }));
        note("Bovenop de gewone helderheid: 100% = zoals ingesteld.");
        break;
      case "set": case "add":
        fSelect(box, "Teller", "bsVar", VARS.map(v => [v, v]), n.v, v => upd(() => { n.v = v; }));
        { const d = fWrap(box, `<div class="lab"><span>${n.t === "set" ? "Op" : "Met"}</span></div><input type="number" id="bsNum" value="${n.n}" min="-32768" max="32767" inputmode="numeric">`);
          d.querySelector("input").onchange = e => upd(() => { n.n = Math.max(-32768, Math.min(32767, Math.round(+e.target.value) || 0)); e.target.value = n.n; }); }
        note("Er zijn vier tellers: a, b, c en d. Ze beginnen op 0.");
        break;
      case "repeat":
        fRange(box, "Hoe vaak", "bsCount", 1, 50, 1, n.n, x => x + " keer", v => upd(() => { n.n = Math.max(1, Math.min(9999, v)); }));
        break;
      case "if": condFields(n, box); break;
      default: note(blockHelp(n.t) || "");
    }
  }
  function condFields(n, box) {
    const c = n.c;
    fSelect(box, "Voorwaarde", "bsCond", [["weekend", "het is weekend"], ["weekday", "het is doordeweeks"], ["chance", "kans (willekeurig)"],
      ["time", "het is tussen twee tijden"], ["month", "het is een bepaalde maand"], ["eq", "teller is gelijk aan"],
      ["gt", "teller is groter dan"], ["lt", "teller is kleiner dan"], ["every", "elke zoveelste keer (teller)"]], c.k, v => upd(() => {
      const keep = {v: c.v || "a"};
      n.c = {weekend: {k: v}, weekday: {k: v}, chance: {k: v, n: 30}, time: {k: v, from: "17:00", to: "23:00"}, month: {k: v, n: 12},
        eq: {k: v, ...keep, n: 5}, gt: {k: v, ...keep, n: 5}, lt: {k: v, ...keep, n: 5}, every: {k: v, ...keep, n: 3}}[v];
    }, true));
    if (c.k === "chance") fRange(box, "Kans", "bsChance", 0, 100, 1, c.n, x => x + "%", v => upd(() => { c.n = Math.min(100, v); }));
    if (c.k === "month") fSelect(box, "Maand", "bsMonth", MONTHS.map((m, i) => [i + 1, m]), c.n, v => upd(() => { c.n = +v; delete c.n2; }));
    if (c.k === "time") {
      const d = fWrap(box, `<div class="lab"><span>Tussen</span></div><div class="row"><input type="time" id="bsFrom" value="${c.from}"> en <input type="time" id="bsTo" value="${c.to}"></div>`);
      const [a, b] = d.querySelectorAll("input");
      a.onchange = () => { if (a.value) upd(() => { c.from = a.value; }); };
      b.onchange = () => { if (b.value) upd(() => { c.to = b.value; }); };
    }
    if (VAR_CONDS.has(c.k)) {
      fSelect(box, "Teller", "bsVar", VARS.map(v => [v, v]), c.v, v => upd(() => { c.v = v; }));
      const d = fWrap(box, `<div class="lab"><span>${c.k === "every" ? "Elke zoveelste keer" : "Getal"}</span></div><input type="number" id="bsNum" value="${c.n}" inputmode="numeric">`);
      d.querySelector("input").onchange = e => upd(() => {
        const lo = c.k === "every" ? 1 : -32768;
        c.n = Math.max(lo, Math.min(32767, Math.round(+e.target.value) || lo)); e.target.value = c.n;
      });
    }
    const d = fWrap(box, `<label class="sw"><input type="checkbox" id="bsElse" ${n.els ? "checked" : ""}> <span>Met een <b>anders</b>-deel (als het niet zo is)</span></label>`);
    d.querySelector("input").onchange = e => {
      if (!e.target.checked && n.els && n.els.length && !confirm("Het anders-deel met de blokken erin weghalen?")) { e.target.checked = true; return; }
      upd(() => {
        n.els = e.target.checked ? [] : null;
        if (!n.els && cursor.pid === n._id && cursor.slot === "els") cursor = {pid: n._id, slot: "kids", idx: n.kids.length};
      });
    };
  }
  // opties van de animatie, met dezelfde soorten knoppen als bij Spelen
  async function animOpts(n, box) {
    const defs = typeof OPTS !== "undefined" && OPTS[n.m], m = n.m, id = n._id;
    if (!defs) { box.innerHTML = '<p class="muted" style="font-size:13px">Deze animatie heeft geen opties.</p>'; return; }
    let base;
    if (n.o) base = n.o.slice();
    else {
      try {
        const cur = await (await fetch("/api/opts?m=" + m)).json();
        base = defs.map((d, k) => (cur.set >> k) & 1 ? cur.v[k] : optDefaultByte(d));
      } catch (e) { base = defs.map(optDefaultByte); }
    }
    while (base.length < 12) base.push(0);
    if (!sheet || sheet.id !== id || n.m !== m || !box.isConnected) return;
    box.innerHTML = `<h3>Opties van ${H(animName(m))}</h3><p class="muted" style="font-size:12.5px;margin:0 0 4px" id="bsOptNote">${n.o
      ? "Dit blok heeft eigen opties." : "Nu zoals bij Spelen ingesteld. Verander je iets, dan krijgt dit blok eigen opties."}</p>`;
    const set = (k, v) => upd(() => { if (!n.o) n.o = base.slice(0, 12); n.o[k] = +v & 255; base[k] = +v & 255; $("bsOptNote").textContent = "Dit blok heeft eigen opties."; });
    defs.forEach((o, k) => {
      const [name, type, , extra] = o, v = base[k], d = document.createElement("div"); d.className = "opt";
      if (type === "S") {
        d.innerHTML = `<div class="lab"><span>${name}</span><span>${Math.round(v / 2.55)}%</span></div><input type="range" id="bsO${k}" min="0" max="255" value="${v}">`;
        const r = d.querySelector("input"), lab = d.querySelector(".lab span:last-child");
        r.oninput = () => lab.textContent = Math.round(r.value / 2.55) + "%"; r.onchange = () => set(k, r.value);
      } else if (type === "A") {
        d.innerHTML = `<label class="sw"><input type="checkbox" id="bsO${k}" ${v ? "checked" : ""}> ${name}</label>`;
        const c = d.querySelector("input"); c.onchange = () => set(k, c.checked ? 1 : 0);
      } else if (type === "K") {
        d.innerHTML = `<div class="lab"><span>${name}</span></div><select id="bsO${k}">${extra.map((x, i) => `<option value="${i}" ${i === v ? "selected" : ""}>${x}</option>`).join("")}</select>`;
        const s = d.querySelector("select"); s.onchange = () => set(k, s.value);
      } else if (type === "C") {
        d.innerHTML = `<div class="lab"><span>${name}</span></div><input type="range" class="hue" id="bsO${k}" min="0" max="255" value="${v}">`;
        const r = d.querySelector("input"); r.onchange = () => set(k, r.value);
      } else if (type === "N") {
        d.innerHTML = `<div class="lab"><span>${name}</span></div><div class="num"><button class="btn" type="button">&minus;</button><span id="bsO${k}">${v}</span><button class="btn" type="button">+</button></div>`;
        const [minus, plus] = d.querySelectorAll("button"), out = d.querySelector(".num span");
        const step = dir => { const x = Math.min(extra[1], Math.max(extra[0], (parseInt(out.textContent, 10) || extra[0]) + dir)); out.textContent = x; set(k, x); };
        minus.onclick = () => step(-1); plus.onclick = () => step(1);
      }
      box.appendChild(d);
    });
    if (n.o) {
      const b = document.createElement("button"); b.className = "btn"; b.id = "bsOptReset"; b.type = "button"; b.style.width = "100%"; b.style.marginTop = "6px";
      b.textContent = "Opties zoals bij Spelen"; b.onclick = () => upd(() => { n.o = null; }, true);
      box.appendChild(b);
    }
  }

  // ------------------------------------------------------------------ opslaan en afspelen
  function checked() {            // tekst van de editor, gecontroleerd met dezelfde regels als de firmware
    const code = compact(ed.prog);
    parse(code);
    if (code.length > MAX_TEXT) throw new Error(`De demo is te lang als tekst (${code.length} van ${MAX_TEXT} tekens). Haal wat blokken weg.`);
    return ed.prog;
  }
  async function save() {
    closeSheet(true);
    let code;
    try { code = compact(checked()); } catch (e) { alert(e.message); return false; }
    const name = (ed.name || "").replace(/[|;]/g, "").trim().slice(0, 16) || "Demo";
    if (ed.i < 0 && progs().length >= MAX_PROGS) { alert(`Maximaal ${MAX_PROGS} demo's per ontwerp.`); return false; }
    const r = await fetch("/api/prog", {method: "POST", body: new URLSearchParams({i: ed.i, name, code})});
    if (!r.ok) { alert((await r.text()) || "Opslaan mislukt"); return false; }
    let d = null; try { d = await r.json(); } catch (e) {}
    if (ed.i < 0) ed.i = d && d.progs ? d.progs.length - 1 : progs().length;
    ed.name = name; ed.dirty = false;
    await loadDesign();
    const b = $("bxSave"); if (b) { b.textContent = "Opgeslagen ✓"; setTimeout(() => { const x = $("bxSave"); if (x) x.textContent = "Opslaan"; }, 1500); }
    return true;
  }
  async function playDev() {
    closeSheet(true);
    let code;
    try { code = compact(checked()); } catch (e) { alert(e.message); return; }
    simStop();
    const saved = ed.i >= 0 && !ed.dirty;
    const r = await fetch("/api/prog/play" + (saved ? "?i=" + ed.i : ""), saved ? {method: "POST"} : {method: "POST", body: new URLSearchParams({code})});
    if (!r.ok) { alert((await r.text()) || "Afspelen mislukt"); return; }
    ed.runCode = saved ? null : code;
    load();
  }
  async function simPlay(code, idx, name) {
    if (!hasSim()) return;
    try {
      simStop(true);
      if (window.simShow) await window.simShow();     // bij Maken: voorbeeld op de simulatie zetten
      let byIdx = false;
      if (idx >= 0) {                                  // alleen als de simulatie dezelfde demo onder dit nummer heeft
        try { await window.Sim.play({prog: idx}); const st = window.Sim.status(); byIdx = st.prog === idx && st.prog_name === name; } catch (e) {}
      }
      if (!byIdx) await window.Sim.play({code});
      simRun = true; simSt = null;
      if (ed) ed.simCode = code;
      if (typeof window.Sim.status === "function") simTimer = setInterval(() => { try { simSt = window.Sim.status(); } catch (e) { simSt = null; } applyRun(); }, 300);
      applyRun();
    } catch (e) { simRun = false; alert("Simulatie lukt niet: " + (e.message || e)); }
  }
  function simStop(keepView) {
    clearInterval(simTimer);
    const was = simRun;
    if (simRun && window.Sim && typeof window.Sim.stop === "function") { try { window.Sim.stop(); } catch (e) {} }
    simRun = false; simSt = null;
    applyRun();
    if (was && !keepView && window.simHide) window.simHide();   // bij Maken: terug naar de echte RopeLight
  }

  // ------------------------------------------------------------------ live oplichten
  function runFor() {
    if (!ed) return null;
    if (simRun) return simSt && ed.simCode === compact(ed.prog) ? {at: simSt.prog_at || [], info: simSt.prog_info || "", sim: true} : {at: [], info: "", sim: true};
    const s = lastSt;
    if (!devRunning(s)) return null;
    const mine = (ed.i >= 0 && s.prog === ed.i && !ed.dirty) || (ed.runCode && ed.runCode === compact(ed.prog) && s.prog !== ed.i);
    return {at: mine ? (s.prog_at || []) : [], info: s.prog_info || "", other: !mine};
  }
  function applyRun() {
    const ws = $("bxWs");
    const run = runFor();
    document.body.classList.toggle("bxRun", !!run && !run.sim);
    const row = $("bxRunRow");
    if (row) {
      row.hidden = !run;
      $("bxToDev").hidden = !(run && run.sim);
      $("bxRunInfo").textContent = run ? (run.sim ? "simulatie" : run.other ? "er speelt een andere demo" : "speelt op RopeLight") + (run.info ? " · " + run.info : "") : "";
    }
    if (!ws) return;
    ws.querySelectorAll(".bx.run,.bx.done").forEach(e => e.classList.remove("run", "done"));
    ws.querySelectorAll(".bxBadge").forEach(e => e.remove());
    curDesc = "";
    if (!run || !run.at.length) return;
    const anc = new Set(), at = new Set(run.at.map(Number));
    let maxAt = -1;
    at.forEach(id => {
      const el = ws.querySelector(`.bx[data-sid="${id}"]`);
      if (!el) return;
      el.classList.add("run"); maxAt = Math.max(maxAt, id);
      if (!curDesc) curDesc = el.textContent.replace(/⋮/g, "").replace(/\s+/g, " ").trim();
      let c = el.parentElement && el.parentElement.closest(".bxC");
      let badged = false;
      while (c) {
        const head = c.firstElementChild;
        if (head && head.dataset.sid !== undefined) anc.add(+head.dataset.sid);
        if (!badged && head && head.dataset.t === "repeat") {
          const m = /(\d+)\s*van\s*(\d+)/.exec(run.info || "");
          if (m) { head.insertAdjacentHTML("beforeend", `<span class="bxBadge">${m[1]}/${m[2]}</span>`); badged = true; }
        }
        c = c.parentElement && c.parentElement.closest(".bxC");
      }
    });
    ws.querySelectorAll(".bx[data-sid]").forEach(el => {
      const s = +el.dataset.sid;
      if (s < maxAt && !anc.has(s) && !at.has(s)) el.classList.add("done");
    });
  }

  // ------------------------------------------------------------------ koppelingen met index.html / design.js
  function syncBody() {
    const on = !!ed && visible();
    document.body.classList.toggle("bxEditing", on);
    if (!on) { document.body.classList.remove("bxRun"); closeSheet(true); }
  }
  window.renderProgs = () => { if (ed) renderEditor(); else renderList(); };
  window.PROG_KEY = PROG_KEY;
  window.progName = i => (progs()[i] || {}).name || "demo " + i;
  window.progParse = parse;           // voor tests: progParse(tekst) -> blokken
  window.progPrint = print;           // progPrint(blokken) -> tekst
  window.progExamples = EXAMPLES;
  // statusLoop (index.html) roept dit elke seconde aan met /api/status
  window.progStatus = s => {
    const was = devRunning(lastSt) ? lastSt.prog : null, now = devRunning(s) ? s.prog : null;
    lastSt = s;
    if (ed && !devRunning(s)) ed.runCode = null;
    if (ed && visible()) applyRun();
    else if (!ed && visible() && was !== now) renderList();
    if (was !== now && typeof curGroup !== "undefined" && curGroup === -4 && typeof showGroup === "function") showGroup(-4);   // Demo's -> Demo's
  };
  // drawBar (index.html) roept dit aan na het tekenen: speelt er een demo, dan tonen we die
  window.progBar = s => {
    if (!devRunning(s)) return;
    const name = s.prog_name || (s.prog >= 0 ? window.progName(s.prog) : "demo");
    if (s.mode !== 22) {
      $("bNow").innerHTML = "&#129513; " + H(name);
      $("bTags").innerHTML = '<span class="tag">demo</span>' + (s.slot >= 0 ? '<span class="tag">tijdvak</span>' : "");
      $("bProg").classList.add("loop");
    }
    const run = runFor();
    $("bTime").innerHTML = H(s.prog_info || "speelt") + (run && !run.sim && run.at.length && curDesc ? " &middot; " + H(curDesc) : "");
    if (s.mode !== 22) $("bOpts").innerHTML = "&nbsp;";
  };
  // Spelen -> chip "Demo's"
  window.progGroup = (modes, opts) => {
    const playing = devRunning(lastSt) ? lastSt.prog : null;
    progs().forEach((p, i) => {
      const b = document.createElement("button"); b.textContent = p.name; b.dataset.prg = i;
      if (i === playing) b.className = "on";
      b.onclick = () => post("/api/prog/play?i=" + i);
      modes.appendChild(b);
    });
    opts.innerHTML = '<p class="muted" style="font-size:13px">' + (progs().length ? "" : "Nog geen demo's. ") +
      "Demo's maak en bewerk je bij Maken &rarr; Demo's.</p>" + (playing !== null ? '<button class="btn" id="prgStopAnim" style="width:100%">&#9632; Demo stoppen</button>' : "");
    if ($("prgStopAnim")) $("prgStopAnim").onclick = stopDev;
  };
  document.querySelectorAll("nav button[data-t], #dSeg button").forEach(b => b.addEventListener("click", () => setTimeout(syncBody, 0)));
  document.addEventListener("keydown", e => {
    if (e.key === "Escape" && sheet) { closeSheet(true); return; }
    if (!ed || !visible() || !(e.ctrlKey || e.metaKey) || e.shiftKey || e.key.toLowerCase() !== "z") return;
    const t = document.activeElement;
    if (t && (t.tagName === "TEXTAREA" || (t.tagName === "INPUT" && /^(text|number|search|time)$/.test(t.type)))) return;
    e.preventDefault(); doUndo();
  });
  addEventListener("beforeunload", e => { if (ed && ed.dirty) { e.preventDefault(); e.returnValue = ""; } });
})();
