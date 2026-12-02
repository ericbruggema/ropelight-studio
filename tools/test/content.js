// j. Inhoud van de voorbeeldontwerpen (examples/*.txt, gemaakt door tools/make_examples.py):
//    elke scène, show en demo speelt in de simulatie zonder fout en geeft licht.
//    - namen max 16 tekens met toegestane tekens; per ontwerp minstens 3 scènes, 2 shows en 2 demo's
//    - scène: speelt (modus 51) een hele cyclus (min. 4 s); er is licht, en elke groep waar een laag op
//      werkt licht ergens in die tijd op (groepen met rol "uit" mogen niet gebruikt worden)
//    - demo: strikt gecontroleerd (zoals opslaan: bestaan alle animaties, scènes en groepen?), speelt 20 s met licht
//    - show: alle onderdelen zijn geldig (show_count = aantal onderdelen) en elk onderdeel geeft licht
//
//   los:  node tools/test/content.js [bestand.txt ...]     (zonder bestanden: examples/*.txt)
"use strict";
const fs = require("fs"), path = require("path");
const H = require("./harness");
const MODE_SCENE = 51, MODE_SHOW = 22, MODE_PROG = 253;
const NAME_OK = /^[A-Za-z0-9 \-_.()]{1,16}$/;

const exampleFiles = () => {
  const d = path.join(H.ROOT, "examples");
  return fs.readdirSync(d).filter(f => f.endsWith(".txt")).sort().map(f => path.join(d, f));
};
const parseLeds = s => {
  const out = [];
  for (const part of (s || "").split(",")) {
    if (!part) continue;
    const [a, b] = part.split("-").map(Number);
    for (let i = a; i <= (b === undefined ? a : b); i++) out.push(i);
  }
  return out;
};

function openText(text) {
  const o = H.Sim.open(text, "");
  if (o.error) throw new Error(o.error);
  H.Sim.set({bright: 255, speed: 100});
  return o;
}

// Eén ontwerp nakijken. label = korte naam voor de meldingen.
function checkDesign(text, label) {
  const o = openText(text);
  const d = o.design, n = o.leds;
  const groups = d.groups.map(g => ({...g, idx: parseLeds(g.leds)}));
  const off = new Set();
  groups.forEach(g => { if (/(^|\+)uit($|\+)/.test(g.roles)) g.idx.forEach(i => off.add(i)); });
  const scenes = d.scenes || [], shows = d.shows || [], progs = d.progs || [];
  const L = s => `${label}: ${s}`;

  H.check(L(`minstens 3 scènes, 2 shows, 2 demo's`), scenes.length >= 3 && shows.length >= 2 && progs.length >= 2,
    `${scenes.length} scènes, ${shows.length} shows, ${progs.length} demo's`);
  const badNames = [...scenes, ...shows, ...progs].map(x => x.name).filter(nm => !NAME_OK.test(nm));
  H.check(L("namen max 16 tekens, toegestane tekens"), !badNames.length, badNames.join(", "));

  // ---- scènes
  scenes.forEach((sc, i) => H.guard(L(`scène ${i} "${sc.name}"`), () => {
    openText(text);
    const layers = sc.layers.split(";").map(l => l.split(",").map(Number));
    const used = [...new Set(layers.map(l => l[2]).filter(g => g !== 255))];
    const bad = [];
    if (layers.length > 6) bad.push(`${layers.length} lagen (max 6)`);
    for (const g of used) {
      if (!groups[g]) bad.push(`groep ${g} bestaat niet`);
      else if (groups[g].idx.every(k => off.has(k))) bad.push(`groep ${g} "${groups[g].name}" is altijd uit`);
    }
    const r = H.post("/api/scene/play?i=" + i);
    if (!r.ok) { H.check(L(`scène ${i} "${sc.name}"`), false, r.status + " " + r.text); return; }
    const secs = Math.max(4, sc.cycle / 10 + 0.5);
    const litG = new Map(used.map(g => [g, 0]));
    let lit = 0, frames = 0, litFrames = 0;
    H.run(secs, px => {
      frames++;
      const s = H.sum(px); lit += s; if (s > 0) litFrames++;
      for (const g of used) {
        if (!groups[g] || litG.get(g)) continue;
        for (const k of groups[g].idx) if (!off.has(k) && (px[3 * k] | px[3 * k + 1] | px[3 * k + 2])) { litG.set(g, 1); break; }
      }
    });
    if (H.status().play !== MODE_SCENE) bad.push("speelt niet als scène (modus " + H.status().play + ")");
    if (!lit) bad.push(`${secs} s zwart`);
    for (const [g, v] of litG) if (!v && groups[g]) bad.push(`groep "${groups[g].name}" bleef donker`);
    H.check(L(`scène ${i} "${sc.name}" (${sc.cycle / 10} s)`), !bad.length,
      bad.length ? bad.join("; ") : `${layers.length} lagen, licht in ${Math.round(100 * litFrames / frames)}% van de beelden, groepen ${used.map(g => groups[g].name).join("/") || "alle leds"}`);
  }));

  // ---- demo's
  progs.forEach((p, i) => H.guard(L(`demo ${i} "${p.name}"`), () => {
    openText(text);
    const bad = [];
    if (!p.ok) bad.push("tekst niet te lezen");
    const strict = H.post("/api/prog/play", {code: p.code});           // strikt, zoals bij opslaan/testen
    if (!strict.ok) bad.push("strikt: " + strict.text);
    openText(text);
    const r = H.post("/api/prog/play?i=" + i);
    if (!r.ok) bad.push(r.status + " " + r.text);
    let lit = 0, black = 0, frames = 0, left = -1;
    if (r.ok) H.run(20, (px, t) => {
      frames++; const s = H.sum(px); lit += s; if (!s) black++;
      if (t % 1000 === 0 && left < 0 && H.status().mode !== MODE_PROG) left = t / 1000;
    });
    if (r.ok && !lit) bad.push("20 s zwart");
    if (left >= 0 && left < 5) bad.push(`al na ${left} s klaar`);
    H.check(L(`demo ${i} "${p.name}" (${p.code.split("\n").length} regels, ${p.code.length} tekens)`), !bad.length,
      bad.length ? bad.join("; ") : `20 s, ${Math.round(100 * black / frames)}% zwarte beelden${left >= 0 ? ", klaar na " + left + " s" : ""}`);
  }));

  // ---- shows
  shows.forEach((sh, i) => H.guard(L(`show ${i} "${sh.name}"`), () => {
    openText(text);
    const items = sh.items.split(",").filter(Boolean).map(x => x.split(":").map(Number));
    const bad = [];
    if (items.length > 64) bad.push(items.length + " onderdelen (max 64)");
    for (const [k] of items) {
      if (k >= 140 && k < 156 && !scenes[k - 140]) bad.push(`scène ${k - 140} bestaat niet`);
      if (k >= 160 && k < 172 && !progs[k - 160]) bad.push(`demo ${k - 160} bestaat niet`);
    }
    const r = H.post("/api/showdef/play?i=" + i);
    if (!r.ok) { H.check(L(`show ${i} "${sh.name}"`), false, r.status + " " + r.text); return; }
    H.run(1);
    const s0 = H.status();
    if (s0.mode !== MODE_SHOW) bad.push("modus " + s0.mode);
    if (s0.show_count !== items.length) bad.push(`show_count ${s0.show_count}, verwacht ${items.length} (ongeldig onderdeel weggelaten?)`);
    for (let k = 1; k <= Math.min(s0.show_count || 0, items.length); k++) {
      H.post("/api/nav?what=show&to=" + k);
      let lit = 0; H.run(3, px => { lit += H.sum(px); });
      if (!lit) bad.push(`onderdeel ${k} (${items[k - 1][0]}) 3 s zwart`);
    }
    H.check(L(`show ${i} "${sh.name}" (${items.length} onderdelen)`), !bad.length, bad.length ? bad.join("; ") : items.map(x => x[0]).join(","));
  }));
}

module.exports = async function content(files) {
  H.setGroup("j. inhoud van de voorbeeldontwerpen");
  for (const f of (files && files.length ? files : exampleFiles()))
    await H.guard(path.basename(f), () => checkDesign(fs.readFileSync(f, "utf8"), path.basename(f, ".txt")));
};
module.exports.checkDesign = checkDesign;

if (require.main === module) (async () => {
  await H.loadSim();
  await module.exports(process.argv.slice(2));
  const fail = H.results.filter(r => !r.ok);
  console.log(`\n${H.results.length - fail.length} PASS, ${fail.length} FAIL`);
  process.exit(fail.length ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
