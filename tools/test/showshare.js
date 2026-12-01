// Shows delen: export bundelt demo's (prog=-regels, groepsnummers als namen), import maakt ze aan of
// hergebruikt ze en nummert de sleutels 160+ om; oude exports zonder prog= werken nog; fade tot 10 s.
// Los te draaien: SIM_WASM=... node tools/test/showshare.js
"use strict";
const H = require("./harness");
const PROG_KEY = 160, SCENE_KEY = 140;

const design = () => H.get("/api/design").json();
const keys = sh => sh.items.split(",").filter(Boolean).map(p => +p.split(":")[0]);

module.exports = async function showshare() {
  H.setGroup("shows delen (demo's, fade)");
  let o = H.open("design.txt", "design_backup.txt");
  const progs0 = o.design.progs || [];
  if (progs0.length < 2) { H.skip("show export met demo's", "fixture heeft minder dan 2 demo's"); return; }
  const groups = o.design.groups || [];

  // Show met beide demo's (omgekeerd), een scène en een animatie
  let exp = "";
  await H.guard("export met demo's", () => {
    const r = H.post("/api/showdef", {i: -1, name: "Deeltest", secs: 30, trans: 1, fade: 30,
      items: `${PROG_KEY + 1}:0,${SCENE_KEY}:5,3:0,${PROG_KEY}:12`});
    H.check("show met demo's opslaan", r.ok, r.ok ? "" : r.status + " " + r.text);
    const d = design(), si = d.shows.length - 1;
    H.check("demo-sleutels blijven in de show", keys(d.shows[si]).includes(PROG_KEY) && keys(d.shows[si]).includes(PROG_KEY + 1), d.shows[si].items);
    const e = H.get("/api/showdef/export?i=" + si);
    exp = e.text;
    const lines = exp.split("\n");
    const pl = lines.filter(l => l.startsWith("prog="));
    H.check("export heeft 2 prog=-regels", pl.length === 2, pl.length + " regels");
    H.check("eerste prog= is demo 1 (volgorde van de show)", pl[0] && pl[0].startsWith("prog=" + progs0[1].name + "|"), pl[0]);
    const showL = lines.find(l => l.startsWith("show=")) || "";
    H.check("show-regel: demo-sleutels opnieuw genummerd", showL.endsWith(`|${PROG_KEY}:0,${SCENE_KEY}:5,3:0,${PROG_KEY + 1}:12`), showL);
    H.check("show= staat als laatste", lines.filter(Boolean).pop() === showL, "");
    // numerieke groepsverwijzingen ("color 17 ...") -> naam
    const m = /color (\d+) /.exec(progs0[1].code.replace(/\n/g, ";"));
    if (m && +m[1] < groups.length) {
      const nm = groups[+m[1]].name.replace(/ /g, "_");
      H.check(`groep ${m[1]} wordt '${nm}' in de demotekst`, pl[0].includes(`color ${nm} `), pl[0]);
    } else H.skip("groepsnummer -> naam", "demo 1 heeft geen 'color <nr>'");
    H.check("'color 255' (alle leds) blijft een nummer", !/color 255 /.test(progs0[0].code.replace(/\n/g, ";")) || pl[1].includes("color 255 "), pl[1]);
  });
  if (!exp) return;

  await H.guard("import in ontwerp zonder die demo", () => {
    H.open("design.txt", "design_backup.txt");
    H.req("DELETE", "/api/prog?i=0");                // Kerstverhaal weg; Eerste demo wordt demo 0
    let d = design();
    const nShows = d.shows.length;
    const N = progs0.length;
    H.check("voorbereiding: demo 0 weg", d.progs.length === N - 1 && d.progs[0].name === progs0[1].name, d.progs.map(p => p.name).join(","));
    const r = H.post("/api/showdef/import", exp);
    H.check("import gelukt", r.ok, r.ok ? "" : r.status + " " + r.text);
    d = design();
    H.check("ontbrekende demo aangemaakt, bestaande niet verdubbeld", d.progs.length === N && d.progs[N - 1].name === progs0[0].name,
      d.progs.map(p => p.name).join(","));
    H.check("aangemaakte demo is in orde", d.progs[N - 1] && d.progs[N - 1].ok && d.progs[N - 1].code === progs0[0].code, "");
    const sh = d.shows[nShows];
    H.check("show toegevoegd", sh && sh.name === "Deeltest", sh && sh.name);
    // in de show: eerst demo 1 van het origineel (hier 0), aan het eind demo 0 (hier de nieuwe, N-1)
    const k = sh ? keys(sh) : [];
    H.check("demo-sleutels omgenummerd", k[0] === PROG_KEY && k[k.length - 1] === PROG_KEY + N - 1, sh && sh.items);
    H.check("fade 30 meegekomen", sh && sh.fade === 30, sh && sh.fade);
    const r2 = H.post("/api/showdef/import", exp);
    d = design();
    H.check("tweede import hergebruikt beide demo's", r2.ok && d.progs.length === N, r2.status + ", " + d.progs.length + " demo's");
    // de show speelt de geïmporteerde demo
    H.post("/api/showdef/play?i=" + nShows); H.run(1);
    H.check("geïmporteerde show speelt", H.status().mode === 22, "modus " + H.status().mode);
  });

  await H.guard("oude export zonder prog=", () => {
    H.open("design.txt", "design_backup.txt");
    const old = exp.split("\n").filter(l => !l.startsWith("prog=")).join("\n");
    const n0 = design().progs.length, s0 = design().shows.length;
    const r = H.post("/api/showdef/import", old);
    H.check("oude export importeert", r.ok, r.ok ? "" : r.status + " " + r.text);
    const d = design(), sh = d.shows[s0];
    H.check("geen demo's aangemaakt", d.progs.length === n0, d.progs.length + " demo's");
    H.check("demo-sleutels vallen weg, de rest blijft", sh && keys(sh).every(k => k < PROG_KEY) && keys(sh).length === 2, sh && sh.items);
  });

  await H.guard("demo-limiet", () => {
    H.open("design.txt", "design_backup.txt");
    H.req("DELETE", "/api/prog?i=0");
    while (design().progs.length < 12) {
      const r = H.post("/api/prog", {i: -1, name: "Vul" + design().progs.length, code: "wait 1"});
      if (!r.ok) throw new Error("demo aanmaken: " + r.text);
    }
    const s0 = design().shows.length;
    const r = H.post("/api/showdef/import", exp);
    H.check("vol (12 demo's): import met nieuwe demo geweigerd", r.status === 400 && /demo/.test(r.text), r.status + " " + r.text);
    H.check("bij weigeren niets veranderd", design().shows.length === s0 && design().progs.length === 12, "");
  });

  await H.guard("show-fade tot 10 s", () => {
    H.open("design.txt", "design_backup.txt");
    const s0 = design().shows.length;
    const line = f => `# KerstmanLeds show v1\ngroupnames=\nshow=Fade${f}|60|0|1|${f}|3:0,5:0\n`;
    H.post("/api/showdef/import", line(100));
    H.post("/api/showdef/import", line(250));
    let d = design();
    H.check("import fade 100 (10 s) blijft 100", d.shows[s0] && d.shows[s0].fade === 100, d.shows[s0] && d.shows[s0].fade);
    H.check("import fade 250 begrensd op 100", d.shows[s0 + 1] && d.shows[s0 + 1].fade === 100, d.shows[s0 + 1] && d.shows[s0 + 1].fade);
    // afspelen met een geïmporteerde fade 100: 5 s per onderdeel, via zwart
    H.post("/api/showdef/import", "show=Fadespel|5|0|1|100|3:5,5:5\n");
    H.post("/api/showdef/play?i=" + (s0 + 2));
    H.run(13);                                     // onderdeel 5 s + 8 s van de uitfade (10 s): nog onderdeel 1
    const p13 = H.status().show_pos;
    H.run(9);                                      // t = 22 s: uitfade klaar (15 s), volgende onderdeel
    const p22 = H.status().show_pos;
    H.check("10 s fade: na 8 s fade nog hetzelfde onderdeel, daarna het volgende", p13 === 1 && p22 === 2, `show_pos ${p13} -> ${p22}`);
    // opslaan via /api/showdef (handler in profiles.h)
    H.post("/api/showdef", {i: s0, secs: 60, fade: 100});
    H.post("/api/showdef", {i: s0 + 1, secs: 60, fade: 180});
    d = design();
    H.check("opslaan fade 100 blijft 100", d.shows[s0].fade === 100, d.shows[s0].fade);
    H.check("opslaan fade 180 begrensd op 100", d.shows[s0 + 1].fade === 100, d.shows[s0 + 1].fade);
  });
};

if (require.main === module) {
  (async () => {
    await H.loadSim();
    await module.exports();
    const fail = H.results.filter(r => !r.ok);
    console.log(`\n${H.results.length - fail.length} PASS, ${fail.length} FAIL`);
    process.exit(fail.length ? 1 : 0);
  })().catch(e => { console.error(e); process.exit(1); });
}
