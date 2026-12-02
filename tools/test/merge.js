// m. Ontwerpen samenvoegen (web/merge.js, mergeProfiles): twee fixtures samen, in de simulatie importeren en
//    openen; aantal leds, groepen met verschoven leds, hoofdgroepen, limieten en delen zonder posities.
"use strict";
const fs = require("fs"), path = require("path"), vm = require("vm");
const H = require("./harness");

let merge = null;
function load() {
  if (merge) return merge;
  globalThis.window = globalThis;
  vm.runInThisContext(fs.readFileSync(path.join(H.ROOT, "web", "merge.js"), "utf8"), {filename: "web/merge.js"});
  merge = globalThis.mergeProfiles;
  return merge;
}
const design = () => H.get("/api/design").json();

module.exports = async function mergeSuite() {
  H.setGroup("m. ontwerpen samenvoegen");
  const mergeProfiles = load();
  const grid = H.fixture("p2.txt"), eric = H.fixture("p1.txt");   // Raster 10x10 (100 leds, 13 groepen), Tekst Eric (192, 5)

  await H.guard("samenvoegen: tekst", () => {
    const r = mergeProfiles([grid, eric], {name: "Samen", layout: "row"});
    H.check("samenvoegen: 292 leds, 20 groepen, geen waarschuwing", r.leds === 292 && r.groups === 20 && !r.warnings.length,
      `${r.leds} leds, ${r.groups} groepen, ${r.warnings.join(" / ")}`);
    const map = (r.text.match(/^map=(.*)$/m) || [])[1] || "";
    H.check("map heeft 4 hex-tekens per led", map.length === 292 * 4, map.length);
    H.check("sim=1 (beide delen sim) en pin van het eerste deel", /^sim=1$/m.test(r.text) && /^pin=5$/m.test(r.text));
    // naast elkaar: alle leds van deel 2 rechts van deel 1
    const maxX1 = Math.max(...r.points.slice(0, 100).map(p => p[0])), minX2 = Math.min(...r.points.slice(100).map(p => p[0]));
    H.check("naast elkaar: deel 2 rechts van deel 1", maxX1 < minX2, `${maxX1} < ${minX2}`);
    const c = mergeProfiles([grid, eric], {layout: "col"});
    const maxY1 = Math.max(...c.points.slice(0, 100).map(p => p[1])), minY2 = Math.min(...c.points.slice(100).map(p => p[1]));
    H.check("onder elkaar: deel 2 onder deel 1", maxY1 < minY2, `${maxY1} < ${minY2}`);
  });

  await H.guard("samenvoegen: in de simulatie", () => {
    const r = mergeProfiles([grid, eric], {name: "Samen", layout: "row"});
    const imp = H.post("/api/profile/import", r.text);
    let list = [];
    try { list = imp.json().list || []; } catch (e) {}
    let fs = true;
    try { fs = imp.json().fs !== false; } catch (e) {}
    // de simulatie heeft geen bestandssysteem (fs:false, lege lijst): dan alleen 200 eisen
    H.check("importeren via /api/profile/import", imp.ok && (!fs || list.some(p => p.name === "Samen" && p.leds === 292)), imp.status + " " + imp.text.slice(0, 200));
    const o = H.Sim.open(r.text, "");
    if (!H.check("ontwerp laadt in de simulatie", !o.error, o.error)) return;
    const d = design();
    H.check("leds en posities", d.leds === 292 && d.have_map, `${d.leds} ${d.have_map}`);
    const g = n => d.groups.find(x => x.name === n) || {};
    H.check("groep per deel", d.groups[0].name === "Raster 10x10" && d.groups[0].leds === "0-99" &&
      d.groups[1].name === "Tekst Eric" && d.groups[1].leds === "100-291", JSON.stringify(d.groups.slice(0, 2)));
    H.check("leds van overgenomen groepen verschoven", g("Tekst Lette E").leds === "100-133,146-152" ||
      d.groups.some(x => /Letter E/.test(x.name) && x.leds === "100-133,146-152"), JSON.stringify(d.groups.map(x => [x.name, x.leds])));
    const rij1 = d.groups[2];
    H.check("groepen van deel 1 houden hun leds", /Rij 1$/.test(rij1.name) && rij1.leds === "0-9", JSON.stringify(rij1));
    const rolE = d.groups.find(x => /Letter E/.test(x.name));
    H.check("rollen en kleur overgenomen", rolE && rolE.color === "ff2020" && /focus/.test(rolE.roles), JSON.stringify(rolE));
    H.check("namen max 16 tekens en uniek", d.groups.every(x => x.name.length <= 16) && new Set(d.groups.map(x => x.name)).size === d.groups.length,
      d.groups.map(x => x.name).join(", "));
    H.check("deelgroepen zijn hoofdgroep van hun groepen", d.groups.slice(2).every(x => x.parent === 0 || x.parent === 1) &&
      d.groups[0].parent === -1 && d.groups[1].parent === -1, JSON.stringify(d.groups.map(x => x.parent)));
  });

  await H.guard("samenvoegen: limieten", () => {
    let err = "";
    try { mergeProfiles([grid, eric], {maxLeds: 250}); } catch (e) { err = e.message; }
    H.check("te veel leds wordt geweigerd", /292/.test(err), err);
    err = "";
    try { mergeProfiles([grid]); } catch (e) { err = e.message; }
    H.check("één deel wordt geweigerd", /minstens 2/.test(err), err);
    const r = mergeProfiles([grid, grid, eric], {name: "Veel"});
    H.check("max 32 groepen: rest valt af met waarschuwing", r.groups === 32 && r.dropped.length === 3 + 13 + 13 + 5 - 32 + 0 &&
      r.warnings.some(w => /Niet overgenomen/.test(w)), `${r.groups} groepen, weg: ${r.dropped.join(", ")}`);
    const o = H.Sim.open(r.text, "");
    const d = !o.error && design();
    H.check("ingekort ontwerp laadt; ingekort deel 3 zonder hoofdgroep", d && d.groups.length === 32 && d.groups[0].name === "Raster 10x10" &&
      d.groups[1].name === "Raster 10x10 2" && d.groups.filter(x => x.name.startsWith("Tekst E ")).every(x => x.parent === -1) && d.groups.every(x => x.parent <= 1),
      o.error || JSON.stringify(d.groups.map(x => [x.name, x.parent])));
  });

  await H.guard("samenvoegen: deel zonder posities", () => {
    const bare = "# KerstmanLeds profiel v1\nname=Los stuk\nleds=20\npin=4\ngroup=Kop||00ff00|0-4\n";
    const r = mergeProfiles([bare, eric], {name: "Met los"});
    H.check("waarschuwing voor deel zonder posities", r.warnings.some(w => /Los stuk/.test(w) && /posities/.test(w)), r.warnings.join(" / "));
    H.check("geen sim=1 als niet alle delen sim zijn; pin van deel 1", !/^sim=/m.test(r.text) && /^pin=4$/m.test(r.text));
    const ys = new Set(r.points.slice(0, 20).map(p => p[1]));
    H.check("deel zonder posities staat als rechte lijn", ys.size === 1, [...ys].join(","));
    const o = H.Sim.open(r.text, "");
    const d = !o.error && design();
    H.check("laadt; deel zonder volledige groepen wordt geen hoofdgroep", d && d.leds === 212 && d.groups[2].leds === "0-4" &&
      d.groups[2].parent === -1 && d.groups.slice(3).every(x => x.parent === 1), o.error || JSON.stringify(d.groups.map(x => [x.name, x.leds, x.parent])));
  });
};
