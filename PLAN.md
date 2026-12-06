# RopeLight Studio – plan

Bijgewerkt: 2 december 2026.

RopeLight Studio laat een adresseerbare lichtslang (WS2812B) in **elke vorm** spelen: een figuur, letters, een logo,
een raster of een bord. De animaties kennen de vorm: ze weten waar elke led hangt en welke delen er zijn. Alles werkt
vanuit een webpagina op de controller zelf, zonder app, cloud of account.

Dit plan beschrijft wat het systeem kan, met alle modi en opties, de grenzen en beperkingen, en wat er nog kan
komen. Bestandsformaten en API-details staan in [ONTWERP.md](ONTWERP.md), de gebruikersuitleg in
[README.md](README.md).

---

## 1. Uitgangspunten

- **Vorm eerst.** Een ontwerp bestaat uit leds met een positie (x, y van 0..255), opgedeeld in groepen met een naam,
  kleur en rollen. Animaties gebruiken die posities en groepen, dus dezelfde animatie past zich aan elke vorm aan.
- **Alles op de controller.** De webpagina, de simulatie en alle gegevens staan op de ESP. Internet is alleen nodig
  voor de tijd en (als je dat aanzet) het weer.
- **Eén code, twee plekken.** De firmware wordt ook als WebAssembly gebouwd. Daardoor draait in de browser precies
  hetzelfde als op de leds: de simulatie, de tests en de voorbeelden gebruiken dezelfde code.
- **Zelf maken zonder programmeren.** Scènes (lagen), shows (afspeellijsten) en demo's (blokken zoals in Scratch)
  maak je in de pagina.
- **Veilig en herstelbaar.** Veilig opslaan, een nood-modus, volledige back-up, een wachtwoord en een stroomlimiet.

## 2. Hardware

| Onderdeel | Keuze |
|---|---|
| Controller | ESP32-C3 (Arduino-ESP32 3.x / ESP-IDF 5), partitie *Minimal SPIFFS* (1,9 MB programma, 128 KB opslag) |
| Leds | WS2812B of compatibel, 1–1000 per ontwerp, datapin per ontwerp instelbaar (GPIO 0–10, 20, 21) |
| Led-driver | eigen asynchrone RMT-driver: 3 bytes per led, het volgende beeld wordt berekend terwijl het vorige verstuurd wordt |
| Voeding | instelbaar in de pagina (W, V, mA per led op vol wit); de firmware begrenst de stroom |
| Netwerk | 2,4 GHz wifi, `ropelight-studio.local`, eigen setup-hotspot als er geen wifi is |

## 3. Opbouw

```
firmware/        de sketch: animaties, scènes, shows, demo-VM, led-driver, webserver, opslag
firmware/sim/    vervangers voor Arduino/ESP, zodat dezelfde firmware als WebAssembly draait
web/             de webpagina (HTML/JS), ingebakken in de firmware
mapper/          led-posities uit een filmpje halen (pc); de telefoon kan het ook in de browser
tools/           simulatie bouwen, tests, documentatie bijwerken
```

## 4. Begrippen

| Begrip | Betekenis |
|---|---|
| **Ontwerp** (profiel) | één lichtslang in een vorm: aantal leds, datapin, posities, groepen, scènes, shows, demo's, tijdvakken, teksten, paletten en wat er speelt bij opstarten |
| **Groep** | een benoemd deel van de slang (rand, letter, wiel…) met eventueel een eigen kleur en rollen; groepen mogen overlappen en kunnen onder een hoofdgroep vallen |
| **Rol** | vertelt animaties waar iets is: `wiel`, `midden`, `focus`, `top`, `zwaai`, `trap`, `puls`, `uit` |
| **Modus** | een ingebouwde animatie (zie [Modi en opties](#7-modi-en-opties)) |
| **Scène** | wat er *tegelijk* speelt: lagen over groepen, eventueel in stappen |
| **Show** | wat er *na elkaar* speelt: een afspeellijst met overgangen |
| **Demo** | een klein programma van blokken: speel, wacht, kleur, herhaal, kies willekeurig, reageer op een tik |
| **Tijdvak** | op vaste tijden vanzelf een show of demo |

### Rollen

| Rol | Wat | Zonder deze rol |
|---|---|---|
| `wiel` | draaiende cirkel; de firmware zoekt per groep de beste cirkel (max 4 wielen) | Wielen en Fietsen verborgen |
| `midden` | middelpunt voor rimpels, golven, explosies | midden van alle leds |
| `focus` | tweede middelpunt (bv. een gezicht of logo) voor spotlicht, hart, praten | tussen midden en bovenste punt |
| `top` | bovenkant/punt, bv. het scharnier van de ruitenwisser | hoogste led |
| `zwaai` | deel dat heen en weer zwaait | Zwaaien verborgen |
| `trap` | twee delen die om de beurt oplichten | geen trapbeweging |
| `puls` | delen die meepulseren | Ho-ho-ho verborgen |
| `uit` | altijd donker, bv. verbindingsstukken tussen letters | – |

## 5. Functies

### 5.1 Spelen en Live

- **Spelen:**
  - kies een demo, scène of modus;
  - het voorbeeld speelt eerst alleen op je scherm;
  - daarna kun je het **even tonen** op de leds (30 s, 5 min of tot je stopt) of **aan een show toevoegen**.
- **Live:**
  - show kiezen, aan/uit, vorige/volgende/ga naar;
  - helderheid, snelheid (25–400%) en accentkleur.
- **Live-balk** op elk tabblad:
  - wat er speelt (show en positie);
  - als middelste regel de demo, scène of animatie binnen de show (tikken opent die bij Spelen);
  - het ontwerp.
- **Live-knoppen:**
  - **Flits** (vasthouden of vast, 1–25 per seconde);
  - **Zwart** (alles uit, de animatie loopt door);
  - **crossfader** van wat speelt naar een gekozen animatie, scène, demo of show.
- **Bedieningsscherm:** een groot aanraakscherm met tegels voor shows, scènes, demo's en favoriete animaties.
  Bedoeld voor een tablet aan de muur of op een feest.
- **Live meekijken:** de echte ledkleuren op hun posities (±10 beelden per seconde). Je kunt dit uitzetten om data
  te sparen.
- **App op het beginscherm** (manifest en icoon).

### 5.2 Maken

- **Ontwerpen:**
  - max 8, wisselen zonder herstart;
  - nieuw via een wizard (ook rasters en ledmatrixen);
  - importeren, exporteren en samenvoegen (bv. losse delen die apart gescand zijn);
  - **simulatie-ontwerpen** die alleen in het voorbeeld spelen.
- **Posities:**
  - scannen met een telefoonfilmpje (in de browser) of op de pc;
  - spiegelen en draaien;
  - losse leds verslepen.
- **Groepen:**
  - naam, eigen kleur, rollen en hoofdgroepen;
  - een plaatje per groep;
  - aanklikken op het voorbeeld en vormen als rechthoek of van–tot;
  - automatische voorstellen en een controle op leds zonder groep.
- **Scènes:**
  - lagen met een effect of animatie per groep;
  - mengwijzen bedekken, optellen, lichtste en dimmen;
  - *Altijd aan* en *Stappen* met een tijdlijn;
  - paletten en sjablonen, live voorbeeld en ongedaan maken;
  - een laag kopiëren en plakken, ook naar een ander ontwerp (de groep gaat op naam).
- **Shows:**
  - onderdelen met een eigen duur, willekeurige volgorde;
  - overgang hard, via zwart of mengen;
  - te delen tussen ontwerpen.
- **Demo's:** de blokkeneditor met dezelfde tekst als de firmware (zie [Demo-taal](#8-demo-taal)).
- **Wanneer:** tijdvakken die op vaste tijden een show of demo spelen.
- **Bij opstarten:** per ontwerp een animatie, scène, demo of show. Zonder keuze speelt het **testpatroon** (blokjes
  rood/groen/blauw) om te zien of alle leds werken.

### 5.3 Instellingen

- **Algemeen:** animatiegroepen aan/uit (verbergen in Spelen en de show-editor) en live meekijken.
- **Klok en schema:**
  - alleen aan tussen twee tijden, of op de zon (aan bij zonsondergang, uit bij zonsopkomst, met verschuiving);
  - helderheid volgens de klok ('s nachts zachter).
- **Weer en locatie:** de locatie, en het weer elke 30 minuten van Open-Meteo (standaard uit), voor de tekstscroller.
- **Oud en nieuw:** aftellen naar middernacht.
- **Systeem:**
  - wifi;
  - stroomlimiet met rekenhulp voor de voeding;
  - wachtwoord;
  - back-up (volledig of alleen instellingen);
  - firmware bijwerken via de pagina (OTA);
  - debug en statistieken.

### 5.4 Uitleg in de pagina

- Een ⓘ-knop bij bijna elk kopje.
- "Wat kan ik hier?" per tabblad.
- Uitleg per animatie bij de opties.
- Een volledige handleiding met zoeken (`#handleiding`).

## 6. Opties per modus: hoe ze werken

- Elke modus kan tot **12 opties** hebben:
  - **schuif** (0–100%);
  - **aan/uit**;
  - **keuze** (lijst);
  - **kleur** (kleurtoon);
  - **aantal** (met minimum en maximum).
- Opties gelden voor alle ontwerpen en worden per modus bewaard (alleen wat je aanpast). **Standaard** zet ze terug.
- In een scène of demo kan een laag of blok **eigen opties** hebben, los van Spelen.
- Algemene regelaars die voor elke modus gelden: helderheid, snelheid (25–400%) en accentkleur. Die laatste
  gebruiken o.a. radar, bal, lijnen, kleurverf en ruitenwisser.
- In de code: `P(k, standaard)`, `Ps(k, %)`, `Pr(k, %, laag, hoog)` en `Pb(k, aan)`. De namen staan in
  `web/opts*.js`, en de volgorde daar is `k`.

## 7. Modi en opties

<!-- plan-modi:begin -->
Er zijn **111 modi** (0–110), in 13 groepen. 83 modi hebben eigen opties. Het **ID** gebruik je in de API (`/api/mode?m=ID`), de **code** in de tekst van een demo (`play <code> <seconden>`). Bij een keuze is de standaardwaarde **vet**. Dit hoofdstuk wordt gemaakt met `tools/make_plan_modes.py`.

### Kleur

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 2 | Regenboog | `rainbow` | Regenboog die over de figuur schuift, langs de strip of van links naar rechts. | Breedte (schuif, standaard 40%)<br>Richting: **Langs strip** / Links-rechts / Boven-onder / Rond<br>Verzadiging (schuif, standaard 100%)<br>Achteruit (aan/uit, standaard uit) |
| 21 | Kleurverf | `kleurverf` | Een kwast verft de figuur kleur voor kleur. | Kwastsnelheid (schuif, standaard 40%)<br>Volgorde: **Afwisselend** / Eigen kleuren / Accent / Regenboog / Willekeurig<br>Witte flits (aan/uit, standaard aan)<br>Kwastlengte (schuif, standaard 30%) |
| 40 | Lavalamp | `lavalamp` | Langzaam drijvende klodders zoals in een lavalamp. | Klodders (aantal 2–8, standaard 5)<br>Grootte (schuif, standaard 50%)<br>Palet: **Regenboog** / Warm / Koud / Kerst<br>Achtergrondkleur (kleur) |
| 41 | Plasma | `plasma` | Golvend plasma in een palet. | Schaal (schuif, standaard 50%)<br>Palet: **Regenboog** / Vuur / IJs / Kerst<br>Onrust (schuif, standaard 50%)<br>Helderheid (schuif, standaard 100%) |
| 42 | Kleurenwiel | `kleurenwiel` | Kleuren draaien rond een middelpunt. | Middelpunt: **Focus** / Middelpunt (rol) / Midden van de kaart<br>Richting: **Met de klok** / Tegen de klok<br>Rondes (aantal 1–4, standaard 1)<br>Uitdoven naar buiten (schuif, standaard 50%) |
| 43 | Discobal | `discobal` | Lichtvlekjes van een draaiende discobal. | Vlekjes (schuif, standaard 50%)<br>Grootte (schuif, standaard 40%)<br>Draaisnelheid (schuif, standaard 50%)<br>Alleen wit (aan/uit, standaard uit)<br>Vullen van (midden) (schuif, standaard 0%)<br>Vullen tot (rand) (schuif, standaard 100%)<br>Richting: **Met de klok** / Tegen de klok<br>Achtergrond (schuif, standaard 5%) |
| 44 | Spotlicht | `spotlicht` | Een spotlicht dat rondzwerft of op de focus blijft. | Grootte (schuif, standaard 40%)<br>Blijft op de focus (aan/uit, standaard aan)<br>Spotkleur: **Eigen kleuren** / Wit / Accent<br>Twee spots (aan/uit, standaard uit) |
| 93 | Mozaïek | `mozaiek` | Vlakken die om de beurt een nieuwe kleur krijgen, als een mozaïek. | – |
| 96 | Oplossen | `oplossen` | Leds vullen zich in willekeurige volgorde met kleur en lossen daarna weer op. | Snelheid (schuif, standaard 50%)<br>Kleur: **Regenboog per ronde** / Willekeurig per led / Accent / Kerst / Ontwerpkleuren<br>Pauze vol (schuif, standaard 30%)<br>Pauze leeg (schuif, standaard 20%)<br>Korrels: **Losse leds** / Klontjes<br>Zacht overgaan (aan/uit, standaard aan)<br>Leegmaken: **Naar zwart** / Meteen volgende kleur |
| 100 | Dansende schaduwen | `schaduwen` | Lichtvlekken schuiven heen en weer en mengen hun kleuren, als zon door bladeren. | Aantal vlekken (aantal 2–10, standaard 5)<br>Grootte (schuif, standaard 45%)<br>Snelheid (schuif, standaard 40%)<br>Kleuren: **Warm** / Regenboog / Eigen kleuren / Accent<br>Achtergrond (schuif, standaard 10%)<br>Omgekeerd (donkere schaduwen) (aan/uit, standaard uit) |
| 107 | Schotse ruit | `tartan` | Een geweven Schotse ruit die langzaam verschuift. | Palet: **Kerst rood-groen** / Blauw-groen / Rood-zwart / Tinten accent<br>Ruitgrootte (schuif, standaard 50%)<br>Schuifsnelheid (schuif, standaard 30%)<br>Richting: **Schuin** / Horizontaal / Stil<br>Weefstructuur (aan/uit, standaard aan) |

### Beweging

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 3 | Links → rechts | `sweepx` | Een gekleurde band die van links naar rechts over de figuur schuift. | Breedte band (schuif, standaard 40%)<br>Kleur: **Regenboog** / Accent / Eigen kleuren<br>Heen en terug (aan/uit, standaard uit)<br>Achtergrond (schuif, standaard 0%) |
| 4 | Boven → onder | `sweepy` | Een gekleurde band die van boven naar onder schuift. | Breedte band (schuif, standaard 40%)<br>Kleur: **Regenboog** / Accent / Eigen kleuren<br>Heen en terug (aan/uit, standaard uit)<br>Achtergrond (schuif, standaard 0%) |
| 5 | Vanuit midden | `center` | Ringen die vanuit een middelpunt naar buiten (of binnen) lopen. | Ringafstand (schuif, standaard 50%)<br>Middelpunt: **Midden van de kaart** / Middelpunt (rol) / Focus<br>Richting: **Naar buiten** / Naar binnen<br>Kleuren: **Regenboog** / Accent / Eigen kleuren<br>Diepte (schuif, standaard 100%)<br>Snelheid (schuif, standaard 50%) |
| 14 | Stuiterlijnen | `stuiterlijnen` | Lijnen die over de figuur stuiteren en kruisen. | Lijndikte (schuif, standaard 40%)<br>Aantal lijnen (aantal 1–4, standaard 2)<br>Kruispunt wit (aan/uit, standaard aan)<br>Spoor (schuif, standaard 50%)<br>Snelheid (schuif, standaard 50%)<br>Kleuren: Accent / Regenboog / **Willekeurig**<br>Willekeurige richtingen (aan/uit, standaard uit) |
| 15 | Radar | `radar` | Een radarbundel draait rond een middelpunt; af en toe een blip. | Bundelbreedte (schuif, standaard 50%)<br>Middelpunt: **Midden van de kaart** / Middelpunt (rol) / Focus<br>Achtergrond (schuif, standaard 10%)<br>Blips (aan/uit, standaard uit)<br>Kleur: Accent / Groen / Regenboog / **Willekeurig**<br>Snelheid (schuif, standaard 40%) |
| 16 | Scanner | `scanner` | Een band die heen en weer scant, zoals een scanner. | Bandbreedte (schuif, standaard 40%)<br>Richting: **Omlaag** / Omhoog / Links-rechts<br>Bandkleur: **Wit** / Accent<br>Pauze (schuif, standaard 0%)<br>Snelheid (schuif, standaard 40%) |
| 17 | Stuiterbal | `stuiterbal` | Ballen die stuiteren met zwaartekracht, tot ze blijven liggen. | Vullen tot (hoogte) (schuif, standaard 100%)<br>Stuiterkracht (schuif, standaard 75%)<br>Aantal ballen (aantal 1–5, standaard 1)<br>Grootte (schuif, standaard 50%)<br>Kleur: Accent / Per bal anders / Regenboog / **Willekeurig**<br>Spoor (schuif, standaard 50%)<br>Richting: Links-rechts / Rechts-links / Heen en weer / **Willekeurige plek**<br>Zwaartekracht (schuif, standaard 50%)<br>Ontwerp zichtbaar (aan/uit, standaard aan)<br>Flits bij stuit (aan/uit, standaard uit)<br>Aan het eind: **Opnieuw** / Blijven liggen<br>Vullen van (bij willekeurige plek) (schuif, standaard 50%) |
| 29 | Meteoren | `meteoren` | Vallende meteoren met een staart, eventueel met inslag. | Hoeveel (schuif, standaard 40%)<br>Staartlengte (schuif, standaard 60%)<br>Richting: **Linksonder** / Rechtsonder / Recht omlaag / Willekeurig<br>Grootte (schuif, standaard 50%)<br>Kleur: Wit / Accent / **Willekeurig**<br>Snelheid (schuif, standaard 50%)<br>Inslag met explosie (aan/uit, standaard uit) |
| 30 | Ruitenwisser | `ruitenwisser` | Een ruitenwisser die rond een scharnier zwaait, van net buiten de ene kant van het ontwerp tot net buiten de andere. | Voorbij de rand (schuif, standaard 20%)<br>Wissers (aantal 1–2, standaard 1)<br>Scharnier: **Top** / Middelpunt (rol) / Midden onder<br>Snelheid (schuif, standaard 50%)<br>Kleur: **Accent** / Wit / Regenboog<br>Lengte (schuif, standaard 100%) |
| 31 | Explosie | `explosie` | Een explosie: een ring die vanuit een middelpunt uitdijt. | Middelpunt: **Middelpunt (rol)** / Focus / Willekeurig<br>Ringdikte (schuif, standaard 50%)<br>Pauze (schuif, standaard 30%)<br>Alleen naar buiten (aan/uit, standaard uit)<br>Kleur: **Regenboog** / Accent / Vuur<br>Snelheid (schuif, standaard 50%) |
| 45 | Vijver | `vijver` | Druppels in een vijver met kringen. | Druppels (schuif, standaard 50%)<br>Ringafstand (schuif, standaard 50%)<br>Waterkleur: **Blauw** / Groen / Accent<br>Ringsnelheid (schuif, standaard 50%) |
| 49 | Wind | `wind` | Windstrepen die over de figuur waaien. | Hoeveelheid (schuif, standaard 50%)<br>Streeplengte (schuif, standaard 50%)<br>Richting: **Naar links** / Naar rechts / Omlaag / Willekeurig<br>Ontwerp zichtbaar (schuif, standaard 60%)<br>Kleuren: **Wit** / Kleur / Zwart-wit / Willekeurig |
| 50 | Matrix | `matrix` | Vallende groene tekens zoals in The Matrix. | Stroken (schuif, standaard 50%)<br>Staartlengte (schuif, standaard 50%)<br>Kleur: **Groen** / Blauw / Rood / Accent / Willekeurig<br>Valsnelheid (schuif, standaard 50%) |

### Vorm

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 6 | Kleuren | `kleuren` | Elke groep in zijn eigen kleur, eventueel langzaam ademend. De rustige basis. | Top-delen: **Rood** / Groen / Blauw / Wit<br>Groene delen: **Groen** / Rood / Blauw / Wit<br>Wielen: **Wit** / Goud / Zilver / Regenboog<br>Langzaam ademen (aan/uit, standaard uit) |
| 10 | Glans | `glans` | Een glanzende lichtband die af en toe schuin over de figuur strijkt. | Breedte band (schuif, standaard 40%)<br>Hoek (schuif, standaard 50%)<br>Rust (schuif, standaard 50%)<br>Bereik: Bovenkant / Bovenste helft / **Alles** |
| 19 | Ademgolf | `ademgolf` | Een zachte golf van licht die over de figuur ademt. | Tempo (schuif, standaard 50%)<br>Richting: **Omlaag** / Omhoog / Vanuit midden<br>Diepte (schuif, standaard 85%)<br>Golflengte (schuif, standaard 50%) |
| 20 | Twinkel | `twinkel` | Twinkelende sterretjes over een gedimde achtergrond. | Aantal (schuif, standaard 40%)<br>Uitdoven (schuif, standaard 50%)<br>Achtergrond (schuif, standaard 55%)<br>Kleur: **Wit** / Goud / Accent / Willekeurig / Warm & koud |
| 34 | Hartslag | `hartslag` | Een kloppend hart op de focus met gloed. | Slagen per minuut (aantal 40–160, standaard 55)<br>Gloed (schuif, standaard 60%)<br>Rest (schuif, standaard 50%)<br>Kleur hart (kleur) |

### Figuur (rollen)

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 7 | Zwaaien | `zwaai` | Het deel met de rol Zwaaien zwaait heen en weer (alleen als zo'n groep bestaat). | Zwaaisnelheid (schuif, standaard 50%)<br>Zwaaiduur (schuif, standaard 50%)<br>Rust (schuif, standaard 40%)<br>Kleur zwaaideel (kleur) |
| 8 | Wielen | `wielen` | Groepen met de rol Wiel draaien rond. | Draaisnelheid (schuif, standaard 40%)<br>Richting: **Vooruit** / Achteruit |
| 9 | Fietsen | `fietsen` | Groepen met de rol Wiel draaien, de rol Trappen gaat om de beurt en de rol Zwaaien zwaait. | Trapsnelheid (schuif, standaard 40%)<br>Zwaaien (aan/uit, standaard aan)<br>Trap-delen om de beurt (aan/uit, standaard aan)<br>Wielen volgen trapsnelheid (aan/uit, standaard aan) |
| 23 | Ho-ho-ho | `hohoho` | Het deel met de rol Pulseren pulseert op het ritme van ho-ho-ho. | Aantal ho's (aantal 1–5, standaard 3)<br>Pauze (schuif, standaard 50%)<br>Top doet mee (aan/uit, standaard aan)<br>Kracht (schuif, standaard 75%) |

### Vuur

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 11 | Vuurwerkpijl | `vuurwerkpijl` | Een vuurwerkpijl schiet omhoog en ontploft in vonken. Met salvo's. | Grootte (schuif, standaard 50%)<br>Vonken (schuif, standaard 40%)<br>Wachttijd (schuif, standaard 30%)<br>Kleur: **Willekeurig** / Accent / Goud<br>Knetteren (kans per pijl) (schuif, standaard 50%)<br>Salvo (pijlen achter elkaar) (aantal 1–6, standaard 1) |
| 12 | Vuurrad | `vuurrad` | Een draaiend vuurrad met vonkende armen. | Armen (aantal 2–8, standaard 4)<br>Draaisnelheid (schuif, standaard 50%)<br>Brandduur (schuif, standaard 50%)<br>Richting: **Met de klok** / Tegen de klok<br>Kleuren: Regenboog / Vuur / Eigen kleur / **Willekeurig**<br>Bereik (schuif, standaard 50%)<br>Eigen kleur (kleur) |
| 13 | Vuurwerkshow | `vuurwerkshow` | Een hele vuurwerkshow met pijlen, klappers en fonkels. | Hoeveelheid (schuif, standaard 50%)<br>Grote klappers (aan/uit, standaard aan)<br>Grootte (schuif, standaard 50%)<br>Kleuren: **Willekeurig** / Kerst / Goud / Accent<br>Silhouet (schuif, standaard 25%)<br>Willekeurige tijden (aan/uit, standaard aan)<br>Fonkels (schuif, standaard 30%) |
| 24 | Vuur | `vuur` | Vlammen die omhoog lekken, met vonken. | Vlamhoogte (schuif, standaard 55%)<br>Onrust (schuif, standaard 50%)<br>Soort: **Rood** / Blauw gas / Groen / Regenboog<br>Vonken omhoog (aan/uit, standaard uit) |
| 25 | Bliksem | `bliksem` | Bliksemflitsen met vertakkingen en naflikkeren. | Hoe vaak (schuif, standaard 40%)<br>Vertakkingen (schuif, standaard 30%)<br>Naflikkeren (aan/uit, standaard aan)<br>Regen (aan/uit, standaard uit)<br>Kleur flits: **Wit** / Blauw / Paars<br>Gerommel minimaal (schuif, standaard 50%)<br>Narommelen minimaal (1-20 s) (schuif, standaard 30%)<br>Gerommel maximaal (schuif, standaard 80%)<br>Narommelen maximaal (1-20 s) (schuif, standaard 60%)<br>Startplek: **Bovenkant** / Overal<br>Zigzag (schuif, standaard 40%)<br>Lengte (schuif, standaard 100%) |

### Winter

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 18 | Sneeuw | `sneeuw` | Vallende sneeuw met wind; blijft eventueel liggen. | Hoeveelheid (schuif, standaard 50%)<br>Grootte (schuif, standaard 40%)<br>Wind (schuif, standaard 50%)<br>Blijft liggen op wielen (aan/uit, standaard aan)<br>Achtergrond (schuif, standaard 30%) |
| 26 | Noorderlicht | `noorderlicht` | Golvend noorderlicht in groen, blauw of roze. | Palet: **Groen-blauw** / Roze-paars / Alle<br>Golfgrootte (schuif, standaard 50%)<br>Helderheid (schuif, standaard 100%)<br>Donkere stukken (schuif, standaard 50%) |
| 27 | Kaarsjes | `kaarsjes` | Flakkerende kaarsjes die af en toe uitwaaien. | Flakkeren (schuif, standaard 50%)<br>Kleurtemperatuur (schuif, standaard 30%)<br>Af en toe uitwaaien (aan/uit, standaard uit)<br>Helderheid (schuif, standaard 100%) |
| 35 | Snoepstok | `snoepstok` | Rood-witte schuine strepen, zoals een zuurstok. | Streepbreedte (schuif, standaard 40%)<br>Hoek (schuif, standaard 25%)<br>Tweede kleur: **Wit** / Groen / Goud<br>Richting: **Omhoog** / Omlaag |
| 36 | Kerstboom | `kerstboom` | Knipperende kerstboomlampjes in groepjes. | Knippertempo (schuif, standaard 40%)<br>Groepjes (aantal 2–6, standaard 4)<br>Kleurenset: **Klassiek** / Warm wit / Koud / Regenboog<br>Zacht faden (aan/uit, standaard uit) |
| 37 | Rijp | `rijp` | IJs dat langzaam bevriest en glinstert. | Snelheid bevriezen (schuif, standaard 50%)<br>Hoe lang bevroren (schuif, standaard 30%)<br>Glinsteren (schuif, standaard 40%)<br>IJskleur: Wit / **Blauw** / Paars |
| 38 | Sterrenhemel | `sterrenhemel` | Fonkelende sterren met af en toe een vallende ster. | Aantal sterren (schuif, standaard 40%)<br>Vallende ster (hoe vaak) (schuif, standaard 40%)<br>Nachtkleur (kleur)<br>Fonkelsnelheid (schuif, standaard 50%) |
| 39 | Cadeautjes | `cadeautjes` | Vallende cadeautjes in kerstkleuren. | Hoeveelheid (schuif, standaard 50%)<br>Grootte (schuif, standaard 50%)<br>Valsnelheid (schuif, standaard 50%)<br>Kleuren: Kerst / Pastel / **Willekeurig** |
| 90 | Kerstslinger | `kerstslinger` | Kerstkleuren (rood, groen, goud, wit) stromen over de figuur, met twinkels. | – |
| 94 | Sneeuwbol | `sneeuwbol` | Een geschudde sneeuwbol: vlokken wervelen rond, dwarrelen neer en blijven op randen liggen. | Hoeveelheid (schuif, standaard 60%)<br>Schudden om de … s (schuif, standaard 22%)<br>Schudkracht (schuif, standaard 60%)<br>Valsnelheid (schuif, standaard 40%)<br>Sneeuwkleur: **Wit** / Goud / Zilverblauw / Glitter regenboog<br>Achtergrond (schuif, standaard 15%)<br>Blijft liggen (aan/uit, standaard aan) |
| 95 | Ouderwetse lampjes | `kerstlampen` | Ouderwetse gekleurde kerstlampen die traag aan- en uitgloeien, soms hapert er één. | Lampafstand (schuif, standaard 40%)<br>Lampgrootte (schuif, standaard 50%)<br>Tempo (schuif, standaard 40%)<br>Hoeveel tegelijk aan (schuif, standaard 60%)<br>Kleurenset: **Klassiek** / Warm wit / Pastel / Accent<br>Nagloeien (schuif, standaard 50%)<br>Plaatsing: **Langs de strip** / Over het vlak<br>Haperende lamp (aan/uit, standaard aan) |

### Spel

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 28 | Pac-Man | `pacman` | Pac-Man eet stippen over het netwerk van buur-leds, achtervolgd door spookjes. | Spookjes (aantal 0–50, standaard 3)<br>Stippen (aan/uit, standaard aan)<br>Krachtpil (aan/uit, standaard aan)<br>Snelheid (schuif, standaard 40%) |
| 46 | Snake | `snake` | Snake kruipt over de figuur en eet appels. | Startlengte (aantal 2–40, standaard 6)<br>Appels (schuif, standaard 50%)<br>Kleur (kleur)<br>Snelheid (schuif, standaard 40%)<br>Regenboog (aan/uit, standaard uit)<br>Bonusblokjes (aan/uit, standaard aan) |
| 47 | Tetris | `tetris` | Tetris: blokken vallen tot het veld vol is. | Valsnelheid (schuif, standaard 50%)<br>Blokgrootte: 1 / **2** / 3<br>Kleuren: **Regenboog** / Kerst<br>Willekeurige kleuren (aan/uit, standaard aan) |
| 48 | Pingpong | `pingpong` | Pingpong met een bal en twee batjes. | Balgrootte (schuif, standaard 50%)<br>Batjes (schuif, standaard 50%)<br>Ontwerp zichtbaar (aan/uit, standaard uit)<br>Balsnelheid (schuif, standaard 50%) |
| 61 | Mieren | `mieren` | Mieren lopen over het netwerk en volgen elkaars spoor. | Aantal mieren (aantal 1–24, standaard 8)<br>Snelheid (schuif, standaard 40%)<br>Spoor blijft (schuif, standaard 50%)<br>Spoor volgen (schuif, standaard 60%)<br>Spoorkleur (kleur) |
| 62 | Botsautootjes | `botsautos` | Botsautootjes rijden en botsen. | Aantal auto's (aantal 2–8, standaard 4)<br>Snelheid (schuif, standaard 50%)<br>Lengte (aantal 1–12, standaard 4)<br>Baan: **Langs de strip** / Over het netwerk<br>Ontwerp zichtbaar (schuif, standaard 5%) |
| 65 | Domino | `domino` | Dominostenen vallen om en worden weer opgezet. | Valsnelheid (schuif, standaard 50%)<br>Opzetten: **Terug lopen** / Vanaf het begin / Alles tegelijk<br>Kleur: **Eigen kleuren** / Accent / Regenboog / Wit<br>Liggend zichtbaar (schuif, standaard 8%)<br>Versnellen (aan/uit, standaard aan) |
| 79 | Tikkertje | `tikkertje` | Tikkertje: de tikker jaagt op de lopers. | – |
| 80 | Schilder | `schilder` | Een schilder verft led voor led de figuur vol. | – |
| 81 | Doolhof-oplosser | `doolhof` | Een doolhof wordt opgelost over het buren-netwerk. | – |
| 82 | Kettingreactie | `kettingreactie` | Een kettingreactie springt van led naar led. | – |
| 83 | Memory | `memory` | Memory: stukken lichten op en zoeken hun paar. | – |
| 101 | Popcorn | `popcorn` | Popcorn plopt onderaan open, vliegt in een boog omhoog en valt terug. | Hoeveelheid (schuif, standaard 45%)<br>Vullen van (hoogte) (schuif, standaard 30%)<br>Vullen tot (hoogte) (schuif, standaard 90%)<br>Zwaartekracht (schuif, standaard 50%)<br>Kleur: **Popcorn** / Regenboog / Accent<br>Korrelgrootte (schuif, standaard 40%)<br>Pan zichtbaar (aan/uit, standaard aan) |
| 102 | Game of Life | `gameoflife` | Conway's Game of Life op een raster; jonge en oude cellen hebben eigen kleuren. | Rastergrootte (aantal 8–48, standaard 24)<br>Tempo (schuif, standaard 35%)<br>Kleur: **Leeftijd** / Regenboog / Accent / Groen<br>Nagloeien (schuif, standaard 50%)<br>Startdichtheid (schuif, standaard 35%)<br>Opnieuw na stilstand (aan/uit, standaard aan) |
| 103 | Verkeerslicht | `verkeerslicht` | Een stoplicht met echte tijden: groen, oranje en rood, of knipperend oranje. | Groentijd (schuif, standaard 30%)<br>Oranjetijd (schuif, standaard 30%)<br>Roodtijd (schuif, standaard 30%)<br>Indeling: **Banden boven-onder** / Banden links-rechts / Drie lampen<br>Knipperend oranje (nachtstand) (aan/uit, standaard uit)<br>Groen knippert voor oranje (aan/uit, standaard uit)<br>Achtergrond (uit-lampen) (schuif, standaard 12%) |

### Natuur

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 52 | Vuurvliegjes | `vuurvliegjes` | Vuurvliegjes die zachtjes oplichten en rondzweven. | Aantal (schuif, standaard 50%)<br>Grootte (schuif, standaard 40%)<br>Knippertempo (schuif, standaard 50%)<br>Kleur (kleur)<br>Ontwerp zichtbaar (schuif, standaard 5%) |
| 53 | Golven aan zee | `zeegolven` | Golven die aanrollen met schuim. | Golftempo (schuif, standaard 50%)<br>Vullen tot (schuif, standaard 100%)<br>Richting: **Van links** / Van rechts / Van onder / Van boven<br>Schuim (schuif, standaard 50%)<br>Waterkleur (kleur)<br>Vullen van (schuif, standaard 25%) |
| 54 | Zonsopkomst | `zonsopkomst` | Een zon komt langzaam op (en eventueel weer onder). | Duur zonsopkomst (schuif, standaard 20%)<br>Vasthouden (schuif, standaard 30%)<br>Daarna: **Opnieuw** / Blijven staan / Zonsondergang<br>Zon zichtbaar (aan/uit, standaard aan)<br>Helderheid (schuif, standaard 100%) |
| 55 | Herfstbladeren | `herfstbladeren` | Vallende herfstbladeren in de wind. | Hoeveelheid (schuif, standaard 50%)<br>Grootte (schuif, standaard 40%)<br>Valsnelheid (schuif, standaard 50%)<br>Wind (schuif, standaard 50%)<br>Ontwerp zichtbaar (schuif, standaard 10%) |
| 56 | Onweer op afstand | `onweer` | Onweer in de verte: flitsen achter wolken. | Hoe vaak (schuif, standaard 40%)<br>Grootte wolk (schuif, standaard 50%)<br>Kleur flits: **Wit** / Blauw / Paars / Oranje<br>Helderheid (schuif, standaard 70%)<br>Wolken zichtbaar (schuif, standaard 35%) |
| 69 | Waterval | `waterval` | Water stort omlaag met schuim. | – |
| 70 | Bloei | `bloei` | Bloemen groeien en bloeien op. | – |
| 72 | Getijden | `getijden` | Het water stijgt en zakt met eb en vloed. | – |
| 98 | Zeepbellen | `zeepbellen` | Zeepbellen met een glanzende regenboogrand stijgen wiebelend op en knappen met een spatje. | Aantal (aantal 1–16, standaard 6)<br>Grootte van (schuif, standaard 30%)<br>Grootte tot (schuif, standaard 70%)<br>Stijgsnelheid (schuif, standaard 40%)<br>Wiebelen (schuif, standaard 50%)<br>Glans: **Regenboog** / Zilver / Accent<br>Knappen (aan/uit, standaard aan)<br>Vullen van (knaphoogte) (schuif, standaard 40%)<br>Vullen tot (knaphoogte) (schuif, standaard 100%) |
| 99 | Wolken | `wolken` | Zachte kleurwolken die langzaam met de wind over de figuur drijven. | Palet: **Pastel** / Avondrood / Kerst / Tinten accent<br>Windrichting: **Naar rechts** / Naar links / Omhoog / Omlaag / Schuin<br>Windsnelheid (schuif, standaard 30%)<br>Wolkgrootte (schuif, standaard 50%)<br>Contrast (donkere gaten) (schuif, standaard 35%)<br>Helderheid (schuif, standaard 80%) |

### Ruimte

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 57 | Warp-snelheid | `warp` | Sterren schieten langs: warp-snelheid. | Aantal sterren (schuif, standaard 50%)<br>Snelheid (schuif, standaard 50%)<br>Streeplengte (schuif, standaard 50%)<br>Kleur: **Wit** / Blauwwit / Regenboog / Accent<br>Middelpunt: **Middelpunt (rol)** / Midden van de kaart / Focus |
| 58 | Zwart gat | `zwartgat` | Spiraalarmen draaien een zwart gat in. | Draaisnelheid (schuif, standaard 50%)<br>Armen (aantal 1–5, standaard 2)<br>Grootte gat (schuif, standaard 40%)<br>Kleur: **Paars-blauw** / Vuur / Regenboog / Accent<br>Middelpunt: **Middelpunt (rol)** / Midden van de kaart / Focus |
| 59 | Pulsar | `pulsar` | Een draaiende pulsarbundel die nagloeit. | Draaisnelheid (schuif, standaard 50%)<br>Bundelbreedte (schuif, standaard 30%)<br>Nagloeien (schuif, standaard 40%)<br>Kleur: **Wit** / Accent / Nieuwe kleur per ronde / Regenboog<br>Middelpunt: **Middelpunt (rol)** / Midden van de kaart / Focus |
| 60 | Caleidoscoop | `caleidoscoop` | Gespiegeld kleurpatroon zoals in een caleidoscoop. | Tempo (schuif, standaard 50%)<br>Schaal (schuif, standaard 50%)<br>Spiegeling: **4 kwadranten** / 8 delen<br>Palet: **Regenboog** / Vuur / IJs / Kerst<br>Middelpunt: **Middelpunt (rol)** / Midden van de kaart / Focus |
| 63 | Vuurtoren | `vuurtoren` | Een vuurtorenbundel draait rond. | Draaisnelheid (schuif, standaard 30%)<br>Bundelbreedte (schuif, standaard 50%)<br>Gloed rest (schuif, standaard 15%)<br>Draaipunt: **Middelpunt (rol)** / Top / Midden van de kaart<br>Kleur: **Warm wit** / Wit / Accent / Eigen kleuren |
| 104 | Julia-fractal | `julia` | Een langzaam veranderende Julia-fractal over de hele figuur, met lopende kleuren. | Snelheid (schuif, standaard 30%)<br>Zoom (schuif, standaard 40%)<br>Detail (schuif, standaard 60%)<br>Palet: **Vuur** / IJs / Regenboog / Accent<br>Draaien (aan/uit, standaard aan)<br>Kleuren laten lopen (schuif, standaard 30%) |
| 105 | Lissajous | `lissajous` | Lichtpunten tekenen een Lissajous-figuur met een lang nagloeiend spoor. | Snelheid (schuif, standaard 40%)<br>Spoorlengte (schuif, standaard 60%)<br>Verhouding: 1:2 / 2:3 / 3:4 / 3:5 / **Wisselend**<br>Lijndikte (schuif, standaard 40%)<br>Kleur: **Regenboog langs het spoor** / Accent / Wit<br>Aantal punten (aantal 1–3, standaard 2) |
| 108 | Zonnestralen | `zonnestralen` | Draaiende, pulserende kleurstralen vanuit een gloeiende kern. | Middelpunt: Focus / **Middelpunt** / Midden figuur<br>Aantal stralen (aantal 3–24, standaard 12)<br>Draaisnelheid (schuif, standaard 30%)<br>Straalbreedte (schuif, standaard 45%)<br>Kleur: **Regenboog** / Warm / Kerst / Accent<br>Pulseren (schuif, standaard 50%)<br>Vullen tot (schuif, standaard 100%) |

### Feest

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 64 | Stadionwave | `stadionwave` | Een stadionwave gaat door de figuur. | Snelheid (schuif, standaard 50%)<br>Breedte golf (schuif, standaard 40%)<br>Richting: **Links-rechts** / Rechts-links / Heen en weer<br>Kleur: **Eigen kleuren** / Regenboog / Accent / Wit<br>Opstaan in de hoogte (aan/uit, standaard aan) |
| 66 | Confetti-kanon | `confetti` | Een kanon schiet confetti de lucht in. | Aantal deeltjes (schuif, standaard 50%)<br>Kracht (schuif, standaard 50%)<br>Waaierbreedte (schuif, standaard 50%)<br>Kanon: **Onder midden** / Middelpunt (rol) / Links en rechts / Willekeurig<br>Pauze (schuif, standaard 30%)<br>Vullen van (hoogte) (schuif, standaard 60%)<br>Vullen tot (hoogte) (schuif, standaard 100%) |
| 67 | Glitterbal | `glitterbal` | Glitter flitst over de eigen kleuren. | Hoeveelheid glitter (schuif, standaard 50%)<br>Basiskleur: **Eigen kleuren** / Eigen kleur / Accent<br>Eigen kleur (kleur)<br>Basis helderheid (schuif, standaard 35%)<br>Glitterduur (schuif, standaard 30%) |
| 68 | Neonbord | `neonbord` | Delen gaan flikkerend aan zoals een neonbord. | Tussentijd (schuif, standaard 40%)<br>Flikkeren (schuif, standaard 50%)<br>Aan blijven (schuif, standaard 40%)<br>Kleuren: **Eigen kleuren** / Neon roze / Neon blauw / Regenboog per deel<br>Delen zonder groepen (aantal 2–16, standaard 6)<br>Haperen (hoe vaak, 0 = nooit) (schuif, standaard 50%) |
| 84 | Lichtjesparade | `parade` | Een parade van gekleurde blokjes. | – |
| 85 | Valentijn | `valentijn` | Een kloppend hart in rood en roze. | – |
| 86 | Halloween | `halloween` | Griezelige gloed met spookjes en een oog. | – |
| 87 | Pasen | `pasen` | Gekleurde paaseieren verschijnen. | – |
| 88 | Koningsdag | `koningsdag` | Oranje golven en de Nederlandse vlag. | – |
| 91 | Stroboscoop | `stroboscoop` | Stroboscoop: reeksen korte flitsen met een pauze. Let op: flitsen is niet voor iedereen prettig. | – |
| 92 | Praten | `praten` | Licht dat vanuit de focus of het midden praat, met willekeurige uitslagen. | – |
| 97 | Ogen in het donker | `ogen` | Paren ogen gaan open in het donker, knipperen, kijken opzij en sluiten weer. | Aantal paren (aantal 1–8, standaard 4)<br>Hoe vaak (schuif, standaard 50%)<br>Oogafstand/grootte (schuif, standaard 40%)<br>Knipperen (aan/uit, standaard aan)<br>Kleur: **Kattenogen (geel/groen)** / Rood / Wit / Accent<br>Achtergrond (schuif, standaard 5%)<br>Hoe lang open (schuif, standaard 50%) |

### Techniek

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 71 | Zandloper | `zandloper` | Een zandloper loopt leeg en draait om. | – |
| 73 | Radar met echo's | `radarecho` | Radar met echo's die blijven nagloeien. | – |
| 74 | Hartmonitor | `hartmonitor` | Een hartmonitor met piek en flits. | – |
| 75 | Laserscan | `laserscan` | Laserlijnen scannen over de figuur. | – |
| 76 | Glitch | `glitch` | Digitale storing: blokjes, ruis en kleurverschuiving. | – |
| 77 | Laadbalk | `laadbalk` | Een laadbalk die volloopt. | – |
| 78 | Hologram | `hologram` | Flikkerende hologramlijnen. | – |
| 106 | DNA-spiraal | `dna` | Een draaiende dubbele helix met diepte en sporten tussen de strengen. | Draaisnelheid (schuif, standaard 40%)<br>Windingen (schuif, standaard 40%)<br>Breedte (schuif, standaard 75%)<br>Kleur streng 1 (kleur)<br>Kleur streng 2 (kleur)<br>Sporten (aan/uit, standaard aan)<br>Richting: **Staand** / Liggend |

### Tekst

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 89 | Tekstscroller | `tekst` | Lopende tekst. Elk ontwerp heeft 8 teksten; de optie Tekst kiest welke. Met %tijd%, %temp%, %weer% en meer vul je iets in. | – |
| 110 | Afbeelding | `afbeelding` | Je eigen plaatje of geanimeerde GIF op de figuur. Kies de afbeelding bij de opties; elk ontwerp heeft er één. | Snelheid (schuif, standaard 50%)<br>Helderheid (schuif, standaard 100%)<br>Overvloeien (schuif, standaard 0%)<br>Herhalen (aan/uit, standaard aan) |

### Overig

| ID | Naam | Code | Wat het doet | Opties |
|---:|---|---|---|---|
| 0 | Looplicht | `chase` | Een paar leds lopen langs de strip; elke zoveelste led is rood. Om te testen of de strip klopt. | Snelheid (schuif, standaard 50%)<br>Elke N-de led rood (aantal 5–100, standaard 50)<br>Lengte (aantal 1–20, standaard 1) |
| 1 | Scanpatroon | `map` | Het knipperpatroon voor de scanner. Niet aanpassen: de scanner verwacht precies dit patroon. | – |
| 22 | Show | `show` | Speelt een show af. | – |
| 32 | Aftellen | `aftellen` | Telt af en eindigt met vuurwerk. | Afteltijd: 10 s / 30 s / **60 s**<br>Vuurwerk (minuten) (aantal 1–30, standaard 10)<br>Balkkleur (kleur)<br>Flitsen laatste 10 s (aan/uit, standaard aan) |
| 33 | Klok | `klok` | Een klok met wijzers over de figuur. | Wijzerdikte (schuif, standaard 50%)<br>Secondewijzer (aan/uit, standaard uit)<br>Kwartier-zwaai (aan/uit, standaard aan)<br>Kleuren: **Goud-wit** / Rood-groen / Blauw-wit<br>Achtergrond (schuif, standaard 18%)<br>Knipperen op heel/half uur (aan/uit, standaard aan)<br>Willekeurige kleuren (aan/uit, standaard uit) |
| 51 | Scène | `scene` | Speelt een scène af. | – |
| 109 | TV-licht | `tvlicht` | Het flakkerende licht van een tv in een donkere kamer, met scènewissels. | Hoe vaak scènewissel (schuif, standaard 50%)<br>Flakkeren (schuif, standaard 50%)<br>Kleurtint: **Koel** / Warm / Kleurrijk<br>Licht vanaf: **Links** / Rechts / Onder / Overal<br>Helderheid (schuif, standaard 80%) |

<!-- plan-modi:end -->

## 8. Demo-taal

Een demo is tekst (en in de pagina blokken). Belangrijkste regels:

| Regel | Wat |
|---|---|
| `play <modus> <s>` | speel een modus (ID of code) zo lang; `0` = zetten en door |
| `scene <i> <s>` · `show <i> <s>` | speel een scène of show |
| `wait <s>` | wachten |
| `trans <0\|1\|2> <s>` | volgende overgang: hard, via zwart, mengen |
| `color <groep> <rrggbb>` · `uncolor <groep>` | kleur over een groep leggen en weghalen |
| `fx <groep> …` · `bright <%>` · `off` · `clear` | effect, helderheid, alles uit, alles weer normaal |
| `repeat N { … }` · `forever { … }` | herhalen |
| `together { … }` · `random { … }` · `do { … }` | tegelijk (max 4 draden), willekeurig één, groeperen |
| `if weekend\|weekday\|chance P\|time A B\|month M\|a = N … { } else { }` | voorwaarden |
| `set a N` · `add a N` | tellers a–d |
| `ontap { … }` | reageren op een tik |
| `stop` | demo stoppen, terug naar wat er speelde |

## 9. Grenzen

| Wat | Grens | Opmerking |
|---|---|---|
| Leds per ontwerp | 1000 | ook de grens van het scanpatroon (10 bits) |
| Ontwerpen | 8 | als tekstbestand in de opslag |
| Groepen per ontwerp | 32 | één niveau hoofdgroepen |
| Wielen | 4 | rol `wiel` |
| Scènes / lagen | 16 per ontwerp / 6 per scène | elke laag kost 5 bytes per led werkgeheugen |
| Shows / onderdelen | 8 per ontwerp / 64 per show | duur 5–3600 s per onderdeel |
| Demo's | 12 per ontwerp | max 4 draden, max 8 bovenlagen, max 64 stappen per draad per beeld |
| Tijdvakken | 6 per ontwerp | |
| Eigen paletten | 4 per ontwerp | naast de ingebouwde |
| Teksten (tekstscroller) | 8 per ontwerp, 120 bytes per tekst | |
| Opties | 12 per modus | |
| Afbeelding (modus 110) | 1 per ontwerp, max 24 KB, max 256 kleuren | langere GIF's worden ingekort (de duur blijft) |
| Beelden per seconde | ±30 µs per led: ~66 bij 500 leds, ~33 bij 1000 | |
| Flits | 1–25 per seconde | stopt na 10 s zonder contact |
| Crossfader | – | stopt na 60 s zonder contact |
| Opslag | 128 KB voor alle ontwerpen en afbeeldingen | |
| Firmware | ±1,84 MB van 1,97 MB (93%) | nog ±120 KB vrij voor nieuwe functies |
| Werkgeheugen | ±66 KB vrij tijdens het draaien | |

## 10. Beperkingen

- **Crossfader:** tijdens het mengen staat de oude bron stil op zijn laatste beeld; alleen de nieuwe speelt live.
  Twee bronnen tegelijk live past niet in het geheugen.
- **Rol-animaties** (Zwaaien, Wielen, Fietsen, Ho-ho-ho) werken alleen met de juiste rollen en kunnen niet los in
  een show. Zet ze in een scène.
- **Dezelfde animatie twee keer in één scène** deelt de interne toestand. Het resultaat is dan anders dan je
  verwacht.
- **Overlappende groepen:** de basiskleur van een led komt van de *onderste* groep met een kleur. Een laag met
  "kleur van de groep" kan daardoor een andere kleur tonen.
- **Niet als laag in een scène:** Map-patroon, Show, Scène en Bliksem.
- **Afbeelding:** niet in export of back-up. Als het aantal leds niet klopt, krijgen alleen de eerste leds een kleur.
- **Tijd:** tijdvakken, zon en dimmen werken pas als de tijd via internet bekend is. Het tijdschema "uit" wint van
  een tijdvak.
- **Andere aantallen:** een ander aantal leds laat de gescande posities vervallen.
- **Netwerk:**
  - `.local` werkt niet op alle Android-telefoons; gebruik dan het IP-adres;
  - alleen 2,4 GHz-wifi.
- **Dichte ontwerpen:** de plaatjes bij groepen zijn klein. Fijne verschillen (bv. rand en binnenkant van een
  letter) zie je beter in het grote voorbeeld.
- **Ruimte:** de flash is voor 93% vol, dus grote nieuwe functies passen maar beperkt.

## 11. Veiligheid en privacy

- Opslaan gaat via een tijdelijk bestand. Een stroomonderbreking laat de vorige versie staan.
- Nood-modus: loopt hij twee keer vlak na het opstarten vast, dan start hij zonder profiel en blijven wifi en
  updaten werken.
- Een wachtwoord op de pagina en de update. De setup-hotspot blijft bruikbaar voor de wifi-wizard.
- De back-up bevat geen wifi-gegevens en geen wachtwoord.
- Stroomlimiet: het beeld wordt evenredig gedimd vlak voor het versturen.
- Flits en strobo stoppen vanzelf. De stroboscoop-modus heeft een waarschuwing.
- Het weer stuurt alleen de afgeronde locatie (±1 km) naar Open-Meteo. Staat het weer uit, dan gaat er niets heen.

## 12. Testen

- `node tools/test_all.js` voert **320 tests** uit op de WebAssembly-simulatie, in een paar seconden. Getest worden:
  - elke modus op elk testontwerp;
  - demo's, shows, scènes, tijdvakken, opstarten en even tonen;
  - groepen, samenvoegen en teksten;
  - de parser van de blokkeneditor;
  - afbeelding, live-knoppen en voorbeeldinhoud.
- `tools/test/check_web.js` controleert de syntax van de webbestanden.
- Dezelfde test draait bij elke push op GitHub.
- **Nog niet op echte leds getest:**
  - afbeelding/GIF-weergave;
  - Flits, Zwart en de crossfader;
  - het bedieningsscherm volledig scherm op een tablet;
  - een laag plakken naar een ander ontwerp.

## 13. Ideeën en volgende stappen

| # | Idee | Stand |
|---|---|---|
| 1 | **Muziek via de telefoon**: de pagina luistert via de microfoon en stuurt volume en bas/midden/hoog; animaties en scènes reageren op de beat. Later eventueel een I2S-microfoon op de ESP | uitgesteld |
| 2 | **Extern aansturen via E1.31/Art-Net**: een modus "Extern" voor xLights, Jinx! of QLC+ (muziekshows), met de gescande posities voor de mapping | open |
| 3 | **Camera live op de leds**: wat de telefooncamera ziet op de vorm (±1,5 KB per beeld bij 500 leds) | open |
| 4 | **MIDI-controller** via Web MIDI: knoppen en schuiven voor helderheid, scènes en strobo | open |
| 5 | Afbeelding meenemen in export en back-up | open |
| 6 | Crossfader met twee live bronnen, als er geheugen vrijkomt | open |
| – | Afbeelding/GIF, live-knoppen, bedieningsscherm, laag kopiëren | klaar |

## 14. Werkwijze

```
python tools/build_sim.py          # firmware als WebAssembly (simulatie)
python web/embed.py                # webpagina en simulatie in de firmware zetten
node tools/test_all.js             # alle tests moeten PASS zijn
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs firmware/KerstmanLeds
curl -F "firmware=@KerstmanLeds.ino.bin" http://ropelight-studio.local/api/update
```

**Dit plan en de README bijwerken** na een wijziging aan modi of opties:

```
node tools/make_mode_previews.js <ontwerp.txt> modes.json
python tools/make_plan_modes.py modes.json        # hoofdstuk 7 van dit plan
python tools/make_mode_previews.py modes.json …   # tabel in de README
```

Elke wijziging wordt getest en gecompileerd voordat hij op de controller komt. Commit en push gaan rechtstreeks
naar `main`.
