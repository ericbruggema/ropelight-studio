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
- **109 animatiemodi** (0–88 en 90–109) in groepen, plus eigen **scènes** (lagen, stappen, paletten) en **shows**.
- **Eigen ontwerpen** voor elke vorm, tot **1000 leds**, ook rasters/ledmatrixen en
  **simulatie-ontwerpen** die alleen in het voorbeeld spelen.
- **Eigen led-driver**: asynchrone RMT, 3 bytes per led, maximaal ~66 beelden per seconde op 516 leds.
- **Stroom en voeding** (limiet in watt, rekenhulp voor je voeding), **wachtwoord** op de webpagina, **volledige back-up** en firmware bijwerken vanuit de pagina.
- **Klok, zon en weer**: 's nachts zachter, aan bij zonsondergang en uit bij zonsopkomst, temperatuur en weer in de
  tekstscroller.
- **App op je beginscherm**: de pagina met een eigen icoon, als een app.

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

| Modus | Wat |
|---|---|
| 0 chase | één led loopt langs (elke 50e is rood), het nummer verschijnt op serial |
| 1 map | aan/uit-patroon voor de camera |
| 2 rainbow | regenboog over de led-nummers |
| 3 sweepx / 4 sweepy | veeg links→rechts / boven→onder (gebruikt de map) |
| 5 center | ringen vanuit het midden (gebruikt de map) |
| 6 kleuren | de originele blokkleuren wit/rood/groen |
| 7 zwaai | de bovenste groene hand (434–444) zwaait 4 s, rust 2 s |
| 8 wielen | drie lichte spaken draaien rond in beide wielen |
| 9 fietsen | wielen + schoenen die om de beurt trappen + zwaaiende hand |
| 10 glans | witte lichtbaan glijdt schuin over hoofd en bovenlijf |
| 11 vuurwerkpijl | pijl schiet omhoog en ontploft in een ring met vonken |
| 12 vuurrad | draaiende spiraalarmen vanuit de buik, versnelt en dooft uit |
| 13 vuurwerkshow | meerdere pijlen door elkaar, af en toe een grote witte klapper |
| 14 stuiterlijnen | een liggende en een staande lijn stuiteren; kruispunt is wit |
| 15 radar | draaiende bundel met vervagende staart |
| 16 scanner | band zakt omlaag en laat de kleuren achter, de volgende wist ze weer |
| 17 stuiterbal | bal met zwaartekracht stuitert van links naar rechts |
| 18 sneeuw | vallende vlokken, een deel blijft even op de wielen liggen |
| 19 ademgolf | ademen in eigen kleuren, als golf van boven naar beneden |
| 20 twinkel | eigen kleuren met fonkelende witte sterretjes |
| 21 kleurverf | een kwast schildert de strip in: eigen kleuren, dan accentkleur, dan regenboog |
| 22 show | speelt de gekozen show af: een afspeellijst van animaties, favorieten en scènes (zie [Shows](#shows)) |
| 23 hohoho | pak en muts schudden drie keer, elke 8 s |
| 24 vuur | vuursimulatie: warmte stijgt van onder naar boven op |
| 25 bliksem | af en toe een flits van boven naar beneden, flikkert na |
| 26 noorderlicht | groen-blauw-paarse golven die langzaam drijven |
| 27 kaarsjes | elke led flakkert als een kaarsvlam |
| 28 pacman | Pac-Man eet de stippen langs de strip, drie spookjes erachter |
| 29 meteoren | vallende sterren schuin naar linksonder met lange staarten |
| 30 ruitenwisser | lijn slingert heen en weer vanaf de punt van de muts |
| 31 explosie | de kerstman vliegt kleurig uit elkaar en komt terug |
| 32 aftellen | aftelbalk + vuurwerk; buiten oud en nieuw een demo van 25 s |
| 33 klok | uur- en minutenwijzer rond de buik; elk kwartier zwaait hij |
| 34 hartslag | rode pak klopt "ba-dum" met een rode gloed |
| 35 snoepstok | rood-witte diagonale strepen die langzaam schuiven |
| 36 kerstboom | vaste kerstkleuren per led, groepjes knipperen om de beurt |
| 37 rijp | bevriest van buiten naar binnen, ontdooit van binnen naar buiten |
| 38 sterrenhemel | donkerblauw met fonkelende sterren en af en toe een vallende ster |
| 39 cadeautjes | gekleurde pakjes vallen en stapelen op; vol = opnieuw |
| 40 lavalamp | zachte kleurklodders drijven omhoog |
| 41 plasma | vloeiend kleureffect |
| 42 kleurenwiel | kleuren draaien rond het hoofd |
| 43 discobal | draaiende licht- en kleurvlekjes |
| 44 spotlicht | een spot zoekt over de kerstman en blijft op het gezicht staan |
| 45 vijver | druppels geven uitdijende ringen |
| 46 snake | slang kruipt langs de strip, eet appels en groeit |
| 47 tetris | blokjes vallen en vullen de kerstman; volle rij verdwijnt |
| 48 pingpong | twee batjes kaatsen een bal heen en weer |
| 49 wind | witte windstrepen van rechts naar links |
| 50 matrix | groene vallende codestrepen |
| 51 scène | speelt de gekozen scène van het ontwerp |
| 52–88 | nog 37 animaties in de groepen **Natuur** (o.a. vuurvliegjes, waterval, getijden), **Ruimte** (warp, zwart gat, pulsar), **Techniek** (zandloper, hartmonitor, laserscan, glitch, hologram), **Spel** (mieren, domino, tikkertje, doolhof, memory) en **Feest** (stadionwave, confetti, Valentijn, Halloween, Pasen, Koningsdag). Zie [OPTIES.md](OPTIES.md) |
| 89 | **Tekstscroller**: 8 eigen teksten per ontwerp (optie *Tekst* kiest welke; ook `%tijd%`, `%datum%`, `%kerst%`, `%temp%`, `%weer%` …), vet/cursief, 1×–4×. Het mooist op een raster zoals 100x10 |
| 90–109 | nog 20 animaties: **Kerstslinger**, **Stroboscoop**, **Praten**, **Mozaïek**, **Sneeuwbol**, **Ouderwetse lampjes**, **Oplossen**, **Ogen in het donker**, **Zeepbellen**, **Wolken**, **Dansende schaduwen**, **Popcorn**, **Game of Life**, **Verkeerslicht**, **Julia-fractal**, **Lissajous**, **DNA-spiraal**, **Schotse ruit**, **Zonnestralen** en **TV-licht**. Zie [OPTIES.md](OPTIES.md) |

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
