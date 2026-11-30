// b. Demo's: elke demo uit het fixture-ontwerp speelt 60 s (forever-demo's blijven in modus 253, eindige
//    demo's mogen klaar zijn en geven dan de vorige modus terug), plus /api/nav voor demo's:
//    volgende/vorige/naar blok, een blok van 0 s wordt overgeslagen, to=300 geeft 400.
"use strict";
const H = require("./harness");
const MODE_PROG = 253;
const at = () => JSON.stringify(H.status().prog_at || []);

module.exports = async function demos() {
  H.setGroup("b. demo's");
  const o = H.open("design.txt", "design_backup.txt");
  const progs = (o.design.progs || []);
  H.check("ontwerp heeft demo's", progs.length > 0, progs.length + " demo's");

  // ---- elke demo 60 s
  for (const [i, p] of progs.entries()) await H.guard(`demo ${i} "${p.name}" 60 s`, () => {
    H.open("design.txt", "design_backup.txt");
    const before = H.status().mode;
    const r = H.post("/api/prog/play?i=" + i);
    if (!H.check(`demo ${i} "${p.name}" start`, r.ok, r.ok ? "" : r.status + " " + r.text)) return;
    const forever = /\bforever\b/.test(p.code || "");
    let lit = 0, leftAt = -1, endMode = -1;
    H.run(60, (px, t) => {
      lit += H.sum(px);
      if (t % 1000 === 0 && leftAt < 0) { const s = H.status(); if (s.mode !== MODE_PROG) { leftAt = t / 1000; endMode = s.mode; } }
    });
    let ok = lit > 0, why = lit > 0 ? "" : "60 s zwart";
    if (leftAt >= 0 && forever) { ok = false; why = `forever-demo verliet modus 253 na ${leftAt} s (modus ${endMode})`; }
    else if (leftAt >= 0 && endMode !== before) { ok = false; why = `na afloop modus ${endMode}, verwacht de vorige (${before})`; }
    else if (leftAt >= 0) why = `eindige demo klaar na ~${leftAt} s, terug naar modus ${endMode}`;
    else why = "speelt nog na 60 s";
    H.check(`demo ${i} "${p.name}" 60 s`, ok, why);
  });

  // ---- navigeren
  await H.guard("demo nav", () => {
    const o2 = H.open("design.txt", "design_backup.txt");
    const nav = (q) => H.post("/api/nav?what=demo&" + q);
    const noDemo = nav("d=1");
    H.check("nav zonder demo geeft 409", noDemo.status === 409, "status " + noDemo.status);
    const P = o2.design.progs;
    let di = P.findIndex(p => p.name === "Kerstman en co");
    if (di < 0) di = 0;
    H.post("/api/prog/play?i=" + di); H.run(2);
    const parts = JSON.parse(H.get("/api/nav/demo").text).parts || [];
    const anims = parts.filter(p => p[1] === "anim");
    H.check(`demo "${P[di].name}": /api/nav/demo geeft blokken`, anims.length >= 3, anims.length + " animatieblokken");
    const seq = [at()];
    for (let k = 0; k < 3; k++) { const r = nav("d=1"); H.run(1); seq.push(at()); if (!r.ok) H.check("nav volgende", false, r.status + " " + r.text); }
    H.check("volgende (3x) gaat telkens naar een ander blok", seq.every((s, k) => !k || s !== seq[k - 1]), seq.join(" -> "));
    nav("d=-1"); H.run(1); const b1 = at();
    nav("d=-1"); H.run(1); const b2 = at();
    H.check("vorige (2x) loopt dezelfde weg terug", b1 === seq[2] && b2 === seq[1], `${seq[3]} -> ${b1} -> ${b2}, verwacht ${seq[2]} -> ${seq[1]}`);
    const bad = [];
    for (const [idx, , mode, dur] of anims) {
      if (!(dur > 0)) continue;
      const r = nav("to=" + idx); H.Sim.frame(40);
      const s = H.status();
      if (!r.ok || !(s.prog_at || []).includes(idx) || s.play !== mode) bad.push(`blok ${idx}: status ${r.status}, prog_at ${JSON.stringify(s.prog_at)}, play ${s.play} (verwacht ${mode})`);
    }
    H.check(`naar elk animatieblok (${anims.length})`, !bad.length, bad.join("; "));
    H.run(25);
    H.check("25 s na navigeren speelt de demo nog", H.status().mode === MODE_PROG, "modus " + H.status().mode);
    const r300 = nav("to=300");
    H.check("to=300 geeft 400", r300.status === 400, r300.status + " " + r300.text);
  });

  // ---- blok van 0 s: naar dat blok springen landt op het volgende blok
  await H.guard("blok van 0 s", () => {
    H.open("design.txt", "design_backup.txt");
    const code = "forever {\n play sneeuw 5\n play vuur 0\n play plasma 5\n play pacman 5\n}";
    const r = H.post("/api/prog/play", {code});
    if (!H.check("testdemo met 0-s-blok start", r.ok, r.ok ? "" : r.status + " " + r.text)) return;
    H.run(0.5);
    const parts = JSON.parse(H.get("/api/nav/demo").text).parts || [];
    const k = parts.findIndex(p => p[2] === 24), vuur = parts[k], next = parts[k + 1];
    if (!H.check("0-s-blok staat in de blokkenlijst", vuur && vuur[3] === 0 && next, JSON.stringify(parts))) return;
    H.post("/api/nav?what=demo&to=" + vuur[0]); H.Sim.frame(40);
    const s = H.status();
    H.check("naar 0-s-blok landt op het volgende blok", (s.prog_at || []).includes(next[0]) && s.play === next[2],
      `prog_at ${JSON.stringify(s.prog_at)}, play ${s.play}; verwacht blok ${next[0]} (animatie ${next[2]})`);
  });
};
