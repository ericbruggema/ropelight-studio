# Ontwerpen: profielen, groepen, scènes en shows

Met het tabblad **Maken** op de webpagina werkt dezelfde ESP met elke vorm, niet alleen met
de kerstman. Een ontwerp (in de code: *profiel*) zegt hoeveel leds er zijn, waar ze hangen, uit
welke onderdelen (*groepen*) het bestaat, welke eigen combinaties (*scènes*) je hebt gemaakt en
welke afspeellijsten (*shows*) er zijn.

De webpagina heeft vier tabbladen:

| Tabblad | Inhoud |
|---|---|
| **Spelen** | Favorieten, Scènes, Shows en de animatiegroepen: hier kies je wat er speelt |
| **Maken** | **Ontwerp** (profielen, posities scannen, kaart aanpassen), **Groepen** (met plaatjes en hoofdgroepen), **Scènes** (lagen tegelijk, met paletten), **Shows** (na elkaar), **Demo's** (met regels) en **Wanneer** (tijdvakken) |
| **Instellen** | helderheid, snelheid, accentkleur, animatiegroepen aan/uit, tijdschema, helderheid volgens de klok, aan/uit op de zon, locatie, weer, oud en nieuw, live meekijken |
| **Systeem** | wifi, stroomlimiet, wachtwoord, back-up, firmware bijwerken en debug |

**Scène of show?** Een **scène** is wat er *tegelijk* speelt: lagen over groepen, eventueel in
stappen na elkaar. Een **show** is wat er *na elkaar* speelt: een afspeellijst van animaties,
favorieten en scènes.

## 1. Profielen

Een profiel bevat:

- het **aantal leds** (1..1000, zie [Grenzen](#6-led-driver-grenzen-en-stroom)),
- de **datapin**: GPIO 0..10, 20 of 21 (11..17 zijn van het flashgeheugen, 18/19 van USB; de firmware weigert die),
- of het een **simulatie** is (zie [Simulatie-ontwerpen](#simulatie-ontwerpen)),
- de **gescande posities** (de map, per led een x en y van 0..255),
- de **groepen** met hun kleuren en rollen (max 32),
- de **scènes** (max 16) en de **eigen paletten** (max 4),
- de **shows** (max 8, elk max 64 onderdelen) en de **tijdvakken** (max 6), zie [Shows](#4-shows),
- de **teksten** voor de tekstscroller (max 8, elk max 120 bytes), zie [OPTIES.md](OPTIES.md),
- wat er speelt **bij opstarten** (profielregel `startup=N`, zie hieronder).

**Bij opstarten** (Instellingen &rarr; Algemeen): na aanzetten of een herstart speelt RopeLight het gekozen
onderdeel van het actieve ontwerp, net alsof je het zelf kiest. Sleutel `N`: 0..109 animatie, 140+ scène,
160+ demo, 180+ show (`startup.h`). Niets gekozen (geen `startup=`-regel, ook bij oude profielen en back-ups),
of het onderdeel bestaat niet meer: het **testpatroon** (modus 254, niet in de animatielijst): blokjes van 10
leds rood, groen, blauw over alle leds, met de gewone helderheid en stroomlimiet, elke ronde opnieuw getekend tot
er iets anders gekozen wordt. Status: `mode`/`play` 254, `mode_name` `testpatroon`. *Even tonen* vanaf het
testpatroon gaat daarna terug naar het testpatroon. Een scène, show of demo verwijderen werkt de sleutel bij
(hogere nummers schuiven op, de verwijderde zelf wordt "niets"). Tijdvakken gaan voor (de eerste controle na het
opstarten kiest het tijdvak) en het tijdschema blijft gelden. Vroeger kwam na een herstart de laatst gekozen
modus terug (NVS `mode`, `showidx`, `scene`, `prog`); die worden nog wel bijgehouden, maar niet meer bij het
opstarten gebruikt.

Profielen staan als tekstbestand in het flashgeheugen (LittleFS): `/p0.txt` .. `/p7.txt`, dus
**maximaal 8**. Wisselen gaat **zonder herstart**: de strip wordt omgezet naar het nieuwe aantal
leds en de nieuwe pin. Het gekozen profiel blijft bewaard na een herstart.

**Algemeen, voor alle profielen:** de animatie-opties, de favorieten en de instellingen
(helderheid, snelheid, kleur, tijdschema aan/uit, stroomlimiet, animatiegroepen) staan in het
NVS-geheugen en horen niet bij een profiel. De animaties werken op elke vorm. **Shows,
tijdvakken en paletten horen wel bij het profiel.**

Bij *Actief ontwerp* pas je de naam, het aantal leds, de pin en *Simulatie* aan. Een ander aantal
leds laat de gescande posities vervallen (opnieuw scannen) en haalt leds voorbij het einde uit
de groepen. Bij *Alle ontwerpen* kies je **Gebruiken**, download je een profiel (&#8681;), of
verwijder je een profiel dat niet actief is. Het actieve profiel kan niet weg.

**Importeren** zet een geëxporteerd bestand in een vrije plek; daarna kies je zelf *Gebruiken*.

Een nieuwe scan (via `/scan` of `decode.py --upload`) gaat altijd naar het **actieve** profiel en
moet precies zoveel regels hebben als dat profiel leds heeft.

### Nieuw ontwerp (wizard)

1. **Basis**: naam, *Soort*, *Simulatie*, datapin, en *Beginnen met*: leeg, of een kopie van een
   ander profiel. Kopiëren neemt posities, groepen en scènes over, **alleen bij hetzelfde aantal
   leds** (anders begint het leeg). *Maken en gebruiken* maakt het profiel en zet het meteen aan.
   - *Lichtslang in een eigen vorm*: je vult het aantal leds in en scant daarna de posities.
   - *Raster / ledmatrix*: de posities worden uitgerekend (zie [Rasters](#rasters-en-ledmatrixen)).
2. **Scannen**: hang de slang in zijn vorm en film het patroon met de scanner. *Ik heb gescand*
   controleert of de posities binnen zijn; *Later scannen* slaat de stap over. Heeft het
   profiel al posities (kopie of raster), dan wordt deze stap overgeslagen.
3. **Groepen**: *Voorstellen zoeken* of *Zelf tekenen* (zie hieronder).
4. **Klaar**: toont welke speciale animaties nog verborgen zijn omdat een rol ontbreekt.

### Simulatie-ontwerpen

Een ontwerp met **Simulatie** aan (`sim=1` in het bestand) gebruikt de echte leds niet. Zo kun
je een ontwerp maken en uitproberen zonder dat die slang of matrix er hangt.

- De ESP rekent elk beeld gewoon uit: animaties, scènes, shows, rol `uit` en tikken werken
  zoals anders. Je ziet het resultaat in het voorbeeld op de webpagina (*Live meekijken*, dat
  de pixelbuffer leest via `GET /api/pixels`).
- Er gaat **niets naar de datapin**. Bij het aanzetten worden de aangesloten leds één keer
  uitgezet; daarna **blijven ze donker**.
- De verzendtijd wordt **nagebootst**: per beeld wacht de firmware tot ongeveer **30 µs per led**
  sinds het vorige beeld verstreken is. Het tempo en de beelden per seconde zijn dus ongeveer
  zoals met echte leds van die lengte.
- Mengen (show-overgang) en de stroomlimiet werken alleen op de zendbuffer; in een simulatie
  zie je ze dus niet.

Aan- of uitzetten: het vinkje *Simulatie* in de wizard of bij *Actief ontwerp*
(`POST /api/profile/new?…&sim=1` of `POST /api/profile/edit?sim=0|1`). Bij het kiezen van een
raster in de wizard staat het vinkje vanzelf aan.

### Rasters en ledmatrixen

Bij *Soort: Raster / ledmatrix* in de wizard vul je **breed** en **hoog** in (elk 1..100, samen
max 1000 leds). Verder:

- **slangsgewijs bedraad** (standaard aan): rij 1 loopt van links naar rechts, rij 2 terug,
  enzovoort, zoals bij de meeste ledmatrixen. Uit: elke rij begint links.
- **eerste led linksonder** (anders linksboven).

De pagina rekent de posities uit (passend in 0..255 met dezelfde verhouding, gecentreerd) en
maakt de groepen *Rij 1* .. *Rij n* (bij maximaal 20 rijen, anders *Bovenste helft* en
*Onderste helft*), *Rand*, *Midden* (rol `midden`) en *Bovenrand* (rol `top`). Het ontwerp gaat
via `POST /api/profile/import` naar een vrije plek, wordt meteen gebruikt en de wizard gaat door
naar de stap *Groepen*.

**Voorbeelden** staan in `examples/`, alle met `sim=1`. Importeer ze bij *Maken → Ontwerp →
Importeren*:

| Bestand | Leds | Inhoud |
|---|---|---|
| `raster-10x10.txt` | 100 | slangsgewijs raster, groepen per rij, Rand, Midden, Bovenrand |
| `raster-25x25.txt` | 625 | idem, met Bovenste/Onderste helft in plaats van rijen |
| `raster-100x10.txt` | 1000 | idem, groepen per rij; het maximum aantal leds |
| `tekst-eric.txt` | 192 | het woord ERIC als **één streng**; de stukjes tussen de letters zitten in de groep *Verbinding* met rol `uit`. 5 scènes (o.a. *Letter na letter*, *Looplicht ERIC*), shows *Eric avond* en *Eric feest*, demo's *Typemachine* en *Letterdans* |
| `ropelight.txt` | 913 | ROPE / LIGHT als neonletters: per letter eerst de **buitencontour**, dan een **binnencontour** (30 % van de streepdikte naar binnen); tussen de letters alleen draad, geen leds. Groepen per letter onder de hoofdgroepen *Rope* en *Light*, plus *Buitenkant* en *Binnenkant*. 6 scènes (o.a. *Neon rood*: buitenkant rood ademend, binnenkant plasma; *Vuur en ijs*), shows *Lichtreclame* en *RopeLight feest*, 3 demo's |
| `matrixbord.txt` | 812 | verkeersbord boven de snelweg: paneel 28×28 (slangsgewijs) plus 4 gele knipperlampen van 7 leds in de hoeken. Elk symbool is een groep (Ring, 50..130, Kruis, Pijlen, Einde, Driehoek, Werker, File, Lampen boven/onder). 16 borden als scène (maximumsnelheden, adviessnelheden met knipperlampen, rijstrook dicht/open, pijlen, einde, werk, file), demo's *Alle borden* (controle), *File ontstaat*, *Ongeluk*, *Werkvak*; show *Alle borden* speelt alles op volgorde. Test `signs` kijkt elk bord pixel voor pixel na |

Ze worden gemaakt met `python tools/make_examples.py` (schrijft `examples/*.txt` opnieuw).

### Kaart aanpassen

Bij *Maken → Ontwerp → Posities scannen*, onder **Kaart aanpassen**:

- **Spiegelen** &harr; / &varr;: binnen het eigen kader van de posities.
- **Draaien** &#8635; / &#8634;: een kwartslag rond het midden, daarna weer passend in 0..255
  met dezelfde verhouding (gecentreerd).
- **Posities met de hand verbeteren**: het voorbeeld toont alle leds en een lijn in de
  volgorde van de strip. Sleep een led naar de juiste plek; de buren in de strip worden rood
  (vorige) en blauw (volgende), het nummer staat erbij. Bij loslaten gaat de nieuwe plek naar
  de ESP (`POST /api/map/led`). De firmware rekent buren, wielen en middelpunten pas opnieuw uit
  en slaat op na 1,5 s zonder nieuwe verplaatsing. *Klaar* of een ander tabblad zet het uit.

Spiegelen en draaien worden meteen opgeslagen; wielen, buren en middelpunten worden opnieuw
berekend.

### Bestandsformaat

Hetzelfde formaat voor opslag, exporteren en importeren. Eén regel per ding:

```
# KerstmanLeds profiel v1
name=Rendier
leds=300
pin=5
sim=1
map=<per led 4 hex-tekens: 2 voor x, 2 voor y>
group=<naam>|<rollen>|<rrggbb of ->|<leds>[|<hoofdgroep>]
scene=<naam>|<cyclus>|<show>|<laag>;<laag>;...
palette=<naam>|<rrggbb>,<rrggbb>,...
show=<naam>|<sec per onderdeel>|<willekeurig 0/1>|<overgang 0/1/2>|<fadeduur>|<sleutel>:<sec>,...
slots=<HH:MM>-<HH:MM>-<shownr of p<demonr>>;...
startup=<sleutel>
prog=<naam>|<tekst met ; in plaats van newlines>
text=<k>|<tekst>
```

| Regel | Betekenis |
|---|---|
| `name=` | naam, max 24 tekens; alleen letters, cijfers, spatie en `- _ . ( )` |
| `leds=` | aantal leds, 1..1000. Verplicht: zonder geldige `leds=` is het geen profiel |
| `pin=` | datapin (standaard 5) |
| `sim=` | `1` = simulatie-ontwerp (niets naar de leds); ontbreekt = gewoon |
| `map=` | precies `leds × 4` hex-tekens, bv. `8040` = x 128, y 64. Klopt de lengte niet, dan geen posities |
| `group=` | naam (max 16 tekens) · rollen met `+`, bv. `wiel+puls` (leeg = geen) · kleur `rrggbb` of `-` (geen eigen kleur) · leds als `0-104,120,130-135` · optioneel het nummer van de **hoofdgroep** (alleen als de groep eronder valt). Eén niveau diep: een hoofdgroep valt zelf nergens onder, en zijn leds zijn altijd precies alle leds van zijn onderdelen (wordt na laden opnieuw uitgerekend). Een hoofdgroep geeft geen eigen kleur en telt niet mee als los onderdeel in animaties als Neon en Mozaïek. Oudere firmware leest het 5e veld niet en ziet gewoon een groep |
| `scene=` | naam (max 16) · cyclus in tienden van seconden (0 = geen tijdlijn, max 36000) · oude vlag *in de show* (`0`/`1`; alleen nog gebruikt bij het omzetten naar de show "Alles") · lagen gescheiden door `;` (zie [Laag als tekst](#laag-als-tekst)) |
| `palette=` | eigen palet: naam · 2..8 kleuren. Altijd 4 regels op volgorde: de eerste is palet 8, de laatste palet 11. Een leeg vak is `palette=\|` |
| `show=` | één regel per show (max 8): naam · standaard seconden per onderdeel · willekeurige volgorde · overgang `0` hard, `1` via zwart, `2` mengen · fadeduur in tienden van seconden · onderdelen als `sleutel:sec` (sec `0` = standaardduur), zie [Shows](#4-shows) |
| `slots=` | tijdvakken (max 6): `van-tot-shownr`, gescheiden door `;`, bv. `17:00-20:00-0;20:00-23:00-1`; `p3` in plaats van een shownummer = demo 3 |
| `startup=` | bij opstarten: sleutel 0..109 animatie, 140+ scène, 160+ demo, 180+ show. Ontbreekt (of ongeldig) = niets gekozen: het testpatroon |
| `prog=` | demo (max 12): naam · tekst, zie [Demo's](#4b-demos) |
| `text=` | tekst voor de tekstscroller: nummer `0..7` (Tekst 1..8) · tekst, max 120 bytes. Alleen niet-lege teksten. Geen regel voor tekst 1 = de oude ene tekst uit NVS (`txt`) |

Groepen worden gelezen in de volgorde van het bestand; die volgorde telt voor de kleuren.

### Afbeelding (animatie 110)

Elk ontwerp kan één eigen afbeelding hebben (plaatje of geanimeerde GIF), los van de profieltekst
in `/img<ontwerp>.bin` (LittleFS). Niet in export/back-up; verwijderen van het ontwerp wist hem ook.
De browser (`web/image.js`) maakt het bestand: inlezen met `ImageDecoder` (of een eigen GIF-lezer,
of `<img>` voor één beeld), over de led-posities leggen (*passend*, *vullen* of *uitrekken* binnen het
kader van de posities, eventueel gedraaid en gespiegeld), per led de kleur nemen, gelijke beelden na
elkaar samenvoegen, zo nodig beelden gelijkmatig overslaan tot het past (de duur gaat naar het vorige
beeld) en hoogstens 256 kleuren (median cut). Formaat, alles little-endian:

```
"RLI1"  u16 leds  u16 beelden  u16 kleuren  u16 0        kop, 12 bytes
kleuren x (r, g, b)                                      palet
beelden x (u16 duur in ms, leds x kleurnummer)
```

Grootte = 12 + 3 x kleuren + beelden x (2 + leds), max. **24 KB** (en wat LittleFS nog vrij heeft,
min 12 KB marge): bij 516 leds en 256 kleuren 45 beelden. De firmware (`image.h`) houdt alleen het
palet en het huidige beeld in het werkgeheugen (1,8 KB, `scratch`) en leest elk volgend beeld uit het
bestand. Klopt het aantal leds niet met het ontwerp, dan krijgen alleen de eerste leds een kleur.
In de simulatie begint het ontwerp zonder afbeelding; `image.js` zet hem er bij openen (en bij het
kaartje) in vanuit RopeLight.

## 2. Groepen en rollen

Een groep is een naam, een set leds, een eigen kleur (optioneel) en rollen. Groepen mogen
overlappen. **De basiskleur van een led komt van de laatste groep met een kleur waar hij in zit**
(in de lijst: de onderste); een led zonder groep met kleur is wit. Die basiskleuren gebruiken
o.a. *Kleuren*, *Ademgolf*, *Twinkel* en effectlagen met "kleur van de groep".

### Rollen

Rollen vertellen speciale animaties waar ze moeten werken.

| Rol | Wat | Zonder deze rol |
|---|---|---|
| `wiel` | draaiende cirkel. Per groep zoekt de firmware de cirkel waar de meeste leds op liggen (RANSAC, straal 12..100); het wiel = alle leds van de groep op of binnen de velg. Max 4 wielen. Gebruikt door Wielen, Fietsen en de wielkleur van Kleuren | **8 Wielen** en **9 Fietsen** verborgen |
| `midden` | middelpunt (gemiddelde van de leds) voor o.a. rimpels, golven, rijp, vuurrad | midden van alle leds |
| `focus` | tweede middelpunt (bij de kerstman: het gezicht), bv. voor Spotlicht | halverwege midden en bovenste punt |
| `top` | bovenkant/punt: de hoogste led met deze rol, o.a. het scharnier van de Ruitenwisser; bij Ho-ho-ho schudt de top mee (optie *Muts doet mee*); Kleuren kleurt deze leds met de mutskleur | de hoogste led van alle leds |
| `zwaai` | deel dat zwaait (hand), in led-volgorde | **7 Zwaaien** verborgen; Fietsen zwaait niet |
| `trap` | twee delen die om de beurt oplichten (schoenen): de eerste en tweede groep met deze rol | Fietsen trapt niet |
| `puls` | delen die meepulseren bij Ho-ho-ho (het pak) | **23 Ho-ho-ho** verborgen |
| `uit` | **altijd donker** (op de webpagina: *Altijd uit*): stukjes slang die je niet wilt zien, bv. de verbindingen tussen letters of een stuk achter een paal | alles kan oplichten |

Samengevat: **7 Zwaaien** heeft `zwaai` nodig, **8 Wielen** en **9 Fietsen** hebben `wiel` nodig,
**23 Ho-ho-ho** heeft `puls` nodig. Een rol telt alleen als de groep minstens één led heeft.
Ontbreekt een nodige rol, dan is de animatie verborgen op de webpagina. (Los in een show kunnen
deze rol-animaties sowieso niet; zie [Shows](#4-shows).) Alle andere animaties werken altijd; zonder `midden`, `focus` of `top` vallen ze terug
op het midden van de kaart of de bovenste led.

**Rol `uit`:** animaties rekenen deze leds gewoon mee (ze blijven deel van de streng en van het
buren-netwerk), maar vlak voor het versturen zet de firmware ze op zwart (`applyOffLeds` in de
pixelbuffer). Ze zijn dus ook donker in het voorbeeld en tellen niet mee voor de stroom.

### De groepeneditor

Tik een groep in de lijst om hem te bewerken (of *+ Nieuwe groep*). Het voorbeeld bovenaan
toont dan de leds: gekozen leds groot in de groepskleur, de rest klein en gedimd. Kies leds met:

- **Tikken**: tik op een led om hem aan of uit te zetten.
- **Rechthoek**: sleep een rechthoek over het voorbeeld.
- **Van–tot**: tik de eerste en daarna de laatste led van een stuk slang; alle led-nummers
  daartussen gaan mee.
- **weghalen in plaats van toevoegen**: tikken, rechthoek en van–tot halen dan leds weg.
- **Groeien**: voegt leds toe die dicht bij de gekozen leds liggen (binnen 1,6 × de gewone
  afstand tussen buren langs de slang).
- **Alles**, **Niets**, **Omkeren**.
- Het **tekstvak** met led-nummers (`0-104,120-135`) kun je ook direct bewerken.

Verder: naam, *eigen kleur* aan/uit met kleurkiezer, en de rollen. **De gekozen leds knipperen
op het echte ontwerp** (wit / halve groepskleur), de andere leds branden heel zwak in hun
basiskleur. Dit stopt bij Opslaan of Annuleren, en anders na 60 s.

Met &#9650; / &#9660; verschuif je een groep in de lijst (de volgorde bepaalt welke kleur wint).
Verwijder je een groep, dan gaan lagen in scènes die hem gebruikten naar *alle leds*.

### Voorstellen zoeken

Werkt alleen met gescande posities. De pagina zoekt:

- **stukken slang**: waar twee opeenvolgende leds ver uit elkaar liggen (meer dan 3,5 × de gewone
  afstand) begint een nieuw stuk. Stukken van minder dan 5 leds tellen niet. Naam `Stuk a-b`.
- **cirkels** (wielen): tot 4 cirkels (straal 12..100), steeds de beste en die leds eruit.
  Een cirkel heeft genoeg leds nodig (minstens 16, of de halve straal). Naam `Cirkel n`, rol `wiel`.

Wijs met de muis een voorstel aan om het 8 s op de echte leds te laten oplichten. *Gekozen
toevoegen* maakt er groepen van (zonder eigen kleur); hernoemen en kleuren doe je daarna.

## 3. Scènes

Een scène stapelt **lagen** (max 6 per scène, max 16 scènes per profiel). Per laag kies je:

| Instelling | Betekenis |
|---|---|
| **Wat** | een effect (zie hieronder), een bestaande animatie met eigen opties, of een rol-animatie |
| **Waar** | een groep, of *Alle leds*. Alleen deze leds worden door de laag veranderd. *Kies op het voorbeeld*: tik een led aan en de kleinste groep waar die led in zit wordt gekozen |
| **Instellingen** | per effect: kleur (eigen, van de groep, regenboog of palet), tweede kleur, snelheid, grootte, richting |
| **Helderheid** | 0..100 % |
| **Mengen** | hoe de laag op de lagen eronder komt (zie tabel) |
| **uitrekken** | de x/y-coördinaten van de groep worden uitgerekt naar 0..255, zodat een golf of animatie de hele groep vult in plaats van alleen het stukje van de kaart |

| Mengwijze | Wat |
|---|---|
| **Bedekken** (vervangen) | de laag komt bovenop en bedekt wat eronder zit (tijdens het faden geleidelijk) |
| **Optellen** | kleuren worden opgeteld (max 255); mooi voor sneeuw, vonken en twinkels |
| **Lichtste** | per kleurkanaal de hoogste waarde; zwart laat de laag eronder zien |
| **Dimmen** | vermenigvuldigen: de laag werkt als dimmer over de lagen eronder (zwart = uit, wit = ongewijzigd) |

De lagen worden van boven naar beneden gemengd: laag 1 eerst. Elke laag tekent in een eigen
buffer, dus animaties met sporen of deeltjes blijven werken.

**Niet als laag:** 1 Map-patroon, 22 Show, 25 Bliksem en 51 Scène zelf. Ze staan niet in de lijst.

**Let op:** gebruik je dezelfde animatie twee keer in één scène, dan delen die lagen de interne
toestand van de animatie (deeltjes, posities). Het resultaat is dan anders dan je verwacht.

### De scène-editor

Bij **Maken → Scènes** staat de lijst met scènes: &#9654; afspelen, &#9998; bewerken,
dupliceren, &#8681; exporteren en verwijderen. *Importeren* zet een gedeelde scène erbij (zie
[Scènes en shows delen](#scènes-en-shows-delen)). Onder de lijst staan de [paletten](#paletten).

**Nieuwe scène:** eerst kies je een **sjabloon** als begin; daarna is alles aan te passen.

| Sjabloon | Wat |
|---|---|
| Leeg | één laag in de groepskleuren |
| Wielen draaien | looplicht rond in elke groep met rol `wiel` (alleen als die er is) |
| Om de beurt pulseren | elke groep (max 5) is een stap: ze pulseren na elkaar (minstens 2 groepen nodig) |
| Kleurgolf over alles | golf in het palet Kerst over alle leds |
| Twinkel overal | zachte groepskleuren met twinkels erbovenop |
| Verhaaltje in 3 stappen | zwaaien, dan een golf vanuit het midden, dan alles in regenboog |
| Feest | regenboog met vonken; de groepen met rol `top` flitsen als een stroboscoop |

De editor heeft twee delen:

- **Altijd aan**: lagen die de hele tijd spelen, bijvoorbeeld een achtergrond. Zijn er ook
  stappen, dan kies je per laag *bovenop de stappen* (anders eronder).
- **Stappen**: spelen **na elkaar**; na de laatste begint de scène opnieuw. Per stap: de
  **duur** (0,2..3600 s), **in-/uitfaden** (0..25 s) en een of meer lagen. Met &#9650; /
  &#9660; verander je de volgorde; een stap kun je ook dupliceren. Een lege stap is even donker
  (of alleen *Altijd aan*). De cyclus van de scène is de som van de duren.

Een **laag** is een ingeklapte kaart met een samenvatting (wat, waar, kleur); tik om hem open
te klappen. Lagen kun je verschuiven, dupliceren en verwijderen. Er staat steeds hoeveel van de
6 lagen gebruikt zijn.

**Tijdlijn:** boven de stappen staat een balk met per stap een blokje zo breed als de duur.
Tik een blokje om die stap te kiezen; sleep de rechterrand om de duur te veranderen. Speelt het
voorbeeld, dan loopt er een **speelkop** mee (uit `scene_pos` en `scene_cycle_ms` van de status).

**Oude scènes** waarvan de lagen niet netjes na elkaar lopen (overlappende tijdvakken) opent de
editor in de handmatige stand: per stap kies je zelf het begin, en *herhalen na* geeft de
cyclus. *Netjes achter elkaar zetten* zet de stappen weer achter elkaar.

**Live voorbeeld:** elke wijziging speelt na 0,3 s meteen op het echte ontwerp
(`POST /api/scene/preview`), nog zonder op te slaan. Lagen die niet veranderd zijn lopen gewoon
door. Het voorbeeld stopt bij *Opslaan*, *Annuleren*, een ander tabblad of het sluiten van de
pagina; daarna komt terug wat er eerst speelde. De firmware stopt het ook vanzelf na 10 minuten
zonder nieuw verzoek, en als iemand intussen iets anders kiest.

**Ongedaan maken:** de knop &#8630; (met het aantal stappen) of **Ctrl+Z** zet de vorige
toestand terug, tot 60 stappen. Snel achter elkaar typen in hetzelfde veld telt als één stap.

**Opslaan** bewaart de scène, **Opslaan en afspelen** speelt hem daarna meteen (modus 51); wil je
hem na aanzetten zien, kies hem dan bij *Bij opstarten*. Een scène zet je in een show bij
**Maken → Shows**.

**Opslag:** het bestandsformaat is niet veranderd. Lagen van *Altijd aan* krijgen duur 0;
lagen in een stap krijgen het tijdvak van die stap (`start`, `len`) en zijn fadeduur. Lagen die
*bovenop de stappen* staan komen achter de stap-lagen. Een laag begint opnieuw (verse start)
telkens als zijn tijdvak begint.

### Effecten

Zestien eenvoudige effecten. Looplicht, Vullen, Regenboog, Vonken, Ademen en Verloop *langs de
slang* lopen over de leds van de groep in nummervolgorde, van de eerste naar de laatste. Golf,
Verloop in een richting en Druppels gebruiken de posities op de kaart. De Rijder volgt het
buren-netwerk.

| Nr | Effect | Instellingen |
|---|---|---|
| 0 | Vaste kleur | kleur |
| 1 | Pulseren | kleur, snelheid (dooft tot 8 %) |
| 2 | Looplicht langs de slang | kleur, snelheid, staartlengte, richting normaal/andersom |
| 3 | Golf | kleur, snelheid, golflengte, richting: rechts, links, omlaag, omhoog, naar buiten, naar binnen |
| 4 | Twinkelen | kleur, snelheid, hoeveelheid (hoeveel leds meedoen) |
| 5 | Flikkeren (kaars) | kleur, snelheid |
| 6 | Knipperen | kleur, snelheid, aan-tijd (10..90 % van de periode) |
| 7 | Uit (zwart) | geen; handig met *Bedekken* om een groep uit te zetten |
| 8 | Regenboog langs de slang | snelheid, aantal kleuren |
| 9 | Vullen en leeglopen | kleur, snelheid, richting normaal/andersom |
| 10 | Verloop | kleur 1 → kleur 2 (of door het palet), richting: de zes van Golf of *langs de slang* (normaal/andersom); beweging (helemaal links = stil) |
| 11 | Vonken langs de slang | kleur, snelheid, hoeveelheid (2..16 vonken met een staartje) |
| 12 | Druppels | kleur, snelheid, hoeveelheid (1..12 druppels die omlaag vallen en versnellen) |
| 13 | Rijder | kleur, snelheid, staartlengte, aantal rijders 1..4. Een lichtje rijdt over het buren-netwerk, ook over kruisingen; met een groep blijft hij binnen die groep |
| 14 | Stroboscoop | kleur (en kleur 2), flitstempo 1..12 per seconde, flitsduur, soort: kleur 1 / om en om kleur 1 en 2 / willekeurige helft / willekeurige helft om en om |
| 15 | Ademen tussen twee kleuren | kleur 1 en kleur 2, snelheid: rustig heen en weer |

De instellingen van een effectlaag staan in `val[0..8]` (elk 0..255):

| val | Betekenis |
|---|---|
| 0 | tint van kleur 1 |
| 1 | verzadiging van kleur 1 (0 = wit) |
| 2 | snelheid: ongeveer 0,05 .. 3 keer per seconde. Verloop: 0 = stil. Stroboscoop: 1..12 flitsen per seconde |
| 3 | grootte: staartlengte / golflengte / hoeveelheid / aan-tijd / aantal kleuren / flitsduur; bij Verloop hoe vaak het zich herhaalt, bij Ademen hoeveel de kleur langs de slang verschuift |
| 4 | richting: 0 rechts, 1 links, 2 omlaag, 3 omhoog, 4 naar buiten, 5 naar binnen; **Verloop: 6 langs de slang, 7 langs de slang andersom**. Looplicht, vullen, vonken en ademen: oneven = andersom. **Rijder: aantal rijders − 1** (0..3). **Stroboscoop: 0 kleur 1, 1 om en om kleur 1 en 2, 2 willekeurige helft, 3 willekeurige helft om en om** |
| 5 | kleurbron: 0 eigen kleur, 1 kleur van de groep (basiskleur per led), 2 regenboog, **3 palet** |
| 6 | paletnummer 0..11 (bij kleurbron 3) |
| 7 | tint van kleur 2 (Verloop, Stroboscoop, Ademen) |
| 8 | verzadiging van kleur 2 (0 = wit) |

### Paletten

Een palet is een rijtje kleuren voor een effectlaag (*Kleur → Palet*, `val[5]` = 3 en `val[6]` =
nummer). Er zijn 12 vakken:

| Nr | Palet |
|---|---|
| 0 | Kerst (rood, groen, wit) |
| 1 | IJs (wit, lichtblauw, blauw, donkerblauw) |
| 2 | Vuur (donkerrood, rood, oranje, geel) |
| 3 | Goud |
| 4 | Pastel (5 kleuren) |
| 5 | Regenboog (6 kleuren) |
| 6 | Oceaan (5 kleuren) |
| 7 | Snoepstok (rood, wit) |
| 8..11 | **eigen paletten** van het ontwerp, elk een naam (max 16 tekens) en 2..8 kleuren |

Eigen paletten maak je bij **Maken → Scènes**, kaart *Paletten*: tik een vak, kies de kleuren
(+ en &times;) en *Opslaan*; *Wissen* maakt het vak weer leeg. Ze worden in het profiel opgeslagen
(`palette=`-regels). Een laag die een leeg of onbekend palet gebruikt krijgt het palet Kerst.

### Animatie als laag

Een animatielaag gebruikt dezelfde opties als bij de animaties op het tabblad Spelen, maar bewaart ze in de
laag zelf: `val[0..11]` met in `mask` per bit welke optie is aangepast (de rest blijft standaard).
Zie [OPTIES.md](OPTIES.md). Bij het kiezen van een animatie staat *uitrekken* standaard uit.

### Laag als tekst

In het profielbestand en in de API is een laag één regel met komma's:

```
kind,src,group,blend,bright,stretch,start,len,fade,mask,v0,v1,...,v11
```

| Veld | Waarde |
|---|---|
| `kind` | 0 = effect, 1 = animatie |
| `src` | effectnummer 0..15, of animatienummer |
| `group` | groepnummer (0 = eerste groep), 255 = alle leds |
| `blend` | 0 bedekken (vervangen), 1 optellen, 2 lichtste, 3 dimmen |
| `bright` | 0..255 |
| `stretch` | 0/1 |
| `start`, `len` | tijdvak in **tienden van seconden** (0..36000); `len` 0 = altijd |
| `fade` | tienden van seconden, 0..255 |
| `mask` | animatie: bitmasker van aangepaste opties |
| `v0..v11` | instellingen (effect: alleen v0..v8 gebruikt) |

Voorbeeld: `0,3,2,1,200,1,30,20,5,0,40,255,140,60,4,2,0,0,0,0,0,0` = golf naar buiten in groep 2,
optellen, 78 %, uitgerekt, van 3,0 s tot 5,0 s met 0,5 s faden, regenboogkleuren.

Een onbekend effectnummer wordt Vaste kleur; een laag met een animatie die geen laag mag zijn
wordt overgeslagen. Verwijzingen naar groepen schuiven mee als je groepen verplaatst of verwijdert.

### Scènes en shows delen

Een scène of show kun je exporteren (&#8681; in de lijst) en in een ander ontwerp importeren
(*Importeren* onder de lijst). Omdat groepnummers per ontwerp verschillen, gaan de **namen** van
de gebruikte groepen mee:

```
# KerstmanLeds scene v1
groupnames=3:Buik,17:Muts
scene=Muts knippert|0|0|0,6,17,0,255,1,0,0,0,0,...
```

- **Scène importeren:** elke `scene=`-regel wordt een nieuwe scène. Groepen worden op naam
  gekoppeld (hoofdletters tellen niet); een naam die hier niet bestaat wordt *alle leds*.
- **Show exporteren:** de `show=`-regel plus de scènes en demo's waar de show naar verwijst, als
  `scene=`- en `prog=`-regels (bestand begint met `# KerstmanLeds show v1`). In de demo's worden
  groepsnummers vervangen door namen (spaties als `_`), zodat ze in een ander ontwerp de juiste
  groep vinden. Favorieten vallen weg (die horen niet bij het ontwerp).
- **Show importeren:** de scènes komen achter de bestaande scènes en de show wordt toegevoegd;
  de scène-sleutels worden opnieuw genummerd. Een demo met dezelfde naam en tekst wordt
  hergebruikt, andere demo's worden toegevoegd (past het niet onder de 12, dan gebeurt er niets en
  krijg je een melding). Oude exports zonder `prog=`-regels werken nog; demo-onderdelen vallen dan weg. Onderdelen die hier niet in een show mogen
  vallen weg.

Er moet plek zijn: max 16 scènes en 8 shows, anders verandert er niets en zegt de melding
hoeveel er te veel zijn.

## 4. Shows

Een show is een **afspeellijst**: de onderdelen spelen na elkaar (modus 22). Shows horen bij het
actieve ontwerp, net als scènes: **max 8 shows per profiel, elk max 64 onderdelen**. Je maakt en
bewerkt ze bij **Maken → Shows**; afspelen doe je bij **Spelen → Shows**. Delen: zie
[Scènes en shows delen](#scènes-en-shows-delen).

Per show:

| Instelling | Betekenis |
|---|---|
| **Naam** | naam van de show |
| **Seconden per onderdeel** | standaardduur, 5..3600 s |
| **Eigen duur** | per onderdeel een eigen duur; 0 = de standaardduur van de show |
| **Willekeurige volgorde** | aan = de onderdelen in willekeurige volgorde |
| **Overgang** | **hard wisselen**; **via zwart**: het beeld dooft uit in de fadeduur (0,1..10 s), dan wisselt het onderdeel en komt het nieuwe weer op; of **mengen**: het laatste beeld van het oude onderdeel vloeit in de fadeduur over in het nieuwe, dat al live speelt |

**Mengen** werkt in de zendbuffer: bij de wissel bewaart de firmware een kopie van het laatst
verstuurde beeld en mengt die per beeld met het nieuwe (`xfStart`), van helemaal oud naar
helemaal nieuw. De pixelbuffer blijft het echte beeld van de animatie, want sommige animaties
lezen hun vorige beeld terug. Het voorbeeld op de pagina toont daarom het nieuwe onderdeel
meteen.

**Onderdelen** zijn animaties, favorieten en scènes van het actieve ontwerp. In het bestand en
de API heeft elk onderdeel een sleutel:

| Sleutel | Onderdeel |
|---|---|
| `0..99` | animatie (modus) |
| `100..131` | favoriet nr. sleutel − 100 |
| `140..155` | scène nr. sleutel − 140 |
| `160..171` | demo nr. sleutel − 160 (duur 0 = eigen tijd, zie [Demo's](#4b-demos)) |

Niet toegestaan als onderdeel: 1 Map-patroon, 22 Show, 51 Scène en de **rol-animaties 7 Zwaaien,
8 Wielen, 9 Fietsen en 23 Ho-ho-ho** (ook niet als favoriet). Wil je die in een show, maak er dan
een scène van en zet de scène in de show. Ongeldige sleutels worden stil weggelaten.
Animatiegroepen die bij *Instellen → Animatiegroepen* uit staan, verschijnen niet in de show-editor.

**Omzetten:** een ontwerp zonder shows krijgt bij de eerste start de show **"Alles"**, gemaakt van
de oude instellingen: de animaties en favorieten die in de oude show stonden, de scènes met de
oude vlag *in de show*, en de oude eigen volgorde, willekeurig en seconden.

**Zonder gekozen show** toont modus 22 de eigen kleuren.

### Tijdvakken

Bij **Maken → Wanneer** koppel je tijdvakken aan een show of demo (max 6), bv. 17:00–20:00 show 0.
Tijdvakken werken **zodra de klok bekend is** (tijd via internet), ook als het tijdschema uit staat; er hoeft
niets bij Instellingen aan. Zolang de klok nog niet bekend is (`"time_ok":false` in `/api/status`) start er geen
tijdvak; dat gebeurt vanzelf zodra de tijd binnen is. Staat het tijdschema ("Alleen aan tussen", Instellingen →
Klok) wel aan, dan is buiten die tijden alles uit, ook tijdens een tijdvak: uit wint.

- Tijdens een tijdvak speelt automatisch die show.
- Kies je tijdens een tijdvak zelf iets, dan blijft dat zo tot het tijdvak voorbij is.
- Na het tijdvak komt de vorige keuze terug (ook het testpatroon of onderdeel van "Bij opstarten").

**Doorspelen:** een show begint alleen opnieuw bij onderdeel 1 als je zelf iets kiest. Wordt het
tijdschema wakker, stopt het knipperen van een groep (highlight), verandert de vorm of sla je een
tekst op, dan gaat de show verder met het onderdeel dat er speelde.

## 4b. Demo's

Een **demo** is een klein programma van blokken (zoals Scratch): speel dit, wacht, kleur die
groep, herhaal, kies willekeurig, reageer op een tik. Demo's horen bij het ontwerp: **max 12 per
profiel** (`MAX_PROGS`). De blokkeneditor (`web/blocks.js`) en de simulatie in de browser gebruiken
precies hetzelfde tekstformaat; de firmware en de simulatie compileren dezelfde parser en VM
(`firmware/KerstmanLeds/programs.h`, puur C++).

### Tekstformaat

Statements staan op een eigen regel of worden gescheiden door `;`. `{` en `}` zijn losse tekens
(mogen tegen een woord aan staan). `#` is commentaar tot het einde van de regel. Hoofdletters tellen
niet. Max **2000 tekens, 160 statements, 8 diep genest, 4 draden** (per stapel).

| Statement | Wat |
|---|---|
| `play M S [o=<24 hex>] [m=<masker>] [g=G]` | animatie M, S seconden. `o=`: de 12 opties (zie [OPTIES.md](OPTIES.md)), dan tellen alle 12 als ingesteld (of alleen de bits van `m=`, hex); zonder `o=` de opgeslagen opties van die animatie. `g=`: alleen op groep G (als een scène-laag), weglaten/255 = alles |
| `scene I S` | scène I, S seconden; `0` = één volle cyclus (scène zonder tijdlijn: 10 s) |
| `fav I S` · `show I S` | favoriet I / show I, S seconden |
| `wait S` | wachten; seconden met één decimaal (`0.5` of `0,5`), max 3600 |
| `trans K S` | overgang voor de **volgende** wissel (eenmalig): `0` hard, `1` via zwart (S uit + S in), `2` mengen; S seconden (max 30). Ook `hard`/`zwart`/`mengen` |
| `color G rrggbb` | bovenlaag: groep G krijgt deze kleur (tot `uncolor`/`clear`) |
| `uncolor G` | bovenlaag van groep G weg |
| `fx F G rrggbb [snelheid] [grootte] [richting] [kleurbron]` | bovenlaag met effect F (0..15, zie [Effecten](#effecten)) op groep G; snelheid/grootte in % (standaard 50), richting 0..7 en kleurbron 0..3 zoals `val[4]`/`val[5]` |
| `bright P` | helderheid 0..100 %, vermenigvuldiger bovenop de gewone helderheid |
| `off` | alles zwart (bovenlaag op alle leds) tot `clear`/`uncolor 255`; latere `color` komt erbovenop |
| `clear` | alle bovenlagen weg, helderheid 100 |
| `set V X` · `add V X` | variabelen `a b c d` (geheel, −32768..32767); X mag ook een variabele zijn |
| `repeat N { }` | N keer (N mag een variabele zijn) |
| `forever { }` | altijd |
| `together { }` | elk kind loopt als eigen draad; klaar als alle kinderen klaar zijn |
| `random { }` | één kind willekeurig; meer in één tak: `do { }` |
| `do { }` | groepje statements |
| `if COND { } else { }` | `else` optioneel, `else if` mag |
| `stop` | demo stoppen |
| `ontap { }` | alleen bovenaan, max één: bij een tik (`/api/tap`) onderbreekt dit de hoofdstapel; daarna gaat de hoofdstapel verder bij het **volgende** statement (het wachten van dat moment is voorbij). Opnieuw tikken begint ontap opnieuw |

COND: `weekend` · `weekday` · `chance 30` · `time 20:00 23:00` · `month 12` (of `month 11 12`) ·
`a = 5` (ook `==`) · `a > 5` · `a < 5` · `every a 3` (a % 3 == 0). Zonder bekende tijd (geen
internet) zijn weekend/weekday/time/month onwaar.

Getallen voor animatie, scène, favoriet, show en groep mogen ook **namen** zijn (één woord, `_` =
spatie, hoofdletters tellen niet), bv. `color Muts ff0000`, `play sneeuw 30`; groep `all`/`alles` =
255. De editor schrijft nummers. Een blok mag ook met `end` sluiten in plaats van `}` (zonder `{`),
en `start` bovenaan wordt overgeslagen (oude schrijfwijze van de mockups).

**Nummering** (oplichten in de editor): pre-order over de boom vanaf 0; elk statement (ook
repeat/forever/if/random/together/do/ontap) één nummer, `else` niet.

**Foutmeldingen** zijn Nederlands met regelnummer, bv. `regel 3: onbekend blok 'plai'`,
`regel 1: einde van 'repeat' ontbreekt ('}' of 'end')`, `regel 2: 'together' maakt te veel draden (5, max 4)`,
`regel 4: scène 12 bestaat niet`. Bij opslaan en testen controleert de firmware ook of de nummers in
dit ontwerp bestaan (strikt); bij het laden van een profiel alleen de vorm, en een verwijzing die
niet (meer) bestaat wordt bij het spelen overgeslagen (het wachten loopt gewoon). Verwijder of
verplaats je scènes of groepen, kijk dan je demo's na: de nummers in de tekst schuiven niet mee.

### Gedrag

- Een demo draait als **modus 253** (`MODE_PROG`, `mode_name` "demo"). Eerst speelt de **basis**: wat
  het laatste `play`/`scene`/`fav`/`show` zette, met de gewone animatie-, scène- en showcode
  (zonder basis: de eigen kleuren, modus 6). Daarna de **bovenlagen** in de volgorde waarin ze gezet
  zijn (max 8; één per groep, een nieuwe op dezelfde groep vervangt de oude; vol = de oudste
  eruit): kleur, effect (dezelfde effectcode als scènes, bedekkend) of uit. Dan `bright`. Tikken
  (rimpels) en de stroomlimiet komen daar nog overheen.
- `play M S` blokkeert S seconden; `S = 0` zet alleen en gaat meteen door (handig in `together`).
  Geldt ook voor `fav` en `show`. Tijden zijn echte seconden (niet de animatiesnelheid); een scène
  met `0` duurt één cyclus op de huidige snelheid.
- Overgangen: `trans 2` = de bestaande "mengen" (`xfStart`), `trans 1` dooft uit en weer op.
- Klaar (einde van de hoofdstapel) of `stop`: terug naar wat er ervoor speelde. Een demo met
  alleen `ontap` (lege hoofdstapel) blijft wachten op tikken.
- Een `show` in een demo die zelf in een show speelt wordt overgeslagen; een show als basis van een
  demo slaat demo-onderdelen over.
- Per beeld doet elke draad hooguit 64 stappen: een `forever` zonder wachten loopt de kerstman
  niet vast. Na een herstart speelt wat bij *Bij opstarten* gekozen is (zie [Profielen](#1-profielen)).

### Opslag, shows en tijdvakken

- Profielregel `prog=<naam>|<tekst>`: naam max 16 tekens (zoals andere namen), in de tekst zijn
  newlines `;` (een `;` in commentaar wordt `,`). Gaat mee in export, `copy=`, de volledige
  back-up en `POST /api/profile/save`.
- **Show-onderdeel**: sleutel `160 + i` (`PROG_KEY`). Het onderdeel stopt als de demo klaar is of
  de duur om is. Duur `0` = **eigen tijd**: tot de demo klaar is; een demo die nooit klaar is
  (`forever`, alleen `ontap`) krijgt dan de standaardduur van de show. Bij een show-export vallen
  demo-onderdelen weg (zoals favorieten).
- **Tijdvak**: `slots=20:00-23:00-p3` speelt demo 3. Is hij klaar, dan begint hij opnieuw tot het
  tijdvak voorbij is. In `GET /api/design` staat zo'n tijdvak als `"show":-1,"prog":3`.

### Web-API (demo's)

| | |
|---|---|
| `POST /api/prog` | `i` (−1/weglaten = nieuw), `name`, `code` (tekst met newlines) → JSON van `/api/design`, of 400 met de foutmelding. Speelt deze demo al, dan begint hij opnieuw met de nieuwe tekst |
| `DELETE /api/prog?i=` | verwijderen; show-sleutels en tijdvakken schuiven mee → design-JSON |
| `POST /api/prog/play?i=` | opgeslagen demo afspelen → status. Of `code=` (niet opgeslagen test, eventueel met `i`/`name` voor de status; zonder `i` is `prog` −2). 400 = foutmelding |
| `POST /api/nav?what=demo\|show\|scene` | statusbalk: `d=1`/`d=-1` volgende/vorige, of `to=` (demo: bloknummer, show: onderdeel 1..n), scène: `t=` tienden van seconden in de cyclus. Demo: doorspoelen (wachten lopen meteen af, alleen de laatste basis gaat mengend naar de leds); naar een blok = opnieuw beginnen en doorspoelen, bij `random`/`if` de tak met dat blok. Vorige: geschiedenis van 8 basis-blokken → status, of 409 als er niets speelt |
| `GET /api/nav/demo` | onderdelen van de lopende demo: `{"prog","name","parts":[[blok,"anim\|scene\|fav\|show",nummer,tienden s],..]}` (zonder de blokken van `ontap`) |
| `POST /api/prog/stop` | stoppen, terug naar wat er ervoor speelde (in een show: door naar het volgende onderdeel) → status |
| `GET /api/prog/export?i=` | bestand `demo-<naam>.txt`: `# KerstmanLeds demo v1`, `name=..`, daarna de tekst |
| `POST /api/prog/import` | body = exportbestand, of een of meer `prog=naam\|tekst`-regels → design-JSON |
| `POST /api/profile/save?i=N` | body = volledige profieltekst voor een **niet-actief** profiel (bewerken vanuit de simulatie); veilig opgeslagen (`writeFileSafe`). Weigert het actieve profiel, een tekst zonder geldige kop of pin, en `prog=`-regels die niet te lezen zijn → `/api/profiles`-JSON |

`GET /api/design` heeft `progs`: `[{"i":0,"name":"..","code":"..\n..","ok":true,"endless":false}]`
(`ok` = de tekst is te lezen, `endless` = speelt nooit vanzelf af).

Status (`/api/status`): `prog` (spelende demo, −1 = geen, −2 = test), `prog_name`, `prog_at`
(nummers van de statements die nu lopen, één per draad) en `prog_info` (bv. `herhaal 2 van 3 · nog 4 s`,
`tik` tijdens ontap). `play` is de animatie van de basis.

### Voor de simulatie

`programs.h` gebruikt geen Arduino. De host maakt deze functies:

```cpp
void     progHostBase(const ProgBase &b);       // basis wisselen (soort, nummer, groep, opties, overgang)
uint32_t progHostSceneMs(uint8_t scene);        // echte duur van één cyclus in ms (0 = geen)
uint32_t progHostRandom();
bool     progHostClock(uint8_t &wday, uint8_t &month, uint16_t &minute);   // false = tijd onbekend
int      progHostName(uint8_t kind, const char *name, uint8_t len);       // PK_*: naam -> nummer of -1
bool     progHostValid(uint8_t kind, int v);    // bestaat dit nummer (alleen strikt)
```

Gebruik: `progCompile(tekst, len, prog, err, strikt)`, `progVmStart(vm, &prog, ms)`, elk beeld
`progVmTick(vm, ms)`, `progVmTap`, `progVmDone`, `progVmAt`, `progVmInfo`; de bovenlagen staan in
`vm.ovl[]` (tekenen op volgorde van `seq`, `fresh` = effect opnieuw beginnen) en de helderheid in
`vm.bright`. De firmware-host staat in `prog_host.h` (tekenen: `progPost()`).

## 4c. Klok, zon en weer

Alles bij **Instellen**, in `clock.h`. Deze instellingen gelden voor RopeLight, niet per ontwerp
(NVS), en gaan mee in de back-up.

### Helderheid volgens de klok

Tussen twee tijden (standaard **23:00–07:00**) gaat de helderheid naar een percentage (standaard
**40%**, 5..100). Over middernacht mag. Het gaat zacht: in ongeveer **2 minuten** omlaag of omhoog.

- Alleen de echte leds worden gedimd (vlak voor het versturen, `dimMul`); het voorbeeld op de
  pagina blijft vol.
- Zonder tijd (nog geen NTP) wordt er niet gedimd.
- NVS: `dim`, `dimfrom`/`dimto` (minuten), `dimpct`.

### Locatie

Breedte en lengte in graden, bewaard op RopeLight (NVS `lat`/`lon`, graden × 10000). Nodig voor
de zon en het weer. **Zoek plaats** op de pagina zoekt een plaatsnaam op bij de geocoding van
Open-Meteo, vanuit je browser (niet vanuit RopeLight). Je kunt de getallen ook zelf invullen.

### Aan en uit op de zon

Staat het **tijdschema** aan, dan vervangen deze twee de vaste tijden:

| Instelling | Betekenis |
|---|---|
| **Aan bij zonsondergang** | de aan-tijd wordt zonsondergang + verschuiving (-120..120 min) |
| **Uit bij zonsopkomst** | de uit-tijd wordt zonsopkomst + verschuiving (-120..120 min) |

Ze werken los van elkaar: bv. aan bij zonsondergang en uit om 23:00. RopeLight rekent de zon zelf
uit (NOAA-benadering, ±1–2 min), elke minuut, zonder internetdienst; alleen de klok komt via NTP.
Zonder locatie, of bij poolnacht of middernachtzon, gelden de vaste tijden.
NVS: `sunon`/`sunoff`, `sunonofs`/`sunoffofs`.

### Weer

Standaard **uit**. Aan (NVS `wx`): elke 30 minuten haalt RopeLight de temperatuur en het weer
bij **api.open-meteo.com** (gratis, geen account), in een eigen taak zodat de animaties niet
haperen. Lukt het niet, dan na 5 minuten opnieuw.

- **Privacy:** alleen de locatie gaat mee, afgerond op 2 decimalen (ongeveer 1 km).
- In de tekstscroller: `%temp%` (bv. `8°`) en `%weer%`: zonnig, half bewolkt, bewolkt, mist,
  motregen, regen, sneeuw, buien, sneeuwbuien of onweer.
- Weer uit, geen locatie, of langer dan 3 uur geen antwoord: `?`.

## 5. De kerstman als profiel 0

Bij de eerste start met deze firmware (of als profiel 0 niet te laden is) zet de ESP de oude
vaste kerstman automatisch om naar **profiel 0 "Kerstman"**: 516 leds op GPIO5, de map uit het
NVS-geheugen (of anders uit `ledmap.h`) en deze 19 groepen:

| Groep | Rollen | Kleur | Leds |
|---|---|---|---|
| Voorwiel | wiel | wit | 0–104 |
| Pak onder | puls | rood | 105–119 |
| Schoen links | trap | groen | 120–135 |
| Buik | midden, puls | rood | 136–221 |
| Schoen rechts | trap | groen | 222–234 |
| Pak boven | puls | rood | 235–250 |
| Mouw | | wit | 251–252 |
| Hand stuur | | groen | 253–258 |
| Frame | | wit | 259–419 |
| Achterwiel | wiel | wit | uit het frame gezocht (zie onder) |
| Hand | | groen | 420–422 |
| Arm | | rood | 423–430 |
| Manchet | | wit | 431–433 |
| Zwaaihand | zwaai | groen | 434–444 |
| Manchet 2 | | wit | 445–446 |
| Arm 2 | | rood | 447–451 |
| Gezicht | focus | wit | 452–494 |
| Muts | top | rood | 495–506 |
| Bolletje | top | wit | 507–515 |

Het achterwiel: eerst alle frame-leds (259–419) linksonder op de kaart (x < 120, y > 140), daarna
houdt de firmware alleen de leds op of binnen de gevonden velg. Daarna is alles gewoon aan te passen.

## 6. Led-driver, grenzen en stroom

### De led-driver

De firmware verstuurt de beelden met een **eigen asynchrone RMT-driver** (`leddriver.h`, ESP-IDF 5
`rmt_tx` met een bytes-encoder, 10 MHz). `strip.show()` van Adafruit NeoPixel wordt niet meer
gebruikt; de bibliotheek is alleen nog de pixelbuffer (`setPixelColor`, `getPixels`,
`setBrightness`).

- Elk beeld wordt gekopieerd naar een eigen **zendbuffer van 3 bytes per led** (bij het opstarten
  één keer gereserveerd voor 1000 leds) en op de achtergrond verstuurd. Intussen rekent de
  hoofdlus het volgende beeld uit.
- De volgende show wacht alleen als het vorige beeld nog onderweg is, plus de reset-pauze van
  300 µs.
- Een led kost ongeveer **30 µs**. Met 516 leds is een beeld ~15 ms onderweg: **maximaal ~66
  beelden per seconde**. Met 1000 leds ~30 ms, ruim 30 per seconde.

### Aantal leds en geheugen

- De firmware heeft ruimte voor **1000 leds** (`MAX_LEDS`, de tabellen; ook de grens van het
  scanpatroon met 10 bits). Omdat de oude ~96 bytes per led van `show()` niet meer nodig zijn,
  **past 1000 leds** gewoon.
- Een profiel met meer leds vraagt alleen een grotere pixelbuffer (3 bytes per led). De firmware
  kijkt eerst of het grootste vrije geheugenblok genoeg is; lukt het omzetten toch niet, dan gaat
  hij **terug naar het oude aantal en de oude pin** en meldt "te weinig geheugen voor N leds".
  Er verandert dan niets.
- Scènes vragen per laag 5 bytes per led extra.
- `GET /api/design` geeft het grootste vrije blok (`heap_block`) en `max_leds`.

### Stroomlimiet

Bij **Systeem → Stroomlimiet** stel je een maximum in ampère in (0..60 A, 0 = geen limiet;
opgeslagen in NVS als `maxma`, in mA). De kaart toont de geschatte stroom nu (A en W bij 5 V),
de limiet, en *begrensd* zolang de limiet ingrijpt; ter vergelijking: N leds vol wit is
ongeveer N × 0,06 A.

- Schatting per led, na de helderheid: **0,6 mA rust + 15 mA per kleurkanaal op 255**.
- Komt de schatting boven de limiet, dan schaalt de driver het hele beeld evenredig omlaag,
  vlak voor het versturen (na mengen). De pixelbuffer en het voorbeeld blijven onbegrensd.
- Leds met rol `uit` zijn zwart en tellen dus alleen hun ruststroom.

## 7. Web-API

Alle POST-parameters mogen in de URL of als formulier. Fouten komen terug als tekst met
status 400/404/500. Wat het actieve profiel verandert wordt meteen opgeslagen. Staat er een
[wachtwoord](#veiligheid) op, dan vraagt elk verzoek HTTP Basic-auth (anders 401).

| | |
|---|---|
| `GET /api/design` | JSON van het actieve profiel: `profile`, `name`, `leds`, `pin`, `sim`, `have_map`, `roles_present` (bitmasker), `wheels`, `groups` (`name`, `roles`, `color`, `leds`, `n`), `scenes` (`name`, `cycle`, `show`, `layers`), `shows` (`name`, `secs`, `rand`, `trans`, `fade`, `items` als `"13:0,24:0,140:20"`), `slots` (`from`, `to`, `show`), `palettes` (alle 12: `i`, `name`, `colors` als `"ff0000,00a000,ffffff"`, `builtin`; een leeg eigen vak heeft `colors` `""`), `modes_off` (verborgen animaties), `heap_block`, `max_leds` |
| `GET /api/profiles` | JSON: `active`, `fs`, `list` (`i`, `name`, `leds`, `pin`), `fs_used`, `fs_total` |
| `GET /api/image?i=` | afbeelding van ontwerp i (standaard het actieve): `{"has","size","leds","frames","colors","max"}`; `max` = zoveel bytes mag een nieuwe zijn. `&raw=1`: het bestand zelf (404 als er geen is). Zie [Afbeelding](#afbeelding-animatie-110) |
| `POST /api/image?i=&off=&size=` | stuk van het bestand als hex-tekst in de body (max. 4 KB data per stuk, de pagina stuurt 2 KB). `off=0` begint opnieuw (`/imgN.tmp`), elk volgend stuk moet precies aansluiten (anders 409). Het laatste stuk: kop en lengte controleren (400), dan vervangt het de oude afbeelding en geeft het de info. 413 als `size` niet past, 404 als het ontwerp niet bestaat |
| `DELETE /api/image?i=` | afbeelding wissen; geeft de info |
| `POST /api/profile/new?name=&leds=&pin=` | nieuw profiel in de eerste vrije plek. `&copy=i`: map, groepen en scènes van profiel i (alleen bij gelijk aantal leds). `&sim=1`: simulatie. `&activate=1`: meteen gebruiken. Geeft de profielenlijst |
| `POST /api/profile/activate?i=` | profiel i gebruiken (zonder herstart). Is de huidige animatie daar niet beschikbaar, dan modus 6 |
| `POST /api/profile/edit?name=&leds=&pin=&sim=` | actief profiel aanpassen (alles optioneel). Ander aantal leds: map vervalt, groepen worden ingekort. `sim=1` zet de echte leds één keer uit |
| `DELETE /api/profile?i=` | profiel i verwijderen (niet het actieve) |
| `GET /api/profile/export` | profielbestand downloaden (`profiel-<naam>.txt`); `?i=` voor een ander profiel |
| `POST /api/profile/import` | body = profieltekst (`text/plain`); komt in een vrije plek, wordt niet actief |
| `POST /api/group?i=&name=&roles=&color=&leds=` | groep opslaan; `i` weglaten of -1 = nieuw. `roles` bv. `wiel+puls` of `uit`, `color` = `rrggbb` (leeg = geen eigen kleur), `leds` bv. `0-10,20`, `parent` = nummer van de hoofdgroep (-1 of leeg = geen; 400 bij een ongeldige keuze; `leds` wordt genegeerd voor een hoofdgroep). Alleen meegegeven velden veranderen |
| `DELETE /api/group?i=` | groep verwijderen; lagen ernaar gaan naar alle leds, onderdelen van een hoofdgroep blijven bestaan, in demo's wordt een nummer de oude naam (de demo-controle meldt dan *onbekende groep*) |
| `POST /api/group/move?i=&d=-1\|1` | groep verschuiven (wisselt met de groep `d` plekken verder); scènes, hoofdgroepen en demo's schuiven mee |
| `POST /api/highlight?leds=&s=` | leds laten knipperen op de echte strip, `s` seconden (1..300, standaard 20). `?stop=1` stopt |
| `POST /api/scene?i=&name=&cycle=&show=&layers=` | scène opslaan; `i` weglaten of -1 = nieuw. `cycle` in tienden van seconden, `show` 0/1 (oude vlag, de pagina gebruikt hem niet meer), `layers` = lagen met `;` |
| `DELETE /api/scene?i=` | scène verwijderen |
| `POST /api/scene/play?i=` | scène i afspelen (modus 51); geeft de status |
| `POST /api/scene/preview?cycle=&layers=&name=` | scène meteen spelen zonder op te slaan (live voorbeeld). De keuze van daarvoor wordt onthouden; stopt vanzelf na 10 min zonder nieuw verzoek. `?stop=1` zet de vorige keuze terug. Antwoord `ok` |
| `GET /api/scene/export?i=` | scène als tekst: `groupnames=` plus de `scene=`-regel |
| `POST /api/scene/import` | body = geëxporteerde scène(s); groepen op naam, onbekend = alle leds |
| `POST /api/palette?i=8..11&name=&colors=rrggbb,...` | eigen palet opslaan (2..8 kleuren); lege `colors` = wissen, zonder `colors` alleen hernoemen |
| `POST /api/showdef?i=&name=&secs=&rand=&trans=&fade=&items=` | show opslaan; `i` -1 = nieuw. `secs` 5..3600, `rand` 0/1, `trans` 0 hard / 1 via zwart / 2 mengen, `fade` 1..50 (tienden s), `items` = `sleutel:sec,...` |
| `DELETE /api/showdef?i=` | show verwijderen |
| `POST /api/showdef/play?i=` | show i afspelen (zet modus 22 en kiest deze show); geeft de status |
| `GET /api/showdef/export?i=` | show als tekst: `groupnames=`, de gebruikte scènes en demo's en de `show=`-regel (zonder favorieten) |
| `POST /api/showdef/import` | body = geëxporteerde show; scènes en show komen erbij, sleutels opnieuw genummerd |
| `POST /api/slots?slots=` | tijdvakken opslaan, bv. `17:00-20:00-0;20:00-23:00-p1` (max 6; leeg = geen; `p1` = demo 1) |
| `POST /api/startup?key=N` | bij opstarten: `-1` = niets (testpatroon), 0..109 animatie, 140+ scène, 160+ demo, 180+ show. 400 bij een sleutel buiten die gebieden, 404 als het onderdeel niet bestaat (of de animatie niet op dit ontwerp kan). Staat ook als `startup` in `GET /api/design` en `/api/status` |
| `POST /api/testpattern` | testpatroon (modus 254) over alle leds tot er iets anders gekozen wordt. Antwoord `ok` |
| `POST /api/live?flash=&hz=&blackout=` | live-knoppen (`live.h`, niets wordt bewaard). `flash=1`: wit flitsen over het beeld, `hz` 1..25 (standaard 8, half aan, half uit); zonder nieuw `flash=1` binnen 10 s gaat het vanzelf uit; `flash=0` meteen uit. `blackout=1`/`0`/`t` (omschakelen): alle leds zwart; de animatie loopt door en zwart blijft bij een andere keuze. Flitsen gaat over zwart heen. Alleen in de zendbuffer, `/api/pixels` en de simulatie; de pixelbuffer van de animatie blijft het echte beeld. Geeft de status |
| `POST /api/xfade?to=K&mix=M` | crossfader. `K` = sleutel zoals bij `/api/startup` (0..109 animatie, 140+ scène, 160+ demo, 180+ show; 404 als hij niet bestaat). Het eerste verzoek met 0 < M < 255 houdt het laatste beeld van A vast (`xfStart`, dezelfde buffer als de show-overgang *mengen*), start B zoals *even tonen* zonder tijd (`peek.h`) en mengt A * (255 - M) + B * M. Volgende verzoeken veranderen alleen `mix` (`to` mag weg). `mix=255`: B blijft en wordt bewaard als keuze; `mix=0`: terug naar A (een show gaat verder bij hetzelfde onderdeel). Begint het met 255, dan speelt B meteen; met 0 gebeurt niets. Iets anders kiezen stopt het mengen; 60 s geen verzoek: naar de dichtstbijzijnde kant. 409 als er nog geen beeld verstuurd is. Geeft de status |
| `.. /api/prog ..` | demo's opslaan, afspelen, delen: zie [Demo's](#4b-demos); ook `POST /api/profile/save?i=N` |
| `POST /api/map/transform?op=flipx\|flipy\|rot90\|rot270` | kaart spiegelen of een kwartslag draaien en opslaan |
| `POST /api/map/led?i=&x=&y=` | één led verplaatsen (x, y 0..255); opgeslagen na 1,5 s zonder nieuwe verplaatsing. Antwoord `ok` |
| `POST /api/power?max_ma=` | stroomlimiet in mA, 0..60000 (0 = geen); geeft de status |
| `POST /api/catoff?list=` | animatiegroepen die verborgen zijn, met komma's, bv. `Winter,Vuur` (leeg = alles zichtbaar); geeft de status |
| `GET /api/text?k=0..7` | tekst van de tekstscroller: `{"txt","slot","texts":[8 teksten],"max":120}` (`k` weg = tekst 1) |
| `POST /api/text?k=0..7&t=` | tekst opslaan in het actieve ontwerp (max 120 bytes); een lopende show begint niet opnieuw. Antwoord `{"ok":true}` |
| `POST /api/dim?on=&from=&to=&pct=` | helderheid volgens de klok: `on` 0/1, `from`/`to` als `HH:MM`, `pct` 5..100 (alles optioneel); geeft de status |
| `POST /api/sun?on=&on_ofs=&off=&off_ofs=` | aan bij zonsondergang / uit bij zonsopkomst: `on`/`off` 0/1, verschuivingen -120..120 min; geeft de status |
| `POST /api/location?lat=&lon=` | locatie in graden (breedte -90..90, lengte -180..180, anders 400); geeft de status |
| `POST /api/weather?on=` | weer ophalen aan (1) of uit (0); geeft de status |
| `GET /api/backup/full` | volledige back-up als tekst (zie [Veiligheid](#veiligheid)) |
| `POST /api/backup/full` | body = volledige back-up (`text/plain`): alles terugzetten en het opgeslagen profiel activeren. Antwoord `ok` |
| `POST /api/password?new=` | webwachtwoord instellen (max 32 gewone tekens); leeg = uit. Antwoord `ok` |

Antwoord van de groep-, scène-, palet- en show-aanroepen, van `/api/scene/import`,
`/api/showdef/import`, `/api/map/transform`, `/api/slots`, `/api/startup` en `/api/profile/edit`: dezelfde JSON als
`GET /api/design`.

`GET /api/status` geeft daarnaast `profile`, `sim`, `roles`, `scene` en `scene_name`;
`scene_pos` (0..1000, plek in de cyclus; -1 = geen scène met tijdlijn) en `scene_cycle_ms`; `preview` (live voorbeeld bezig); `amps` (geschatte stroom in A, na begrenzing),
`max_ma` (limiet, 0 = geen) en `limited` (limiet grijpt nu in); `auth` (wachtwoord aan);
`cat_off` (verborgen animatiegroepen). Voor de show: `show` (gekozen show, -1 = geen),
`show_name`, `show_item_ms` (duur van het huidige onderdeel, voor de voortgangsbalk),
`show_left_ms`, `show_seq` (de speelbare sleutels van de gekozen show), `show_pos`,
`show_count`, `show_rand` en `slot` (actief tijdvak, -1 = geen). `time_ok`: de klok is bekend (NTP); pas dan
starten tijdvakken (`time` is dan `HH:MM`, anders leeg). Voor demo's: `prog`, `prog_name`, `prog_at` en `prog_info` (zie [Demo's](#4b-demos)).
Klok, zon en weer ([4c](#4c-klok-zon-en-weer)): `dim_on`, `dim_from`, `dim_to`, `dim_pct`, `dim_now` (huidige
dimstand in %), `lat`, `lon`, `sunrise`, `sunset` (`HH:MM`, leeg = onbekend), `sun_on`, `sun_on_ofs`, `sun_off`,
`sun_off_ofs`, `wx_on`, `wx` en `wx_temp` (`?` = onbekend). Live-knoppen: `flash`, `flash_hz`, `blackout`, `xf_mix`
(-1 = geen crossfade, anders 1..254) en `xf_to` (sleutel van B, -1 = geen). `show_s`, `show_list` en
`show_custom` bestaan nog maar worden niet meer gebruikt.

**Firmware bijwerken:** `POST /api/update` (multipart, veld `firmware`), ook vanuit
*Systeem → Firmware bijwerken*.

**Oud (legacy):** `POST /api/showlist`, `/api/showorder` en `/api/show` (de vroegere ene show
met lijst, volgorde en duur onder Instellen) bestaan nog in de firmware, maar de pagina gebruikt
ze niet meer. Favorieten (`/api/fav*`) zijn verwijderd; showsleutels 100..139 vallen weg.

## Veiligheid

- **Opslaan** gaat via een tijdelijk bestand (`/pN.txt.tmp`) dat pas daarna het echte bestand vervangt. Valt de stroom weg tijdens het schrijven, dan blijft de vorige versie staan.
- **Flashgeheugen formatteren** gebeurt alleen bij de allereerste start. Daarna wordt een beschadigd bestandssysteem nooit automatisch gewist.
- **Nood-modus:** loopt de ESP twee keer achter elkaar vast vlak na het opstarten, dan laadt hij het profiel niet. Hetzelfde gebeurt als het profiel niet te laden is. Hij draait dan de kerstman alleen in het geheugen, zodat wifi en updaten blijven werken. In die modus wordt niets opgeslagen, dus je bestaande profielen blijven onaangeroerd. Na 30 seconden goed draaien gaat de teller weer op 0.
- **Volledige back-up** (Systeem → Back-up → *Volledige back-up downloaden*): één tekstbestand met de instellingen (zoals `/api/backup`, zonder wifi; ook dimmen, locatie, zon en weer), het actieve profielnummer en alle profielbestanden, elk na een kopregel `### profiel N`. *Terugzetten* controleert eerst alles; klopt er iets niet, dan verandert er niets. Daarna worden de profielen uit de back-up geschreven (andere profielen blijven staan), de instellingen teruggezet (wifi en het webwachtwoord blijven zoals ze zijn) en het opgeslagen profiel geactiveerd. *Alleen instellingen* is de oude back-up zonder profielen.
- **Wachtwoord** (Systeem → Wachtwoord): staat het aan (NVS `webpass`, max 32 gewone tekens), dan vraagt elk verzoek, ook `/api/update`, om HTTP Basic-auth met gebruiker **`kerstman`**. Uitzondering: wie via de eigen setup-hotspot binnenkomt kan de wifi-wizard blijven gebruiken. Instellen of wijzigen kan alleen als je al ingelogd bent. Vergeten? Typ op serial **`wachtwoord wissen`**.

> **Rol-animaties.** Zwaaien, Wielen, Fietsen en Ho-ho-ho staan niet in de algemene lijst bij Spelen en mogen niet als onderdeel in een show (ook niet als favoriet). Je gebruikt ze als laag in een scène (kopje "Rol-animaties" in de scène-editor); ze werken op de groepen met de rol zwaai, wiel, trap of puls.
