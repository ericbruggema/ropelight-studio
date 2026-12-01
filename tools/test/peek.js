// g. "Even tonen" (peek): iets tijdelijk spelen, daarna terug naar de show op hetzelfde onderdeel.
//    Ook: gewoon iets kiezen maakt het klaar zonder terugzetten; oude demotekst "fav i s" laadt nog (= wacht).
"use strict";
const H = require("./harness");
const MODE_SHOW = 22, DISCO = 43;

module.exports = async function peek() {
  H.setGroup("g. even tonen");
  const o = H.open("design.txt", "design_backup.txt");
  if (!(o.design.shows || []).length) { H.skip("even tonen", "ontwerp zonder show"); return; }

  await H.guard("even tonen met tijd, daarna show bij hetzelfde onderdeel", () => {
    H.open("design.txt", "design_backup.txt");
    H.post("/api/showdef/play?i=0"); H.run(1);
    H.post("/api/nav?what=show&to=3"); H.run(1);
    const s0 = H.status();
    if (!H.check("show staat op onderdeel 3", s0.mode === MODE_SHOW && s0.show_pos === 3, `modus ${s0.mode}, onderdeel ${s0.show_pos}`)) return;
    const left0 = s0.show_left_ms;
    const r = H.post(`/api/mode?m=${DISCO}&peek=2`);
    H.run(0.5);
    const s1 = H.status();
    H.check("speelt even discobal", r.ok && s1.mode === DISCO && s1.peek_left >= 1 && s1.peek_left <= 2,
      `status ${r.status}, modus ${s1.mode}, peek_left ${s1.peek_left}`);
    H.check("status noemt wat terugkomt", s1.peek_pos === 3 && typeof s1.peek_back === "string" && s1.peek_back.length > 0 && !!s1.peek_what,
      `peek_pos ${s1.peek_pos}, peek_back "${s1.peek_back}", peek_what "${s1.peek_what}"`);
    H.run(2.5);
    const s2 = H.status();
    H.check("na de tijd: terug naar de show op onderdeel 3", s2.mode === MODE_SHOW && s2.show_pos === 3 && !("peek_left" in s2),
      `modus ${s2.mode}, onderdeel ${s2.show_pos}, peek_left ${s2.peek_left}`);
    H.check("onderdeel gaat verder met de resterende tijd", s2.show_left_ms > 0 && s2.show_left_ms <= left0 + 200,
      `voor ${left0} ms, na ${s2.show_left_ms} ms`);
  });

  await H.guard("tot ik stop, dan /api/peek/stop", () => {
    H.open("design.txt", "design_backup.txt");
    H.post("/api/showdef/play?i=0"); H.run(1);
    H.post("/api/nav?what=show&to=2"); H.run(1);
    H.post(`/api/mode?m=${DISCO}&peek=0`); H.run(5);
    const s1 = H.status();
    H.check("blijft spelen zonder tijd (peek_left -1)", s1.mode === DISCO && s1.peek_left === -1, `modus ${s1.mode}, peek_left ${s1.peek_left}`);
    H.post("/api/mode?m=18&peek=0"); H.run(0.5);
    const s2 = H.status();
    H.check("tweede keer even: terugkeer blijft de show", s2.mode === 18 && s2.peek_pos === 2, `modus ${s2.mode}, peek_pos ${s2.peek_pos}`);
    const r = H.post("/api/peek/stop"); H.run(0.5);
    const s3 = H.status();
    H.check("stop: terug naar de show op onderdeel 2", r.ok && s3.mode === MODE_SHOW && s3.show_pos === 2 && !("peek_left" in s3),
      `modus ${s3.mode}, onderdeel ${s3.show_pos}`);
  });

  await H.guard("gewoon iets kiezen maakt even tonen klaar", () => {
    H.open("design.txt", "design_backup.txt");
    H.post("/api/showdef/play?i=0"); H.run(1);
    H.post(`/api/mode?m=${DISCO}&peek=2`); H.run(0.5);
    H.post("/api/mode?m=18"); H.run(3);
    const s = H.status();
    H.check("blijft op de gekozen animatie", s.mode === 18 && !("peek_left" in s), `modus ${s.mode}, peek_left ${s.peek_left}`);
  });

  await H.guard("scène even tonen", () => {
    H.open("design.txt", "design_backup.txt");
    if (!(o.design.scenes || []).length) { H.skip("scène even tonen", "geen scènes"); return; }
    H.post("/api/showdef/play?i=0"); H.run(1);
    H.post("/api/scene/play?i=0&peek=1"); H.run(0.3);
    const s1 = H.status();
    H.check("scène speelt even", s1.mode === 51 && s1.peek_left >= 0, `modus ${s1.mode}, peek_left ${s1.peek_left}`);
    H.run(1.5);
    H.check("daarna weer de show", H.status().mode === MODE_SHOW, "modus " + H.status().mode);
  });

  await H.guard("demo even tonen", () => {
    H.open("design.txt", "design_backup.txt");
    H.post("/api/showdef/play?i=0"); H.run(1);
    H.post("/api/nav?what=show&to=4"); H.run(1);
    const r = H.post("/api/prog/play?peek=2&code=" + encodeURIComponent("forever\n  play 43 1\n  play 18 1\nend"));
    H.run(0.5);
    const s1 = H.status();
    H.check("demo speelt even", r.ok && s1.peek_left >= 1 && s1.peek_pos === 4, `status ${r.status}${r.ok ? "" : " " + r.text}, peek_left ${s1.peek_left}, peek_pos ${s1.peek_pos}`);
    H.run(2.5);
    const s2 = H.status();
    H.check("daarna show op onderdeel 4", s2.mode === MODE_SHOW && s2.show_pos === 4, `modus ${s2.mode}, onderdeel ${s2.show_pos}`);
    const r2 = H.post("/api/prog/play?peek=5&code=" + encodeURIComponent("play 43 1"));
    H.run(2);
    const s3 = H.status();
    H.check("demo die eerder klaar is: ook terug naar de show", r2.ok && s3.mode === MODE_SHOW && s3.show_pos === 4 && !("peek_left" in s3),
      `modus ${s3.mode}, onderdeel ${s3.show_pos}, peek_left ${s3.peek_left}`);
  });

  await H.guard("oude demotekst met fav", () => {
    H.open("design.txt", "design_backup.txt");
    const r = H.post("/api/prog/play?code=" + encodeURIComponent("play 18 2\nfav 0 1\nplay 43 2"));
    H.check("fav i s laadt nog (wordt wachten)", r.ok, r.ok ? "" : r.status + " " + r.text);
    H.post("/api/prog/stop");
  });
};
