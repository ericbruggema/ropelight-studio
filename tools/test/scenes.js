// d. Scènes met een tijdlijn (cycle > 0): /api/nav?what=scene&t=<tienden s> zet scene_pos (promille van de cyclus).
//    Scènes zonder tijdlijn: spelen zonder fout en nav geeft 409.
"use strict";
const H = require("./harness");
const MODE_SCENE = 51;

module.exports = async function scenes() {
  H.setGroup("d. scènes");
  const o = H.open("design.txt", "design_backup.txt");
  const list = o.design.scenes || [];
  H.check("ontwerp heeft scènes met een tijdlijn", list.some(s => s.cycle > 0), list.map(s => `${s.name}:${s.cycle}`).join(", "));
  for (const [i, sc] of list.entries()) await H.guard(`scène ${i} "${sc.name}"`, () => {
    H.open("design.txt", "design_backup.txt");
    const r = H.post("/api/scene/play?i=" + i);
    if (!r.ok) { H.check(`scène ${i} "${sc.name}" start`, false, r.status + " " + r.text); return; }
    let lit = 0; H.run(2, px => { lit += H.sum(px); });
    const s = H.status();
    if (!sc.cycle) {
      const n = H.post("/api/nav?what=scene&t=5");
      H.check(`scène ${i} "${sc.name}" (geen tijdlijn)`, s.play === MODE_SCENE && lit > 0 && n.status === 409,
        `play ${s.play}, licht ${lit > 0}, nav ${n.status}`);
      return;
    }
    const bad = [], seen = [];
    const c = sc.cycle;                                 // tienden van een seconde
    for (const t of [0, Math.floor(c / 4), Math.floor(c / 2), Math.floor(3 * c / 4), c - 1]) {
      const rr = H.post("/api/nav?what=scene&t=" + t); H.Sim.frame(40);
      const pos = H.status().scene_pos, want = t * 1000 / c, tol = 40 / (c * 100) * 1000 + 15;
      seen.push(`t=${t}:${pos}`);
      if (!rr.ok || Math.abs(pos - want) > tol) bad.push(`t=${t}: scene_pos ${pos}, verwacht ~${Math.round(want)} (status ${rr.status})`);
    }
    H.post("/api/nav?what=scene&t=" + (c + 50)); H.Sim.frame(40);
    const pe = H.status().scene_pos;
    if (pe < 900) bad.push(`t voorbij het einde: scene_pos ${pe}, verwacht vlak voor het einde`);
    H.check(`scène ${i} "${sc.name}" (cyclus ${c / 10} s): t= zet scene_pos`, !bad.length && s.play === MODE_SCENE,
      bad.length ? bad.join("; ") : seen.join(" "));
  });
};
