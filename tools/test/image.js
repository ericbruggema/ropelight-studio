// o. Afbeelding (animatie 110): /api/image uploaden in stukken (hex), terugleveren, kleuren per led,
//    duur per beeld, snelheid, niet herhalen, overvloeien, foute uploads en wissen.
"use strict";
const H = require("./harness");
const M = 110;
const opt = (k, v) => H.post(`/api/opts?m=${M}&k=${k}&v=${v}`);
const info = () => JSON.parse(H.get("/api/image").text);

// Bestand zoals web/image.js het maakt: kop "RLI1", palet, per beeld u16 duur + kleurnummer per led
function makeImage(n, pal, frames) {
  const size = 12 + pal.length * 3 + frames.length * (2 + n), b = new Uint8Array(size), dv = new DataView(b.buffer);
  b.set([82, 76, 73, 49]);
  dv.setUint16(4, n, true); dv.setUint16(6, frames.length, true); dv.setUint16(8, pal.length, true);
  let p = 12;
  for (const c of pal) { b.set(c, p); p += 3; }
  for (const f of frames) {
    dv.setUint16(p, f.ms, true); p += 2;
    for (let i = 0; i < n; i++) b[p + i] = f.idx(i);
    p += n;
  }
  return b;
}
const hex = b => Buffer.from(b).toString("hex");
function upload(bytes, chunk = 1500, i) {
  let r;
  for (let off = 0; off < bytes.length; off += chunk) {
    r = H.post(`/api/image?off=${off}&size=${bytes.length}` + (i !== undefined ? "&i=" + i : ""), hex(bytes.subarray(off, off + chunk)));
    if (!r.ok) return r;
  }
  return r;
}
// tijdstippen (ms) waarop led 1 (rood, groen, blauw) van kleur wisselt, in stapjes van 10 ms
function changes(ms, led = 1) {
  const out = [];
  let prev = null;
  for (let t = 10; t <= ms; t += 10) {
    const px = H.Sim.frame(10), c = px[3 * led] + "," + px[3 * led + 1] + "," + px[3 * led + 2];
    if (prev !== null && c !== prev) out.push([t, c]);
    prev = c;
  }
  return out;
}
const near = (a, b, tol = 25) => Math.abs(a - b) <= tol;

module.exports = async function image() {
  H.setGroup("o. afbeelding (110)");
  const o = H.open("design.txt", "design_backup.txt"), n = o.leds;
  const RED = [255, 0, 0], GREEN = [0, 255, 0], BLUE = [0, 0, 255];

  await H.guard("zonder afbeelding", async () => {
    const g = info();
    H.check("GET /api/image: nog geen afbeelding, wel ruimte", g.has === false && g.max >= 20000, JSON.stringify(g));
    await H.Sim.play({mode: M});
    let lit = 0; H.run(2, px => { lit += H.sum(px); });
    H.check("zonder afbeelding: zacht voorbeeldbeeld (niet zwart)", lit > 0 && H.status().mode === M);
  });

  const img = makeImage(n, [RED, GREEN, BLUE], [
    {ms: 500, idx: () => 0}, {ms: 300, idx: i => i % 3}, {ms: 200, idx: () => 2}]);

  await H.guard("uploaden", async () => {
    const r = upload(img);
    const j = r.ok ? r.json() : {};
    H.check(`upload in stukken (${img.length} bytes)`, r.ok && j.has && j.frames === 3 && j.colors === 3 && j.leds === n && j.size === img.length,
      r.status + " " + r.text);
    const raw = H.get("/api/image?raw=1");
    H.check("GET ?raw=1 geeft precies hetzelfde bestand terug", raw.ok && Buffer.compare(Buffer.from(raw.bytes), Buffer.from(img)) === 0,
      `${raw.status}, ${raw.bytes.length} bytes`);
  });

  await H.guard("kleuren per led", async () => {
    await H.Sim.play({mode: M});
    let px = H.Sim.frame(20); px = H.Sim.frame(20);
    let bad = 0;
    for (let i = 0; i < n; i++) if (px[3 * i] < 250 || px[3 * i + 1] || px[3 * i + 2]) bad++;
    H.check("beeld 1: alle leds rood", !bad, bad + " leds anders");
    H.run(0.5);                                         // nu in beeld 2 (500..800 ms)
    px = H.Sim.frame(10);
    bad = 0;
    for (let i = 0; i < n; i++) { const want = [RED, GREEN, BLUE][i % 3]; if ([0, 1, 2].some(k => Math.abs(px[3 * i + k] - want[k]) > 5)) bad++; }
    H.check("beeld 2: rood/groen/blauw om en om, zoals het kleurnummer per led", !bad, bad + " leds anders");
  });

  await H.guard("duur per beeld", async () => {
    await H.Sim.play({mode: M});
    const ch = changes(2100);
    const t = ch.map(c => c[0]);
    H.check("wissels na 500, 800, 1000 ms en dan opnieuw (1500, 1800, 2000)",
      t.length === 6 && [500, 800, 1000, 1500, 1800, 2000].every((v, k) => near(t[k], v)), JSON.stringify(ch));
    opt(0, 255);                                       // snelheid 4x
    await H.Sim.play({mode: M});
    const t4 = changes(600).map(c => c[0]);
    H.check("snelheid 100%: 4x zo snel (125, 200, 250 ms)", t4.length >= 3 && [125, 200, 250].every((v, k) => near(t4[k], v, 15)), JSON.stringify(t4));
    H.post(`/api/opts?m=${M}&reset=1`);
    opt(3, 0);                                         // niet herhalen
    await H.Sim.play({mode: M});
    const once = changes(3000);
    const last = H.Sim.frame(10);
    H.check("niet herhalen: blijft op het laatste beeld (blauw)", once.length === 2 && last[5] > 250 && !last[3], JSON.stringify(once));
    H.post(`/api/opts?m=${M}&reset=1`);
  });

  await H.guard("overvloeien en helderheid", async () => {
    opt(2, 255);
    await H.Sim.play({mode: M});
    H.run(0.48);
    const mids = new Set();
    for (let k = 0; k < 20; k++) { const px = H.Sim.frame(10); if (px[3] > 10 && px[3] < 245) mids.add(px[3]); }
    H.check("overvloeien: tussenkleuren bij de wissel", mids.size >= 3, [...mids].join(","));
    H.post(`/api/opts?m=${M}&reset=1`);
    opt(1, 128);
    await H.Sim.play({mode: M});
    const px = H.run(0.1);
    H.check("helderheid 50%: rood is gedimd", px[0] > 20 && px[0] < 200, "rood " + px[0]);
    H.post(`/api/opts?m=${M}&reset=1`);
  });

  await H.guard("foute uploads", async () => {
    const ok = info();
    let r = H.post(`/api/image?off=100&size=${img.length}`, hex(img.subarray(100, 200)));
    H.check("stuk in verkeerde volgorde: 409", r.status === 409, r.status + " " + r.text);
    r = H.post(`/api/image?off=0&size=60000`, hex(img.subarray(0, 100)));
    H.check("te groot: 413", r.status === 413, r.status + " " + r.text);
    const broken = img.slice(); broken[0] = 88;
    r = upload(broken);
    H.check("kop klopt niet: 400, oude afbeelding blijft", r.status === 400 && info().size === ok.size, r.status + " " + r.text);
    const short = img.slice(0, img.length - 50); new DataView(short.buffer).setUint16(6, 3, true);
    r = upload(short);
    H.check("lengte klopt niet met de kop: 400", r.status === 400, r.status + " " + r.text);
    r = H.get("/api/image?i=7");
    H.check("ontwerp dat niet bestaat: 404", r.status === 404, r.status + " " + r.text);
  });

  await H.guard("andere grootte en wissen", async () => {
    const small = makeImage(10, [GREEN], [{ms: 100, idx: () => 0}]);
    let r = upload(small);
    await H.Sim.play({mode: M});
    let px = H.run(0.1);
    H.check("afbeelding voor minder leds: die leds groen, de rest uit", r.ok && px[1] > 250 && px[3 * 10 + 1] === 0 && px[3 * (n - 1) + 1] === 0);
    r = H.req("DELETE", "/api/image");
    H.check("DELETE: weg", r.ok && info().has === false, r.text);
    px = H.run(1);
    H.check("na wissen weer het voorbeeldbeeld (niet zwart)", H.sum(px) > 0 && H.status().mode === M);
    r = H.get("/api/image?raw=1");
    H.check("GET ?raw=1 zonder afbeelding: 404", r.status === 404);
  });

  await H.guard("groot bestand", async () => {
    const big = makeImage(n, Array.from({length: 256}, (_, k) => [k, 255 - k, (k * 7) & 255]),
      Array.from({length: Math.floor((24576 - 12 - 768) / (2 + n))}, (_, f) => ({ms: 50, idx: i => (i + f) & 255})));
    const r = upload(big, 4096);
    const j = r.ok ? r.json() : {};
    H.check(`${j.frames} beelden x ${n} leds, 256 kleuren (${big.length} bytes) past`, r.ok && j.frames > 10, r.status + " " + r.text);
    await H.Sim.play({mode: M});
    const ch = changes(1000);
    H.check("speelt: elke ~50 ms een ander beeld", ch.length >= 17 && ch.length <= 21, ch.length + " wissels in 1 s");
    H.req("DELETE", "/api/image");
  });
};
