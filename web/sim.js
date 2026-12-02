// Simulatie: de echte RopeLight-firmware als WebAssembly (sim.wasm, gebouwd met tools/build_sim.py).
// Draait helemaal in de telefoon/pc; de echte RopeLight merkt er niets van.
//
//   await Sim.load()                       sim.wasm ophalen en starten
//   Sim.open(profielTekst, backup?)        -> {leds, name, map:[[x,y]..], groups:[..], design} of {error}
//   await Sim.play({mode, opts}) / {scene:i} / {show:i} / {prog:i} / {code:"..."}
//                                          (niets open: eerst het actieve ontwerp); Sim.stop() stopt een demo
//   Sim.set({bright, speed, hue})
//   Sim.frame(ms)                          -> Uint8Array rgb (leds*3), zoals /api/pixels op RopeLight
//   Sim.status()                           -> zoals /api/status (+ item_ms; prog, prog_name, prog_at, prog_info)
//   Sim.tap(x, y)                          rimpeling (0..255)
//   Sim.request(methode, url, body, form)  elk firmware-endpoint, maar dan in de simulatie
//   Sim.profileText()                      het (bewerkte) ontwerp als profieltekst
"use strict";
(function () {
  const enc = new TextEncoder(), dec = new TextDecoder();
  let ex = null, loading = null;
  const S = {loaded: false, opened: false, leds: 0, timeOffsetMs: 0, noClock: false, console: false};   // noClock: klok (NTP) nog niet bekend

  const mem = () => new Uint8Array(ex.memory.buffer);
  function put(s) {
    const b = typeof s === "string" ? enc.encode(s) : s;
    const p = ex.sim_alloc(b.length + 1), m = mem();
    m.set(b, p); m[p + b.length] = 0;
    return [p, b.length];
  }
  function cstr(p, n) {
    const m = mem();
    if (n === undefined) { n = 0; while (m[p + n]) n++; }
    return dec.decode(m.subarray(p, p + n));
  }

  // ---- wat de wasm van buiten nodig heeft
  const imports = {
    env: {
      js_console(p, n) { if (S.console) console.debug("[sim] " + cstr(p, n).replace(/\n$/, "")); },
      js_localtime(p) {
        if (S.noClock) return 0;
        const d = new Date(Date.now() + S.timeOffsetMs), v = new Int32Array(ex.memory.buffer, p, 8);
        const start = new Date(d.getFullYear(), 0, 1);
        v[0] = d.getFullYear() - 1900; v[1] = d.getMonth(); v[2] = d.getDate(); v[3] = d.getHours();
        v[4] = d.getMinutes(); v[5] = d.getSeconds(); v[6] = d.getDay(); v[7] = Math.floor((d - start) / 86400000);
        return 1;
      },
      emscripten_notify_memory_growth() {},
    },
    wasi_snapshot_preview1: {
      environ_sizes_get(c, s) { const v = new Uint32Array(ex.memory.buffer); v[c >> 2] = 0; v[s >> 2] = 0; return 0; },
      environ_get() { return 0; },
      fd_close() { return 0; },
      clock_time_get(id, prec, p) {                     // time() in clock.h (zon); zelfde verschuiving als js_localtime
        new DataView(ex.memory.buffer).setBigUint64(p, BigInt(Math.round(Date.now() + S.timeOffsetMs)) * 1000000n, true);
        return 0;
      },
      fd_seek() { return 70; },
      fd_write(fd, iov, cnt, nw) {
        const v = new Uint32Array(ex.memory.buffer);
        let t = 0;
        for (let k = 0; k < cnt; k++) t += v[(iov >> 2) + 2 * k + 1];
        v[nw >> 2] = t;
        return 0;
      },
    },
  };

  S.load = function (src) {
    if (loading) return loading;
    loading = (async () => {
      let bytes;
      if (src instanceof ArrayBuffer || ArrayBuffer.isView(src)) bytes = src;
      else {
        const r = await fetch(src || "/sim.wasm");
        if (!r.ok) throw new Error("sim.wasm niet gevonden (" + r.status + ")");
        bytes = await r.arrayBuffer();
      }
      const {instance} = await WebAssembly.instantiate(bytes, imports);
      ex = instance.exports;
      ex._initialize();
      ex.sim_init((Math.random() * 4294967295) >>> 0 || 1);
      S.loaded = true;
    })();
    loading.catch(() => { loading = null; });
    return loading;
  };

  // Een firmware-endpoint aanroepen. body: string (tekst of formulier) of URLSearchParams/object (formulier).
  S.request = function (method, url, body, form) {
    if (!ex) throw new Error("Sim.load() eerst");
    if (body && typeof body === "object" && !(body instanceof Uint8Array)) {
      body = (body instanceof URLSearchParams ? body : new URLSearchParams(body)).toString(); form = true;
    }
    const [pm] = put(method), [pu] = put(url);
    let pb = 0, nb = 0;
    if (body) [pb, nb] = put(body);
    const status = ex.sim_request(pm, pu, pb, nb, form ? 1 : 0);
    ex.sim_free(pm); ex.sim_free(pu); if (pb) ex.sim_free(pb);
    const p = ex.sim_resp_body(), n = ex.sim_resp_len();
    const bytes = mem().slice(p, p + n);
    const type = cstr(ex.sim_resp_type()), headers = cstr(ex.sim_resp_headers());
    S.leds = ex.sim_leds();
    return {status, ok: status >= 200 && status < 300, type, headers, bytes,
      get text() { return dec.decode(bytes); }, json() { return JSON.parse(dec.decode(bytes)); }};
  };
  const post = (url, body) => S.request("POST", url, body);

  // Ontwerp openen (profieltekst). backup = tekst van /api/backup van RopeLight (opties).
  S.open = function (text, backup) {
    const [pt, nt] = put(text), [pb, nb] = put(backup || "");
    const err = ex.sim_open(pt, nt, pb, nb);
    ex.sim_free(pt); ex.sim_free(pb);
    if (err) return {error: cstr(ex.sim_text(), ex.sim_text_len())};
    S.opened = true;
    S.leds = ex.sim_leds();
    const map = S.request("GET", "/api/map").text.trim().split("\n").map(l => l.split(" ").map(Number));
    const design = S.request("GET", "/api/design").json();
    return {leds: S.leds, name: design.name, map, groups: design.groups, design};
  };

  const optsBody = o => {                              // [12 getallen] | {set, v} | "24 hex-tekens"
    if (o == null) return null;
    if (typeof o === "string") {
      const v = []; for (let k = 0; k < 12; k++) v.push(parseInt(o.substr(2 * k, 2), 16) || 0);
      return {set: 0xFFF, v};
    }
    if (Array.isArray(o)) return {set: 0xFFF, v: o};
    return {set: o.set ?? o.mask ?? 0xFFF, v: o.v || o.val || []};
  };
  // Animatie spelen met deze opties (zonder ze te bewaren)
  function playMode(m, opts) {
    const r = post("/api/mode?m=" + m);
    const o = optsBody(opts);
    if (o) {
      const p = ex.sim_alloc(12), mm = mem();
      for (let k = 0; k < 12; k++) mm[p + k] = o.v[k] | 0;
      ex.sim_apply_opts(o.set, p); ex.sim_free(p);
    }
    return r;
  }
  // Afspelen. Geeft een Promise ({ok, status, text}); bij een fout (bv. "regel 3: onbekend blok") wordt hij
  // afgewezen met de melding van de firmware. Is er nog geen ontwerp open, dan wordt eerst het ACTIEVE
  // ontwerp van RopeLight geopend (via SimUI als die er is, zodat het beeld ook de simulatie toont).
  S.play = async function (w) {
    if (!S.opened) await openActive();
    const r = playNow(w);
    if (!r.ok) throw new Error(r.text || "afspelen mislukt (" + r.status + ")");
    return r;
  };
  async function openActive() {
    if (window.SimUI && typeof window.SimUI.openActive === "function") await window.SimUI.openActive();
    if (S.opened) return;
    await S.load();
    const prof = await (await fetch("/api/profiles")).json();
    const text = await (await fetch("/api/profile/export?i=" + prof.active)).text();
    const backup = await fetch("/api/backup").then(r => r.ok ? r.text() : "").catch(() => "");
    const o = S.open(text, backup);
    if (o.error) throw new Error(o.error);
  }
  function playNow(w) {
    let r;
    if (w.scene !== undefined) r = post("/api/scene/play?i=" + w.scene);
    else if (w.show !== undefined) r = post("/api/showdef/play?i=" + w.show);
    else if (w.prog !== undefined) r = post("/api/prog/play?i=" + w.prog);
    else if (w.code !== undefined) r = post("/api/prog/play", {code: w.code});
    else r = playMode(w.mode, w.opts);
    return {ok: r.ok, status: r.status, text: r.ok ? "" : r.text};
  }
  S.stop = () => { if (S.opened) post("/api/prog/stop"); };
  S.set = function (o) {
    if (o.bright !== undefined) post("/api/bright?b=" + Math.round(o.bright));
    if (o.speed !== undefined) post("/api/speed?s=" + Math.round(o.speed));
    if (o.hue !== undefined) post("/api/hue?h=" + Math.round(o.hue));
  };
  S.tap = (x, y, h) => post(`/api/tap?x=${Math.round(x)}&y=${Math.round(y)}&h=${h ?? Math.floor(Math.random() * 65536)}`);
  S.status = function () {
    const s = S.request("GET", "/api/status").json();
    s.item_ms = s.show_item_ms;
    return s;
  };
  S.frame = function (ms) {
    const p = ex.sim_frame(Math.max(0, Math.round(ms || 0)));
    S.leds = ex.sim_leds();
    return mem().slice(p, p + S.leds * 3);
  };
  S.profileText = () => { const n = ex.sim_profile_text(); return cstr(ex.sim_text(), n); };
  // "Herstart": wat de firmware aan het eind van setup() doet (bij opstarten: gekozen onderdeel of testpatroon).
  // false als deze sim.wasm dat nog niet kent.
  S.boot = () => { if (!ex.sim_boot) return false; ex.sim_boot(); return true; };
  S.setConsole = on => { S.console = !!on; if (ex) ex.sim_console(on ? 1 : 0); };

  (typeof window !== "undefined" ? window : globalThis).Sim = S;
})();
