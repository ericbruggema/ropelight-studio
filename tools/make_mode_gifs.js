// Bewegende voorbeelden (GIF) van alle modi: elke modus speelt in de simulatie (WASM) op een ontwerp;
// de lengte per modus staat in tools/mode_gifs.json (standaard 10 s op echte snelheid, trage modi langer
// of versneld). Bewaart ruwe RGB-beelden.
//
//   node tools/make_mode_gifs.js <ontwerp.txt> <map> [raster]   -> <map>/map.json en <map>/NNN.bin
//   (ALLEEN=10,30 als omgevingsvariabele: alleen die modi)
//   python tools/make_mode_gifs.py <map> docs/modes/gif/<naam>   -> NNN.gif
//
// Met "raster" als derde argument gelden de skip: "raster"-regels. Modus 110 (Afbeelding) krijgt een
// voorbeeldafbeelding: een kloppend hart op een lopende regenboog.
"use strict";
const fs = require("fs"), path = require("path");
const H = require("./test/harness");
const CFG = require("./mode_gifs.json");

const STEP = 40, START = 500;   // 0,5 s inlopen
const cfgOf = m => Object.assign({}, CFG.default, CFG.modes[m] || {});

// voorbeeldafbeelding (RLI1, zoals web/image.js maakt): 12 beelden van 150 ms
function sampleImage(map) {
  const xs = map.map(p => p[0]), ys = map.map(p => p[1]);
  const x0 = Math.min(...xs), y0 = Math.min(...ys), span = Math.max(Math.max(...xs) - x0, Math.max(...ys) - y0, 1);
  const pal = [[0, 0, 0], [255, 0, 40], [255, 255, 255]];
  const HUES = 24;
  for (let h = 0; h < HUES; h++) {           // regenboog, gedempt
    const f = k => { const v = Math.max(0, Math.min(1, Math.abs(((h / HUES * 6 + k) % 6) - 3) - 1)); return Math.round(v * 200); };
    pal.push([f(0), f(4), f(2)]);
  }
  const n = map.length, F = 12;
  const b = Buffer.alloc(12 + pal.length * 3 + F * (2 + n));
  b.write("RLI1", 0); b.writeUInt16LE(n, 4); b.writeUInt16LE(F, 6); b.writeUInt16LE(pal.length, 8);
  let p = 12;
  for (const c of pal) { b[p++] = c[0]; b[p++] = c[1]; b[p++] = c[2]; }
  for (let k = 0; k < F; k++) {
    b.writeUInt16LE(150, p); p += 2;
    const s = 1 + 0.18 * Math.sin(k / F * 2 * Math.PI);
    for (let i = 0; i < n; i++) {
      const u = (map[i][0] - x0) / span, v = (map[i][1] - y0) / span;   // 0..1, y naar beneden
      const x = (u - 0.5) * 2.6 / s, y = -(v - 0.45) * 2.6 / s;
      const heart = Math.pow(x * x + y * y - 1, 3) - x * x * y * y * y <= 0;
      const edge = heart && Math.pow(x * x * 1.25 + y * y * 1.25 - 1, 3) - 1.95 * x * x * y * y * y > 0;
      b[p + i] = heart ? (edge ? 2 : 1) : 3 + Math.floor((u + v) * HUES / 2 + k * 2) % HUES;
    }
    p += n;
  }
  return b;
}

(async () => {
  const [designFile, outDir, kind] = process.argv.slice(2);
  const text = fs.readFileSync(designFile, "utf8");
  fs.mkdirSync(outDir, {recursive: true});
  await H.loadSim();
  const o0 = H.Sim.open(text, "");
  if (o0.error) throw new Error(o0.error);
  fs.writeFileSync(path.join(outDir, "map.json"), JSON.stringify({map: o0.map, ms: STEP * 2}));
  const img = sampleImage(o0.map);
  const total = H.status().modes || 111;
  for (let m = 0; m < total; m++) {
    const c = cfgOf(m);
    if (process.env.ALLEEN && !process.env.ALLEEN.split(",").map(Number).includes(m)) continue;
    const file = path.join(outDir, String(m).padStart(3, "0") + ".bin");
    if (c.skip === "all" || (c.skip === "raster" && kind === "raster")) { if (fs.existsSync(file)) fs.unlinkSync(file); continue; }
    H.Sim.open(text, "");
    H.Sim.set({bright: 255, speed: 100});
    H.Sim.timeOffsetMs = 0;
    const tick = () => { if (c.clockx) H.Sim.timeOffsetMs += STEP * (c.clockx - 1); };   // klok versneld
    if (m === 110) {
      for (let off = 0; off < img.length; off += 1500)
        H.post(`/api/image?off=${off}&size=${img.length}`, img.subarray(off, off + 1500).toString("hex"));
    }
    H.post("/api/mode?m=" + m);
    for (let t = 0; t < START; t += STEP) { tick(); H.Sim.frame(STEP); }
    const parts = [];
    for (let k = 0; k < c.secs * 1000 / STEP; k++) {
      tick();
      const px = H.Sim.frame(STEP);
      if (k % c.every === 0) parts.push(Buffer.from(px));
    }
    fs.writeFileSync(file, Buffer.concat(parts));
    process.stdout.write(m % 10 === 9 ? m + "\n" : ".");
  }
  console.log("\n" + total + " modi ->", outDir);
})().catch(e => { console.error(e); process.exit(1); });
