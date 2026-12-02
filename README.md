<p align="center"><img src="docs/brand/logo.png" alt="RopeLight Studio" width="420"></p>

# RopeLight Studio

Lichtslangen in elke vorm, met animaties die de vorm kennen. Het eerste ontwerp is een fietsende kerstman.

ESP32-C3 Super Mini, WS2812B-lichtslang met **516 leds**, data op **GPIO5**.

```
firmware/KerstmanLeds/   Arduino-sketch (ook te bouwen met PlatformIO)
mapper/decode.py         filmpje -> led-posities (ledmap.json, preview, ledmap.h, of via wifi)
mapper/simulate.py       testvideo maken; check.py vergelijkt met de waarheid
tools/make_examples.py   voorbeeldontwerpen (rasters, tekst) maken in examples/
tools/build_sim.py       de firmware als WebAssembly bouwen (web/sim.wasm, simulatie in de browser)
tools/record_demos.py    de demo-video's opnemen (Playwright + Edge)
firmware/sim/            vervangers voor Arduino/ESP-onderdelen voor de simulatie
```

In het kort:

- **Demo's met blokken**: bouw zelf een programma zoals in Scratch (herhaal, kies willekeurig, als&hellip;dan, bij tik) en
  zet het in een show of op vaste tijden.
- **Simulatie in de browser**: dezelfde firmware als WebAssembly in je telefoon. Probeer een ander ontwerp, terwijl
  RopeLight gewoon doorspeelt.
- **110 animatiemodi** (0–88 en 90–110, waaronder je eigen **afbeelding of GIF**) in groepen, plus eigen **scènes** (lagen, stappen, paletten) en **shows**.
- **Eigen ontwerpen** voor elke vorm, tot **1000 leds**, ook rasters/ledmatrixen en
  **simulatie-ontwerpen** die alleen in het voorbeeld spelen.
- **Eigen led-driver**: asynchrone RMT, 3 bytes per led, maximaal ~66 beelden per seconde op 516 leds.
- **Stroom en voeding** (limiet in watt, rekenhulp voor je voeding), **wachtwoord** op de webpagina, **volledige back-up** en firmware bijwerken vanuit de pagina.
- **Klok, zon en weer**: 's nachts zachter, aan bij zonsondergang en uit bij zonsopkomst, temperatuur en weer in de
  tekstscroller.
- **App op je beginscherm**: de pagina met een eigen icoon, als een app.
- **Live-knoppen**: **Flits** (stroboscoop zolang je drukt), **Zwart** (alles meteen uit, de animatie loopt door) en een
  **crossfader** die mengt naar een animatie, scène, demo of show, zoals een DJ-mengpaneel.
- **Bedieningsscherm**: grote tegels voor een tablet aan de muur of op een feest (`http://ropelight-studio.local/#bediening`).

## Screenshots

Rechtstreeks van RopeLight met de kerstman als ontwerp (`python tools/make_screenshots.py`), op drie formaten:
**mobiel** (375 px breed, hieronder per onderdeel), **[tablet](#op-een-tablet)** (768 px) en
**[desktop](#op-een-desktop)** (1440 px). Bovenaan (of links) staat steeds het live voorbeeld: de echte led-kleuren
op hun gescande plek. Alle screenshots per formaat: [`docs/screenshots`](docs/screenshots) (mobiel),
[`docs/screenshots/tablet`](docs/screenshots/tablet) en [`docs/screenshots/desktop`](docs/screenshots/desktop).

### Spelen

| Animatiegroepen | Opties van een animatie | Shows kiezen |
|:---:|:---:|:---:|
| <img src="docs/screenshots/01-spelen.jpg" width="230"> | <img src="docs/screenshots/02-opties.jpg" width="230"> | <img src="docs/screenshots/03-spelen-shows.jpg" width="230"> |
| Groepen als knoppen; tik om te spelen. | Per animatie eigen instellingen, ook als favoriet te bewaren. | Bij Live kies je een show van het ontwerp. |

| Demo's spelen |
|:---:|
| <img src="docs/screenshots/25-spelen-demos.jpg" width="230"> |
| Je eigen demo's staan ook bij Spelen. |

### Maken: ontwerpen en groepen

| Actief ontwerp | Alle ontwerpen | Nieuw: raster / ledmatrix |
|:---:|:---:|:---:|
| <img src="docs/screenshots/04-maken-ontwerp.jpg" width="230"> | <img src="docs/screenshots/05-ontwerpen.jpg" width="230"> | <img src="docs/screenshots/06-wizard-raster.jpg" width="230"> |
| Naam, aantal leds, pin, simulatie; de groepen staan eronder. | Kerstman, tekst "Eric", drie rasters, RopeLight en Matrixbord. | De wizard rekent de posities zelf uit. |

| Groepen | Groep bewerken | Rollen |
|:---:|:---:|:---:|
| <img src="docs/screenshots/07-groepen.jpg" width="230"> | <img src="docs/screenshots/08-groep-bewerken.jpg" width="230"> | <img src="docs/screenshots/09-rollen.jpg" width="230"> |
| Onderdelen met kleur en rol; de volgorde telt. | Leds kiezen op het voorbeeld (tikken, rechthoek, van–tot). | Rollen sturen de speciale animaties; "Altijd uit" verbergt leds. |

### Maken: scènes en shows

| Scènes | Paletten | Sjablonen |
|:---:|:---:|:---:|
| <img src="docs/screenshots/10-scenes.jpg" width="230"> | <img src="docs/screenshots/11-paletten.jpg" width="230"> | <img src="docs/screenshots/15-sjablonen.jpg" width="230"> |
| Afspelen, bewerken, dupliceren, delen. | 8 ingebouwde en 4 eigen paletten. | Een kant-en-klaar begin voor een nieuwe scène. |

| Scène-editor | Stappen en tijdlijn | Een laag |
|:---:|:---:|:---:|
| <img src="docs/screenshots/12-scene-editor.jpg" width="230"> | <img src="docs/screenshots/13-stappen-tijdlijn.jpg" width="230"> | <img src="docs/screenshots/14-laag.jpg" width="230"> |
| Speelt live mee terwijl je bewerkt. | Sleep de blokken om de duur te veranderen; de gele streep loopt mee. | Wat, waar, kleur, snelheid, mengen. |

| Show-editor |
|:---:|
| <img src="docs/screenshots/16-show-editor.jpg" width="230"> |
| Onderdelen met eigen duur; overgang hard, via zwart of mengen. |

### Maken: demo's met blokken

| Demo's | Blokkeneditor | De lade |
|:---:|:---:|:---:|
| <img src="docs/screenshots/26-demos.jpg" width="230"> | <img src="docs/screenshots/27-blokken-editor.jpg" width="230"> | <img src="docs/screenshots/28-blokken-lade.jpg" width="230"> |
| Spelen in de simulatie (&#9654;&#128065;) of op RopeLight (&#9654;&#128161;); voorbeelden om mee te beginnen. | Blokken stapelen zoals in Scratch; de witte lijn is waar een nieuw blok komt. | Vijf soorten: starten, afspelen, licht, besturing, tellen. |

| Een blok instellen | Een demo speelt |
|:---:|:---:|
| <img src="docs/screenshots/29-blok-instellen.jpg" width="230"> | <img src="docs/screenshots/30-demo-speelt.jpg" width="230"> |
| Animatie, duur, groep en de opties van die animatie. | Het blok dat speelt licht wit op; hier in de simulatie. |

### Instellen en Systeem

| Instellen | Tijdschema en tijdvakken | Stroomlimiet |
|:---:|:---:|:---:|
| <img src="docs/screenshots/17-instellen.jpg" width="230"> | <img src="docs/screenshots/18-tijdschema.jpg" width="230"> | <img src="docs/screenshots/19-stroomlimiet.jpg" width="230"> |
| Helderheid, snelheid, animatiegroepen aan/uit. | Wanneer RopeLight aan is (tijdvakken staan nu bij Maken &rarr; Wanneer). | Schatting van de stroom en een maximum. |

| Back-up en firmware | Live meetwaarden |
|:---:|:---:|
| <img src="docs/screenshots/20-backup-firmware.jpg" width="230"> | <img src="docs/screenshots/21-systeem-live.jpg" width="230"> |
| Volledige back-up en firmware bijwerken vanuit de pagina. | Wifi, geheugen, beelden per seconde, stroom. |

| Over RopeLight Studio | Handleiding |
|:---:|:---:|
| <img src="docs/screenshots/31-over-logo.jpg" width="230"> | <img src="docs/screenshots/32-handleiding.jpg" width="230"> |
| Logo en versie bij Systeem. | Volledige handleiding met zoeken; achter elk kopje een &#9432;-knop. |

### Simulatie in de browser: andere ontwerpen zonder ledstrip

De simulatie draait in je telefoon; RopeLight speelt ondertussen door (klein beeld rechtsonder).

| Tekst "Eric" (één streng) | Raster 25×25 | Raster 100×10 |
|:---:|:---:|:---:|
| <img src="docs/screenshots/22-simulatie-eric.jpg" width="230"> | <img src="docs/screenshots/23-raster-25x25.jpg" width="230"> | <img src="docs/screenshots/24-raster-100x10.jpg" width="230"> |
| De verbindingen tussen de letters zijn leds met de rol "Altijd uit" (de vage puntjes). | Caleidoscoop op 625 gesimuleerde leds. | Koningsdag op 1000 gesimuleerde leds. |

### Op een tablet

Dezelfde pagina op 768 px: het voorbeeld bovenaan is groter, de knoppen staan ruimer.

| Spelen | Ontwerp en groepen | Groepen met plaatjes |
|:---:|:---:|:---:|
| <img src="docs/screenshots/tablet/01-spelen.jpg" width="260"> | <img src="docs/screenshots/tablet/04-maken-ontwerp.jpg" width="260"> | <img src="docs/screenshots/tablet/07-groepen.jpg" width="260"> |

| Scène-editor | Show-editor | Demo met blokken |
|:---:|:---:|:---:|
| <img src="docs/screenshots/tablet/12-scene-editor.jpg" width="260"> | <img src="docs/screenshots/tablet/16-show-editor.jpg" width="260"> | <img src="docs/screenshots/tablet/27-blokken-editor.jpg" width="260"> |

| Klok en tijdschema | Statistieken | Simulatie: raster 25×25 |
|:---:|:---:|:---:|
| <img src="docs/screenshots/tablet/18-tijdschema.jpg" width="260"> | <img src="docs/screenshots/tablet/21-systeem-live.jpg" width="260"> | <img src="docs/screenshots/tablet/23-raster-25x25.jpg" width="260"> |

### Op een desktop

Op een breed scherm staat het menu links, het voorbeeld in het midden en de bediening rechts, zodat je ziet wat er
gebeurt terwijl je instelt.

| Spelen | Ontwerp en groepen | Groepen met plaatjes |
|:---:|:---:|:---:|
| <img src="docs/screenshots/desktop/01-spelen.jpg" width="300"> | <img src="docs/screenshots/desktop/04-maken-ontwerp.jpg" width="300"> | <img src="docs/screenshots/desktop/07-groepen.jpg" width="300"> |

| Scène-editor | Show-editor | Demo met blokken |
|:---:|:---:|:---:|
| <img src="docs/screenshots/desktop/12-scene-editor.jpg" width="300"> | <img src="docs/screenshots/desktop/16-show-editor.jpg" width="300"> | <img src="docs/screenshots/desktop/27-blokken-editor.jpg" width="300"> |

| Klok en tijdschema | Statistieken | Simulatie: raster 25×25 |
|:---:|:---:|:---:|
| <img src="docs/screenshots/desktop/18-tijdschema.jpg" width="300"> | <img src="docs/screenshots/desktop/21-systeem-live.jpg" width="300"> | <img src="docs/screenshots/desktop/23-raster-25x25.jpg" width="300"> |

Op een pc of tablet naast elkaar: links RopeLight live, in het midden de simulatie.

<img src="docs/screenshots/33-naast-elkaar.jpg" width="700">

## Demo's met blokken

Bij **Maken &rarr; Demo's** bouw je een demo door blokken te stapelen. Tik een blok in de lade onderaan; het komt
op de witte lijn. Tik een blok om het in te stellen. &#9654;&#128065; speelt de demo in de simulatie,
&#9654;&#128161; op RopeLight zelf, en het blok dat speelt licht op.

Uitlegvideo's (promo, eerste demo, oud en nieuw, raster 25&times;25) per apparaat staan in `docs/video/<apparaat>/`;
ze worden gemaakt met `python tools/record_demos.py` (zie [docs/VIDEO_PLAN.md](docs/VIDEO_PLAN.md)).

| Soort | Blokken |
|---|---|
| Starten | bij start · bij tik op RopeLight |
| Afspelen | speel animatie / scène / favoriet / show · wacht · overgang |
| Licht | groep kleur · groep normaal · effect op groep · helderheid · alles uit · bovenlagen weg |
| Besturing | herhaal N keer · herhaal altijd · tegelijk · kies willekeurig · doe · als&hellip;dan&hellip;anders (weekend, doordeweeks, kans, tijd, maand) · stop |
| Tellen | zet a/b/c/d · tel op · als a = / > / < · elke zoveelste keer |

Een demo is ook gewoon tekst (Als tekst, exporteren, back-up):

```
forever {
  trans 2 2
  play 38 10              # Sterrenhemel, 10 s
  random { play 18 8; play 26 8; play 41 8 }
  repeat 3 { color 17 ff0000; wait 0.5; color 17 ffffff; wait 0.5 }
  if chance 30 { play 13 12 }
}
ontap { play 25 3 }
```

Demo's kunnen een onderdeel van een show zijn ("eigen tijd") en in een tijdvak spelen. Het formaat en de API staan
in [ONTWERP.md](ONTWERP.md) (hoofdstuk Demo's).

## Simulatie in de browser

De firmware wordt met emscripten ook gebouwd als WebAssembly (`web/sim.wasm`, 133 kB gzip, uit flash geserveerd).
Bij **Maken &rarr; Ontwerp &rarr; &#128065; Simuleren** draait een ander ontwerp volledig in je telefoon of pc, met
precies dezelfde animaties, scènes, shows en demo's. RopeLight speelt ondertussen gewoon door (klein beeld
rechtsonder). Met de schakelaar **Simulatie / RopeLight** kies je waarvoor je iets kiest; op een breed scherm staan
ze naast elkaar. Wijzigingen aan een niet-actief ontwerp worden in dat ontwerp bewaard.

Bouwen na een firmwarewijziging:

```
python tools/build_sim.py      # emsdk in %USERPROFILE%\emsdk
python web/embed.py
```

## Testen

De tests draaien op dezelfde simulatie (`web/sim.wasm`), dus zonder ledstrip en zonder npm-pakketten:

```
node tools/test_all.js              # alles, duurt een paar seconden
node tools/test_all.js demos text   # alleen deze onderdelen (anims, demos, shows, scenes, text, parser)
node tools/test/check_web.js        # syntax van web/*.js en de inline scripts van de html-pagina's
```

Getest worden: elke animatie op elk ontwerp in `tools/test/fixtures/` (niet helemaal zwart), elke demo een minuut
lang plus vorige/volgende/ga naar, shows en scènes met stappen, de tekstscroller (tekst opslaan, vervangers,
stil-modus) en of de blokkeneditor (`web/blocks.js`) demo-tekst net zo leest als de firmware. Elke test print
PASS of FAIL met de reden; bij een FAIL is de exitcode 1. Na een nieuwe `web/sim.wasm` dus altijd even draaien.

Op GitHub doet de workflow `.github/workflows/test.yml` hetzelfde bij elke push en pull request.

## 1. Uploaden

Arduino IDE: bord **ESP32C3 Dev Module**, **USB CDC On Boot: Enabled**, bibliotheek **Adafruit NeoPixel**.
Nodig: Arduino-ESP32 **3.x** (ESP-IDF 5), want de led-driver gebruikt `driver/rmt_tx.h`.

> Het aantal leds in het ontwerp moet kloppen met de slang: leds voorbij dat aantal krijgen
> geen data en blijven staan zoals ze waren.

## 2. Wifi instellen

Kies één van twee manieren:

- **Via je telefoon:** zonder wifi-gegevens start de ESP meteen een eigen netwerk, en als verbinden met je
  thuisnetwerk 20 s niet lukt ook: **RopeLight-Setup** (wachtwoord `ropelight123`). Verbind daarmee; de pagina
  opent vanzelf, anders `http://192.168.4.1`. Bij **Systeem &rarr; Ander wifi-netwerk** vul je je thuisnetwerk in.
- **Via serial** (USB, 115200 baud, regeleinde Newline): typ `wifi` en volg de stappen.
  `wifi status` vertelt waarom verbinden mislukt (bv. alleen 5 GHz, wachtwoord fout), `ip` geeft het adres,
  `wifi forget` wist het netwerk en `wachtwoord wissen` haalt het paginawachtwoord weg.

Daarna is de bediening te vinden op **http://ropelight-studio.local**, of op het IP-adres (router of log); sommige
Android-telefoons kennen `.local` niet. De ESP blijft het thuisnetwerk opnieuw proberen terwijl het eigen netwerk
aan staat. De helderheid en de ontwerpen blijven bewaard na een herstart.

**Bij opstarten** (Instellingen &rarr; Algemeen, per ontwerp): kies wat RopeLight speelt na aanzetten of een
herstart: een demo, show, scène of animatie. Niets gekozen (standaard, ook na een update): het **testpatroon**,
blokjes van 10 leds rood, groen en blauw over de hele strip (met de gewone helderheid en stroomlimiet), zo zie je
dat alle leds werken. Het blijft staan tot je iets anders kiest. Bestaat het gekozen onderdeel niet meer, dan ook
het testpatroon. Tijdvakken en het tijdschema gaan voor.

## 3. Modi

<!-- modi:begin -->
Alle 111 modi, gesimuleerd op de kerstman (links) en het raster 25x25 (rechts): bewegend (standaard 10 seconden, trage modi langer of versneld; zie `tools/mode_gifs.json`), plus stilstaand 3 momenten (na 1,5, 4 en 7 seconden). Het **ID** gebruik je in de web-API (`/api/mode?m=ID`), de sleutel (`code`) in de tekst van een demo (`play sneeuw 10`). Gemaakt met `tools/make_mode_previews.js` + `.py` en `tools/make_mode_gifs.js` + `.py`.

| ID | Naam | Uitleg | Voorbeeld |
|---:|---|---|---|
| 0 | **Looplicht**<br>`chase` | Een paar leds lopen langs de strip; elke zoveelste led is rood. Om te testen of de strip klopt. <sub>(Overig)</sub><br><br>**Opties:** Snelheid <sub>(50%)</sub> · Elke N-de led rood <sub>(50, 5–100)</sub> · Lengte <sub>(1, 1–20)</sub> | <img src="docs/modes/gif/kerstman/000.gif" width="160"> <img src="docs/modes/gif/raster/000.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/000.png) · [raster](docs/modes/raster/000.png)</sub> |
| 1 | **Scanpatroon**<br>`map` | Het knipperpatroon voor de scanner. Niet aanpassen: de scanner verwacht precies dit patroon. <sub>(Overig)</sub> | <img src="docs/modes/gif/kerstman/001.gif" width="160"> <img src="docs/modes/gif/raster/001.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/001.png) · [raster](docs/modes/raster/001.png)</sub> |
| 2 | **Regenboog**<br>`rainbow` | Regenboog die over de figuur schuift, langs de strip of van links naar rechts. <sub>(Kleur)</sub><br><br>**Opties:** Breedte <sub>(40%)</sub> · Richting <sub>(**Langs strip** / Links-rechts / Boven-onder / Rond)</sub> · Verzadiging <sub>(100%)</sub> · Achteruit <sub>(uit)</sub> | <img src="docs/modes/gif/kerstman/002.gif" width="160"> <img src="docs/modes/gif/raster/002.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/002.png) · [raster](docs/modes/raster/002.png)</sub> |
| 3 | **Links → rechts**<br>`sweepx` | Een gekleurde band die van links naar rechts over de figuur schuift. <sub>(Beweging)</sub><br><br>**Opties:** Breedte band <sub>(40%)</sub> · Kleur <sub>(**Regenboog** / Accent / Eigen kleuren)</sub> · Heen en terug <sub>(uit)</sub> · Achtergrond <sub>(0%)</sub> | <img src="docs/modes/gif/kerstman/003.gif" width="160"> <img src="docs/modes/gif/raster/003.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/003.png) · [raster](docs/modes/raster/003.png)</sub> |
| 4 | **Boven → onder**<br>`sweepy` | Een gekleurde band die van boven naar onder schuift. <sub>(Beweging)</sub><br><br>**Opties:** Breedte band <sub>(40%)</sub> · Kleur <sub>(**Regenboog** / Accent / Eigen kleuren)</sub> · Heen en terug <sub>(uit)</sub> · Achtergrond <sub>(0%)</sub> | <img src="docs/modes/gif/kerstman/004.gif" width="160"> <img src="docs/modes/gif/raster/004.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/004.png) · [raster](docs/modes/raster/004.png)</sub> |
| 5 | **Vanuit midden**<br>`center` | Ringen die vanuit een middelpunt naar buiten (of binnen) lopen. <sub>(Beweging)</sub><br><br>**Opties:** Ringafstand <sub>(50%)</sub> · Middelpunt <sub>(**Midden van de kaart** / Middelpunt (rol) / Focus)</sub> · Richting <sub>(**Naar buiten** / Naar binnen)</sub> · Kleuren <sub>(**Regenboog** / Accent / Eigen kleuren)</sub> · Diepte <sub>(100%)</sub> · Snelheid <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/005.gif" width="160"> <img src="docs/modes/gif/raster/005.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/005.png) · [raster](docs/modes/raster/005.png)</sub> |
| 6 | **Kleuren**<br>`kleuren` | Elke groep in zijn eigen kleur, eventueel langzaam ademend. De rustige basis. <sub>(Vorm)</sub><br><br>**Opties:** Top-delen <sub>(**Rood** / Groen / Blauw / Wit)</sub> · Groene delen <sub>(**Groen** / Rood / Blauw / Wit)</sub> · Wielen <sub>(**Wit** / Goud / Zilver / Regenboog)</sub> · Langzaam ademen <sub>(uit)</sub> | <img src="docs/modes/gif/kerstman/006.gif" width="160"> <img src="docs/modes/gif/raster/006.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/006.png) · [raster](docs/modes/raster/006.png)</sub> |
| 7 | **Zwaaien**<br>`zwaai` | Het deel met de rol Zwaaien zwaait heen en weer (alleen als zo'n groep bestaat). <sub>(Figuur (rollen))</sub><br><br>**Opties:** Zwaaisnelheid <sub>(50%)</sub> · Zwaaiduur <sub>(50%)</sub> · Rust <sub>(40%)</sub> · Kleur zwaaideel <sub>(kleur)</sub> | <img src="docs/modes/gif/kerstman/007.gif" width="160"><br><sub>raster: werkt alleen met de rol Zwaaien (raster heeft geen rollen); stilstaand: [kerstman](docs/modes/007.png) · [raster](docs/modes/raster/007.png)</sub> |
| 8 | **Wielen**<br>`wielen` | Groepen met de rol Wiel draaien rond. <sub>(Figuur (rollen))</sub><br><br>**Opties:** Draaisnelheid <sub>(40%)</sub> · Richting <sub>(**Vooruit** / Achteruit)</sub> | <img src="docs/modes/gif/kerstman/008.gif" width="160"><br><sub>raster: werkt alleen met de rol Wiel (raster heeft geen rollen); stilstaand: [kerstman](docs/modes/008.png) · [raster](docs/modes/raster/008.png)</sub> |
| 9 | **Fietsen**<br>`fietsen` | Groepen met de rol Wiel draaien, de rol Trappen gaat om de beurt en de rol Zwaaien zwaait. <sub>(Figuur (rollen))</sub><br><br>**Opties:** Trapsnelheid <sub>(40%)</sub> · Zwaaien <sub>(aan)</sub> · Trap-delen om de beurt <sub>(aan)</sub> · Wielen volgen trapsnelheid <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/009.gif" width="160"><br><sub>raster: werkt alleen met rollen (raster heeft geen rollen); stilstaand: [kerstman](docs/modes/009.png) · [raster](docs/modes/raster/009.png)</sub> |
| 10 | **Glans**<br>`glans` | Een glanzende lichtband die af en toe schuin over de figuur strijkt. <sub>(Vorm)</sub><br><br>**Opties:** Breedte band <sub>(40%)</sub> · Hoek <sub>(50%)</sub> · Rust <sub>(50%)</sub> · Bereik <sub>(Bovenkant / Bovenste helft / **Alles**)</sub> | <img src="docs/modes/gif/kerstman/010.gif" width="160"> <img src="docs/modes/gif/raster/010.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/010.png) · [raster](docs/modes/raster/010.png)</sub> |
| 11 | **Vuurwerkpijl**<br>`vuurwerkpijl` | Een vuurwerkpijl schiet omhoog en ontploft in vonken. Met salvo's. <sub>(Vuur)</sub><br><br>**Opties:** Grootte <sub>(50%)</sub> · Vonken <sub>(40%)</sub> · Wachttijd <sub>(30%)</sub> · Kleur <sub>(**Willekeurig** / Accent / Goud)</sub> · Knetteren (kans per pijl) <sub>(50%)</sub> · Salvo (pijlen achter elkaar) <sub>(1, 1–6)</sub> | <img src="docs/modes/gif/kerstman/011.gif" width="160"> <img src="docs/modes/gif/raster/011.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/011.png) · [raster](docs/modes/raster/011.png)</sub> |
| 12 | **Vuurrad**<br>`vuurrad` | Een draaiend vuurrad met vonkende armen. <sub>(Vuur)</sub><br><br>**Opties:** Armen <sub>(4, 2–8)</sub> · Draaisnelheid <sub>(50%)</sub> · Brandduur <sub>(50%)</sub> · Richting <sub>(**Met de klok** / Tegen de klok)</sub> · Kleuren <sub>(Regenboog / Vuur / Eigen kleur / **Willekeurig**)</sub> · Bereik <sub>(50%)</sub> · Eigen kleur <sub>(kleur)</sub> | <img src="docs/modes/gif/kerstman/012.gif" width="160"> <img src="docs/modes/gif/raster/012.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/012.png) · [raster](docs/modes/raster/012.png)</sub> |
| 13 | **Vuurwerkshow**<br>`vuurwerkshow` | Een hele vuurwerkshow met pijlen, klappers en fonkels. <sub>(Vuur)</sub><br><br>**Opties:** Hoeveelheid <sub>(50%)</sub> · Grote klappers <sub>(aan)</sub> · Grootte <sub>(50%)</sub> · Kleuren <sub>(**Willekeurig** / Kerst / Goud / Accent)</sub> · Silhouet <sub>(25%)</sub> · Willekeurige tijden <sub>(aan)</sub> · Fonkels <sub>(30%)</sub> | <img src="docs/modes/gif/kerstman/013.gif" width="160"> <img src="docs/modes/gif/raster/013.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/013.png) · [raster](docs/modes/raster/013.png)</sub> |
| 14 | **Stuiterlijnen**<br>`stuiterlijnen` | Lijnen die over de figuur stuiteren en kruisen. <sub>(Beweging)</sub><br><br>**Opties:** Lijndikte <sub>(40%)</sub> · Aantal lijnen <sub>(2, 1–4)</sub> · Kruispunt wit <sub>(aan)</sub> · Spoor <sub>(50%)</sub> · Snelheid <sub>(50%)</sub> · Kleuren <sub>(Accent / Regenboog / **Willekeurig**)</sub> · Willekeurige richtingen <sub>(uit)</sub> | <img src="docs/modes/gif/kerstman/014.gif" width="160"> <img src="docs/modes/gif/raster/014.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/014.png) · [raster](docs/modes/raster/014.png)</sub> |
| 15 | **Radar**<br>`radar` | Een radarbundel draait rond een middelpunt; af en toe een blip. <sub>(Beweging)</sub><br><br>**Opties:** Bundelbreedte <sub>(50%)</sub> · Middelpunt <sub>(**Midden van de kaart** / Middelpunt (rol) / Focus)</sub> · Achtergrond <sub>(10%)</sub> · Blips <sub>(uit)</sub> · Kleur <sub>(Accent / Groen / Regenboog / **Willekeurig**)</sub> · Snelheid <sub>(40%)</sub> | <img src="docs/modes/gif/kerstman/015.gif" width="160"> <img src="docs/modes/gif/raster/015.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/015.png) · [raster](docs/modes/raster/015.png)</sub> |
| 16 | **Scanner**<br>`scanner` | Een band die heen en weer scant, zoals een scanner. <sub>(Beweging)</sub><br><br>**Opties:** Bandbreedte <sub>(40%)</sub> · Richting <sub>(**Omlaag** / Omhoog / Links-rechts)</sub> · Bandkleur <sub>(**Wit** / Accent)</sub> · Pauze <sub>(0%)</sub> · Snelheid <sub>(40%)</sub> | <img src="docs/modes/gif/kerstman/016.gif" width="160"> <img src="docs/modes/gif/raster/016.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/016.png) · [raster](docs/modes/raster/016.png)</sub> |
| 17 | **Stuiterbal**<br>`stuiterbal` | Ballen die stuiteren met zwaartekracht, tot ze blijven liggen. <sub>(Beweging)</sub><br><br>**Opties:** Vullen tot (hoogte) <sub>(100%)</sub> · Stuiterkracht <sub>(75%)</sub> · Aantal ballen <sub>(1, 1–5)</sub> · Grootte <sub>(50%)</sub> · Kleur <sub>(Accent / Per bal anders / Regenboog / **Willekeurig**)</sub> · Spoor <sub>(50%)</sub> · Richting <sub>(Links-rechts / Rechts-links / Heen en weer / **Willekeurige plek**)</sub> · Zwaartekracht <sub>(50%)</sub> · Ontwerp zichtbaar <sub>(aan)</sub> · Flits bij stuit <sub>(uit)</sub> · Aan het eind <sub>(**Opnieuw** / Blijven liggen)</sub> · Vullen van (bij willekeurige plek) <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/017.gif" width="160"> <img src="docs/modes/gif/raster/017.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/017.png) · [raster](docs/modes/raster/017.png)</sub> |
| 18 | **Sneeuw**<br>`sneeuw` | Vallende sneeuw met wind; blijft eventueel liggen. <sub>(Winter)</sub><br><br>**Opties:** Hoeveelheid <sub>(50%)</sub> · Grootte <sub>(40%)</sub> · Wind <sub>(50%)</sub> · Blijft liggen op wielen <sub>(aan)</sub> · Achtergrond <sub>(30%)</sub> | <img src="docs/modes/gif/kerstman/018.gif" width="160"> <img src="docs/modes/gif/raster/018.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/018.png) · [raster](docs/modes/raster/018.png)</sub> |
| 19 | **Ademgolf**<br>`ademgolf` | Een zachte golf van licht die over de figuur ademt. <sub>(Vorm)</sub><br><br>**Opties:** Tempo <sub>(50%)</sub> · Richting <sub>(**Omlaag** / Omhoog / Vanuit midden)</sub> · Diepte <sub>(85%)</sub> · Golflengte <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/019.gif" width="160"> <img src="docs/modes/gif/raster/019.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/019.png) · [raster](docs/modes/raster/019.png)</sub> |
| 20 | **Twinkel**<br>`twinkel` | Twinkelende sterretjes over een gedimde achtergrond. <sub>(Vorm)</sub><br><br>**Opties:** Aantal <sub>(40%)</sub> · Uitdoven <sub>(50%)</sub> · Achtergrond <sub>(55%)</sub> · Kleur <sub>(**Wit** / Goud / Accent / Willekeurig / Warm & koud)</sub> | <img src="docs/modes/gif/kerstman/020.gif" width="160"> <img src="docs/modes/gif/raster/020.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/020.png) · [raster](docs/modes/raster/020.png)</sub> |
| 21 | **Kleurverf**<br>`kleurverf` | Een kwast verft de figuur kleur voor kleur. <sub>(Kleur)</sub><br><br>**Opties:** Kwastsnelheid <sub>(40%)</sub> · Volgorde <sub>(**Afwisselend** / Eigen kleuren / Accent / Regenboog / Willekeurig)</sub> · Witte flits <sub>(aan)</sub> · Kwastlengte <sub>(30%)</sub> | <img src="docs/modes/gif/kerstman/021.gif" width="160"> <img src="docs/modes/gif/raster/021.gif" width="160"><br><sub>20 s; stilstaand: [kerstman](docs/modes/021.png) · [raster](docs/modes/raster/021.png)</sub> |
| 22 | **Show**<br>`show` | Speelt een show af. <sub>(Overig)</sub> | <img src="docs/modes/gif/kerstman/022.gif" width="160"> <img src="docs/modes/gif/raster/022.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/022.png) · [raster](docs/modes/raster/022.png)</sub> |
| 23 | **Ho-ho-ho**<br>`hohoho` | Het deel met de rol Pulseren pulseert op het ritme van ho-ho-ho. <sub>(Figuur (rollen))</sub><br><br>**Opties:** Aantal ho's <sub>(3, 1–5)</sub> · Pauze <sub>(50%)</sub> · Top doet mee <sub>(aan)</sub> · Kracht <sub>(75%)</sub> | <img src="docs/modes/gif/kerstman/023.gif" width="160"><br><sub>raster: werkt alleen met de rol Pulseren (raster heeft geen rollen); stilstaand: [kerstman](docs/modes/023.png) · [raster](docs/modes/raster/023.png)</sub> |
| 24 | **Vuur**<br>`vuur` | Vlammen die omhoog lekken, met vonken. <sub>(Vuur)</sub><br><br>**Opties:** Vlamhoogte <sub>(55%)</sub> · Onrust <sub>(50%)</sub> · Soort <sub>(**Rood** / Blauw gas / Groen / Regenboog)</sub> · Vonken omhoog <sub>(uit)</sub> | <img src="docs/modes/gif/kerstman/024.gif" width="160"> <img src="docs/modes/gif/raster/024.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/024.png) · [raster](docs/modes/raster/024.png)</sub> |
| 25 | **Bliksem**<br>`bliksem` | Bliksemflitsen met vertakkingen en naflikkeren. <sub>(Vuur)</sub><br><br>**Opties:** Hoe vaak <sub>(40%)</sub> · Vertakkingen <sub>(30%)</sub> · Naflikkeren <sub>(aan)</sub> · Regen <sub>(uit)</sub> · Kleur flits <sub>(**Wit** / Blauw / Paars)</sub> · Gerommel minimaal <sub>(50%)</sub> · Narommelen minimaal (1-20 s) <sub>(30%)</sub> · Gerommel maximaal <sub>(80%)</sub> · Narommelen maximaal (1-20 s) <sub>(60%)</sub> · Startplek <sub>(**Bovenkant** / Overal)</sub> · Zigzag <sub>(40%)</sub> · Lengte <sub>(100%)</sub> | <img src="docs/modes/gif/kerstman/025.gif" width="160"> <img src="docs/modes/gif/raster/025.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/025.png) · [raster](docs/modes/raster/025.png)</sub> |
| 26 | **Noorderlicht**<br>`noorderlicht` | Golvend noorderlicht in groen, blauw of roze. <sub>(Winter)</sub><br><br>**Opties:** Palet <sub>(**Groen-blauw** / Roze-paars / Alle)</sub> · Golfgrootte <sub>(50%)</sub> · Helderheid <sub>(100%)</sub> · Donkere stukken <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/026.gif" width="160"> <img src="docs/modes/gif/raster/026.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/026.png) · [raster](docs/modes/raster/026.png)</sub> |
| 27 | **Kaarsjes**<br>`kaarsjes` | Flakkerende kaarsjes die af en toe uitwaaien. <sub>(Winter)</sub><br><br>**Opties:** Flakkeren <sub>(50%)</sub> · Kleurtemperatuur <sub>(30%)</sub> · Af en toe uitwaaien <sub>(uit)</sub> · Helderheid <sub>(100%)</sub> | <img src="docs/modes/gif/kerstman/027.gif" width="160"> <img src="docs/modes/gif/raster/027.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/027.png) · [raster](docs/modes/raster/027.png)</sub> |
| 28 | **Pac-Man**<br>`pacman` | Pac-Man eet stippen over het netwerk van buur-leds, achtervolgd door spookjes. <sub>(Spel)</sub><br><br>**Opties:** Spookjes <sub>(3, 0–50)</sub> · Stippen <sub>(aan)</sub> · Krachtpil <sub>(aan)</sub> · Snelheid <sub>(40%)</sub> | <img src="docs/modes/gif/kerstman/028.gif" width="160"> <img src="docs/modes/gif/raster/028.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/028.png) · [raster](docs/modes/raster/028.png)</sub> |
| 29 | **Meteoren**<br>`meteoren` | Vallende meteoren met een staart, eventueel met inslag. <sub>(Beweging)</sub><br><br>**Opties:** Hoeveel <sub>(40%)</sub> · Staartlengte <sub>(60%)</sub> · Richting <sub>(**Linksonder** / Rechtsonder / Recht omlaag / Willekeurig)</sub> · Grootte <sub>(50%)</sub> · Kleur <sub>(Wit / Accent / **Willekeurig**)</sub> · Snelheid <sub>(50%)</sub> · Inslag met explosie <sub>(uit)</sub> | <img src="docs/modes/gif/kerstman/029.gif" width="160"> <img src="docs/modes/gif/raster/029.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/029.png) · [raster](docs/modes/raster/029.png)</sub> |
| 30 | **Ruitenwisser**<br>`ruitenwisser` | Een ruitenwisser die rond een scharnier zwaait, van net buiten de ene kant van het ontwerp tot net buiten de andere. <sub>(Beweging)</sub><br><br>**Opties:** Voorbij de rand <sub>(20%)</sub> · Wissers <sub>(1, 1–2)</sub> · Scharnier <sub>(**Top** / Middelpunt (rol) / Midden onder)</sub> · Snelheid <sub>(50%)</sub> · Kleur <sub>(**Accent** / Wit / Regenboog)</sub> · Lengte <sub>(100%)</sub> | <img src="docs/modes/gif/kerstman/030.gif" width="160"> <img src="docs/modes/gif/raster/030.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/030.png) · [raster](docs/modes/raster/030.png)</sub> |
| 31 | **Explosie**<br>`explosie` | Een explosie: een ring die vanuit een middelpunt uitdijt. <sub>(Beweging)</sub><br><br>**Opties:** Middelpunt <sub>(**Middelpunt (rol)** / Focus / Willekeurig)</sub> · Ringdikte <sub>(50%)</sub> · Pauze <sub>(30%)</sub> · Alleen naar buiten <sub>(uit)</sub> · Kleur <sub>(**Regenboog** / Accent / Vuur)</sub> · Snelheid <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/031.gif" width="160"> <img src="docs/modes/gif/raster/031.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/031.png) · [raster](docs/modes/raster/031.png)</sub> |
| 32 | **Aftellen**<br>`aftellen` | Telt af en eindigt met vuurwerk. <sub>(Overig)</sub><br><br>**Opties:** Afteltijd <sub>(10 s / 30 s / **60 s**)</sub> · Vuurwerk (minuten) <sub>(10, 1–30)</sub> · Balkkleur <sub>(kleur)</sub> · Flitsen laatste 10 s <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/032.gif" width="160"> <img src="docs/modes/gif/raster/032.gif" width="160"><br><sub>28 s; stilstaand: [kerstman](docs/modes/032.png) · [raster](docs/modes/raster/032.png)</sub> |
| 33 | **Klok**<br>`klok` | Een klok met wijzers over de figuur. <sub>(Overig)</sub><br><br>**Opties:** Wijzerdikte <sub>(50%)</sub> · Secondewijzer <sub>(uit)</sub> · Kwartier-zwaai <sub>(aan)</sub> · Kleuren <sub>(**Goud-wit** / Rood-groen / Blauw-wit)</sub> · Achtergrond <sub>(18%)</sub> · Knipperen op heel/half uur <sub>(aan)</sub> · Willekeurige kleuren <sub>(uit)</sub> | <img src="docs/modes/gif/kerstman/033.gif" width="160"> <img src="docs/modes/gif/raster/033.gif" width="160"><br><sub>20 s; de tijd loopt 720x zo snel (4 uur in 20 s); stilstaand: [kerstman](docs/modes/033.png) · [raster](docs/modes/raster/033.png)</sub> |
| 34 | **Hartslag**<br>`hartslag` | Een kloppend hart op de focus met gloed. <sub>(Vorm)</sub><br><br>**Opties:** Slagen per minuut <sub>(55, 40–160)</sub> · Gloed <sub>(60%)</sub> · Rest <sub>(50%)</sub> · Kleur hart <sub>(kleur)</sub> | <img src="docs/modes/gif/kerstman/034.gif" width="160"> <img src="docs/modes/gif/raster/034.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/034.png) · [raster](docs/modes/raster/034.png)</sub> |
| 35 | **Snoepstok**<br>`snoepstok` | Rood-witte schuine strepen, zoals een zuurstok. <sub>(Winter)</sub><br><br>**Opties:** Streepbreedte <sub>(40%)</sub> · Hoek <sub>(25%)</sub> · Tweede kleur <sub>(**Wit** / Groen / Goud)</sub> · Richting <sub>(**Omhoog** / Omlaag)</sub> | <img src="docs/modes/gif/kerstman/035.gif" width="160"> <img src="docs/modes/gif/raster/035.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/035.png) · [raster](docs/modes/raster/035.png)</sub> |
| 36 | **Kerstboom**<br>`kerstboom` | Knipperende kerstboomlampjes in groepjes. <sub>(Winter)</sub><br><br>**Opties:** Knippertempo <sub>(40%)</sub> · Groepjes <sub>(4, 2–6)</sub> · Kleurenset <sub>(**Klassiek** / Warm wit / Koud / Regenboog)</sub> · Zacht faden <sub>(uit)</sub> | <img src="docs/modes/gif/kerstman/036.gif" width="160"> <img src="docs/modes/gif/raster/036.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/036.png) · [raster](docs/modes/raster/036.png)</sub> |
| 37 | **Rijp**<br>`rijp` | IJs dat langzaam bevriest en glinstert. <sub>(Winter)</sub><br><br>**Opties:** Snelheid bevriezen <sub>(50%)</sub> · Hoe lang bevroren <sub>(30%)</sub> · Glinsteren <sub>(40%)</sub> · IJskleur <sub>(Wit / **Blauw** / Paars)</sub> | <img src="docs/modes/gif/kerstman/037.gif" width="160"> <img src="docs/modes/gif/raster/037.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/037.png) · [raster](docs/modes/raster/037.png)</sub> |
| 38 | **Sterrenhemel**<br>`sterrenhemel` | Fonkelende sterren met af en toe een vallende ster. <sub>(Winter)</sub><br><br>**Opties:** Aantal sterren <sub>(40%)</sub> · Vallende ster (hoe vaak) <sub>(40%)</sub> · Nachtkleur <sub>(kleur)</sub> · Fonkelsnelheid <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/038.gif" width="160"> <img src="docs/modes/gif/raster/038.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/038.png) · [raster](docs/modes/raster/038.png)</sub> |
| 39 | **Cadeautjes**<br>`cadeautjes` | Vallende cadeautjes in kerstkleuren. <sub>(Winter)</sub><br><br>**Opties:** Hoeveelheid <sub>(50%)</sub> · Grootte <sub>(50%)</sub> · Valsnelheid <sub>(50%)</sub> · Kleuren <sub>(Kerst / Pastel / **Willekeurig**)</sub> | <img src="docs/modes/gif/kerstman/039.gif" width="160"> <img src="docs/modes/gif/raster/039.gif" width="160"><br><sub>25 s; stilstaand: [kerstman](docs/modes/039.png) · [raster](docs/modes/raster/039.png)</sub> |
| 40 | **Lavalamp**<br>`lavalamp` | Langzaam drijvende klodders zoals in een lavalamp. <sub>(Kleur)</sub><br><br>**Opties:** Klodders <sub>(5, 2–8)</sub> · Grootte <sub>(50%)</sub> · Palet <sub>(**Regenboog** / Warm / Koud / Kerst)</sub> · Achtergrondkleur <sub>(kleur)</sub> | <img src="docs/modes/gif/kerstman/040.gif" width="160"> <img src="docs/modes/gif/raster/040.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/040.png) · [raster](docs/modes/raster/040.png)</sub> |
| 41 | **Plasma**<br>`plasma` | Golvend plasma in een palet. <sub>(Kleur)</sub><br><br>**Opties:** Schaal <sub>(50%)</sub> · Palet <sub>(**Regenboog** / Vuur / IJs / Kerst)</sub> · Onrust <sub>(50%)</sub> · Helderheid <sub>(100%)</sub> | <img src="docs/modes/gif/kerstman/041.gif" width="160"> <img src="docs/modes/gif/raster/041.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/041.png) · [raster](docs/modes/raster/041.png)</sub> |
| 42 | **Kleurenwiel**<br>`kleurenwiel` | Kleuren draaien rond een middelpunt. <sub>(Kleur)</sub><br><br>**Opties:** Middelpunt <sub>(**Focus** / Middelpunt (rol) / Midden van de kaart)</sub> · Richting <sub>(**Met de klok** / Tegen de klok)</sub> · Rondes <sub>(1, 1–4)</sub> · Uitdoven naar buiten <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/042.gif" width="160"> <img src="docs/modes/gif/raster/042.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/042.png) · [raster](docs/modes/raster/042.png)</sub> |
| 43 | **Discobal**<br>`discobal` | Lichtvlekjes van een draaiende discobal. <sub>(Kleur)</sub><br><br>**Opties:** Vlekjes <sub>(50%)</sub> · Grootte <sub>(40%)</sub> · Draaisnelheid <sub>(50%)</sub> · Alleen wit <sub>(uit)</sub> · Vullen van (midden) <sub>(0%)</sub> · Vullen tot (rand) <sub>(100%)</sub> · Richting <sub>(**Met de klok** / Tegen de klok)</sub> · Achtergrond <sub>(5%)</sub> | <img src="docs/modes/gif/kerstman/043.gif" width="160"> <img src="docs/modes/gif/raster/043.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/043.png) · [raster](docs/modes/raster/043.png)</sub> |
| 44 | **Spotlicht**<br>`spotlicht` | Een spotlicht dat rondzwerft of op de focus blijft. <sub>(Kleur)</sub><br><br>**Opties:** Grootte <sub>(40%)</sub> · Blijft op de focus <sub>(aan)</sub> · Spotkleur <sub>(**Eigen kleuren** / Wit / Accent)</sub> · Twee spots <sub>(uit)</sub> | <img src="docs/modes/gif/kerstman/044.gif" width="160"> <img src="docs/modes/gif/raster/044.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/044.png) · [raster](docs/modes/raster/044.png)</sub> |
| 45 | **Vijver**<br>`vijver` | Druppels in een vijver met kringen. <sub>(Beweging)</sub><br><br>**Opties:** Druppels <sub>(50%)</sub> · Ringafstand <sub>(50%)</sub> · Waterkleur <sub>(**Blauw** / Groen / Accent)</sub> · Ringsnelheid <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/045.gif" width="160"> <img src="docs/modes/gif/raster/045.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/045.png) · [raster](docs/modes/raster/045.png)</sub> |
| 46 | **Snake**<br>`snake` | Snake kruipt over de figuur en eet appels. <sub>(Spel)</sub><br><br>**Opties:** Startlengte <sub>(6, 2–40)</sub> · Appels <sub>(50%)</sub> · Kleur <sub>(kleur)</sub> · Snelheid <sub>(40%)</sub> · Regenboog <sub>(uit)</sub> · Bonusblokjes <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/046.gif" width="160"> <img src="docs/modes/gif/raster/046.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/046.png) · [raster](docs/modes/raster/046.png)</sub> |
| 47 | **Tetris**<br>`tetris` | Tetris: blokken vallen tot het veld vol is. <sub>(Spel)</sub><br><br>**Opties:** Valsnelheid <sub>(50%)</sub> · Blokgrootte <sub>(1 / **2** / 3)</sub> · Kleuren <sub>(**Regenboog** / Kerst)</sub> · Willekeurige kleuren <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/047.gif" width="160"> <img src="docs/modes/gif/raster/047.gif" width="160"><br><sub>120 s, 5x versneld; stilstaand: [kerstman](docs/modes/047.png) · [raster](docs/modes/raster/047.png)</sub> |
| 48 | **Pingpong**<br>`pingpong` | Pingpong met een bal en twee batjes. <sub>(Spel)</sub><br><br>**Opties:** Balgrootte <sub>(50%)</sub> · Batjes <sub>(50%)</sub> · Ontwerp zichtbaar <sub>(uit)</sub> · Balsnelheid <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/048.gif" width="160"> <img src="docs/modes/gif/raster/048.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/048.png) · [raster](docs/modes/raster/048.png)</sub> |
| 49 | **Wind**<br>`wind` | Windstrepen die over de figuur waaien. <sub>(Beweging)</sub><br><br>**Opties:** Hoeveelheid <sub>(50%)</sub> · Streeplengte <sub>(50%)</sub> · Richting <sub>(**Naar links** / Naar rechts / Omlaag / Willekeurig)</sub> · Ontwerp zichtbaar <sub>(60%)</sub> · Kleuren <sub>(**Wit** / Kleur / Zwart-wit / Willekeurig)</sub> | <img src="docs/modes/gif/kerstman/049.gif" width="160"> <img src="docs/modes/gif/raster/049.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/049.png) · [raster](docs/modes/raster/049.png)</sub> |
| 50 | **Matrix**<br>`matrix` | Vallende groene tekens zoals in The Matrix. <sub>(Beweging)</sub><br><br>**Opties:** Stroken <sub>(50%)</sub> · Staartlengte <sub>(50%)</sub> · Kleur <sub>(**Groen** / Blauw / Rood / Accent / Willekeurig)</sub> · Valsnelheid <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/050.gif" width="160"> <img src="docs/modes/gif/raster/050.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/050.png) · [raster](docs/modes/raster/050.png)</sub> |
| 51 | **Scène**<br>`scene` | Speelt een scène af. <sub>(Overig)</sub> | <img src="docs/modes/gif/kerstman/051.gif" width="160"> <img src="docs/modes/gif/raster/051.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/051.png) · [raster](docs/modes/raster/051.png)</sub> |
| 52 | **Vuurvliegjes**<br>`vuurvliegjes` | Vuurvliegjes die zachtjes oplichten en rondzweven. <sub>(Natuur)</sub><br><br>**Opties:** Aantal <sub>(50%)</sub> · Grootte <sub>(40%)</sub> · Knippertempo <sub>(50%)</sub> · Kleur <sub>(kleur)</sub> · Ontwerp zichtbaar <sub>(5%)</sub> | <img src="docs/modes/gif/kerstman/052.gif" width="160"> <img src="docs/modes/gif/raster/052.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/052.png) · [raster](docs/modes/raster/052.png)</sub> |
| 53 | **Golven aan zee**<br>`zeegolven` | Golven die aanrollen met schuim. <sub>(Natuur)</sub><br><br>**Opties:** Golftempo <sub>(50%)</sub> · Vullen tot <sub>(100%)</sub> · Richting <sub>(**Van links** / Van rechts / Van onder / Van boven)</sub> · Schuim <sub>(50%)</sub> · Waterkleur <sub>(kleur)</sub> · Vullen van <sub>(25%)</sub> | <img src="docs/modes/gif/kerstman/053.gif" width="160"> <img src="docs/modes/gif/raster/053.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/053.png) · [raster](docs/modes/raster/053.png)</sub> |
| 54 | **Zonsopkomst**<br>`zonsopkomst` | Een zon komt langzaam op (en eventueel weer onder). <sub>(Natuur)</sub><br><br>**Opties:** Duur zonsopkomst <sub>(20%)</sub> · Vasthouden <sub>(30%)</sub> · Daarna <sub>(**Opnieuw** / Blijven staan / Zonsondergang)</sub> · Zon zichtbaar <sub>(aan)</sub> · Helderheid <sub>(100%)</sub> | <img src="docs/modes/gif/kerstman/054.gif" width="160"> <img src="docs/modes/gif/raster/054.gif" width="160"><br><sub>68 s, 4x versneld; stilstaand: [kerstman](docs/modes/054.png) · [raster](docs/modes/raster/054.png)</sub> |
| 55 | **Herfstbladeren**<br>`herfstbladeren` | Vallende herfstbladeren in de wind. <sub>(Natuur)</sub><br><br>**Opties:** Hoeveelheid <sub>(50%)</sub> · Grootte <sub>(40%)</sub> · Valsnelheid <sub>(50%)</sub> · Wind <sub>(50%)</sub> · Ontwerp zichtbaar <sub>(10%)</sub> | <img src="docs/modes/gif/kerstman/055.gif" width="160"> <img src="docs/modes/gif/raster/055.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/055.png) · [raster](docs/modes/raster/055.png)</sub> |
| 56 | **Onweer op afstand**<br>`onweer` | Onweer in de verte: flitsen achter wolken. <sub>(Natuur)</sub><br><br>**Opties:** Hoe vaak <sub>(40%)</sub> · Grootte wolk <sub>(50%)</sub> · Kleur flits <sub>(**Wit** / Blauw / Paars / Oranje)</sub> · Helderheid <sub>(70%)</sub> · Wolken zichtbaar <sub>(35%)</sub> | <img src="docs/modes/gif/kerstman/056.gif" width="160"> <img src="docs/modes/gif/raster/056.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/056.png) · [raster](docs/modes/raster/056.png)</sub> |
| 57 | **Warp-snelheid**<br>`warp` | Sterren schieten langs: warp-snelheid. <sub>(Ruimte)</sub><br><br>**Opties:** Aantal sterren <sub>(50%)</sub> · Snelheid <sub>(50%)</sub> · Streeplengte <sub>(50%)</sub> · Kleur <sub>(**Wit** / Blauwwit / Regenboog / Accent)</sub> · Middelpunt <sub>(**Middelpunt (rol)** / Midden van de kaart / Focus)</sub> | <img src="docs/modes/gif/kerstman/057.gif" width="160"> <img src="docs/modes/gif/raster/057.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/057.png) · [raster](docs/modes/raster/057.png)</sub> |
| 58 | **Zwart gat**<br>`zwartgat` | Spiraalarmen draaien een zwart gat in. <sub>(Ruimte)</sub><br><br>**Opties:** Draaisnelheid <sub>(50%)</sub> · Armen <sub>(2, 1–5)</sub> · Grootte gat <sub>(40%)</sub> · Kleur <sub>(**Paars-blauw** / Vuur / Regenboog / Accent)</sub> · Middelpunt <sub>(**Middelpunt (rol)** / Midden van de kaart / Focus)</sub> | <img src="docs/modes/gif/kerstman/058.gif" width="160"> <img src="docs/modes/gif/raster/058.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/058.png) · [raster](docs/modes/raster/058.png)</sub> |
| 59 | **Pulsar**<br>`pulsar` | Een draaiende pulsarbundel die nagloeit. <sub>(Ruimte)</sub><br><br>**Opties:** Draaisnelheid <sub>(50%)</sub> · Bundelbreedte <sub>(30%)</sub> · Nagloeien <sub>(40%)</sub> · Kleur <sub>(**Wit** / Accent / Nieuwe kleur per ronde / Regenboog)</sub> · Middelpunt <sub>(**Middelpunt (rol)** / Midden van de kaart / Focus)</sub> | <img src="docs/modes/gif/kerstman/059.gif" width="160"> <img src="docs/modes/gif/raster/059.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/059.png) · [raster](docs/modes/raster/059.png)</sub> |
| 60 | **Caleidoscoop**<br>`caleidoscoop` | Gespiegeld kleurpatroon zoals in een caleidoscoop. <sub>(Ruimte)</sub><br><br>**Opties:** Tempo <sub>(50%)</sub> · Schaal <sub>(50%)</sub> · Spiegeling <sub>(**4 kwadranten** / 8 delen)</sub> · Palet <sub>(**Regenboog** / Vuur / IJs / Kerst)</sub> · Middelpunt <sub>(**Middelpunt (rol)** / Midden van de kaart / Focus)</sub> | <img src="docs/modes/gif/kerstman/060.gif" width="160"> <img src="docs/modes/gif/raster/060.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/060.png) · [raster](docs/modes/raster/060.png)</sub> |
| 61 | **Mieren**<br>`mieren` | Mieren lopen over het netwerk en volgen elkaars spoor. <sub>(Spel)</sub><br><br>**Opties:** Aantal mieren <sub>(8, 1–24)</sub> · Snelheid <sub>(40%)</sub> · Spoor blijft <sub>(50%)</sub> · Spoor volgen <sub>(60%)</sub> · Spoorkleur <sub>(kleur)</sub> | <img src="docs/modes/gif/kerstman/061.gif" width="160"> <img src="docs/modes/gif/raster/061.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/061.png) · [raster](docs/modes/raster/061.png)</sub> |
| 62 | **Botsautootjes**<br>`botsautos` | Botsautootjes rijden en botsen. <sub>(Spel)</sub><br><br>**Opties:** Aantal auto's <sub>(4, 2–8)</sub> · Snelheid <sub>(50%)</sub> · Lengte <sub>(4, 1–12)</sub> · Baan <sub>(**Langs de strip** / Over het netwerk)</sub> · Ontwerp zichtbaar <sub>(5%)</sub> | <img src="docs/modes/gif/kerstman/062.gif" width="160"> <img src="docs/modes/gif/raster/062.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/062.png) · [raster](docs/modes/raster/062.png)</sub> |
| 63 | **Vuurtoren**<br>`vuurtoren` | Een vuurtorenbundel draait rond. <sub>(Ruimte)</sub><br><br>**Opties:** Draaisnelheid <sub>(30%)</sub> · Bundelbreedte <sub>(50%)</sub> · Gloed rest <sub>(15%)</sub> · Draaipunt <sub>(**Middelpunt (rol)** / Top / Midden van de kaart)</sub> · Kleur <sub>(**Warm wit** / Wit / Accent / Eigen kleuren)</sub> | <img src="docs/modes/gif/kerstman/063.gif" width="160"> <img src="docs/modes/gif/raster/063.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/063.png) · [raster](docs/modes/raster/063.png)</sub> |
| 64 | **Stadionwave**<br>`stadionwave` | Een stadionwave gaat door de figuur. <sub>(Feest)</sub><br><br>**Opties:** Snelheid <sub>(50%)</sub> · Breedte golf <sub>(40%)</sub> · Richting <sub>(**Links-rechts** / Rechts-links / Heen en weer)</sub> · Kleur <sub>(**Eigen kleuren** / Regenboog / Accent / Wit)</sub> · Opstaan in de hoogte <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/064.gif" width="160"> <img src="docs/modes/gif/raster/064.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/064.png) · [raster](docs/modes/raster/064.png)</sub> |
| 65 | **Domino**<br>`domino` | Dominostenen vallen om en worden weer opgezet. <sub>(Spel)</sub><br><br>**Opties:** Valsnelheid <sub>(50%)</sub> · Opzetten <sub>(**Terug lopen** / Vanaf het begin / Alles tegelijk)</sub> · Kleur <sub>(**Eigen kleuren** / Accent / Regenboog / Wit)</sub> · Liggend zichtbaar <sub>(8%)</sub> · Versnellen <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/065.gif" width="160"> <img src="docs/modes/gif/raster/065.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/065.png) · [raster](docs/modes/raster/065.png)</sub> |
| 66 | **Confetti-kanon**<br>`confetti` | Een kanon schiet confetti de lucht in. <sub>(Feest)</sub><br><br>**Opties:** Aantal deeltjes <sub>(50%)</sub> · Kracht <sub>(50%)</sub> · Waaierbreedte <sub>(50%)</sub> · Kanon <sub>(**Onder midden** / Middelpunt (rol) / Links en rechts / Willekeurig)</sub> · Pauze <sub>(30%)</sub> · Vullen van (hoogte) <sub>(60%)</sub> · Vullen tot (hoogte) <sub>(100%)</sub> | <img src="docs/modes/gif/kerstman/066.gif" width="160"> <img src="docs/modes/gif/raster/066.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/066.png) · [raster](docs/modes/raster/066.png)</sub> |
| 67 | **Glitterbal**<br>`glitterbal` | Glitter flitst over de eigen kleuren. <sub>(Feest)</sub><br><br>**Opties:** Hoeveelheid glitter <sub>(50%)</sub> · Basiskleur <sub>(**Eigen kleuren** / Eigen kleur / Accent)</sub> · Eigen kleur <sub>(kleur)</sub> · Basis helderheid <sub>(35%)</sub> · Glitterduur <sub>(30%)</sub> | <img src="docs/modes/gif/kerstman/067.gif" width="160"> <img src="docs/modes/gif/raster/067.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/067.png) · [raster](docs/modes/raster/067.png)</sub> |
| 68 | **Neonbord**<br>`neonbord` | Delen gaan flikkerend aan zoals een neonbord. <sub>(Feest)</sub><br><br>**Opties:** Tussentijd <sub>(40%)</sub> · Flikkeren <sub>(50%)</sub> · Aan blijven <sub>(40%)</sub> · Kleuren <sub>(**Eigen kleuren** / Neon roze / Neon blauw / Regenboog per deel)</sub> · Delen zonder groepen <sub>(6, 2–16)</sub> · Haperen (hoe vaak, 0 = nooit) <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/068.gif" width="160"> <img src="docs/modes/gif/raster/068.gif" width="160"><br><sub>28 s; stilstaand: [kerstman](docs/modes/068.png) · [raster](docs/modes/raster/068.png)</sub> |
| 69 | **Waterval**<br>`waterval` | Water stort omlaag met schuim. <sub>(Natuur)</sub> | <img src="docs/modes/gif/kerstman/069.gif" width="160"> <img src="docs/modes/gif/raster/069.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/069.png) · [raster](docs/modes/raster/069.png)</sub> |
| 70 | **Bloei**<br>`bloei` | Bloemen groeien en bloeien op. <sub>(Natuur)</sub> | <img src="docs/modes/gif/kerstman/070.gif" width="160"> <img src="docs/modes/gif/raster/070.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/070.png) · [raster](docs/modes/raster/070.png)</sub> |
| 71 | **Zandloper**<br>`zandloper` | Een zandloper loopt leeg en draait om. <sub>(Techniek)</sub> | <img src="docs/modes/gif/kerstman/071.gif" width="160"> <img src="docs/modes/gif/raster/071.gif" width="160"><br><sub>100 s, 5x versneld; stilstaand: [kerstman](docs/modes/071.png) · [raster](docs/modes/raster/071.png)</sub> |
| 72 | **Getijden**<br>`getijden` | Het water stijgt en zakt met eb en vloed. <sub>(Natuur)</sub> | <img src="docs/modes/gif/kerstman/072.gif" width="160"> <img src="docs/modes/gif/raster/072.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/072.png) · [raster](docs/modes/raster/072.png)</sub> |
| 73 | **Radar met echo's**<br>`radarecho` | Radar met echo's die blijven nagloeien. <sub>(Techniek)</sub> | <img src="docs/modes/gif/kerstman/073.gif" width="160"> <img src="docs/modes/gif/raster/073.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/073.png) · [raster](docs/modes/raster/073.png)</sub> |
| 74 | **Hartmonitor**<br>`hartmonitor` | Een hartmonitor met piek en flits. <sub>(Techniek)</sub> | <img src="docs/modes/gif/kerstman/074.gif" width="160"> <img src="docs/modes/gif/raster/074.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/074.png) · [raster](docs/modes/raster/074.png)</sub> |
| 75 | **Laserscan**<br>`laserscan` | Laserlijnen scannen over de figuur. <sub>(Techniek)</sub> | <img src="docs/modes/gif/kerstman/075.gif" width="160"> <img src="docs/modes/gif/raster/075.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/075.png) · [raster](docs/modes/raster/075.png)</sub> |
| 76 | **Glitch**<br>`glitch` | Digitale storing: blokjes, ruis en kleurverschuiving. <sub>(Techniek)</sub> | <img src="docs/modes/gif/kerstman/076.gif" width="160"> <img src="docs/modes/gif/raster/076.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/076.png) · [raster](docs/modes/raster/076.png)</sub> |
| 77 | **Laadbalk**<br>`laadbalk` | Een laadbalk die volloopt. <sub>(Techniek)</sub> | <img src="docs/modes/gif/kerstman/077.gif" width="160"> <img src="docs/modes/gif/raster/077.gif" width="160"><br><sub>16 s; stilstaand: [kerstman](docs/modes/077.png) · [raster](docs/modes/raster/077.png)</sub> |
| 78 | **Hologram**<br>`hologram` | Flikkerende hologramlijnen. <sub>(Techniek)</sub> | <img src="docs/modes/gif/kerstman/078.gif" width="160"> <img src="docs/modes/gif/raster/078.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/078.png) · [raster](docs/modes/raster/078.png)</sub> |
| 79 | **Tikkertje**<br>`tikkertje` | Tikkertje: de tikker jaagt op de lopers. <sub>(Spel)</sub> | <img src="docs/modes/gif/kerstman/079.gif" width="160"> <img src="docs/modes/gif/raster/079.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/079.png) · [raster](docs/modes/raster/079.png)</sub> |
| 80 | **Schilder**<br>`schilder` | Een schilder verft led voor led de figuur vol. <sub>(Spel)</sub> | <img src="docs/modes/gif/kerstman/080.gif" width="160"> <img src="docs/modes/gif/raster/080.gif" width="160"><br><sub>30 s; stilstaand: [kerstman](docs/modes/080.png) · [raster](docs/modes/raster/080.png)</sub> |
| 81 | **Doolhof-oplosser**<br>`doolhof` | Een doolhof wordt opgelost over het buren-netwerk. <sub>(Spel)</sub> | <img src="docs/modes/gif/kerstman/081.gif" width="160"> <img src="docs/modes/gif/raster/081.gif" width="160"><br><sub>34 s, 2x versneld; stilstaand: [kerstman](docs/modes/081.png) · [raster](docs/modes/raster/081.png)</sub> |
| 82 | **Kettingreactie**<br>`kettingreactie` | Een kettingreactie springt van led naar led. <sub>(Spel)</sub> | <img src="docs/modes/gif/kerstman/082.gif" width="160"> <img src="docs/modes/gif/raster/082.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/082.png) · [raster](docs/modes/raster/082.png)</sub> |
| 83 | **Memory**<br>`memory` | Memory: stukken lichten op en zoeken hun paar. <sub>(Spel)</sub> | <img src="docs/modes/gif/kerstman/083.gif" width="160"> <img src="docs/modes/gif/raster/083.gif" width="160"><br><sub>30 s; stilstaand: [kerstman](docs/modes/083.png) · [raster](docs/modes/raster/083.png)</sub> |
| 84 | **Lichtjesparade**<br>`parade` | Een parade van gekleurde blokjes. <sub>(Feest)</sub> | <img src="docs/modes/gif/kerstman/084.gif" width="160"> <img src="docs/modes/gif/raster/084.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/084.png) · [raster](docs/modes/raster/084.png)</sub> |
| 85 | **Valentijn**<br>`valentijn` | Een kloppend hart in rood en roze. <sub>(Feest)</sub> | <img src="docs/modes/gif/kerstman/085.gif" width="160"> <img src="docs/modes/gif/raster/085.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/085.png) · [raster](docs/modes/raster/085.png)</sub> |
| 86 | **Halloween**<br>`halloween` | Griezelige gloed met spookjes en een oog. <sub>(Feest)</sub> | <img src="docs/modes/gif/kerstman/086.gif" width="160"> <img src="docs/modes/gif/raster/086.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/086.png) · [raster](docs/modes/raster/086.png)</sub> |
| 87 | **Pasen**<br>`pasen` | Gekleurde paaseieren verschijnen. <sub>(Feest)</sub> | <img src="docs/modes/gif/kerstman/087.gif" width="160"> <img src="docs/modes/gif/raster/087.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/087.png) · [raster](docs/modes/raster/087.png)</sub> |
| 88 | **Koningsdag**<br>`koningsdag` | Oranje golven en de Nederlandse vlag. <sub>(Feest)</sub> | <img src="docs/modes/gif/kerstman/088.gif" width="160"> <img src="docs/modes/gif/raster/088.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/088.png) · [raster](docs/modes/raster/088.png)</sub> |
| 89 | **Tekstscroller**<br>`tekst` | Lopende tekst. Elk ontwerp heeft 8 teksten; de optie Tekst kiest welke. Met %tijd%, %temp%, %weer% en meer vul je iets in. <sub>(Tekst)</sub> | <img src="docs/modes/gif/kerstman/089.gif" width="160"> <img src="docs/modes/gif/raster/089.gif" width="160"><br><sub>25 s; stilstaand: [kerstman](docs/modes/089.png) · [raster](docs/modes/raster/089.png)</sub> |
| 90 | **Kerstslinger**<br>`kerstslinger` | Kerstkleuren (rood, groen, goud, wit) stromen over de figuur, met twinkels. <sub>(Winter)</sub> | <img src="docs/modes/gif/kerstman/090.gif" width="160"> <img src="docs/modes/gif/raster/090.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/090.png) · [raster](docs/modes/raster/090.png)</sub> |
| 91 | **Stroboscoop**<br>`stroboscoop` | Stroboscoop: reeksen korte flitsen met een pauze. Let op: flitsen is niet voor iedereen prettig. <sub>(Feest)</sub> | <img src="docs/modes/091.png" width="300"><br><img src="docs/modes/raster/091.png" width="300"><br><sub>geen bewegend voorbeeld: flitsen in een GIF is niet voor iedereen prettig</sub> |
| 92 | **Praten**<br>`praten` | Licht dat vanuit de focus of het midden praat, met willekeurige uitslagen. <sub>(Feest)</sub> | <img src="docs/modes/gif/kerstman/092.gif" width="160"> <img src="docs/modes/gif/raster/092.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/092.png) · [raster](docs/modes/raster/092.png)</sub> |
| 93 | **Mozaïek**<br>`mozaiek` | Vlakken die om de beurt een nieuwe kleur krijgen, als een mozaïek. <sub>(Kleur)</sub> | <img src="docs/modes/gif/kerstman/093.gif" width="160"> <img src="docs/modes/gif/raster/093.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/093.png) · [raster](docs/modes/raster/093.png)</sub> |
| 94 | **Sneeuwbol**<br>`sneeuwbol` | Een geschudde sneeuwbol: vlokken wervelen rond, dwarrelen neer en blijven op randen liggen. <sub>(Winter)</sub><br><br>**Opties:** Hoeveelheid <sub>(60%)</sub> · Schudden om de … s <sub>(22%)</sub> · Schudkracht <sub>(60%)</sub> · Valsnelheid <sub>(40%)</sub> · Sneeuwkleur <sub>(**Wit** / Goud / Zilverblauw / Glitter regenboog)</sub> · Achtergrond <sub>(15%)</sub> · Blijft liggen <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/094.gif" width="160"> <img src="docs/modes/gif/raster/094.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/094.png) · [raster](docs/modes/raster/094.png)</sub> |
| 95 | **Ouderwetse lampjes**<br>`kerstlampen` | Ouderwetse gekleurde kerstlampen die traag aan- en uitgloeien, soms hapert er één. <sub>(Winter)</sub><br><br>**Opties:** Lampafstand <sub>(40%)</sub> · Lampgrootte <sub>(50%)</sub> · Tempo <sub>(40%)</sub> · Hoeveel tegelijk aan <sub>(60%)</sub> · Kleurenset <sub>(**Klassiek** / Warm wit / Pastel / Accent)</sub> · Nagloeien <sub>(50%)</sub> · Plaatsing <sub>(**Langs de strip** / Over het vlak)</sub> · Haperende lamp <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/095.gif" width="160"> <img src="docs/modes/gif/raster/095.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/095.png) · [raster](docs/modes/raster/095.png)</sub> |
| 96 | **Oplossen**<br>`oplossen` | Leds vullen zich in willekeurige volgorde met kleur en lossen daarna weer op. <sub>(Kleur)</sub><br><br>**Opties:** Snelheid <sub>(50%)</sub> · Kleur <sub>(**Regenboog per ronde** / Willekeurig per led / Accent / Kerst / Ontwerpkleuren)</sub> · Pauze vol <sub>(30%)</sub> · Pauze leeg <sub>(20%)</sub> · Korrels <sub>(**Losse leds** / Klontjes)</sub> · Zacht overgaan <sub>(aan)</sub> · Leegmaken <sub>(**Naar zwart** / Meteen volgende kleur)</sub> | <img src="docs/modes/gif/kerstman/096.gif" width="160"> <img src="docs/modes/gif/raster/096.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/096.png) · [raster](docs/modes/raster/096.png)</sub> |
| 97 | **Ogen in het donker**<br>`ogen` | Paren ogen gaan open in het donker, knipperen, kijken opzij en sluiten weer. <sub>(Feest)</sub><br><br>**Opties:** Aantal paren <sub>(4, 1–8)</sub> · Hoe vaak <sub>(50%)</sub> · Oogafstand/grootte <sub>(40%)</sub> · Knipperen <sub>(aan)</sub> · Kleur <sub>(**Kattenogen (geel/groen)** / Rood / Wit / Accent)</sub> · Achtergrond <sub>(5%)</sub> · Hoe lang open <sub>(50%)</sub> | <img src="docs/modes/gif/kerstman/097.gif" width="160"> <img src="docs/modes/gif/raster/097.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/097.png) · [raster](docs/modes/raster/097.png)</sub> |
| 98 | **Zeepbellen**<br>`zeepbellen` | Zeepbellen met een glanzende regenboogrand stijgen wiebelend op en knappen met een spatje. <sub>(Natuur)</sub><br><br>**Opties:** Aantal <sub>(6, 1–16)</sub> · Grootte van <sub>(30%)</sub> · Grootte tot <sub>(70%)</sub> · Stijgsnelheid <sub>(40%)</sub> · Wiebelen <sub>(50%)</sub> · Glans <sub>(**Regenboog** / Zilver / Accent)</sub> · Knappen <sub>(aan)</sub> · Vullen van (knaphoogte) <sub>(40%)</sub> · Vullen tot (knaphoogte) <sub>(100%)</sub> | <img src="docs/modes/gif/kerstman/098.gif" width="160"> <img src="docs/modes/gif/raster/098.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/098.png) · [raster](docs/modes/raster/098.png)</sub> |
| 99 | **Wolken**<br>`wolken` | Zachte kleurwolken die langzaam met de wind over de figuur drijven. <sub>(Natuur)</sub><br><br>**Opties:** Palet <sub>(**Pastel** / Avondrood / Kerst / Tinten accent)</sub> · Windrichting <sub>(**Naar rechts** / Naar links / Omhoog / Omlaag / Schuin)</sub> · Windsnelheid <sub>(30%)</sub> · Wolkgrootte <sub>(50%)</sub> · Contrast (donkere gaten) <sub>(35%)</sub> · Helderheid <sub>(80%)</sub> | <img src="docs/modes/gif/kerstman/099.gif" width="160"> <img src="docs/modes/gif/raster/099.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/099.png) · [raster](docs/modes/raster/099.png)</sub> |
| 100 | **Dansende schaduwen**<br>`schaduwen` | Lichtvlekken schuiven heen en weer en mengen hun kleuren, als zon door bladeren. <sub>(Kleur)</sub><br><br>**Opties:** Aantal vlekken <sub>(5, 2–10)</sub> · Grootte <sub>(45%)</sub> · Snelheid <sub>(40%)</sub> · Kleuren <sub>(**Warm** / Regenboog / Eigen kleuren / Accent)</sub> · Achtergrond <sub>(10%)</sub> · Omgekeerd (donkere schaduwen) <sub>(uit)</sub> | <img src="docs/modes/gif/kerstman/100.gif" width="160"> <img src="docs/modes/gif/raster/100.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/100.png) · [raster](docs/modes/raster/100.png)</sub> |
| 101 | **Popcorn**<br>`popcorn` | Popcorn plopt onderaan open, vliegt in een boog omhoog en valt terug. <sub>(Spel)</sub><br><br>**Opties:** Hoeveelheid <sub>(45%)</sub> · Vullen van (hoogte) <sub>(30%)</sub> · Vullen tot (hoogte) <sub>(90%)</sub> · Zwaartekracht <sub>(50%)</sub> · Kleur <sub>(**Popcorn** / Regenboog / Accent)</sub> · Korrelgrootte <sub>(40%)</sub> · Pan zichtbaar <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/101.gif" width="160"> <img src="docs/modes/gif/raster/101.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/101.png) · [raster](docs/modes/raster/101.png)</sub> |
| 102 | **Game of Life**<br>`gameoflife` | Conway's Game of Life op een raster; jonge en oude cellen hebben eigen kleuren. <sub>(Spel)</sub><br><br>**Opties:** Rastergrootte <sub>(24, 8–48)</sub> · Tempo <sub>(35%)</sub> · Kleur <sub>(**Leeftijd** / Regenboog / Accent / Groen)</sub> · Nagloeien <sub>(50%)</sub> · Startdichtheid <sub>(35%)</sub> · Opnieuw na stilstand <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/102.gif" width="160"> <img src="docs/modes/gif/raster/102.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/102.png) · [raster](docs/modes/raster/102.png)</sub> |
| 103 | **Verkeerslicht**<br>`verkeerslicht` | Een stoplicht met echte tijden: groen, oranje en rood, of knipperend oranje. <sub>(Spel)</sub><br><br>**Opties:** Groentijd <sub>(30%)</sub> · Oranjetijd <sub>(30%)</sub> · Roodtijd <sub>(30%)</sub> · Indeling <sub>(**Banden boven-onder** / Banden links-rechts / Drie lampen)</sub> · Knipperend oranje (nachtstand) <sub>(uit)</sub> · Groen knippert voor oranje <sub>(uit)</sub> · Achtergrond (uit-lampen) <sub>(12%)</sub> | <img src="docs/modes/gif/kerstman/103.gif" width="160"> <img src="docs/modes/gif/raster/103.gif" width="160"><br><sub>34 s; stilstaand: [kerstman](docs/modes/103.png) · [raster](docs/modes/raster/103.png)</sub> |
| 104 | **Julia-fractal**<br>`julia` | Een langzaam veranderende Julia-fractal over de hele figuur, met lopende kleuren. <sub>(Ruimte)</sub><br><br>**Opties:** Snelheid <sub>(30%)</sub> · Zoom <sub>(40%)</sub> · Detail <sub>(60%)</sub> · Palet <sub>(**Vuur** / IJs / Regenboog / Accent)</sub> · Draaien <sub>(aan)</sub> · Kleuren laten lopen <sub>(30%)</sub> | <img src="docs/modes/gif/kerstman/104.gif" width="160"> <img src="docs/modes/gif/raster/104.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/104.png) · [raster](docs/modes/raster/104.png)</sub> |
| 105 | **Lissajous**<br>`lissajous` | Lichtpunten tekenen een Lissajous-figuur met een lang nagloeiend spoor. <sub>(Ruimte)</sub><br><br>**Opties:** Snelheid <sub>(40%)</sub> · Spoorlengte <sub>(60%)</sub> · Verhouding <sub>(1:2 / 2:3 / 3:4 / 3:5 / **Wisselend**)</sub> · Lijndikte <sub>(40%)</sub> · Kleur <sub>(**Regenboog langs het spoor** / Accent / Wit)</sub> · Aantal punten <sub>(2, 1–3)</sub> | <img src="docs/modes/gif/kerstman/105.gif" width="160"> <img src="docs/modes/gif/raster/105.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/105.png) · [raster](docs/modes/raster/105.png)</sub> |
| 106 | **DNA-spiraal**<br>`dna` | Een draaiende dubbele helix met diepte en sporten tussen de strengen. <sub>(Techniek)</sub><br><br>**Opties:** Draaisnelheid <sub>(40%)</sub> · Windingen <sub>(40%)</sub> · Breedte <sub>(75%)</sub> · Kleur streng 1 <sub>(kleur)</sub> · Kleur streng 2 <sub>(kleur)</sub> · Sporten <sub>(aan)</sub> · Richting <sub>(**Staand** / Liggend)</sub> | <img src="docs/modes/gif/kerstman/106.gif" width="160"> <img src="docs/modes/gif/raster/106.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/106.png) · [raster](docs/modes/raster/106.png)</sub> |
| 107 | **Schotse ruit**<br>`tartan` | Een geweven Schotse ruit die langzaam verschuift. <sub>(Kleur)</sub><br><br>**Opties:** Palet <sub>(**Kerst rood-groen** / Blauw-groen / Rood-zwart / Tinten accent)</sub> · Ruitgrootte <sub>(50%)</sub> · Schuifsnelheid <sub>(30%)</sub> · Richting <sub>(**Schuin** / Horizontaal / Stil)</sub> · Weefstructuur <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/107.gif" width="160"> <img src="docs/modes/gif/raster/107.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/107.png) · [raster](docs/modes/raster/107.png)</sub> |
| 108 | **Zonnestralen**<br>`zonnestralen` | Draaiende, pulserende kleurstralen vanuit een gloeiende kern. <sub>(Ruimte)</sub><br><br>**Opties:** Middelpunt <sub>(Focus / **Middelpunt** / Midden figuur)</sub> · Aantal stralen <sub>(12, 3–24)</sub> · Draaisnelheid <sub>(30%)</sub> · Straalbreedte <sub>(45%)</sub> · Kleur <sub>(**Regenboog** / Warm / Kerst / Accent)</sub> · Pulseren <sub>(50%)</sub> · Vullen tot <sub>(100%)</sub> | <img src="docs/modes/gif/kerstman/108.gif" width="160"> <img src="docs/modes/gif/raster/108.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/108.png) · [raster](docs/modes/raster/108.png)</sub> |
| 109 | **TV-licht**<br>`tvlicht` | Het flakkerende licht van een tv in een donkere kamer, met scènewissels. <sub>(Overig)</sub><br><br>**Opties:** Hoe vaak scènewissel <sub>(50%)</sub> · Flakkeren <sub>(50%)</sub> · Kleurtint <sub>(**Koel** / Warm / Kleurrijk)</sub> · Licht vanaf <sub>(**Links** / Rechts / Onder / Overal)</sub> · Helderheid <sub>(80%)</sub> | <img src="docs/modes/gif/kerstman/109.gif" width="160"> <img src="docs/modes/gif/raster/109.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/109.png) · [raster](docs/modes/raster/109.png)</sub> |
| 110 | **Afbeelding**<br>`afbeelding` | Je eigen plaatje of geanimeerde GIF op de figuur. Kies de afbeelding bij de opties; elk ontwerp heeft er één. <sub>(Tekst)</sub><br><br>**Opties:** Snelheid <sub>(50%)</sub> · Helderheid <sub>(100%)</sub> · Overvloeien <sub>(0%)</sub> · Herhalen <sub>(aan)</sub> | <img src="docs/modes/gif/kerstman/110.gif" width="160"> <img src="docs/modes/gif/raster/110.gif" width="160"><br><sub>stilstaand: [kerstman](docs/modes/110.png) · [raster](docs/modes/raster/110.png)</sub> |
<!-- modi:end -->

Op de webpagina staan de animaties in groepen (Vorm, Winter, Vuur, Kleur, Beweging, Natuur,
Ruimte, Techniek, Spel, Feest, Overig). Bij **Instellen → Animatiegroepen** zet je groepen uit
die je niet wilt zien; ze verdwijnen dan uit Spelen en uit de show-editor.

**Tik op het voorbeeld** op de webpagina: op die plek verschijnt op de echte kerstman een
kleurige rimpeling, over elke animatie heen (`POST /api/tap?x=..&y=..&h=..`).

**Oud en nieuw** (standaard aan, uit te zetten bij Instellen): van 31 december 23:59 tot
1 januari 00:10 telt de kerstman af en geeft daarna vuurwerk, wat de modus of het schema ook is.

### De webpagina

Vier tabbladen:

| Tabblad | Inhoud |
|---|---|
| **Spelen** | Favorieten, Scènes, Shows en de animatiegroepen |
| **Maken** | Ontwerp (incl. posities scannen, kaart spiegelen/draaien, posities met de hand verbeteren), Groepen (met plaatjes en hoofdgroepen), Scènes (met paletten), Shows, Demo's en Wanneer (tijdvakken) |
| **Instellen** | **helderheid**, **snelheid** (25–400%), **accentkleur** (voor radar, bal, lijnen en kleurverf), **animatiegroepen** aan/uit, **tijdschema** (alleen aan tussen twee tijden, Nederlandse tijd via internet, of op de zon), **helderheid volgens de klok**, **locatie**, **weer**, **oud en nieuw**, **live meekijken** |
| **Systeem** | wifi, **stroomlimiet**, **wachtwoord**, **back-up** (volledig of alleen instellingen), **firmware bijwerken** en debug |

De ESP onthoudt alles na een herstart.

**Uitleg in de pagina:** achter bijna elk kopje staat een ⓘ-knop met korte uitleg, en bij een animatie staat
achter *Opties* wat die animatie doet. Bovenaan elk tabblad staat **Wat kan ik hier?**. De **?** linksboven in het
voorbeeld (of `http://ropelight-studio.local/#handleiding`) opent de volledige handleiding, met zoeken. Daarin staan
beginnen, alle tabbladen, ontwerpen, groepen en rollen, scènes, shows, stroom, veiligheid, problemen oplossen en
hoe het script werkt. De teksten staan in `web/help.js`.

**Live beeld uit:** met de knop in het voorbeeld (**Live uit** / **Live beeld aan**) stopt het live beeld van de
echte leds. Dat scheelt data en batterij en geeft meer ruimte op een telefoon. In de simulatie heet de knop **Alleen
simulatie** / **RopeLight live tonen**. De browser onthoudt je keuze.

**Live-knoppen:** bij Live staan **Flits** (wit flitsen zolang je de knop vasthoudt, of **Flits vast**; tempo 1–25
per seconde), **Zwart** (alle leds meteen uit tot je hem weer aantikt; de animatie loopt eronder door, ook als je iets
anders kiest) en de **crossfader**: kies B (animatie, scène, demo of show) en schuif van A (wat nu speelt) naar B. Het
laatste beeld van A blijft staan en mengt met B live; helemaal naar B = B is de nieuwe keuze, terug naar A = zoals het
was. Niets hiervan wordt bewaard; het flitsen stopt vanzelf na 10 s zonder contact met de pagina.

**Bedieningsscherm:** de knop **Bedieningsscherm** bij Live, of `http://ropelight-studio.local/#bediening`, maakt van
de pagina een groot donker aanraakscherm (volledig scherm als de browser dat kan): tegels voor de shows, scènes,
demo's en favoriete animaties van het actieve ontwerp (kiezen met *Aanpassen*, onthouden per browser), helderheid,
Flits, Zwart, aan/uit en het live beeld klein bovenaan. Wat speelt licht op. Code: `web/kiosk.js`.

**App op je beginscherm:** de pagina heeft een manifest en een icoon. Android (Chrome): menu &rarr; *Toevoegen aan
startscherm*. iPhone (Safari): *Deel* &rarr; *Zet op beginscherm*. Over gewoon http werkt het als snelkoppeling
met een eigen icoon.

### Shows

Een **scène** is wat er *tegelijk* speelt (lagen over groepen, korte tijdlijn); een **show** is
wat er *na elkaar* speelt: een afspeellijst van animaties, favorieten en scènes. Shows horen bij
het ontwerp (profiel): max 8 shows van elk max 64 onderdelen, met naam, standaardduur per
onderdeel, eigen duur per onderdeel, willekeurige volgorde en overgang hard, via zwart of
**mengen** (het oude beeld vloeit over in het nieuwe). Je maakt
ze bij **Maken → Shows** en speelt ze af bij **Spelen → Shows**. Met **tijdvakken** (Maken → Wanneer;
werkt zodra de klok bekend is, ook zonder tijdschema) speelt op vaste tijden vanzelf een show of demo. Staat het
tijdschema aan, dan blijft het buiten de "aan"-tijden uit, ook tijdens een tijdvak. Kies je tijdens
een tijdvak zelf iets, dan blijft dat zo tot het tijdvak voorbij is. De oude ene show wordt bij
de eerste start de show **"Alles"**. Zwaaien, Wielen, Fietsen en Ho-ho-ho kunnen niet los in een
show; zet ze in een scène. Een show begint alleen bij onderdeel 1 als je hem zelf kiest; wordt het tijdschema
wakker, stopt het knipperen van een groep of verandert de vorm, dan speelt hij verder waar hij was.
Details, bestandsformaat en API: [ONTWERP.md](ONTWERP.md#4-shows).

De onderdelen van de kerstman (wielen, handen, schoenen, buik) zijn groepen met rollen in
profiel 0 (zie hieronder). Wiel- en buikmiddelpunten worden uit de map berekend.

## Ontwerpen: andere vormen, groepen, scènes en shows

Op het tabblad **Maken** maak je eigen ontwerpen (profielen) voor elke vorm: aantal leds,
datapin, gescande posities, **groepen** met kleur en rollen (wiel, midden, focus, top, zwaai,
trap, puls, uit), **scènes** met lagen en een tijdlijn, en **shows**. Max 8 profielen in het flashgeheugen,
wisselen zonder herstart. De kerstman wordt bij de eerste start vanzelf profiel 0.

- **Rasters/ledmatrixen**: de wizard rekent de posities zelf uit (breed × hoog, slangsgewijs).
- **Simulatie-ontwerpen** (`sim=1`): alles wordt berekend en is te zien in het voorbeeld, maar
  de echte leds blijven donker. Voorbeelden in `examples/` (rasters 10×10, 25×25, 100×10 en de
  tekst ERIC als één streng met verborgen verbindingsleds, rol `uit`).
- **Scène-editor** met *Altijd aan* en *Stappen*, tijdlijn, sjablonen, paletten, live voorbeeld
  op de echte leds en ongedaan maken (Ctrl+Z).
- **Scènes en shows delen**: exporteren en in een ander ontwerp importeren; groepen gaan op naam.

Alles hierover, met bestandsformaat en API, staat in [ONTWERP.md](ONTWERP.md).

## Led-driver en stroom

De leds worden verstuurd met een eigen **asynchrone RMT-driver** (`leddriver.h`); `strip.show()`
van Adafruit wordt niet meer gebruikt. Het beeld gaat naar een zendbuffer van 3 bytes per led en
wordt op de achtergrond verstuurd terwijl het volgende beeld wordt uitgerekend. Een led kost
~30 µs, dus 516 leds halen maximaal ~66 beelden per seconde. Omdat de oude ~96 bytes per led
niet meer nodig zijn, past **1000 leds**.

Bij **Systeem → Stroom en voeding** vul je het vermogen van je voeding (W), de spanning en het verbruik
per led op vol wit (standaard 60 mA) in, en wat je liefst maximaal wilt gebruiken. De pagina rekent uit
hoeveel leds tegelijk vol wit kunnen (100 W op 5 V met 80% limiet: ~266 leds). De firmware schat het
verbruik per beeld (0,6 mA rust + per kleurkanaal een derde van het verbruik op vol wit) en dimt het beeld
als het boven de limiet komt.
Details: [ONTWERP.md](ONTWERP.md#6-led-driver-grenzen-en-stroom).

## Opties en favorieten

Elke animatie heeft eigen opties (tot 12): schuifjes, aan/uit, keuzelijsten, kleur en aantallen.
Ze staan onder de animatieknoppen op de webpagina: de eerste 3 direct, de rest onder *Meer
opties*. Met **Standaard** zet je ze terug. Wat elke optie doet staat in [OPTIES.md](OPTIES.md).

- Opslag: per animatie 14 bytes in het flashgeheugen (`o<modus>`), alleen aangepaste vakjes tellen.
- In de code: `P(k, standaard)`, `Ps(k, %)`, `Pr(k, %, laag, hoog)`, `Pb(k, aan)` in `options.h`.
  De namen en standaardwaarden voor de webpagina staan in `web/opts.js` (volgorde = `k`).
- **Even tonen**: iets tijdelijk op RopeLight spelen terwijl er een show loopt; daarna gaat de show
  verder bij hetzelfde onderdeel (zie hieronder). Favorieten bestaan niet meer (een oude demoregel
  `fav i s` wordt gewoon wachten).
- **Pac-Man en Snake** lopen over een buren-netwerk (de dichtstbijzijnde leds, ook op een
  andere slang) en slaan af op kruispunten.

API: `GET /api/opts?m=N`, `POST /api/opts?m=N&k=K&v=V` (of `&reset=1`).
Even tonen: `&peek=SEC` op `POST /api/mode`, `/api/scene/play`, `/api/showdef/play` en `/api/prog/play`
(1..36000 seconden, `0` = tot je stopt), `POST /api/peek/stop` = meteen terug. De status heeft dan
`peek_left` (seconden, -1 = tot je stopt), `peek_what`, `peek_back` en `peek_pos` (showonderdeel, 1-based, of 0).

**Programma-indeling:** sinds 27-11-2026 *Minimal SPIFFS* (1,9 MB programma). Compileren met
`esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs`.

## Klok, zon en weer

Alles bij **Instellen**:

| Instelling | Wat |
|---|---|
| **Helderheid volgens de klok** | tussen twee tijden (standaard 23:00–07:00) zachter, standaard 40% (5–100%). Gaat in ongeveer 2 minuten omlaag en weer omhoog. Alleen de echte leds, niet het voorbeeld |
| **Locatie** | breedte en lengte, bewaard op RopeLight. **Zoek plaats** zoekt een plaatsnaam op via Open-Meteo, vanuit je browser |
| **Aan/uit op de zon** | met het tijdschema aan: **aan bij zonsondergang** en/of **uit bij zonsopkomst**, elk met een verschuiving van -120 tot 120 minuten. Vervangt de vaste tijden. RopeLight rekent de zon zelf uit, zonder internetdienst |
| **Weer** | standaard uit. Aan: elke 30 minuten temperatuur en weer van api.open-meteo.com (gratis, geen account). Voor de tekstscroller: `%temp%` (bv. `8°`) en `%weer%` (zonnig, bewolkt, regen, sneeuw, onweer …); onbekend = `?` |

**Privacy:** voor het weer stuurt RopeLight alleen de locatie naar Open-Meteo, afgerond op 2 decimalen (ongeveer
1 km). Zonder *Weer* gaat er niets heen.

De **back-up** neemt dimmen, locatie, zon en weer mee; wifi niet.
Details: [ONTWERP.md](ONTWERP.md#4c-klok-zon-en-weer).

## Draadloos updaten

Na één keer via USB uploaden kan een nieuwe versie via wifi: bij **Systeem → Firmware
bijwerken** kies je het `.bin`-bestand (met voortgangsbalk; de pagina wacht tot de ESP terug is),
of met curl:
```powershell
curl.exe -F "firmware=@KerstmanLeds.ino.bin" http://ropelight-studio.local/api/update
```

**Wachtwoord:** zonder wachtwoord kan iedereen op je thuisnetwerk de pagina en de update
gebruiken. Bij **Systeem → Wachtwoord** zet je er een op (gebruiker `kerstman`); dan vraagt
elk verzoek erom, ook de update (`curl.exe -u kerstman:wachtwoord ...`). Via de eigen
setup-hotspot blijft de wifi-wizard bereikbaar. Vergeten: typ `wachtwoord wissen` op serial.

Serial-commando's: `mode N`, `map`, `off`, `led N`, `test`, `bright B`, `ssid …`, `pass …`, `wifi`, `wifi forget`, `wachtwoord wissen`.

## 4. Mappen

### Op je telefoon, zonder pc

1. Open **http://ropelight-studio.local/scan**.
2. Tik op *Start het scanpatroon* en film de kerstman minstens 20 s met de camera-app.
3. Kies de video. De browser rekent de posities uit (ongeveer een halve minuut), toont de
   preview en slaat de map met één tik op.

Op de bedieningspagina laat **Live meekijken** de echte led-kleuren zien op hun posities,
ongeveer 10 keer per seconde. Zo zie je wat de kerstman doet zonder ernaast te zitten.

Klopt de kaart net niet? Bij **Maken → Ontwerp → Kaart aanpassen** spiegel of draai je hem, en
met *Posities met de hand verbeteren* sleep je losse leds naar de goede plek.

De pagina's staan in `web/`. Na een wijziging: `python web/embed.py` en de sketch opnieuw
uploaden. `embed.py` verkleint HTML, CSS en JavaScript (commentaar en inspringen weg, scheelt
~12 KB flash); `--no-minify` zet dat uit, `--verify` controleert het. De firmware wordt gebouwd
zonder C++-exceptions (`firmware/KerstmanLeds/build_opt.h`, scheelt ~94 KB flash; de code
gebruikt nergens try/catch). Testen zonder ESP kan met `python web/devserver.py video.mp4` en dan
`http://localhost:8795/scan.html?video=/video`.

### Met de pc

1. Telefoon stil, de hele kerstman in beeld. Donker of licht maakt weinig uit.
2. Start het patroon: typ `map`, of tik op *Map-patroon* op de webpagina.
3. Film **minstens 20 seconden**.
4. Decodeer en stuur de map direct naar de ESP:
   ```powershell
   cd mapper
   python decode.py kerstman.mp4 --leds 516 --upload http://ropelight-studio.local
   ```
   Wil je de map liever in de sketch zetten, gebruik dan `--header ../firmware/KerstmanLeds/ledmap.h`
   en upload opnieuw. Een map die via wifi is opgeslagen gaat altijd voor op `ledmap.h`.

`ledmap_preview.png` toont de nummers op het beeld: groen is gemeten, oranje is ingevuld tussen de buren.

### Het patroon

Een ronde duurt 5,8 s, in slots van 200 ms: `[wit][wit][zwart][24 code-slots][zwart][zwart]`.
Elk bit is een paar slots: rood→uit = 1, uit→rood = 0. Er zijn 10 bits voor het nummer en
2 pariteitsbits. De decoder kijkt per pixel alleen welke helft feller is, en dan alleen
naar groen+blauw: de rode gloed op de muur telt niet mee, de overbelichte (witte) kern van
een led wel. Daardoor werkt het ook met de automatische belichting van een telefoon.
Andere dingen die de decoder opvangt: variabele framerate (hij gebruikt de tijdstempels),
reflecties (per nummer telt de bovenste vlek) en losse uitschieters.

## Web-API

| | |
|---|---|
| `GET /api/status` | JSON: modus, helderheid, map-bron, wifi, ip; o.a. ook `amps`, `max_ma`, `limited`, `auth`, `preview`, `sim`, `cat_off` |
| `POST /api/mode?m=N` | modus kiezen |
| `POST /api/bright?b=B` | helderheid 1..255 |
| `POST /api/map/start` | map-patroon starten vanaf het begin |
| `GET /api/map` | huidige map, regels `x y` (0..255) |
| `POST /api/map` | nieuwe map opslaan in het actieve profiel (één regel `x y` per led) |
| `DELETE /api/map` | opgeslagen map wissen |
| `POST /api/wifi?ssid=..&pass=..` | wifi opslaan en herstarten |
| `GET /api/design` | actief ontwerp: groepen, scènes, shows, tijdvakken, verborgen animaties |
| `GET /api/profiles` | lijst van profielen |
| `POST /api/profile/new` · `/activate` · `/edit` · `/import`, `GET /api/profile/export`, `DELETE /api/profile` | profielen maken, kiezen, aanpassen, im- en exporteren, verwijderen |
| `POST /api/group` · `/api/group/move`, `DELETE /api/group` | groepen opslaan, verschuiven, verwijderen |
| `POST /api/highlight?leds=..` | leds laten knipperen (`?stop=1` stopt) |
| `POST /api/scene` · `/api/scene/play`, `DELETE /api/scene` | scènes opslaan, afspelen, verwijderen |
| `POST /api/showdef` · `/api/showdef/play`, `DELETE /api/showdef` | shows opslaan, afspelen, verwijderen |
| `POST /api/slots?slots=..` | tijdvakken opslaan (`17:00-20:00-0;...`) |
| `POST /api/startup?key=N` | bij opstarten: `-1` = testpatroon, 0..109 animatie, 140+ scène, 160+ demo, 180+ show (status/design: `startup`) |
| `POST /api/testpattern` | testpatroon (modus 254) tot er iets anders gekozen wordt |
| `POST /api/live?flash=0\|1&hz=1..25&blackout=0\|1\|t` | flitsen en zwart (niet bewaard; flitsen stopt na 10 s zonder nieuw `flash=1`). Status: `flash`, `flash_hz`, `blackout` |
| `POST /api/xfade?to=K&mix=0..255` | crossfader naar sleutel K (zoals `/api/startup`); 255 = B wordt de keuze, 0 = terug naar A. Status: `xf_mix` (-1 = geen), `xf_to` |
| `POST /api/scene/preview` | scène live voorbeeld zonder opslaan (`?stop=1` stopt) |
| `GET /api/scene/export?i=` · `POST /api/scene/import` | scène delen |
| `GET /api/showdef/export?i=` · `POST /api/showdef/import` | show met zijn scènes delen |
| `POST /api/palette?i=8..11&name=..&colors=..` | eigen palet opslaan of wissen |
| `POST /api/map/transform?op=flipx\|flipy\|rot90\|rot270` | kaart spiegelen of draaien |
| `POST /api/map/led?i=&x=&y=` | één led verplaatsen |
| `POST /api/power?max_ma=N` | stroomlimiet in mA (0 = geen) |
| `POST /api/catoff?list=..` | verborgen animatiegroepen, bv. `Winter,Vuur` |
| `GET` / `POST /api/text?k=0..7&t=..` | teksten van de tekstscroller (8 per ontwerp) |
| `POST /api/dim?on=&from=&to=&pct=` | helderheid volgens de klok (status: `dim_on`, `dim_from`, `dim_to`, `dim_pct`, `dim_now`) |
| `POST /api/sun?on=&on_ofs=&off=&off_ofs=` | aan bij zonsondergang / uit bij zonsopkomst (status: `sunrise`, `sunset`, `sun_on`, `sun_on_ofs`, `sun_off`, `sun_off_ofs`) |
| `POST /api/location?lat=&lon=` | locatie opslaan |
| `POST /api/weather?on=` | weer aan/uit (status: `wx_on`, `wx`, `wx_temp`) |
| `GET` / `POST /api/backup/full` | volledige back-up downloaden / terugzetten |
| `POST /api/password?new=..` | webwachtwoord instellen (leeg = uit) |
| `POST /api/update` | nieuwe firmware (multipart, veld `firmware`) |

Oud, niet meer gebruikt door de pagina: `/api/showlist`, `/api/showorder` en `/api/show`.
Parameters van de ontwerp- en show-aanroepen: zie [ONTWERP.md](ONTWERP.md#7-web-api).
