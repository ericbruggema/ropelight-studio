// Alle tests van RopeLight Studio in één keer, op de WebAssembly-simulatie van de firmware (web/sim.wasm).
//
//   node tools/test_all.js            alles
//   node tools/test_all.js anims text alleen deze onderdelen (anims, demos, shows, scenes, text, parser, peek, ..., slots)
//
// Geen npm-pakketten nodig. Elke test print PASS/FAIL met een reden; aan het eind een samenvatting.
// Exitcode 1 als er iets faalt (zo ziet de GitHub-workflow .github/workflows/test.yml het ook).
"use strict";
const H = require("./test/harness");

const SUITES = {
  anims: require("./test/anims"),
  demos: require("./test/demos"),
  shows: require("./test/shows"),
  scenes: require("./test/scenes"),
  text: require("./test/text"),
  parser: require("./test/parser"),
  peek: require("./test/peek"),
  showshare: require("./test/showshare"),
  groups: require("./test/groups"),
  startup: require("./test/startup"),
  slots: require("./test/slots"),
  merge: require("./test/merge"),
  content: require("./test/content"),
  signs: require("./test/signs"),
  image: require("./test/image"),
  live: require("./test/live"),
};

(async () => {
  const t0 = Date.now();
  const only = process.argv.slice(2);
  for (const k of only) if (!SUITES[k]) { console.error("onbekend onderdeel: " + k + " (kies uit " + Object.keys(SUITES).join(", ") + ")"); process.exit(2); }
  await H.loadSim();
  for (const [name, fn] of Object.entries(SUITES)) {
    if (only.length && !only.includes(name)) continue;
    const t = Date.now();
    try { await fn(); } catch (e) { H.check(name + " (onderdeel)", false, "exception: " + (e && e.stack || e)); }
    console.log(`   (${name}: ${((Date.now() - t) / 1000).toFixed(1)} s)`);
  }
  const fail = H.results.filter(r => !r.ok), skipped = H.results.filter(r => r.skipped);
  console.log("\n================ samenvatting");
  console.log(`${H.results.length - fail.length - skipped.length} PASS, ${fail.length} FAIL, ${skipped.length} SKIP in ${((Date.now() - t0) / 1000).toFixed(1)} s`);
  for (const r of fail) console.log(`FAIL  [${r.group}] ${r.name}  -- ${r.reason}`);
  process.exit(fail.length ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
