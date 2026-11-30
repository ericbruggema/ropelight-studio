// c. Shows: /api/nav?what=show met d=1 / d=-1 / to=N verplaatst show_pos (1..show_count) zoals verwacht.
"use strict";
const H = require("./harness");
const MODE_SHOW = 22;

module.exports = async function shows() {
  H.setGroup("c. shows");
  const o = H.open("design.txt", "design_backup.txt");
  const nav = q => H.post("/api/nav?what=show&" + q);
  const none = nav("d=1");
  H.check("nav zonder show geeft 409", none.status === 409, "status " + none.status);

  for (const [i, sh] of (o.design.shows || []).entries()) await H.guard(`show ${i} "${sh.name}"`, () => {
    H.open("design.txt", "design_backup.txt");
    const r = H.post("/api/showdef/play?i=" + i);
    if (!H.check(`show ${i} "${sh.name}" start`, r.ok, r.ok ? "" : r.status + " " + r.text)) return;
    H.run(2);
    const s0 = H.status(), n = s0.show_count;
    H.check("show speelt (modus 22, show_count > 1)", s0.mode === MODE_SHOW && n > 1, `modus ${s0.mode}, show ${s0.show_pos}/${n}`);
    if (n < 2) return;
    const pos = () => H.status().show_pos;
    const p0 = pos();
    nav("d=1"); H.run(1); const p1 = pos();
    nav("d=1"); H.run(1); const p2 = pos();
    H.check("volgende verandert show_pos", p1 !== p0 && p2 !== p1, `${p0} -> ${p1} -> ${p2}`);
    nav("d=-1"); H.run(1); const p3 = pos();
    H.check("vorige gaat terug naar het vorige onderdeel", p3 === p1, `${p2} -> ${p3}, verwacht ${p1}`);
    const bad = [];
    for (const to of [1, 5, Math.ceil(n / 2), n]) {
      const rr = nav("to=" + to); H.run(0.5);
      if (!rr.ok || pos() !== to) bad.push(`to=${to}: status ${rr.status}, show_pos ${pos()}`);
    }
    H.check(`naar onderdeel 1, 5, ${Math.ceil(n / 2)}, ${n}`, !bad.length, bad.join("; "));
    nav("to=" + (n + 10)); H.run(0.5);
    const pb = pos();
    H.check("to voorbij het einde blijft binnen 1..show_count", pb >= 1 && pb <= n, `show_pos ${pb} van ${n}`);
    H.run(20);
    H.check("show speelt na 20 s nog", H.status().mode === MODE_SHOW, "modus " + H.status().mode);
  });
};
