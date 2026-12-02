// Animatie 110 "Afbeelding": een plaatje (PNG/JPG/WebP) of geanimeerde GIF op de figuur.
// Firmware: firmware/KerstmanLeds/image.h (afspelen + opslag /img<ontwerp>.bin, endpoint /api/image).
//
// Het werk gebeurt hier in de browser: inlezen (ImageDecoder als de browser die heeft, anders een eigen
// kleine GIF-lezer of <img> + canvas), het plaatje over de led-posities van het ontwerp leggen (passend,
// vullend of uitgerekt, eventueel gedraaid/gespiegeld), per led de kleur nemen, dubbele beelden samenvoegen,
// zo nodig beelden overslaan tot het past en hoogstens 256 kleuren overhouden (median cut).
// Uploaden gaat in stukken van 2 KB als hex-tekst. In de simulatie (simui.js) gaat de afbeelding naar
// RopeLight (voor dat ontwerp) en ook naar de simulatie, zodat het voorbeeld hem meteen laat zien.
//
// Gebruikt uit index.html: OPTS, pos (led-posities 0..255). renderOpts roept imageCard(box) aan.
"use strict";
Object.assign(OPTS, {
  110: [["Snelheid", "S", 50], ["Helderheid", "S", 100], ["Overvloeien", "S", 0], ["Herhalen", "A", 1]],
});
window.ANIM_HELP = Object.assign(window.ANIM_HELP || {}, {
  110: "Je eigen plaatje of geanimeerde GIF op de figuur. Kies de afbeelding bij de opties; elk ontwerp heeft er één.",
});

(function () {
  const HEAD = 12, CHUNK = 2048, MAX_FRAMES = 400;
  const LS = "rlImgFit";
  const st = {file: null, fileKey: "", stored: null, max: 24576, simKey: ""};
  let fit = {fit: 0, rot: 0, flip: false};
  try { Object.assign(fit, JSON.parse(localStorage.getItem(LS) || "{}")); } catch (e) {}

  // ---------------------------------------------------------------- waar heen: RopeLight en/of de simulatie
  const simOn = () => !!(window.SimUI && SimUI.active() && window.Sim && Sim.opened);
  const net = () => (simOn() ? SimUI.net : fetch);
  const idxQ = () => (simOn() && SimUI.editing() ? "&i=" + SimUI.index() : "");   // ander ontwerp: dat nummer op RopeLight
  const designKey = () => (simOn() ? SimUI.index() + "|" + (SimUI.editing() ? "e" : "a") : "rl");

  // ---------------------------------------------------------------- GIF lezen (zonder ImageDecoder)
  function lzw(data, minCode, n) {
    const out = new Uint8Array(n), clear = 1 << minCode, eoi = clear + 1;
    const prefix = new Uint16Array(4096), suffix = new Uint8Array(4096), stack = new Uint8Array(4097);
    for (let k = 0; k < clear; k++) suffix[k] = k;
    let size = minCode + 1, mask = (1 << size) - 1, avail = clear + 2, old = -1, first = 0, bits = 0, acc = 0, o = 0, i = 0;
    while (o < n) {
      while (bits < size) { if (i >= data.length) return out; acc |= data[i++] << bits; bits += 8; }
      let code = acc & mask; acc >>>= size; bits -= size;
      if (code === clear) { size = minCode + 1; mask = (1 << size) - 1; avail = clear + 2; old = -1; continue; }
      if (code === eoi) break;
      if (old < 0) { if (code >= clear) break; out[o++] = suffix[code]; old = first = code; continue; }
      if (code > avail) break;                          // kapot bestand
      const inCode = code; let sp = 0;
      if (code === avail) { stack[sp++] = first; code = old; }
      while (code >= clear) { stack[sp++] = suffix[code]; code = prefix[code]; }
      first = suffix[code]; stack[sp++] = first;
      if (avail < 4096) {
        prefix[avail] = old; suffix[avail] = first; avail++;
        if (!(avail & mask) && avail < 4096) { size++; mask = (1 << size) - 1; }
      }
      old = inCode;
      while (sp && o < n) out[o++] = stack[--sp];
    }
    return out;
  }
  // Roept onFrame(canvas, ms) aan per (samengesteld) beeld
  async function gifFrames(b, onFrame) {
    let p = 6;
    const u16 = () => { const v = b[p] | (b[p + 1] << 8); p += 2; return v; };
    const W = u16(), H = u16(), fl = b[p]; p += 3;
    let gct = null;
    if (fl & 0x80) { const n = 2 << (fl & 7); gct = b.subarray(p, p + 3 * n); p += 3 * n; }
    const cv = document.createElement("canvas"); cv.width = W; cv.height = H;
    const ctx = cv.getContext("2d"), img = ctx.createImageData(W, H), px = img.data;
    let gce = {ms: 0, disp: 0, tr: -1}, count = 0;
    while (p < b.length && count < MAX_FRAMES) {
      const t = b[p++];
      if (t === 0x3B) break;
      if (t === 0x21) {
        const lbl = b[p++];
        if (lbl === 0xF9) { const f = b[p + 1]; gce = {ms: (b[p + 2] | (b[p + 3] << 8)) * 10, disp: (f >> 2) & 7, tr: f & 1 ? b[p + 4] : -1}; }
        while (b[p]) p += b[p] + 1;
        p++;
        continue;
      }
      if (t !== 0x2C) break;
      const x0 = u16(), y0 = u16(), w = u16(), h = u16(), f = b[p++];
      let ct = gct;
      if (f & 0x80) { const n = 2 << (f & 7); ct = b.subarray(p, p + 3 * n); p += 3 * n; }
      const minCode = b[p++];
      let len = 0;
      for (let q = p; b[q]; q += b[q] + 1) len += b[q];
      const data = new Uint8Array(len);
      for (let o = 0; b[p]; p += b[p] + 1) { data.set(b.subarray(p + 1, p + 1 + b[p]), o); o += b[p]; }
      p++;
      const idx = lzw(data, minCode, w * h);
      const rows = [];
      if (f & 0x40) for (const [s, d] of [[0, 8], [4, 8], [2, 4], [1, 2]]) for (let r = s; r < h; r += d) rows.push(r);
      else for (let r = 0; r < h; r++) rows.push(r);
      const save = gce.disp === 3 ? px.slice() : null;
      if (ct) for (let r = 0; r < h; r++) {
        const y = y0 + rows[r]; if (y >= H) continue;
        for (let c = 0; c < w; c++) {
          const x = x0 + c, v = idx[r * w + c];
          if (x >= W || v === gce.tr || 3 * v + 2 >= ct.length) continue;
          const k = (y * W + x) * 4;
          px[k] = ct[3 * v]; px[k + 1] = ct[3 * v + 1]; px[k + 2] = ct[3 * v + 2]; px[k + 3] = 255;
        }
      }
      ctx.putImageData(img, 0, 0);
      await onFrame(cv, gce.ms);
      count++;
      if (gce.disp === 2) for (let y = y0; y < Math.min(H, y0 + h); y++) px.fill(0, (y * W + x0) * 4, (y * W + Math.min(W, x0 + w)) * 4);
      else if (save) px.set(save);
      gce = {ms: 0, disp: 0, tr: -1};
    }
    if (!count) throw new Error("geen beelden in deze GIF");
  }

  // Alle beelden van een bestand: onFrame(bron, ms). ImageDecoder als die er is, anders zelf.
  async function decode(file, onFrame) {
    const buf = new Uint8Array(await file.arrayBuffer());
    const isGif = buf[0] === 0x47 && buf[1] === 0x49 && buf[2] === 0x46;
    if (window.ImageDecoder && file.type) {
      try {
        if (await ImageDecoder.isTypeSupported(file.type)) {
          const dec = new ImageDecoder({data: buf, type: file.type});
          await dec.tracks.ready; await dec.completed;
          const tr = dec.tracks.selectedTrack, n = Math.min(MAX_FRAMES, tr ? tr.frameCount : 1);
          for (let k = 0; k < n; k++) {
            const {image} = await dec.decode({frameIndex: k});
            try { await onFrame(image, (image.duration || 0) / 1000); } finally { image.close(); }
          }
          dec.close();
          return;
        }
      } catch (e) { console.warn("ImageDecoder:", e); }
    }
    if (isGif) return gifFrames(buf, onFrame);
    const bmp = await createImageBitmap(file);
    try { await onFrame(bmp, 0); } finally { bmp.close && bmp.close(); }
  }

  // ---------------------------------------------------------------- over de leds leggen
  function bounds(P) {
    let x0 = 255, x1 = 0, y0 = 255, y1 = 0;
    for (const [x, y] of P) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
    if (x1 < x0) { x0 = y0 = 0; x1 = y1 = 255; }
    return {x0: x0 - 2, y0: y0 - 2, w: Math.max(4, x1 - x0 + 4), h: Math.max(4, y1 - y0 + 4)};
  }
  // Eén beeld (bron) op een vlak van 256x256 zoals de leds liggen; per led het gemiddelde van 3x3 pixels
  function sampler(P) {
    const cv = document.createElement("canvas"); cv.width = cv.height = 256;
    const ctx = cv.getContext("2d", {willReadFrequently: true}), B = bounds(P);
    return src => {
      const sw = src.displayWidth || src.width, sh = src.displayHeight || src.height, turn = fit.rot % 2 === 1;
      const iw = turn ? sh : sw, ih = turn ? sw : sh;
      let sx = B.w / iw, sy = B.h / ih;
      if (fit.fit === 0) sx = sy = Math.min(sx, sy);
      else if (fit.fit === 1) sx = sy = Math.max(sx, sy);
      ctx.setTransform(1, 0, 0, 1, 0, 0);
      ctx.fillStyle = "#000"; ctx.fillRect(0, 0, 256, 256);
      ctx.imageSmoothingEnabled = true; ctx.imageSmoothingQuality = "high";
      ctx.translate(B.x0 + B.w / 2, B.y0 + B.h / 2);
      ctx.scale(sx * (fit.flip ? -1 : 1), sy);
      ctx.rotate(fit.rot * Math.PI / 2);
      ctx.drawImage(src, -sw / 2, -sh / 2, sw, sh);
      const d = ctx.getImageData(0, 0, 256, 256).data, out = new Uint8Array(P.length * 3);
      P.forEach(([x, y], i) => {
        let r = 0, g = 0, b = 0, n = 0;
        for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) {
          const xx = Math.round(x) + dx, yy = Math.round(y) + dy;
          if (xx < 0 || yy < 0 || xx > 255 || yy > 255) continue;
          const k = (yy * 256 + xx) * 4; r += d[k]; g += d[k + 1]; b += d[k + 2]; n++;
        }
        out[3 * i] = r / n; out[3 * i + 1] = g / n; out[3 * i + 2] = b / n;
      });
      return out;
    };
  }

  // ---------------------------------------------------------------- kleuren: hoogstens 256 (median cut op 5 bits per kanaal)
  function quantize(frames, maxC) {
    const exact = new Map();
    for (const f of frames) for (let i = 0; i < f.rgb.length; i += 3) {
      const c = (f.rgb[i] << 16) | (f.rgb[i + 1] << 8) | f.rgb[i + 2];
      if (!exact.has(c)) { exact.set(c, exact.size); if (exact.size > maxC) break; }
    }
    if (exact.size <= maxC) {
      const pal = [...exact.keys()].map(c => [c >> 16, (c >> 8) & 255, c & 255]);
      return {pal, idx: f => { const o = new Uint8Array(f.rgb.length / 3); for (let i = 0; i < o.length; i++) o[i] = exact.get((f.rgb[3 * i] << 16) | (f.rgb[3 * i + 1] << 8) | f.rgb[3 * i + 2]); return o; }};
    }
    const key = (r, g, b) => ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
    const cnt = new Uint32Array(32768), sum = new Float64Array(32768 * 3);
    for (const f of frames) for (let i = 0; i < f.rgb.length; i += 3) {
      const k = key(f.rgb[i], f.rgb[i + 1], f.rgb[i + 2]);
      cnt[k]++; sum[3 * k] += f.rgb[i]; sum[3 * k + 1] += f.rgb[i + 1]; sum[3 * k + 2] += f.rgb[i + 2];
    }
    const ch = (k, c) => (k >> (10 - 5 * c)) & 31;
    let boxes = [[]];
    for (let k = 0; k < 32768; k++) if (cnt[k]) boxes[0].push(k);
    const range = bx => { let best = [0, 0]; for (let c = 0; c < 3; c++) { let lo = 31, hi = 0; for (const k of bx) { const v = ch(k, c); if (v < lo) lo = v; if (v > hi) hi = v; } if (hi - lo > best[0]) best = [hi - lo, c]; } return best; };
    while (boxes.length < maxC) {
      let pick = -1, score = 0, chan = 0;
      boxes.forEach((bx, j) => {
        if (bx.length < 2) return;
        const [r, c] = range(bx), n = bx.reduce((s, k) => s + cnt[k], 0), sc = r * Math.sqrt(n);
        if (sc > score) { score = sc; pick = j; chan = c; }
      });
      if (pick < 0) break;
      const bx = boxes[pick].sort((a, b) => ch(a, chan) - ch(b, chan)), tot = bx.reduce((s, k) => s + cnt[k], 0);
      let acc = 0, cut = 1;
      for (; cut < bx.length - 1; cut++) { acc += cnt[bx[cut - 1]]; if (acc >= tot / 2) break; }
      boxes.splice(pick, 1, bx.slice(0, cut), bx.slice(cut));
    }
    const map = new Int16Array(32768), pal = boxes.map((bx, j) => {
      let n = 0, r = 0, g = 0, b = 0;
      for (const k of bx) { n += cnt[k]; r += sum[3 * k]; g += sum[3 * k + 1]; b += sum[3 * k + 2]; map[k] = j; }
      return [Math.round(r / n), Math.round(g / n), Math.round(b / n)];
    });
    return {pal, idx: f => { const o = new Uint8Array(f.rgb.length / 3); for (let i = 0; i < o.length; i++) o[i] = map[key(f.rgb[3 * i], f.rgb[3 * i + 1], f.rgb[3 * i + 2])]; return o; }};
  }

  // ---------------------------------------------------------------- bestand maken
  async function build(file, P, max) {
    const sample = sampler(P), N = P.length;
    let frames = [], total = 0;
    await decode(file, (src, ms) => {
      ms = Math.round(ms);
      if (ms < 20) ms = 100;                             // GIF zonder (of met te korte) duur: zoals browsers, 0,1 s
      frames.push({rgb: sample(src), ms}); total++;
    });
    const same = (a, b) => { for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false; return true; };
    frames = frames.reduce((out, f) => {                // gelijke beelden achter elkaar: één beeld, langer
      const l = out[out.length - 1];
      if (l && same(l.rgb, f.rgb)) l.ms += f.ms; else out.push(f);
      return out;
    }, []);
    const fits = Math.max(1, Math.floor((max - HEAD - 768) / (2 + N)));
    let dropped = false;
    if (frames.length > fits) {                        // gelijkmatig overslaan; de duur gaat naar het vorige beeld
      const keep = [];
      for (let j = 0; j < fits; j++) {
        const a = Math.round(j * frames.length / fits), b = Math.round((j + 1) * frames.length / fits);
        keep.push({rgb: frames[a].rgb, ms: frames.slice(a, b).reduce((s, f) => s + f.ms, 0)});
      }
      frames = keep; dropped = true;
    }
    const q = quantize(frames, 256), C = q.pal.length;
    const size = HEAD + 3 * C + frames.length * (2 + N), b = new Uint8Array(size), dv = new DataView(b.buffer);
    b.set([82, 76, 73, 49]);
    dv.setUint16(4, N, true); dv.setUint16(6, frames.length, true); dv.setUint16(8, C, true);
    let p = HEAD;
    q.pal.forEach(c => { b.set(c, p); p += 3; });
    for (const f of frames) { dv.setUint16(p, Math.min(65535, f.ms), true); b.set(q.idx(f), p + 2); p += 2 + N; }
    return {bytes: b, total, frames: frames.length, colors: C, dropped};
  }
  // Bestand lezen (voor het voorbeeld): {n, pal, frames:[{ms, idx}]}
  function parse(b) {
    if (!b || b.length < HEAD || String.fromCharCode(b[0], b[1], b[2], b[3]) !== "RLI1") return null;
    const dv = new DataView(b.buffer, b.byteOffset, b.byteLength), n = dv.getUint16(4, true), F = dv.getUint16(6, true), C = dv.getUint16(8, true);
    if (b.length !== HEAD + 3 * C + F * (2 + n)) return null;
    const pal = [], frames = [];
    for (let k = 0; k < C; k++) pal.push(b.subarray(HEAD + 3 * k, HEAD + 3 * k + 3));
    for (let f = 0, p = HEAD + 3 * C; f < F; f++, p += 2 + n) frames.push({ms: dv.getUint16(p, true), idx: b.subarray(p + 2, p + 2 + n)});
    return {n, pal, frames, size: b.length};
  }

  // ---------------------------------------------------------------- versturen
  const hex = b => Array.from(b, v => (v < 16 ? "0" : "") + v.toString(16)).join("");
  async function sendTo(bytes, post) {
    let r;
    for (let off = 0; off < bytes.length; off += CHUNK) {
      r = await post(`/api/image?off=${off}&size=${bytes.length}`, hex(bytes.subarray(off, off + CHUNK)));
      if (!r.ok) throw new Error(r.text || "fout " + r.status);
    }
    return r;
  }
  const simPost = (u, body) => Sim.request("POST", u, body);
  async function netPost(u, body) {
    const r = await net()(u + idxQ(), {method: "POST", headers: {"Content-Type": "text/plain"}, body});
    return {ok: r.ok, status: r.status, text: await r.text()};
  }
  // De simulatie krijgt dezelfde afbeelding als dit ontwerp op RopeLight (de simulatie begint leeg bij openen)
  async function syncSim(force) {
    if (!simOn()) return;
    const key = designKey();
    if (!force && st.simKey === key) return;
    st.simKey = key;
    try {
      const j = await (await net()("/api/image?x=1" + idxQ())).json();
      const r = j.has ? await net()("/api/image?raw=1" + idxQ()) : null;
      if (r && r.ok) await sendTo(new Uint8Array(await r.arrayBuffer()), simPost);
      else Sim.request("DELETE", "/api/image");
    } catch (e) { st.simKey = ""; }
  }
  window.addEventListener("load", () => {                // na simui.js: bij elk (ander) ontwerp opnieuw
    if (!window.SimUI) return;
    for (const k of ["open", "openActive"]) {
      const f = SimUI[k];
      if (typeof f === "function") SimUI[k] = async function () { st.simKey = ""; const r = await f.apply(this, arguments); syncSim(); return r; };
    }
  });

  // ---------------------------------------------------------------- het kaartje bij de opties
  const kb = n => (n / 1024).toFixed(1).replace(".", ",") + " KB";
  window.imageCard = async function (box) {
    const d = document.createElement("div"); d.className = "opt imgOpt";
    d.innerHTML = `<div class="lab"><span>Afbeelding</span><span class="imgInfo"></span></div>
      <canvas width="240" height="240" style="width:100%;max-width:240px;aspect-ratio:1;display:block;margin:4px auto;background:#000;border-radius:8px"></canvas>
      <div class="mini"><button class="btn imgPick">Afbeelding kiezen</button><button class="btn imgDel">Verwijderen</button></div>
      <div class="mini"><select class="imgFit"><option value="0">Passend</option><option value="1">Vullen</option><option value="2">Uitrekken</option></select>
      <select class="imgRot"><option value="0">Niet draaien</option><option value="1">90&deg;</option><option value="2">180&deg;</option><option value="3">270&deg;</option></select></div>
      <label class="sw"><input type="checkbox" class="imgFlip"> Spiegelen</label>
      <input type="file" accept="image/png,image/jpeg,image/gif,image/webp,image/*" style="display:none">
      <div class="imgMsg" style="font-size:12px;color:#aaa"></div>`;
    box.appendChild(d);
    const q = s => d.querySelector(s), cv = q("canvas"), msg = q(".imgMsg"), infoEl = q(".imgInfo"), inp = q("input[type=file]");
    q(".imgFit").value = fit.fit; q(".imgRot").value = fit.rot; q(".imgFlip").checked = fit.flip;
    let anim = 0;
    if (st.fileKey !== designKey()) st.file = null;   // ander ontwerp: het gekozen bestand hoort daar niet bij
    const say = t => { msg.innerHTML = t; };
    function preview(img) {
      clearTimeout(anim);
      const ctx = cv.getContext("2d"), P = typeof pos !== "undefined" ? pos : [];
      let f = 0;
      const draw = () => {
        if (!cv.isConnected) return;
        ctx.fillStyle = "#000"; ctx.fillRect(0, 0, cv.width, cv.height);
        if (img) {
          const fr = img.frames[f], S = cv.width / 256;
          for (let i = 0; i < Math.min(P.length, img.n); i++) {
            const c = img.pal[fr.idx[i]] || [0, 0, 0];
            ctx.fillStyle = `rgb(${c[0]},${c[1]},${c[2]})`;
            ctx.beginPath(); ctx.arc((P[i][0] + 0.5) * S, (P[i][1] + 0.5) * S, 2.2 * S, 0, 6.2832); ctx.fill();
          }
          if (img.frames.length > 1) { anim = setTimeout(draw, Math.max(20, fr.ms)); f = (f + 1) % img.frames.length; }
        } else {
          ctx.fillStyle = "#777"; ctx.font = "14px system-ui,sans-serif"; ctx.textAlign = "center";
          ctx.fillText("Nog geen afbeelding", cv.width / 2, cv.height / 2);
        }
      };
      draw();
    }
    function showInfo(img) {
      if (!img) { infoEl.textContent = `max ${kb(st.max)}`; return; }
      infoEl.textContent = `${img.frames.length} ${img.frames.length === 1 ? "beeld" : "beelden"} · ${img.pal.length} kleuren · ${kb(img.size)} / ${kb(st.max)}`;
    }
    async function loadStored() {
      try {
        const j = await (await net()("/api/image?x=1" + idxQ())).json();
        st.max = j.max || st.max;
        let img = null;
        if (j.has) img = parse(new Uint8Array(await (await net()("/api/image?raw=1" + idxQ())).arrayBuffer()));
        st.stored = img;
        if (img && typeof pos !== "undefined" && img.n !== pos.length)
          say(`Gemaakt voor ${img.n} leds; dit ontwerp heeft er ${pos.length}. Kies de afbeelding opnieuw.`);
        showInfo(img); preview(img);
      } catch (e) { say("Afbeelding ophalen lukt niet."); preview(null); }
    }
    async function make() {
      const file = st.file, P = typeof pos !== "undefined" ? pos : [];
      if (!file) return;
      if (!P.length) { say("Geen led-posities bekend."); return; }
      say("Bezig met inlezen&hellip;");
      try {
        const res = await build(file, P, st.max);
        const img = parse(res.bytes);
        preview(img); showInfo(img);
        say(`${res.total > 1 ? res.total + " beelden in het bestand" : "Plaatje"}${res.dropped ? `; ${res.frames} passen (de rest overgeslagen, de duur blijft gelijk)` : ""}. Opslaan&hellip;`);
        await sendTo(res.bytes, netPost);
        if (simOn()) { await sendTo(res.bytes, simPost); st.simKey = designKey(); }
        st.stored = img;
        say(`Opgeslagen in dit ontwerp: ${file.name}` + (res.dropped ? ` (${res.frames} van ${res.total} beelden)` : ""));
      } catch (e) { say("Lukt niet: " + (e.message || e)); }
    }
    q(".imgPick").onclick = () => inp.click();
    inp.onchange = () => { if (inp.files[0]) { st.file = inp.files[0]; st.fileKey = designKey(); make(); } inp.value = ""; };
    const refit = () => {
      fit = {fit: +q(".imgFit").value, rot: +q(".imgRot").value, flip: q(".imgFlip").checked};
      try { localStorage.setItem(LS, JSON.stringify(fit)); } catch (e) {}
      if (st.file) make(); else say("Geldt voor de volgende afbeelding die je kiest.");
    };
    q(".imgFit").onchange = q(".imgRot").onchange = q(".imgFlip").onchange = refit;
    q(".imgDel").onclick = async () => {
      if (!st.stored || !confirm("Afbeelding van dit ontwerp verwijderen?")) return;
      try {
        const r = await net()("/api/image?x=1" + idxQ(), {method: "DELETE"});
        if (!r.ok) throw new Error(await r.text());
        if (simOn()) Sim.request("DELETE", "/api/image");
        st.file = null; st.stored = null; say("Verwijderd.");
        showInfo(null); preview(null);
      } catch (e) { say("Verwijderen lukt niet: " + (e.message || e)); }
    };
    await syncSim();
    await loadStored();
  };
  window.RLImage = {build, parse, quantize, lzw};    // voor tests en de console
})();
