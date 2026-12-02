# Opties per animatie (gebouwd 27-11-2026)

> Top, middelpunt en focus zijn de rollen van groepen in het actieve ontwerp (zie ONTWERP.md). Bij de kerstman: top = muts en bolletje, middelpunt = buik, focus = gezicht.

Het optiesysteem zoals het in de firmware zit. Elke animatie krijgt **12 vakjes** van 1 byte (eerst 10;
de Stuiterbal heeft er 12 nodig). De webpagina bepaalt hoe een vakje eruitziet:

| Teken | Soort | Waarde |
|---|---|---|
| S | schuif 0–100 % | 0–255 |
| A | aan/uit | 0/1 |
| K | keuzelijst | 0, 1, 2 … |
| C | kleur (kleurtoon) | 0–255 |
| N | aantal | 1, 2, 3 … |

De eerste 3 opties zijn standaard zichtbaar; de rest staat onder **Meer opties ▾**.
**Standaard**-knop per animatie. **Favorieten**: een animatie + zijn opties bewaren als eigen
knop met naam, ook te kiezen in de show.

## Kerstman
| Animatie | Opties |
|---|---|
| Kleuren | Top-delen-kleur (K) · Groene-delen-kleur (K) · Wielen-kleur (K: wit/goud/zilver/regenboog) · Langzaam ademen (A) |
| Zwaaien | Zwaaisnelheid (S) · Zwaaiduur (S) · Rust (S) · Kleur hand (C) |
| Wielen | Draaisnelheid (S) · Richting (K: vooruit/achteruit) |
| Fietsen | Trapsnelheid (S) · Zwaaien (A) · Schoenen trappen mee (A) · Wielen volgen trapsnelheid (A) |
| Glans | Breedte band (S) · Hoek (S) · Rust (S) · Bereik (K: bovenkant/bovenste helft/alles, standaard alles) |
| Ho-ho-ho | Aantal ho's (N 1–5) · Pauze (S) · Top doet mee (A) · Kracht (S) |
| Hartslag | Slagen per minuut (S 40–160) · Gloed (S) · Rest gedimd (S) · Kleur hart (C) |
| Ademgolf | Tempo (S) · Richting (K: omlaag/omhoog/vanuit midden) · Diepte (S) · Golflengte (S) |
| Twinkel | Aantal (S) · Uitdoven (S) · Achtergrond (S) · Kleur sterretjes (K: wit/goud/accent/willekeurig/warm & koud) |

## Winter
| Animatie | Opties |
|---|---|
| Sneeuw | Hoeveelheid (S) · Grootte (S) · Wind (S: links–recht–rechts) · Blijft liggen op wielen (A) · Achtergrond (S) |
| Rijp | Snelheid bevriezen (S) · Hoe lang bevroren (S) · Glinsteren (S) · IJskleur (K: wit/blauw/paars) |
| Sterrenhemel | Aantal sterren (S) · Vallende ster om de … (S) · Nachtkleur (C) · Fonkelsnelheid (S) |
| Cadeautjes | Hoeveelheid (S) · Grootte (S) · Valsnelheid (S) · Kleuren (K: kerst/pastel/willekeurig) |
| Kerstboom | Knippertempo (S) · Aantal groepjes (N 2–6) · Kleurenset (K: klassiek/warm wit/koud/regenboog) · Zacht faden (A) |
| Snoepstok | Streepbreedte (S) · Hoek (S) · Tweede kleur (K: wit/groen/goud) · Richting (K) |
| Noorderlicht | Palet (K: groen-blauw/roze-paars/alle) · Golfgrootte (S) · Helderheid (S) · Donkere stukken (S) |
| Kaarsjes | Flakkeren (S) · Kleurtemperatuur (S) · Af en toe uitwaaien (A) · Helderheid (S) |

## Vuur
| Animatie | Opties |
|---|---|
| Vuurwerkpijl | Grootte ontploffing (S) · Vonken (S) · Wachttijd (S) · Kleur (K: willekeurig/accent/goud) · Knetteren (A) · **Salvo: meer pijlen snel achter elkaar** (N) |
| Vuurrad | Aantal armen (N 2–8) · Draaisnelheid (S) · Brandduur (S) · Richting (K) · Kleuren (K: regenboog/vuur/accent) · **Bereik: tot de rand of verder** (S) |
| Vuurwerkshow | Hoeveelheid (S) · Grote klappers (A) · Grootte (S) · Kleuren (K, incl. willekeurig) · Silhouet (S) · **Willekeurige tijden** (A) · **Fonkels** (S) |
| Vuur | Vlamhoogte (S) · Onrust (S) · Soort (K: rood/blauw gas/groen/regenboog) · Vonken omhoog (A) |
| Bliksem | Hoe vaak (S) · Vertakkingen (S) · Naflikkeren (A) · Regen tussendoor (A) · Kleur flits (K: wit/blauw/paars) · Gerommel min (S) · Narommelen min (S) · Gerommel max (S) · Narommelen max (S) · Startplek (K: bovenkant/overal; elke flits ergens anders) · Zigzag (S, hoe ver opzij per stap) · Lengte (S, 20–100% van de hoogte) |

## Kleur
| Animatie | Opties |
|---|---|
| Regenboog | Breedte (S) · Richting (K: strip/links-rechts/boven-onder/rond) · Verzadiging (S) · Achteruit (A) |
| Lavalamp | Aantal klodders (N 2–8) · Grootte (S) · Palet (K: regenboog/warm/koud/kerst) · Achtergrondkleur (C) |
| Plasma | Schaal (S) · Palet (K: regenboog/vuur/ijs/kerst) · Onrust (S) · Helderheid (S) |
| Kleurenwiel | Middelpunt (K: focus/middelpunt-rol/midden van de kaart) · Richting (K) · Aantal rondes (N 1–4) · Uitdoven naar buiten (S) |
| Discobal | Aantal vlekjes (S, 6–60) · Grootte (S) · Draaisnelheid (S) · Alleen wit (A) · Vullen van (S, kleinste baan) · Vullen tot (S, grootste baan; 100% = verste led) · Richting (K) · Achtergrond (S) |
| Spotlicht | Grootte (S) · Blijft op gezicht (A) · Spotkleur (K: eigen/wit/accent) · Twee spots (A) |
| Kleurverf | Kwastsnelheid (S) · Volgorde (K: eigen/accent/regenboog/willekeurig) · Witte flits (A) · Kwastlengte (S) |

## Beweging
| Animatie | Opties |
|---|---|
| Links→rechts / Boven→onder | Breedte band (S) · Kleur (K: regenboog/accent/eigen) · Heen en terug (A) · Achtergrond (S) |
| Vanuit midden | Ringafstand (S) · Middelpunt (K: midden van de kaart/middelpunt-rol/focus) · Richting (K: naar buiten/binnen) · Kleuren (K) · **Diepte** (S) · **Snelheid** (S) |
| Stuiterlijnen | Lijndikte (S) · Aantal lijnen (N 1–4) · Kruispunt wit (A) · Spoor (S) · **Snelheid** (S) · **Kleuren** (K, incl. willekeurig) · **Willekeurige richtingen** (A) |
| Radar | Bundelbreedte (S) · Middelpunt (K) · Achtergrond (S) · Blips (A) · **Kleur** (K, incl. willekeurig) · **Snelheid** (S) |
| Scanner | Bandbreedte (S) · Richting (K: omlaag/omhoog/links-rechts) · Bandkleur (K: wit/accent) · Pauze (S) · **Snelheid** (S) |
| Stuiterbal | Vullen tot (S, hoogte) · Stuiterkracht (S) · Aantal (N 1–5) · Grootte (S) · Kleur (K) · Spoor (S) · Richting (K: links-rechts/rechts-links/heen en weer/**willekeurige plek**, standaard) · Zwaartekracht (S) · Kerstman op achtergrond (A) · Flits bij stuit (A) · **Aan het eind: opnieuw / blijven liggen** (K) · Vullen van (S, laagste valhoogte bij willekeurige plek) |
| Meteoren | Hoeveel (S) · Staartlengte (S) · Richting (K, incl. willekeurig) · Grootte (S) · Kleur (K) · **Snelheid** (S) · **Inslag met explosie** (A) |
| Ruitenwisser | Voorbij de rand (S: hoe ver hij buiten het ontwerp doorzwaait; hij keert vanzelf net na de rand) · Aantal wissers (N 1–2) · Scharnier (K: top/middelpunt-rol/midden onder) · Snelheid (S) · Kleur (K) · **Lengte tot voorbij de rand** (S) |
| Explosie | Middelpunt (K: middelpunt-rol/focus/willekeurig) · Ringdikte (S) · Pauze (S) · Alleen naar buiten (A) · **Kleur** (K) · **Snelheid** (S) |
| Vijver | Druppels (S) · Ringafstand (S) · Waterkleur (K: blauw/groen/accent) · Ringsnelheid (S) |
| Wind | Hoeveelheid (S) · Streeplengte (S) · Richting (K, incl. willekeurig) · Ontwerp zichtbaar (S) · **Kleuren** (K: wit/kleur/zwart-wit/willekeurig) |
| Matrix | Aantal stroken (S) · Staartlengte (S) · Kleur (K: groen/blauw/rood/accent/willekeurig) · Valsnelheid (S) |

## Spel
| Animatie | Opties |
|---|---|
| Pac-Man | Aantal spookjes (N 0–**50**) · Stippen (A) · Krachtpil (A) · Snelheid (S). **Nieuw gedrag:** lopen over een netwerk van buur-leds en slaan links/rechts af op kruispunten; spookjes lopen willekeurig over het veld |
| Snake | Startlengte (N) · Appels per ronde (S) · Kleur (C) · Snelheid (S) · **Regenboog** (A) · **Bonusblokjes** (A). **Nieuw gedrag:** beweegt over het buren-netwerk en kan afslaan |
| Tetris | Valsnelheid (S) · Blokgrootte (K: 1/2/3) · Kleuren (K: regenboog/kerst) · **Willekeurige kleuren** (A). **Nieuw gedrag:** blokken blijven liggen tot het hele veld vol is; het spel kiest zelf een slimme plek |
| Pingpong | Balgrootte (S) · Batjeslengte (S) · Ontwerp zichtbaar (A) · Balsnelheid (S) |

## Overig
| Animatie | Opties |
|---|---|
| Klok | Wijzerdikte (S) · Secondewijzer (A) · Kwartier-zwaai (A) · Kleuren (K) · Achtergrond (S) · **Knipperen op heel/half uur** (A) · **Willekeurige kleuren** (A) |
| Aftellen | Afteltijd (K: 10/30/60 s) · Duur vuurwerk (S, standaard **10 minuten**) · Balkkleur (C) · Laatste-10-seconden-flits (A). **Nieuw gedrag:** het licht telt af van langzaam naar heel snel, en dan "pats boem" vuurwerk |
| Looplicht | Snelheid (S) · Elke N-de led rood (N) · Lengte (N) |
| Scanpatroon | geen opties (moet gelijk blijven aan de decoder) |

## Reeks 4 (modus 52–68)
> Middelpunt (K): middelpunt-rol / midden van de kaart / focus. Zonder groep met rol "midden" is het middelpunt het midden van alle leds.
>
> Op het tabblad Spelen: **Natuur** (52–56), **Ruimte** (57–60, 63), **Spel** (61, 62, 65) en **Feest** (64, 66–68).

| Animatie | Opties |
|---|---|
| Vuurvliegjes | Aantal (S) · Grootte (S) · Knippertempo (S) · Kleur (C, standaard geelgroen) · Ontwerp zichtbaar (S) |
| Golven aan zee | Golftempo (S) · Vullen tot (S, verste golfrand) · Richting (K: van links/van rechts/van onder/van boven) · Schuim (S) · Waterkleur (C) · Vullen van (S, laagste stand) |
| Zonsopkomst | Duur zonsopkomst (S, 10–180 s) · Vasthouden (S, 0–60 s) · Daarna (K: opnieuw/blijven staan/zonsondergang) · Zon zichtbaar (A) · Helderheid (S) |
| Herfstbladeren | Hoeveelheid (S) · Grootte (S) · Valsnelheid (S) · Wind (S, 50% = geen) · Ontwerp zichtbaar (S) |
| Onweer op afstand | Hoe vaak (S) · Grootte wolk (S) · Kleur flits (K: wit/blauw/paars/oranje) · Helderheid (S) · Wolken zichtbaar (S) |
| Warp-snelheid | Aantal sterren (S) · Snelheid (S) · Streeplengte (S) · Kleur (K: wit/blauwwit/regenboog/accent) · Middelpunt (K) |
| Zwart gat | Draaisnelheid (S) · Armen (N 1–5) · Grootte gat (S) · Kleur (K: paars-blauw/vuur/regenboog/accent) · Middelpunt (K) |
| Pulsar | Draaisnelheid (S) · Bundelbreedte (S) · Nagloeien (S) · Kleur (K: wit/accent/nieuwe kleur per ronde/regenboog) · Middelpunt (K) |
| Caleidoscoop | Tempo (S) · Schaal (S) · Spiegeling (K: 4 kwadranten/8 delen) · Palet (K: regenboog/vuur/ijs/kerst) · Middelpunt (K) |
| Mieren | Aantal mieren (N 1–24) · Snelheid (S) · Spoor blijft (S) · Spoor volgen (S: kans dat een mier op een kruispunt het sterkste spoor kiest) · Spoorkleur (C) |
| Botsautootjes | Aantal auto's (N 2–8) · Snelheid (S) · Lengte (N 1–12) · Baan (K: langs de strip/over het netwerk) · Ontwerp zichtbaar (S) |
| Vuurtoren | Draaisnelheid (S) · Bundelbreedte (S) · Gloed rest (S) · Draaipunt (K: middelpunt-rol/top/midden van de kaart) · Kleur (K: warm wit/wit/accent/eigen kleuren) |
| Stadionwave | Snelheid (S) · Breedte golf (S) · Richting (K: links-rechts/rechts-links/heen en weer) · Kleur (K: eigen/regenboog/accent/wit) · Opstaan in de hoogte (A) |
| Domino | Valsnelheid (S) · Opzetten (K: terug lopen/vanaf het begin/alles tegelijk) · Kleur (K: eigen/accent/regenboog/wit) · Liggend zichtbaar (S) · Versnellen (A) |
| Confetti-kanon | Aantal deeltjes (S) · Kracht (S) · Waaierbreedte (S) · Kanon (K: onder midden/middelpunt-rol/links en rechts/willekeurig) · Pauze (S, 0,3–5 s) · Vullen van (S) · Vullen tot (S): hoogte waartoe de papiertjes komen, per papiertje willekeurig daartussen |
| Glitterbal | Hoeveelheid glitter (S) · Basiskleur (K: eigen kleuren/eigen kleur/accent) · Eigen kleur (C) · Basis helderheid (S) · Glitterduur (S) |
| Neonbord | Tussentijd (S) · Flikkeren (S: hoe lang een deel start) · Aan blijven (S, 1–20 s) · Kleuren (K: eigen/neon roze/neon blauw/regenboog per deel) · Delen zonder groepen (N 2–16: gelijke stukken strip als het ontwerp geen groepen heeft) · Haperen (S: 0 = nooit, anders gemiddeld om de 30–4 s één deel dat 1x knippert, een paar keer knippert, even lang uit gaat of flakkert; wanneer en welk deel is willekeurig) |

## Reeks 5 (modus 69–88)
> Op het tabblad Spelen: **Natuur** (69, 70, 72), **Techniek** (71, 73–78), **Spel** (79–83) en **Feest** (84–88). Middelpunt (K) werkt zoals bij reeks 4.

### Natuur
| Animatie | Opties |
|---|---|
| Waterval (69) | Hoeveelheid stromen (S) · Valsnelheid (S) · Kleur (K: blauw/turquoise/accent) · Schuim (S) · Achtergrond (S) |
| Bloei (70) | Aantal bloemen (S) · Groeisnelheid (S) · Bloemgrootte (S) · Kleur bloem (K: roze/rood/geel/paars/willekeurig) · Achtergrond (S) |
| Getijden (72) | Getijdeduur (S 6–60 s) · Golfhoogte (S) · Hoogste stand (S) · Laagste stand (S) · Waterkleur (K: zee/tropisch/accent) |

### Techniek
| Animatie | Opties |
|---|---|
| Zandloper (71) | Looptijd (S 5–60 s) · Zandkleur (C) · Glas zichtbaar (A) · Omdraaien laten zien (A) |
| Radar met echo's (73) | Draaisnelheid (S) · Bundelbreedte (S) · Aantal echo's (N 1–8) · Echo's blijven (S) · Middelpunt (K: midden figuur/middelpunt/focus) |
| Hartmonitor (74) | Slagen per minuut (N 40–160) · Snelheid spoor (S) · Weergave (K: strip-volgorde/lijn over de figuur) · Flits bij piek (A) · Kleur (C) |
| Laserscan (75) | Snelheid (S) · Lijndikte (S) · Kleur (K: rood/groen/blauw/accent/regenboog) · Nagloeien (S) · Lijnen (K: beide/alleen liggend/alleen staand) |
| Glitch (76) | Hoeveelheid (S) · Heftigheid (S) · Basis (K: eigen kleuren/accent/regenboog) · Ruis (A) · Kleurverschuiving (A) |
| Laadbalk (77) | Laadtijd (S 2–30 s) · Richting (K: strip-volgorde/onder naar boven/links naar rechts/vanuit middelpunt) · Kleur (K: rood-geel-groen/accent/regenboog) · Flits als vol (A) · In stapjes van 10% (A) |
| Hologram (78) | Lijnafstand (S) · Scansnelheid (S) · Flikkeren (S) · Kleur (K: blauw/cyaan/groen/accent) · Eigen kleuren meemengen (A) |

### Spelletjes (over het buren-netwerk)
| Animatie | Opties |
|---|---|
| Tikkertje (79) | Snelheid (S) · Aantal lopers (N 1–6) · Spoorlengte (S) · Kleur tikker (C) · Kleur lopers (C) |
| Schilder (80) | Snelheid (S) · Kwast (K: alleen de led/met buren) · Kleuren (K: willekeurig/regenboog op volgorde/accent en wit) · Vol bij (S 50–100 %) |
| Doolhof-oplosser (81) | Snelheid (S) · Kleur spoor (C) · Doodlopend zichtbaar (A) · Regenboog spoor (A) |
| Kettingreactie (82) | Snelheid (S) · Kleur (K: vuur/accent/willekeurig per ronde/regenboog) · Nagloeien (S) · Overslagkans (S) |
| Memory (83) | Toontijd (S) · Stukken zonder groepen (N 4–16) · Kleuren (K: regenboog/pastel/kerst) · Rest zichtbaar (S) |
| Lichtjesparade (84) | Snelheid (S) · Bloklengte (N 1–30) · Tussenruimte (N 0–30) · Kleuren (K: regenboog/kerst/feest/accent en wit) · Richting (K: vooruit/achteruit) |

### Feestdagen
| Animatie | Opties |
|---|---|
| Valentijn (85) | Slagen per minuut (N 40–160) · Hartgrootte (S) · Kleur (K: rood/roze/rood-roze) · Vorm (K: hartvorm/rond) · Fonkels (S) |
| Halloween (86) | Gloedtempo (S) · Spookjes (S) · Oog (A) · Oogkleur (K: geel/rood/groen) · Helderheid gloed (S) |
| Pasen (87) | Aantal eieren (S) · Grootte (S) · Levensduur (S) · Streepjes (A) · Achtergrond (S) |
| Koningsdag (88) | Golfsnelheid (S) · Vlag om de … (S 4–40 s) · Vlaggrootte (S) · Golflengte (S) |
| Tekstscroller (89) | Snelheid (S) · Beweging (naar links / naar rechts / stil in het midden) · Grootte (passend / 1×–4×) · Stijl (normaal / vet / cursief / vet en cursief) · Kleur (eigen / regenboog / per letter / rood-groen) · Eigen kleur (C) · Achtergrond (S) · Glinsteren (A) · Tekst (K: Tekst 1–8, vakje 8). Elk ontwerp heeft **8 teksten** (regels `text=k\|…` in het ontwerpbestand); de optie *Tekst* kiest welke, dus een demo-blok, favoriet of scènelaag kan een eigen tekst spelen. Tekst 1 zonder eigen regel = de oude ene tekst (NVS `txt`). De tekst zelf: `GET /api/text?k=0..7` → `{"txt","slot","texts":[8],"max":120}`, `POST /api/text?k=&t=` (max. 120 bytes); opslaan start een lopende show niet opnieuw. Met `\|` scheid je teksten die om de beurt komen. Vervangers: `%tijd%` `%datum%` `%dag%` `%maand%` `%jaar%` `%kerst%` (dagen tot kerst) `%nieuwjaar%` `%naam%` (ontwerp) `%hart%` `%ster%` `%boom%` `%temp%` (bv. `8°`) `%weer%` (zonnig, half bewolkt, bewolkt, mist, motregen, regen, sneeuw, buien, sneeuwbuien, onweer); die laatste twee alleen met *Weer* aan (Instellen), anders `?`. Eigen 5×7-lettertype (tools/make_font.py → font5x7.h); op een raster is elke tekstpixel precies één led. |

## Reeks 6 (modus 90–109)

| Animatie | Opties |
|---|---|
| Kerstslinger (90) | Snelheid (S) · Richting (K: langs de strip/omlaag/omhoog/links-rechts/vanuit midden) · Golflengte (S) · Twinkels (S) · Palet (K: kerst/rood-wit/rood-groen/goud-wit) · Overgang (K: vloeiend/blokken) |
| Stroboscoop (91) | Tempo (S) · Flitsen per reeks (N 1–8) · Pauze (S, 0,3–5 s) · Kleur (K: wit/accent/regenboog/eigen kleuren) · Waar (K: alles/willekeurig kwart/om en om links-rechts) · Willekeurige pauze (A) · Flitsduur (S). Nooit sneller dan ~8 flitsen per seconde |
| Praten (92) | Kleur (C) · Bereik (S) · Spreektempo (S) · Pauzes (S) · Middelpunt (K: focus/middelpunt/midden figuur) · Vorm (K: cirkel/liggende balk/staande balk) · Balkdikte (S) · Ontwerp zichtbaar (A) |
| Mozaïek (93) | Aantal vlakken (N 3–40) · Hoe vaak wisselen (S) · Overgang (K: vloeiend/springen) · Kleuren (K: willekeurig/kerst/pastel/tinten accent) · Vakken (K: vlakken/groepen/losse leds) · Voegen (A) · Vlakken schuiven (A) |
| Sneeuwbol (94) | Hoeveelheid (S) · Schudden om de … s (S) · Schudkracht (S) · Valsnelheid (S) · Sneeuwkleur (K: wit/goud/zilverblauw/glitter regenboog) · Achtergrond (S) · Blijft liggen (A) |
| Ouderwetse lampjes (95) | Lampafstand (S) · Lampgrootte (S) · Tempo (S) · Hoeveel tegelijk aan (S) · Kleurenset (K: klassiek/warm wit/pastel/accent) · Nagloeien (S) · Plaatsing (K: langs de strip/over het vlak) · Haperende lamp (A) |
| Oplossen (96) | Snelheid (S) · Kleur (K: regenboog per ronde/willekeurig per led/accent/kerst/ontwerpkleuren) · Pauze vol (S) · Pauze leeg (S) · Korrels (K: losse leds/klontjes) · Zacht overgaan (A) · Leegmaken (K: naar zwart/meteen volgende kleur) |
| Ogen in het donker (97) | Aantal paren (N 1–8) · Hoe vaak (S) · Oogafstand/grootte (S) · Knipperen (A) · Kleur (K: kattenogen geel/groen/rood/wit/accent) · Achtergrond (S) · Hoe lang open (S) |
| Zeepbellen (98) | Aantal (N 1–16) · Grootte van (S) · Grootte tot (S) · Stijgsnelheid (S) · Wiebelen (S) · Glans (K: regenboog/zilver/accent) · Knappen (A) · Vullen van (knaphoogte) (S) · Vullen tot (knaphoogte) (S) |
| Wolken (99) | Palet (K: pastel/avondrood/kerst/tinten accent) · Windrichting (K: naar rechts/naar links/omhoog/omlaag/schuin) · Windsnelheid (S) · Wolkgrootte (S) · Contrast (donkere gaten) (S) · Helderheid (S) |
| Dansende schaduwen (100) | Aantal vlekken (N 2–10) · Grootte (S) · Snelheid (S) · Kleuren (K: warm/regenboog/eigen kleuren/accent) · Achtergrond (S) · Omgekeerd (donkere schaduwen) (A) |
| Popcorn (101) | Hoeveelheid (S) · Vullen van (hoogte) (S) · Vullen tot (hoogte) (S) · Zwaartekracht (S) · Kleur (K: popcorn/regenboog/accent) · Korrelgrootte (S) · Pan zichtbaar (A) |
| Game of Life (102) | Rastergrootte (N 8–48) · Tempo (S) · Kleur (K: leeftijd/regenboog/accent/groen) · Nagloeien (S) · Startdichtheid (S) · Opnieuw na stilstand (A) |
| Verkeerslicht (103) | Groentijd (S) · Oranjetijd (S) · Roodtijd (S) · Indeling (K: banden boven-onder/banden links-rechts/drie lampen) · Knipperend oranje (nachtstand) (A) · Groen knippert voor oranje (A, standaard uit) · Achtergrond (uit-lampen) (S) |
| Julia-fractal (104) | Snelheid (S) · Zoom (S) · Detail (S) · Palet (K: vuur/ijs/regenboog/accent) · Draaien (A) · Kleuren laten lopen (S) |
| Lissajous (105) | Snelheid (S) · Spoorlengte (S) · Verhouding (K: 1:2/2:3/3:4/3:5/wisselend) · Lijndikte (S) · Kleur (K: regenboog langs het spoor/accent/wit) · Aantal punten (N 1–3) |
| DNA-spiraal (106) | Draaisnelheid (S) · Windingen (S) · Breedte (S) · Kleur streng 1 (C) · Kleur streng 2 (C) · Sporten (A) · Richting (K: staand/liggend) |
| Schotse ruit (107) | Palet (K: kerst rood-groen/blauw-groen/rood-zwart/tinten accent) · Ruitgrootte (S) · Schuifsnelheid (S) · Richting (K: schuin/horizontaal/stil) · Weefstructuur (A) |
| Zonnestralen (108) | Middelpunt (K: focus/middelpunt/midden figuur) · Aantal stralen (N 3–24) · Draaisnelheid (S) · Straalbreedte (S) · Kleur (K: regenboog/warm/kerst/accent) · Pulseren (S) · Vullen tot (S) |
| TV-licht (109) | Hoe vaak scènewissel (S) · Flakkeren (S) · Kleurtint (K: koel/warm/kleurrijk) · Licht vanaf (K: links/rechts/onder/overal) · Helderheid (S) |

## Afbeelding (modus 110)

| Animatie | Opties |
|---|---|
| Afbeelding (110) | Snelheid (S, 0,25×–4×, midden = de duur uit het bestand) · Helderheid (S) · Overvloeien (S: 0 = hard wisselen, hoger = zacht naar het volgende beeld in een deel van de beeldduur) · Herhalen (A; uit = blijft op het laatste beeld staan). De afbeelding zelf kies je in het kaartje bij de opties (web/image.js): PNG, JPG, WebP of (geanimeerde) GIF, met *Passend / Vullen / Uitrekken*, draaien en spiegelen. De browser legt het plaatje over de led-posities van het ontwerp, neemt per led de kleur (gemiddelde van 3×3 pixels op het 256×256-vlak), voegt gelijke beelden samen, slaat zo nodig beelden over tot het past (de totale duur blijft gelijk) en houdt hoogstens 256 kleuren over. **Eén afbeelding per ontwerp**, bestand `/img<ontwerp>.bin` op RopeLight (max. 24 KB: bij 516 leds ~45 beelden). Zonder afbeelding: zachte, langzaam lopende kleurvlakken. Formaat en endpoint: ONTWERP.md, *Afbeelding*. |
