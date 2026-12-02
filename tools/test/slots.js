// i. Tijdvakken (Maken -> Wanneer): werken zodra de klok bekend is, ook als het tijdschema
//    ("Alleen aan tussen", Instellingen -> Klok) uit staat. Schema aan en buiten de tijden: alles uit,
//    ook geen tijdvak. Zelf iets kiezen tijdens een tijdvak blijft staan tot het tijdvak voorbij is;
//    daarna komt de vorige keuze terug (ook het testpatroon van "bij opstarten").
//    De klok wordt verzet met Sim.timeOffsetMs; Sim.noClock = true speelt "klok nog niet bekend" na.
"use strict";
const H = require("./harness");
const MODE_TEST = 254, MODE_PROG = 253, MODE_SHOW = 22, DISCO = 43;

// Lokale tijd van de simulatie op vandaag hh:mm:ss zetten
function at(h, m, s = 30) {
  const d = new Date(); d.setHours(h, m, s, 0);
  H.Sim.timeOffsetMs = d.getTime() - Date.now();
}
const sched = (on, start = "08:00", end = "09:00") => H.post(`/api/schedule?on=${on ? 1 : 0}&start=${start}&end=${end}`);
function setup(slots) {
  H.Sim.noClock = false; at(12, 1);
  H.open("design.txt", "design_backup.txt");
  sched(false);
  const r = H.post("/api/slots?slots=" + encodeURIComponent(slots));
  if (!r.ok) throw new Error("/api/slots: " + r.status + " " + r.text);
}
const st = s => `modus ${s.mode}, slot ${s.slot}, show ${s.show}, slapen ${s.sleeping}, time_ok ${s.time_ok}`;

module.exports = async function slots() {
  H.setGroup("i. tijdvakken");
  const o = H.open("design.txt", "design_backup.txt");
  const d = o.design;
  if (!(d.shows || []).length) { H.skip("tijdvakken", "ontwerp zonder shows"); return; }

  try {
    await H.guard("klok nog niet bekend: geen tijdvak, time_ok false", () => {
      setup("12:00-12:05-0");
      H.post("/api/mode?m=" + DISCO);
      H.Sim.noClock = true; H.run(2);
      let s = H.status();
      H.check("time_ok false, geen tijdvak", s.time_ok === false && s.slot === -1 && s.mode === DISCO, st(s));
      H.Sim.noClock = false; H.run(2);
      s = H.status();
      H.check("klok bekend: tijdvak start (time_ok true)", s.time_ok === true && s.slot === 0 && s.mode === MODE_SHOW && s.show === 0, st(s));
    });

    await H.guard("schema uit: tijdvak speelt, daarna vorige keuze terug", () => {
      setup("12:00-12:05-0");
      at(11, 59); H.post("/api/mode?m=" + DISCO); H.run(2);
      let s = H.status();
      H.check("voor het tijdvak: eigen keuze", s.sched === false && s.slot === -1 && s.mode === DISCO, st(s));
      at(12, 1); H.run(2);
      s = H.status();
      H.check("tijdens het tijdvak: show 0 (schema uit)", s.sched === false && s.slot === 0 && s.mode === MODE_SHOW && s.show === 0, st(s));
      H.check("tijdens het tijdvak: leds aan", H.sum(H.run(1)) > 0, "alles zwart");
      at(12, 6); H.run(2);
      s = H.status();
      H.check("na het tijdvak: disco terug", s.slot === -1 && s.mode === DISCO, st(s));
    });

    await H.guard("tijdvak met een demo (p0), schema uit", () => {
      if (!(d.progs || []).length) { H.skip("demo-tijdvak", "ontwerp zonder demo's"); return; }
      setup("12:00-12:05-p0");
      H.run(2);
      const s = H.status();
      H.check("demo 0 speelt", s.slot === 0 && s.mode === MODE_PROG && s.prog === 0, st(s) + `, demo ${s.prog}`);
    });

    await H.guard("schema aan en buiten de tijden: uit wint", () => {
      setup("12:00-12:05-0");
      H.post("/api/mode?m=" + DISCO);
      sched(true, "08:00", "09:00"); H.run(2);
      let s = H.status();
      H.check("geen tijdvak, slapen", s.sleeping === true && s.slot === -1, st(s));
      H.check("leds uit", H.sum(H.run(1)) === 0, "leds aan");
      sched(true, "11:00", "13:00"); H.run(2);
      s = H.status();
      H.check("binnen de tijden: tijdvak speelt", s.sleeping === false && s.slot === 0 && s.mode === MODE_SHOW, st(s));
    });

    await H.guard("zelf gekozen tijdens het tijdvak blijft staan", () => {
      setup("12:00-12:05-0");
      at(11, 59); H.post("/api/mode?m=6"); H.run(2);
      at(12, 1); H.run(2);
      H.post("/api/mode?m=" + DISCO); H.run(3);
      let s = H.status();
      H.check("eigen keuze wint tijdens het tijdvak", s.slot === 0 && s.mode === DISCO, st(s));
      at(12, 6); H.run(2);
      s = H.status();
      H.check("na het tijdvak blijft de eigen keuze", s.slot === -1 && s.mode === DISCO, st(s));
    });

    await H.guard("bij opstarten (testpatroon) en tijdvak", () => {
      setup("12:00-12:05-0");
      at(12, 1);
      const r = H.Sim.open(H.Sim.profileText(), H.fixture("design_backup.txt"));
      if (r.error) throw new Error(r.error);
      H.Sim.set({bright: 255, speed: 100});
      if (!H.Sim.boot()) { H.skip("opstarten", "sim.wasm zonder sim_boot"); return; }
      H.run(2);
      let s = H.status();
      H.check("na herstart binnen het tijdvak: show", s.slot === 0 && s.mode === MODE_SHOW, st(s));
      at(12, 6); H.run(2);
      s = H.status();
      H.check("na het tijdvak: testpatroon terug", s.slot === -1 && s.mode === MODE_TEST, st(s));
    });
  } finally {
    H.Sim.noClock = false; H.Sim.timeOffsetMs = 0;
    sched(false);
    H.post("/api/slots?slots=");
  }
};
