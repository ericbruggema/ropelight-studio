// e. Tekstscroller (animatie 89): /api/text GET/POST, vervangers zonder crash, stil-modus wisselt elke ~4 s,
//    en tekst opslaan tijdens een show zet de show niet terug.
"use strict";
const H = require("./harness");
const M = 89;
const setText = t => H.post("/api/text?t=" + encodeURIComponent(t));
const getText = () => JSON.parse(H.get("/api/text").text);
const opt = (k, v) => H.post(`/api/opts?m=${M}&k=${k}&v=${v}`);

module.exports = async function text() {
  H.setGroup("e. tekstscroller (89)");
  H.open("design.txt", "design_backup.txt");

  // ---- round-trip
  await H.guard("GET/POST /api/text", () => {
    const g = getText();
    H.check("GET /api/text geeft {txt, max}", typeof g.txt === "string" && g.max > 0, JSON.stringify(g));
    const bad = [];
    for (const s of ["Hallo", 'Hij zei "ho ho"', "a\\b", "Café 5° €", "een|twee|drie", "%tijd% %kerst% %ster%", ""]) {
      const r = setText(s), back = getText().txt;
      if (!r.ok || back !== s) bad.push(`${JSON.stringify(s)} -> ${JSON.stringify(back)} (status ${r.status})`);
    }
    const f = H.post("/api/text", "t=" + encodeURIComponent("via formulier"), true);
    if (!f.ok || getText().txt !== "via formulier") bad.push("POST als formulier: " + JSON.stringify(getText().txt));
    H.check("tekst komt ongewijzigd terug (ook \" \\ UTF-8 | en leeg)", !bad.length, bad.join("; "));
    const max = g.max;
    setText("x".repeat(max + 40));
    const n = getText().txt.length;
    H.check(`te lange tekst wordt afgekapt op ${max}`, n === max, "lengte " + n);
  });

  // ---- vervangers in alle stijlen, op een paar profielen
  for (const prof of ["design.txt", "p1.txt", "p2.txt", "p4.txt"]) await H.guard(`vervangers op ${prof}`, async () => {
    H.open(prof, prof === "design.txt" ? "design_backup.txt" : "backup.txt");
    setText("%dag% %tijd%|%datum% %maand% %jaar%|kerst: %kerst% nj: %nieuwjaar%|%naam% %hart%%ster%%boom% Café|%onbekend% 100%");
    const bad = [];
    const combos = [];
    for (let mv = 0; mv < 3; mv++) for (let sz = 0; sz < 5; sz++) combos.push([mv, sz, (mv + sz) % 4, sz % 4]);
    for (const [mv, sz, st, col] of combos) {
      const what = `beweging ${mv} grootte ${sz} stijl ${st} kleur ${col}`;
      opt(1, mv); opt(2, sz); opt(3, st); opt(4, col);
      try { await H.Sim.play({mode: M}); } catch (e) { bad.push(`${what}: ${e.message}`); continue; }
      let lit = 0; H.run(3, px => { lit += H.sum(px); });
      const s = H.status();
      if (s.mode !== M) bad.push(`${what}: modus ${s.mode}`);
      else if (!lit) bad.push(`${what}: 3 s zwart`);
    }
    H.check(`${prof}: vervangers in ${combos.length} combinaties beweging/grootte/stijl/kleur`, !bad.length, bad.join("; "));
  });

  // ---- stil in het midden: elke ~4 s het volgende stuk
  await H.guard("stil-modus wisselt", async () => {
    H.open("design.txt", "design_backup.txt");
    setText("AB|CD|EF");
    opt(1, 2); opt(2, 2);
    await H.Sim.play({mode: M});
    let prev = "", changes = [];
    H.run(14, (px, t) => { const h = H.hash(px); if (t > 0 && h !== prev) changes.push(t / 1000); prev = h; });
    const gaps = changes.map((c, k) => c - (k ? changes[k - 1] : 0));
    H.check("stil in het midden: elke ~4 s een ander stuk", changes.length === 3 && gaps.every(g => g > 3.5 && g < 4.6),
      "wissels op " + changes.map(c => c.toFixed(2)).join(", ") + " s");
  });

  // ---- tekst opslaan tijdens een show
  await H.guard("tekst opslaan tijdens show", () => {
    H.open("design.txt", "design_backup.txt");
    H.post("/api/showdef/play?i=0"); H.run(2);
    H.post("/api/nav?what=show&to=7"); H.run(1);
    const a = H.status();
    setText("hallo"); H.run(0.5);
    const b = H.status();
    H.check("tekst opslaan tijdens een show houdt show_pos", b.mode === 22 && a.show_pos === b.show_pos && a.play === b.play,
      `voor: pos ${a.show_pos} play ${a.play}; na: modus ${b.mode} pos ${b.show_pos} play ${b.play}`);
  });
};
