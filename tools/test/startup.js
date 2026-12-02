// h. Bij opstarten (startup.h): na een herstart speelt het gekozen onderdeel van het ontwerp; niets gekozen
//    of het bestaat niet meer: het testpatroon (rood, groen, blauw in blokjes van 10 over alle leds).
//    Herstart = profieltekst opnieuw openen + Sim.boot() (sim_boot: het einde van setup()).
"use strict";
const H = require("./harness");
const MODE_TEST = 254, MODE_PROG = 253, MODE_SHOW = 22, MODE_SCENE = 51, DISCO = 43;

// Het ontwerp zoals het nu is (met "startup=") opnieuw laden en opstarten
function reboot() {
  const o = H.Sim.open(H.Sim.profileText(), H.fixture("design_backup.txt"));
  if (o.error) throw new Error(o.error);
  H.Sim.set({bright: 255, speed: 100});
  if (!H.Sim.boot()) throw new Error("deze sim.wasm kent sim_boot niet (python tools/build_sim.py)");
  return o;
}
// Elke led in blok (i/10)%3 alleen rood / groen / blauw (zwart mag: rol "uit")
function pattern(px) {
  const n = px.length / 3;
  let lit = 0, bad = -1, lastLit = false;
  for (let i = 0; i < n; i++) {
    const c = [px[3 * i], px[3 * i + 1], px[3 * i + 2]];
    if (c[0] + c[1] + c[2] === 0) continue;
    lit++;
    if (i >= n - 10) lastLit = true;
    const b = Math.floor(i / 10) % 3;
    for (let k = 0; k < 3; k++) if ((k === b) !== (c[k] > 0) && bad < 0) bad = i;
  }
  return {n, lit, bad, lastLit, ok: bad < 0 && lit >= n * 0.8 && lastLit};
}
const why = p => `${p.lit}/${p.n} leds aan, fout bij led ${p.bad}, laatste blok ${p.lastLit ? "aan" : "uit"}`;

module.exports = async function startup() {
  H.setGroup("h. bij opstarten");
  const o = H.open("design.txt", "design_backup.txt");
  const d = o.design;

  await H.guard("standaard: testpatroon over alle leds", () => {
    H.open("design.txt", "design_backup.txt");
    H.check("oud ontwerp zonder startup= : niets gekozen", H.status().startup === -1 && d.startup === -1, "startup " + H.status().startup);
    reboot();
    const px = H.run(0.5), s = H.status(), p = pattern(px);
    H.check("na herstart: testpatroon", s.mode === MODE_TEST && s.play === MODE_TEST && s.mode_name === "testpatroon",
      `modus ${s.mode}, play ${s.play}, naam ${s.mode_name}`);
    H.check("rood/groen/blauw in blokjes van 10 over alle leds", p.ok, why(p));
    const p2 = pattern(H.run(3));
    H.check("blijft staan (wordt opnieuw getekend)", p2.ok && H.status().mode === MODE_TEST, why(p2));
  });

  await H.guard("gekozen demo speelt na herstart", () => {
    H.open("design.txt", "design_backup.txt");
    if (!(d.progs || []).length) { H.skip("demo bij opstarten", "ontwerp zonder demo's"); return; }
    const r = H.post("/api/startup?key=160");
    H.check("POST /api/startup?key=160", r.ok && r.json().startup === 160, `status ${r.status} ${r.ok ? "" : r.text}`);
    const inText = /\nstartup=160\n/.test(H.Sim.profileText());
    H.check("staat in het ontwerp (profielregel)", inText, inText ? "" : "geen startup=160");
    reboot(); H.run(1);
    const s = H.status();
    H.check("na herstart speelt demo 0", s.mode === MODE_PROG && s.prog === 0 && s.startup === 160, `modus ${s.mode}, demo ${s.prog}, startup ${s.startup}`);
  });

  await H.guard("show en scène bij opstarten", () => {
    H.open("design.txt", "design_backup.txt");
    if ((d.shows || []).length) {
      H.post("/api/startup?key=180"); reboot(); H.run(1);
      const s = H.status();
      H.check("show 0 na herstart", s.mode === MODE_SHOW && s.show === 0, `modus ${s.mode}, show ${s.show}`);
    }
    if ((d.scenes || []).length > 1) {
      H.post("/api/startup?key=141"); reboot(); H.run(1);
      const s = H.status();
      H.check("scène 1 na herstart", s.mode === MODE_SCENE && s.scene === 1, `modus ${s.mode}, scène ${s.scene}`);
    }
    H.post(`/api/startup?key=${DISCO}`); reboot(); H.run(0.5);
    H.check("animatie na herstart", H.status().mode === DISCO, "modus " + H.status().mode);
  });

  await H.guard("verkeerde sleutels", () => {
    H.open("design.txt", "design_backup.txt");
    const a = H.post("/api/startup?key=120"), b = H.post("/api/startup?key=187"), c = H.post("/api/startup?key=-1");
    H.check("120 (vrij gebied) geeft 400", a.status === 400, "status " + a.status);
    H.check("show die niet bestaat geeft 404", b.status === 404 || (d.shows || []).length === 8, "status " + b.status);
    H.check("-1 = niets", c.ok && H.status().startup === -1, "status " + c.status);
  });

  await H.guard("verwijderd onderdeel: bijgewerkt of testpatroon", () => {
    H.open("design.txt", "design_backup.txt");
    const np = (d.progs || []).length, ns = (d.scenes || []).length;
    if (np >= 2) {
      H.post("/api/startup?key=161");
      H.req("DELETE", "/api/prog?i=0");
      H.check("demo ervoor weg: sleutel schuift mee (161 -> 160)", H.status().startup === 160, "startup " + H.status().startup);
      H.req("DELETE", "/api/prog?i=0");
      H.check("de demo zelf weg: niets gekozen", H.status().startup === -1, "startup " + H.status().startup);
    }
    if (ns >= 2) {
      H.post("/api/startup?key=141");
      H.req("DELETE", "/api/scene?i=0");
      H.check("scène ervoor weg: 141 -> 140", H.status().startup === 140, "startup " + H.status().startup);
    }
    if ((d.shows || []).length) {
      H.post("/api/startup?key=180");
      H.req("DELETE", "/api/showdef?i=0");
      H.check("show weg: niets gekozen", H.status().startup === -1, "startup " + H.status().startup);
    }
    reboot(); H.run(0.5);
    H.check("daarna: testpatroon", H.status().mode === MODE_TEST, "modus " + H.status().mode);
    // ontwerp met een sleutel die (door met de hand bewerken) niet meer bestaat
    const t = H.Sim.profileText().replace(/\nstartup=\d+\n/, "\n") + "startup=171\n";
    const o2 = H.Sim.open(t, H.fixture("design_backup.txt"));
    H.check("ontwerp met startup=171 laadt", !o2.error && o2.design.startup === 171, o2.error || "startup " + o2.design.startup);
    H.Sim.boot(); H.run(0.5);
    H.check("demo 11 bestaat niet: testpatroon", H.status().mode === MODE_TEST, "modus " + H.status().mode);
  });

  await H.guard("even tonen vanaf het testpatroon", () => {
    H.open("design.txt", "design_backup.txt");
    reboot(); H.run(0.5);
    const r = H.post(`/api/mode?m=${DISCO}&peek=1`); H.run(0.4);
    const s1 = H.status();
    H.check("speelt even discobal", r.ok && s1.mode === DISCO && s1.peek_back === "testpatroon", `modus ${s1.mode}, terug "${s1.peek_back}"`);
    const px = H.run(1.5), s2 = H.status(), p = pattern(px);
    H.check("daarna weer het testpatroon", s2.mode === MODE_TEST && !("peek_left" in s2) && p.ok, `modus ${s2.mode}, ${why(p)}`);
  });

  await H.guard("knop testpatroon en iets anders kiezen", () => {
    H.open("design.txt", "design_backup.txt");
    const r = H.post("/api/testpattern"); const p = pattern(H.run(0.5));
    H.check("/api/testpattern: zelfde patroon over alle leds", r.ok && H.status().mode === MODE_TEST && p.ok, why(p));
    H.post("/api/mode?m=18"); H.run(0.5);
    H.check("iets kiezen: testpatroon weg", H.status().mode === 18, "modus " + H.status().mode);
  });
};
