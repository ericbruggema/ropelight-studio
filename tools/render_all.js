// Speelt elke animatie op elk ontwerp af in de simulatie (web/sim.wasm) en bewaart beelden, om ze na te kijken.
//
//   node tools/render_all.js <map met p0.txt..pN.txt en backup.txt> <uitvoermap> [modi, bv. 4,46,74] [seconden]
//
// Per ontwerp komt er <uitvoer>/pN.json: {name, map, frames: {mode: [[t, "hex rgb"], ...]}}.
// tools/render_sheet.py maakt daar overzichtsplaatjes van.
"use strict";
const NUM_M = 111;   // = NUM_MODES in KerstmanLeds.ino
const fs = require("fs"), path = require("path"), vm = require("vm");
const root = path.join(__dirname, "..");
const [inDir, outDir, onlyArg, secArg] = process.argv.slice(2);
if (!inDir || !outDir) { console.log("gebruik: node tools/render_all.js <in> <uit> [modi] [seconden]"); process.exit(1); }
fs.mkdirSync(outDir, {recursive: true});

globalThis.window = globalThis;
vm.runInThisContext(fs.readFileSync(path.join(root, "web", "sim.js"), "utf8"));
const Sim = globalThis.Sim;
const SKIP = new Set([1, 22, 51]);                     // map (meetpatroon), show en scène hebben iets anders nodig
const secs = Number(secArg || 8), STEP = 20;
const shotsAt = [0.5, 1.5, 3, 4.5, 6, 8, 11, 15].filter(t => t <= secs);

(async () => {
  await Sim.load(fs.readFileSync(process.env.SIM_WASM || path.join(root, "web", "sim.wasm")));
  const backup = fs.existsSync(path.join(inDir, "backup.txt")) ? fs.readFileSync(path.join(inDir, "backup.txt"), "utf8") : "";
  const only = onlyArg ? onlyArg.split(",").map(Number) : null;
  for (const f of fs.readdirSync(inDir).filter(f => /^p\d+\.txt$/.test(f)).sort()) {
    const o = Sim.open(fs.readFileSync(path.join(inDir, f), "utf8"), backup);
    if (o.error) { console.log(f, "fout:", o.error); continue; }
    Sim.set({bright: 255, speed: 100});
    const out = {name: o.name, map: o.map, frames: {}};
    for (let m = 0; m < NUM_M; m++) {
      if (SKIP.has(m) || (only && !only.includes(m))) continue;
      try { await Sim.play({mode: m}); } catch (e) { out.frames[m] = {error: String(e.message)}; continue; }
      const shots = [];
      let t = 0, k = 0;
      while (k < shotsAt.length) {
        const px = Sim.frame(STEP); t += STEP / 1000;
        if (t >= shotsAt[k] - 1e-6) { shots.push([shotsAt[k], Buffer.from(px).toString("hex")]); k++; }
      }
      out.frames[m] = shots;
    }
    fs.writeFileSync(path.join(outDir, f.replace(".txt", ".json")), JSON.stringify(out));
    console.log("ok", f, o.name, o.leds, "leds");
  }
})().catch(e => { console.error(e); process.exit(1); });
