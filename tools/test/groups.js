// g. Groepen: nesten (één niveau, ouder = onderdelen samen), verwijderen/verplaatsen past
//    verwijzingen aan (ouder-nummers en groepnummers in demo's), en oude profielen zonder
//    het 5e veld (valt onder) laden nog.
"use strict";
const H = require("./harness");

const BASE = `# KerstmanLeds profiel v1
name=Groeptest
leds=60
pin=5
group=Links||ff0000|0-9
group=Rechts||00ff00|10-19
group=Arm||0000ff|20-29
group=Been||-|30-39
prog=Demo|color 1 ff0000;uncolor 2;fx 3 3 00ff00;play 6 5 g=1;color Arm 0000ff;play 6 5 g=alle
`;

function openText(text) {
  const o = H.Sim.open(text, "");
  if (o.error) throw new Error(o.error);
  return o;
}
const design = () => H.get("/api/design").json();
const progLine = () => (H.Sim.profileText().split("\n").find(l => l.startsWith("prog=")) || "");
const groupLines = () => H.Sim.profileText().split("\n").filter(l => l.startsWith("group="));

module.exports = async function groups() {
  H.setGroup("g. groepen");

  await H.guard("oud profiel zonder 'valt onder' laadt", () => {
    openText(BASE);
    const d = design();
    H.check("oud profiel zonder 'valt onder' laadt", d.groups.length === 4 && d.groups.every(g => g.parent === -1),
      JSON.stringify(d.groups.map(g => [g.name, g.parent])));
    H.check("zonder ouders: regels houden 4 velden", groupLines().every(l => l.split("|").length === 4), groupLines().join(" / "));
  });

  await H.guard("ouder = onderdelen samen", () => {
    openText(BASE);
    let r = H.post("/api/group?i=0&parent=3");          // Links valt onder Been
    r = H.post("/api/group?i=1&parent=3");              // Rechts valt onder Been
    let d = design();
    H.check("ouder krijgt de leds van de onderdelen", d.groups[3].leds === "0-19" && d.groups[3].n === 20 &&
      d.groups[0].parent === 3 && d.groups[1].parent === 3, JSON.stringify(d.groups[3]));
    const gl = groupLines();
    H.check("profielregel heeft 5e veld", gl[0].endsWith("|3") && gl[1].endsWith("|3") && gl[3].split("|").length === 4, gl.join(" / "));
    r = H.post("/api/group?i=0&leds=0-4");
    d = design();
    H.check("onderdeel wijzigen: ouder rekent mee", d.groups[3].leds === "0-4,10-19", d.groups[3].leds);
    r = H.post("/api/group?i=3&leds=50-59");
    H.check("leds van een ouder zelf zetten wordt genegeerd", design().groups[3].leds === "0-4,10-19", design().groups[3].leds);
    r = H.post("/api/group?i=3&parent=2");
    H.check("ouder kan zelf nergens onder vallen", r.status === 400, r.status + " " + r.text);
    r = H.post("/api/group?i=2&parent=0");
    H.check("onder een onderdeel vallen kan niet", r.status === 400, r.status + " " + r.text);
    r = H.post("/api/group?i=2&parent=2");
    H.check("onder zichzelf vallen kan niet", r.status === 400, r.status + " " + r.text);
    // opnieuw laden uit de tekst: ouder blijft
    const txt = H.Sim.profileText();
    openText(txt);
    d = design();
    H.check("opnieuw laden: ouder en leds blijven", d.groups[0].parent === 3 && d.groups[3].leds === "0-4,10-19", JSON.stringify(d.groups));
    // kapotte 5e velden: naar zichzelf, ketting -> genegeerd
    openText(BASE.replace("group=Links||ff0000|0-9", "group=Links||ff0000|0-9|0").replace("group=Arm||0000ff|20-29", "group=Arm||0000ff|20-29|0")
      .replace("group=Been||-|30-39", "group=Been||-|30-39|2"));
    d = design();
    H.check("ongeldige ouders worden genegeerd", d.groups[0].parent === -1 && d.groups[2].parent === 0 && d.groups[3].parent === -1,
      JSON.stringify(d.groups.map(g => g.parent)));
  });

  await H.guard("verwijderen past ouders aan", () => {
    openText(BASE);
    H.post("/api/group?i=2&parent=3");                  // Arm onder Been
    H.req("DELETE", "/api/group?i=0");                  // Links weg: Arm=1, Been=2
    let d = design();
    H.check("verwijderen: ouder-nummer schuift mee", d.groups.length === 3 && d.groups[1].name === "Arm" && d.groups[1].parent === 2 &&
      d.groups[2].leds === "20-29", JSON.stringify(d.groups.map(g => [g.name, g.parent, g.leds])));
    H.req("DELETE", "/api/group?i=2");                  // de ouder zelf weg: Arm weer los
    d = design();
    H.check("ouder verwijderd: onderdeel weer los", d.groups[1].parent === -1, JSON.stringify(d.groups.map(g => g.parent)));
  });

  await H.guard("verplaatsen past ouders aan", () => {
    openText(BASE);
    H.post("/api/group?i=2&parent=3");                  // Arm onder Been
    H.post("/api/group/move?i=3&d=-3");                 // Been <-> Links: Been=0, Links=3
    const d = design();
    H.check("verplaatsen: ouder-nummer gaat mee", d.groups[0].name === "Been" && d.groups[2].parent === 0 && d.groups[0].leds === "20-29",
      JSON.stringify(d.groups.map(g => [g.name, g.parent, g.leds])));
  });

  await H.guard("demo-verwijzingen", () => {
    openText(BASE);
    H.post("/api/group/move?i=0&d=1");                  // Links <-> Rechts
    let p = progLine();
    H.check("verplaatsen: groepnummers in demo gaan mee", p === "prog=Demo|color 0 ff0000;uncolor 2;fx 3 3 00ff00;play 6 5 g=0;color Arm 0000ff;play 6 5 g=alle", p);
    openText(BASE);
    H.req("DELETE", "/api/group?i=1");                  // Rechts weg: Arm=1, Been=2
    p = progLine();
    H.check("verwijderen: nummers erna schuiven, verwijderde wordt naam", p === "prog=Demo|color Rechts ff0000;uncolor 1;fx 3 2 00ff00;play 6 5 g=Rechts;color Arm 0000ff;play 6 5 g=alle", p);
    const d = design();
    H.check("demo blijft geldig van vorm", d.progs ? d.progs[0].ok === true : true, JSON.stringify(d.progs && d.progs[0]));
    const r = H.post("/api/prog", {i: "0", code: d.progs ? d.progs[0].code : ""});
    H.check("controleren meldt de verwijderde groep", r.status === 400 && /Rechts/.test(r.text), r.status + " " + r.text);
    // naam die nog bestaat bij een andere groep -> "alle"
    openText(BASE.replace("group=Been||-|30-39", "group=Rechts||-|30-39"));
    H.req("DELETE", "/api/group?i=1");
    p = progLine();
    H.check("verwijderd, naam bestaat nog: wordt 'alle'", p.startsWith("prog=Demo|color alle ff0000;uncolor 1;"), p);
  });
};
