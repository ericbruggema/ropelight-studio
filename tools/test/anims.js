// a. Elke animatie 0..89 (behalve 1 meetpatroon, 22 show, 51 scène) op elk fixture-profiel:
//    afspelen zonder fout, de modus blijft staan en het beeld is niet ~6 s lang helemaal zwart.
"use strict";
const NUM_M = 111;   // = NUM_MODES in KerstmanLeds.ino
const H = require("./harness");

const SKIP = new Set([1, 22, 51]);
const ROLE_MODES = new Set([7, 8, 9, 23]);   // zwaai, wielen, fietsen, hohoho: hebben rollen (groepen) nodig
const SECS = 6;

module.exports = async function anims() {
  H.setGroup("a. animaties op elk profiel");
  const profiles = require("fs").readdirSync(H.FIX).filter(f => /^p\d+\.txt$/.test(f)).sort();
  for (const prof of profiles) {
    let o;
    try { o = H.open(prof, "backup.txt"); } catch (e) { H.check(prof + " openen", false, e.message); continue; }
    const roles = o.design && o.design.roles_present;
    const hasRoles = Array.isArray(roles) ? roles.length > 0 : !!roles;
    const bad = [], blackAllowed = [], still = [];
    for (let m = 0; m < NUM_M; m++) {
      if (SKIP.has(m)) continue;
      try {
        await H.Sim.play({mode: m});
        let lit = 0, frames = new Set();
        H.run(SECS, (px, t) => { lit += H.sum(px); if (t % 1000 === 0) frames.add(H.hash(px)); });
        const st = H.status();
        if (st.mode !== m) { bad.push(`${m}: modus werd ${st.mode}`); continue; }
        if (lit === 0) {
          if (ROLE_MODES.has(m) && !hasRoles) blackAllowed.push(m);
          else bad.push(`${m}: ${SECS} s helemaal zwart`);
        } else if (frames.size < 2 && m !== 6) still.push(m);
      } catch (e) { bad.push(`${m}: exception ${e.message}`); }
    }
    const info = [o.name + ", " + o.leds + " leds"];
    if (blackAllowed.length) info.push("zwart toegestaan (geen rollen): " + blackAllowed.join(","));
    if (still.length) info.push("stilstaand beeld: " + still.join(","));
    H.check(`${prof}: ${NUM_M - SKIP.size} animaties`, !bad.length, bad.length ? bad.join("; ") : info.join(" | "));
  }
};
