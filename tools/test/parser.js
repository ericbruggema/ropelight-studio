// f. Demo-tekst: de parser van de webapp (web/blocks.js, parse/print) tegen de firmware (web/sim.wasm).
//    blocks.js is een IIFE met DOM; hij draait hier in een vm-sandbox met een nep-DOM (Proxy die alles slikt).
//    Getest: print(parse(x)) is stabiel, de firmware accepteert wat de app print, de genummerde blokken
//    (pre-order, zoals prog_at) zijn gelijk aan /api/nav/demo, en foute tekst wordt door beide geweigerd.
"use strict";
const fs = require("fs"), path = require("path"), vm = require("vm");
const H = require("./harness");

function loadBlocks(design) {
  const stub = () => {
    const f = function () {};
    const p = new Proxy(f, {
      get: (t, k) => k === Symbol.toPrimitive ? () => "" : k === Symbol.iterator ? function* () {} : k === "length" ? 0 : p,
      set: () => true, apply: () => p, construct: () => p,
    });
    return p;
  };
  const ctx = {document: stub(), console, setTimeout, clearTimeout, setInterval, clearInterval, addEventListener() {}, $: () => null};
  ctx.window = ctx;
  ctx.dz = {groups: design.groups || [], scenes: design.scenes || [], shows: design.shows || [], progs: design.progs || []};
  ctx.favs = [];
  vm.createContext(ctx);
  vm.runInContext(fs.readFileSync(path.join(H.ROOT, "web", "blocks.js"), "utf8"), ctx, {filename: "web/blocks.js"});
  return ctx;
}

// play-blokken van de hoofdstapel met hun pre-order nummer, zoals de firmware ze telt.
// (/api/nav/demo geeft alleen de hoofdstapel; 'ontap' komt daarna en telt hier niet mee)
function playBlocks(prog) {
  const out = []; let num = 0;
  const walk = list => list.forEach(n => {
    const id = num++;
    if (n.t === "play") out.push([id, n.m, Math.round(n.s * 10)]);
    if (n.kids) walk(n.kids);
    if (n.t === "if" && n.els) walk(n.els);
  });
  walk(prog.main);
  return out;
}

module.exports = async function parser() {
  H.setGroup("f. demo-parser web <-> firmware");
  const o = H.open("design.txt", "design_backup.txt");
  let B;
  try { B = loadBlocks(o.design); } catch (e) { H.skip("blocks.js in nep-DOM laden", "lukt niet: " + e.message); return; }
  if (typeof B.progParse !== "function" || typeof B.progPrint !== "function") { H.skip("parser", "progParse/progPrint niet gevonden"); return; }

  const codes = [
    ...(o.design.progs || []).map(p => ["ontwerp: " + p.name, p.code]),
    ...(B.progExamples || []).map(e => ["voorbeeld: " + e[0], e[2]]),
    ["namen + if/else + ontap", "set a 0\ntrans mengen 1\nforever {\n  add a 1\n  if every a 2 {\n    play sneeuw 2\n  } else {\n    play plasma 1,5\n    play vuur 0\n  }\n  together {\n    play vuurrad 3\n    do {\n      wait 1\n      color muts ff0000\n    }\n  }\n  scene 1 5\n}\nontap {\n  play explosie 3\n}"],
  ];
  for (const [label, code] of codes) await H.guard(label, () => {
    const p = B.progParse(code), t = B.progPrint(p), t2 = B.progPrint(B.progParse(t));
    const why = [];
    if (t2 !== t) why.push("print(parse(print(x))) wijkt af");
    const r = H.post("/api/prog/play", {code: t});
    if (!r.ok) why.push(`firmware weigert de geprinte tekst: ${r.status} ${r.text}`);
    else {
      H.run(0.3);
      const fw = (JSON.parse(H.get("/api/nav/demo").text).parts || []).filter(x => x[1] === "anim").map(x => [x[0], x[2], x[3]]);
      const web = playBlocks(p);
      if (JSON.stringify(fw) !== JSON.stringify(web)) why.push(`blokken verschillen: firmware ${JSON.stringify(fw)} / web ${JSON.stringify(web)}`);
    }
    H.check(label, !why.length, why.join("; ") || `${playBlocks(p).length} play-blokken gelijk`);
  });

  const bad = ["play 300 5", "repeat 3 {\n  play 18 5", "wait", "onbekend 3", "play sneeuw", "color 255 zzzzzz", "}"];
  const diff = [];
  for (const code of bad) {
    let webErr = false; try { B.progParse(code); } catch (e) { webErr = true; }
    const fwErr = !H.post("/api/prog/play", {code}).ok;
    if (webErr !== fwErr) diff.push(`${JSON.stringify(code)}: web ${webErr ? "weigert" : "accepteert"}, firmware ${fwErr ? "weigert" : "accepteert"}`);
  }
  H.check(`foute tekst: web en firmware weigeren allebei (${bad.length} gevallen)`, !diff.length, diff.join("; "));
};
