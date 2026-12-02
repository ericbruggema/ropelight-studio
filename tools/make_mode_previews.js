// Voorbeeldplaatjes van alle modi (animaties) voor de README: elke modus speelt in de simulatie (WASM)
// op een ontwerp; van 3 momenten wordt een beeld bewaard. Schrijft ook de namen en uitleg als JSON.
//
//   node tools/make_mode_previews.js <ontwerp.txt> <uit.json>
//   python tools/make_mode_previews.py <uit.json>        -> docs/modes/NNN.png + tabel voor de README
//
// Namen komen uit web/index.html (groups, ROLE_ANIMS), uitleg uit web/help.js en web/opts7..9.js.
"use strict";
const fs = require("fs"), path = require("path"), vm = require("vm");
const H = require("./test/harness");
const ROOT = path.join(__dirname, "..");
const read = f => fs.readFileSync(path.join(ROOT, f), "utf8");

function names() {
  const html = read("web/index.html");
  const grab = (re) => { const m = html.match(re); if (!m) throw new Error("niet gevonden: " + re); return vm.runInNewContext("(" + m[1] + ")"); };
  const groups = grab(/const groups = (\[[\s\S]*?\n\]);/);
  const role = grab(/const ROLE_ANIMS = (\[[^;]*\]);/);
  const out = {};
  for (const [g, items] of groups) for (const [m, n] of items) out[m] = {name: n.replace(/&rarr;/g, "→"), group: g};
  for (const [m, n] of role) out[m] = {name: n, group: "Figuur (rollen)"};
  out[22] = out[22] || {name: "Show", group: "Overig"};
  out[51] = out[51] || {name: "Scène", group: "Overig"};
  return out;
}
// opties per animatie (web/opts.js + opts7..9.js + image.js): {m: [[naam, soort, standaard, extra], ..]}
const OPTS = (() => {
  const js = read("web/opts.js");
  const ctx = {};
  vm.runInNewContext(js.slice(0, js.indexOf("\n};", js.indexOf("const OPTS = {")) + 3) + "\nthis.OPTS = OPTS;", ctx);
  return ctx.OPTS;
})();
function help() {
  const js = read("web/help.js");
  const m = js.match(/const A = (\{[\s\S]*?\n {2}\});/);
  const A = vm.runInNewContext("(" + m[1] + ")");
  const win = {};
  for (const f of ["web/opts7.js", "web/opts8.js", "web/opts9.js", "web/image.js"]) {
    try { vm.runInNewContext(read(f), {window: win, document: {}, console, OPTS}); } catch (e) { /* alleen OPTS en ANIM_HELP nodig */ }
  }
  return Object.assign(A, win.ANIM_HELP || {});
}

(async () => {
  const [designFile, outFile] = process.argv.slice(2);
  const text = fs.readFileSync(designFile, "utf8");
  await H.loadSim();
  const N = names(), A = help();
  const o0 = H.Sim.open(text, "");
  if (o0.error) throw new Error(o0.error);
  const map = o0.map;
  const modes = [];
  const total = H.status().modes || 110;
  for (let m = 0; m < total; m++) {
    const o = H.Sim.open(text, "");
    H.Sim.set({bright: 255, speed: 100});
    const r = H.post("/api/mode?m=" + m);
    const frames = [];
    let t = 0;
    for (const at of [1.5, 4, 7]) {
      let px;
      while (t < at * 1000) { px = H.Sim.frame(40); t += 40; }
      for (let k = 0; k < 60 && !H.sum(px); k++) { px = H.Sim.frame(40); t += 40; }   // zwart beeld (flits, pauze): even verder
      frames.push(Buffer.from(px).toString("hex"));
    }
    modes.push({m, name: (N[m] || {}).name || "?", group: (N[m] || {}).group || "", help: (A[m] || "").replace(/<[^>]+>/g, ""), opts: OPTS[m] || [],
                ok: r.ok, frames});
    process.stdout.write(m % 10 === 9 ? m + "\n" : ".");
  }
  fs.writeFileSync(outFile, JSON.stringify({map, modes}));
  console.log("\n" + modes.length + " modi ->", outFile);
})().catch(e => { console.error(e); process.exit(1); });
