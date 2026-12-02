// n. Live-knoppen (live.h): flitsen, zwart en de crossfader, in de pixels en in de status.
"use strict";
const H = require("./harness");
const MODE_SCENE = 51, MODE_SHOW = 22, RAINBOW = 2, COLORS = 6;

const allIs = (px, v) => px.every(x => x === v);

module.exports = async function live() {
  H.setGroup("n. live-knoppen");
  const o = H.open("design.txt", "design_backup.txt");
  const nScenes = (o.design.scenes || []).length, nShows = (o.design.shows || []).length;

  await H.guard("flitsen: wit in het ritme, status, vanzelf uit na 10 s", () => {
    H.open("design.txt", "design_backup.txt");
    H.post("/api/mode?m=" + COLORS); H.run(1);
    const s0 = H.status();
    H.check("zonder knoppen: flash/blackout uit, geen crossfade", s0.flash === false && s0.blackout === false && s0.xf_mix === -1,
      `flash ${s0.flash}, blackout ${s0.blackout}, xf_mix ${s0.xf_mix}`);
    const r = H.post("/api/live?flash=1&hz=5");
    let white = 0, other = 0;
    H.run(2, px => { if (allIs(px, 255)) white++; else other++; });
    const s1 = H.status();
    H.check("flash=1&hz=5: afwisselend helemaal wit en het gewone beeld", r.ok && white > 10 && other > 10 && s1.flash === true && s1.flash_hz === 5,
      `status ${r.status}, wit ${white}, anders ${other}, flash ${s1.flash}, hz ${s1.flash_hz}`);
    H.run(11);
    const s2 = H.status();
    let w2 = 0; H.run(1, px => { if (allIs(px, 255)) w2++; });
    H.check("zonder nieuw verzoek na 10 s vanzelf uit", s2.flash === false && w2 === 0, `flash ${s2.flash}, witte beelden ${w2}`);
    H.post("/api/live?flash=1"); H.run(0.5); H.post("/api/live?flash=0");
    let w3 = 0; H.run(1, px => { if (allIs(px, 255)) w3++; });
    H.check("flash=0 zet het meteen uit", H.status().flash === false && w3 === 0, `witte beelden ${w3}`);
  });

  await H.guard("zwart: alles uit, blijft bij een andere keuze, animatie loopt door", () => {
    H.open("design.txt", "design_backup.txt");
    H.post("/api/mode?m=" + RAINBOW); H.run(1);
    const before = H.sum(H.Sim.frame(40));
    H.post("/api/live?blackout=1");
    const px = H.Sim.frame(40);
    H.check("blackout=1: alle leds zwart, status blackout", before > 0 && H.sum(px) === 0 && H.status().blackout === true,
      `licht voor ${before}, na ${H.sum(px)}`);
    H.post("/api/mode?m=" + COLORS); let lit = 0; H.run(1, p => { lit += H.sum(p); });
    const s = H.status();
    H.check("andere animatie gekozen: blijft zwart", s.mode === COLORS && s.blackout === true && lit === 0, `modus ${s.mode}, licht ${lit}`);
    H.post("/api/live?flash=1"); let w = 0; H.run(1, p => { if (allIs(p, 255)) w++; }); H.post("/api/live?flash=0");
    H.check("flitsen werkt ook over zwart", w > 0, `witte beelden ${w}`);
    H.post("/api/live?blackout=t");
    const after = H.sum(H.Sim.frame(40));
    H.check("blackout=t schakelt om: weer licht", H.status().blackout === false && after > 0, `licht ${after}`);
  });

  await H.guard("crossfader: mengen, helemaal naar B, terug naar A", () => {
    if (!nScenes) { H.skip("crossfader", "ontwerp zonder scène"); return; }
    H.open("design.txt", "design_backup.txt");
    H.post("/api/scene/play?i=0"); H.run(1);
    const a = H.Sim.frame(40).slice();
    const r = H.post(`/api/xfade?to=${RAINBOW}&mix=128`);
    const s1 = H.status();
    H.check("start: B speelt, status xf_mix/xf_to", r.ok && s1.play === RAINBOW && s1.xf_mix === 128 && s1.xf_to === RAINBOW,
      `status ${r.status} ${r.text && r.text.slice(0, 60)}, play ${s1.play}, xf_mix ${s1.xf_mix}, xf_to ${s1.xf_to}`);
    H.run(0.5);
    // Zelfde moment (frame(0)): uitkomst = A * (255 - m) + B * m, dus lineair in m
    const at = m => { H.post(`/api/xfade?mix=${m}`); return H.Sim.frame(0).slice(); };
    const p1 = at(1), p64 = at(64), p128 = at(128), p192 = at(192);
    let lin = 0, nearA = 0;
    for (let i = 0; i < p128.length; i++) {
      lin = Math.max(lin, Math.abs(p128[i] - (p64[i] + p192[i]) / 2));
      nearA = Math.max(nearA, Math.abs(p1[i] - a[i]));
    }
    H.check("mengen is lineair in mix (A vast, B live)", lin <= 2, `grootste afwijking ${lin}`);
    H.check("mix=1 is (bijna) het vastgehouden beeld van A", nearA <= 3, `grootste afwijking ${nearA}`);
    H.post("/api/xfade?mix=255"); H.Sim.frame(40);
    const s2 = H.status();
    H.check("mix=255: B is de nieuwe keuze, crossfade klaar", s2.mode === RAINBOW && s2.xf_mix === -1 && s2.xf_to === -1 && !("peek_left" in s2),
      `modus ${s2.mode}, xf_mix ${s2.xf_mix}, peek_left ${s2.peek_left}`);

    H.post("/api/scene/play?i=0"); H.run(1);
    H.post(`/api/xfade?to=${RAINBOW}&mix=100`); H.run(0.5);
    H.post("/api/xfade?mix=0"); H.Sim.frame(40);
    const s3 = H.status();
    H.check("mix=0: terug naar A (scène 0)", s3.mode === MODE_SCENE && s3.scene === 0 && s3.xf_mix === -1, `modus ${s3.mode}, scène ${s3.scene}, xf_mix ${s3.xf_mix}`);

    H.post(`/api/xfade?to=${RAINBOW}&mix=100`); H.run(0.2);
    H.post("/api/mode?m=" + COLORS); H.Sim.frame(40);
    const s4 = H.status();
    H.check("iets anders gekozen tijdens het mengen: crossfade stopt", s4.mode === COLORS && s4.xf_mix === -1, `modus ${s4.mode}, xf_mix ${s4.xf_mix}`);

    H.post(`/api/xfade?to=${RAINBOW}&mix=100`); H.run(61);
    const s5 = H.status();
    H.check("60 s niets: naar de dichtstbijzijnde kant (A)", s5.mode === COLORS && s5.xf_mix === -1, `modus ${s5.mode}, xf_mix ${s5.xf_mix}`);

    const bad = H.post("/api/xfade?to=139&mix=100");
    H.check("onbekende sleutel: 404", bad.status === 404, `status ${bad.status}`);
  });

  await H.guard("crossfader naar een show en een scène", () => {
    H.open("design.txt", "design_backup.txt");
    H.post("/api/mode?m=" + COLORS); H.run(1);
    if (nShows) {
      H.post("/api/xfade?to=180&mix=50"); H.run(1); H.post("/api/xfade?mix=255"); H.run(0.5);
      const s = H.status();
      H.check("show 0 via de crossfader", s.mode === MODE_SHOW && s.show === 0 && s.xf_mix === -1, `modus ${s.mode}, show ${s.show}`);
    } else H.skip("show via de crossfader", "ontwerp zonder show");
    if (nScenes) {
      H.post("/api/xfade?to=140&mix=255"); H.run(0.5);
      const s = H.status();
      H.check("meteen mix=255: scène 0 speelt zonder mengen", s.mode === MODE_SCENE && s.scene === 0 && s.xf_mix === -1, `modus ${s.mode}, scène ${s.scene}`);
    }
  });
};
