// k. Matrixbord (examples/matrixbord.txt): elk bord pixel voor pixel.
//    - per scène: precies de leds van zijn groepen branden, in de groepskleur (rood/wit/groen/amber);
//      de rest van het paneel is zwart
//    - borden met knipperlampen: boven en onder om en om (een halve seconde elk), anders lampen uit
//    - demo "Alle borden": speelt alle 16 borden in volgorde, elk bord herkend aan zijn pixels
//
//   los:  node tools/test/signs.js
"use strict";
const fs = require("fs"), path = require("path");
const H = require("./harness");

const FILE = path.join(H.ROOT, "examples", "matrixbord.txt");
const parseLeds = s => {
  const out = [];
  for (const part of (s || "").split(",")) {
    if (!part) continue;
    const [a, b] = part.split("-").map(Number);
    for (let i = a; i <= (b === undefined ? a : b); i++) out.push(i);
  }
  return out;
};
const hex = c => [parseInt(c.slice(0, 2), 16), parseInt(c.slice(2, 4), 16), parseInt(c.slice(4, 6), 16)];

module.exports = async function signs() {
  H.setGroup("k. matrixbord: borden pixel voor pixel");
  const text = fs.readFileSync(FILE, "utf8");
  const open = () => { const o = H.Sim.open(text, ""); if (o.error) throw new Error(o.error); H.Sim.set({bright: 255, speed: 100}); return o; };
  const o = open();
  const d = o.design;
  const G = d.groups.map(g => ({name: g.name, idx: parseLeds(g.leds), color: g.color}));
  const byName = Object.fromEntries(G.map((g, i) => [g.name, i]));
  const panel = new Set(G[byName.Paneel].idx), top = G[byName["Lampen boven"]].idx, bot = G[byName["Lampen onder"]].idx;
  const scenes = d.scenes;

  // verwacht beeld van een scène: led -> [r,g,b] (zonder lampen)
  const expectOf = sc => {
    const want = new Map();
    for (const l of sc.layers.split(";").map(x => x.split(",").map(Number))) {
      const g = l[2];
      if (g === 255 || g === byName["Lampen boven"] || g === byName["Lampen onder"]) continue;
      for (const k of G[g].idx) want.set(k, hex(G[g].color));
    }
    return want;
  };
  // kleurfamilie i.p.v. exacte waarde: rood, wit, groen of amber
  const fam = (r, g, b) => r > 150 && g > 150 && b > 150 ? "wit" : r > 150 && g < 60 && b < 60 ? "rood" :
    g > 150 && r < 60 && b < 60 ? "groen" : r > 150 && g >= 40 && g <= 200 && b < 50 ? "amber" : "?";
  const near = (px, k, c) => fam(px[3 * k], px[3 * k + 1], px[3 * k + 2]) === fam(...c);
  const dark = (px, k) => px[3 * k] + px[3 * k + 1] + px[3 * k + 2] <= 6;
  const lit = (px, idx) => idx.every(k => near(px, k, [255, 160, 0]));
  const off = (px, idx) => idx.every(k => dark(px, k));
  const matchPanel = (px, want) => {
    let wrong = 0;
    for (const k of panel) if (want.has(k) ? !near(px, k, want.get(k)) : !dark(px, k)) wrong++;
    return wrong;
  };
  const which = px => scenes.findIndex(sc => matchPanel(px, expectOf(sc)) === 0);

  // ---- elk bord
  scenes.forEach((sc, i) => H.guard(`bord ${i} "${sc.name}"`, () => {
    open();
    const r = H.post("/api/scene/play?i=" + i);
    if (!r.ok) { H.check(`bord ${i} "${sc.name}"`, false, r.text); return; }
    const want = expectOf(sc), lamps = sc.cycle > 0;
    const bad = [];
    let wrongMax = 0, phases = {top: 0, bot: 0, both: 0, none: 0};
    H.run(3, (px, t) => {
      if (t < 200) return;                                   // eerste beelden: inschakelen
      wrongMax = Math.max(wrongMax, matchPanel(px, want));
      const tp = lit(px, top), bt = lit(px, bot);
      if (tp && bt) phases.both++; else if (tp) phases.top++; else if (bt) phases.bot++;
      else if (off(px, top) && off(px, bot)) phases.none++;
    });
    if (wrongMax) bad.push(`${wrongMax} paneel-leds verkeerd`);
    if (lamps && (!phases.top || !phases.bot || phases.both)) bad.push(`lampen niet om en om: ${JSON.stringify(phases)}`);
    if (!lamps && (phases.top || phases.bot || phases.both)) bad.push("lampen branden");
    const unique = scenes.filter(s2 => matchPanel(H.run(0.04), expectOf(s2)) === 0).length;
    if (unique !== 1) bad.push(`beeld past bij ${unique} borden`);
    H.check(`bord ${i} "${sc.name}"`, !bad.length, bad.length ? bad.join("; ") : `${want.size} leds aan${lamps ? ", lampen om en om" : ""}`);
  }));

  // ---- demo "Alle borden": volgorde van de borden
  await H.guard("demo Alle borden: alle borden op volgorde", () => {
    open();
    const p = d.progs.findIndex(x => x.name === "Alle borden");
    const r = H.post("/api/prog/play?i=" + p);
    if (!r.ok) { H.check("demo Alle borden", false, r.text); return; }
    const seen = [];
    let last = -2;
    H.run(scenes.length * 3.3 + 2, px => {
      const w = which(px);
      if (w !== last && w >= 0 && seen[seen.length - 1] !== w) seen.push(w);
      last = w;
    });
    const ok = seen.length === scenes.length && seen.every((w, k) => w === k);
    H.check("demo Alle borden: alle borden op volgorde", ok, seen.map(w => scenes[w].name).join(" > "));
  });
};

if (require.main === module) (async () => {
  await H.loadSim();
  await module.exports();
  const fail = H.results.filter(r => !r.ok);
  console.log(`\n${H.results.length - fail.length} PASS, ${fail.length} FAIL`);
  process.exit(fail.length ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
