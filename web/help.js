// Uitleg in de pagina: een (i)-knop achter elk bekend kopje, een uitlegregel per tabblad en een
// volledige handleiding als venster. Werkt vanzelf: een MutationObserver zoekt nieuwe kopjes op.
// Gebruikt uit index.html: $, curMode, modeName; uit design.js: dzSub.
"use strict";
(() => {
  const st = document.createElement("style");
  st.textContent = `
.hlpI{display:inline-flex;align-items:center;justify-content:center;width:19px;height:19px;border-radius:10px;border:1px solid #555;
 background:none;color:#aaa;font:italic 600 12px Georgia,serif;margin-left:6px;padding:0;cursor:pointer;vertical-align:middle;flex:none}
.hlpI.on{background:#3a1715;border-color:#b22;color:#fff}
.hlpBox{background:#1a1f26;border:1px solid #2c3a4a;border-radius:8px;padding:7px 9px;margin:4px 0 8px;font-size:13px;line-height:1.45;color:#cdd;font-weight:400;font-style:normal}
.hlpBox p{margin:0 0 5px}.hlpBox p:last-child{margin:0}.hlpBox ul{margin:2px 0 4px;padding-left:18px}.hlpBox b{color:#fff}
.hlpBox a,.hlpDoc a{color:#8cf;cursor:pointer}
.hlpTab{display:flex;justify-content:flex-end;gap:12px;margin:-2px 0 6px;font-size:12px}
.hlpTab button{background:none;border:0;color:#8cf;font-size:12px;padding:2px 0;cursor:pointer}
#hlpQ{position:absolute;left:8px;top:6px;width:26px;height:26px;border-radius:13px;border:1px solid #444;background:#111c;color:#bbb;
 font:600 15px system-ui;cursor:pointer;padding:0;z-index:2}
#hlpDoc{position:fixed;inset:0;background:#111;z-index:50;display:flex;flex-direction:column}
#hlpDoc header{display:flex;align-items:center;gap:8px;padding:10px 12px;border-bottom:1px solid #2a2a2a;background:#161616}
#hlpDoc header b{flex:none;font-size:16px;white-space:nowrap}
#hlpDoc header input{flex:1;min-width:0;margin:0;padding:6px 8px;font-size:14px}
#hlpDoc header button{background:#2a2a2a;border:0;color:#eee;border-radius:8px;padding:7px 12px;font-size:14px;cursor:pointer}
.hlpDoc{flex:1;overflow-y:auto;padding:8px 14px 40px;max-width:760px;width:100%;margin:0 auto;font-size:14px;line-height:1.55;color:#ddd}
.hlpDoc h2{font-size:18px;color:#ff6a5f;margin:22px 0 6px;border-bottom:1px solid #2a2a2a;padding-bottom:3px}
.hlpDoc h3{font-size:15px;color:#fff;margin:14px 0 4px;font-weight:600}
.hlpDoc p{margin:4px 0 8px}.hlpDoc ul,.hlpDoc ol{margin:4px 0 8px;padding-left:20px}.hlpDoc li{margin:2px 0}
.hlpDoc code{background:#222;border-radius:4px;padding:0 4px;font-size:12.5px;color:#fc9}
.hlpDoc table{border-collapse:collapse;width:100%;font-size:13px;margin:4px 0 10px}
.hlpDoc td,.hlpDoc th{border-bottom:1px solid #262626;padding:3px 6px 3px 0;text-align:left;vertical-align:top}
.hlpDoc th{color:#999;font-weight:500}
.hlpToc{columns:2;column-gap:16px;font-size:13px;background:#181818;border:1px solid #262626;border-radius:10px;padding:8px 10px}
.hlpToc a{display:block;padding:2px 0}
.hlpDoc .hl{background:#5a4a10;border-radius:3px}
.hlpDoc .flash{animation:hlpFl 1.6s}@keyframes hlpFl{from{background:#3a1715}to{background:none}}
`;
  document.head.appendChild(st);

  // ------------------------------------------------------------------ korte uitleg per kopje
  // sleutel = tekst van het kopje (zonder <small>), s = hoofdstuk in de handleiding
  const H = {
    // Live (kiosk.js)
    "Live-knoppen": ["<p><b>Flits</b>: zolang je de knop vasthoudt flitst RopeLight wit (stroboscoop); <b>Flits vast</b> blijft flitsen tot je hem weer aantikt. Het tempo stel je in met <b>Flitstempo</b> (1–25 per seconde). Hoort RopeLight 10 seconden niets van de pagina, dan stopt het flitsen vanzelf.</p><p><b>Zwart</b>: alle leds meteen uit, tot je hem weer aantikt. De animatie loopt onzichtbaar door en zwart blijft staan als je iets anders kiest. Flitsen werkt ook over zwart.</p><p>Niets hiervan wordt bewaard: na een herstart is het weg.</p>", "spelen"],
    "Crossfader": ["<p>Kies wat je wilt mengen (animatie, scène, demo of show) en schuif van <b>A</b> (wat nu speelt) naar <b>B</b>. Halverwege zie je beide door elkaar; het laatste beeld van A blijft daarbij staan en B speelt live.</p><p>Helemaal naar B: dat speelt verder en wordt je keuze. Terug naar A: alles zoals het was.</p>", "spelen"],
    // Instellen
    "Helderheid": ["<p>Hoe fel alle leds samen branden, van heel zwak tot vol. Geldt voor alles: animaties, scènes en shows.</p><p>Tip: binnen is 30–50% vaak genoeg en het spaart stroom. Zie ook <b>Stroom en voeding</b> bij Systeem.</p>", "instellen"],
    "Snelheid": ["<p>Maakt alle animaties sneller of langzamer (25–400%). 100% is het normale tempo.</p><p>Veel animaties hebben daarnaast een eigen snelheid bij hun opties; die vermenigvuldigen met elkaar.</p>", "instellen"],
    "Kleur": ["<p>De <b>accentkleur</b>. Animaties die een kleuroptie 'accent' hebben (radar, stuiterbal, lijnen, kleurverf, ruitenwisser en veel nieuwe) gebruiken deze kleur.</p>", "instellen"],
    "Bij opstarten": ["<p>Kies wat RopeLight speelt als hij aangaat of herstart: een demo, show, scène of animatie van het actieve ontwerp.</p><p><b>Niets gekozen</b> geeft het testpatroon: blokjes rood, groen en blauw over alle leds, zo zie je meteen of elke led werkt. Het blijft staan tot je iets anders kiest. Tijdvakken en het tijdschema gaan wel voor.</p>", "instellen"],
    "Animatiegroepen": ["<p>Zet hele groepen animaties aan of uit. Een groep die uit staat verdwijnt als knop bij <b>Spelen</b> en uit de keuzelijst van de show-editor.</p><p>Handig als je alleen de animaties wilt zien die bij dit ontwerp passen. De keuze staat op RopeLight zelf, dus elke telefoon ziet hetzelfde.</p>", "instellen"],
    "Tijdschema": ["<p>Met <b>Alleen aan tussen</b> gaan de leds buiten die tijden uit. De tijd komt via internet (NTP), dus wifi is nodig.</p><p>Over middernacht kan ook: bijvoorbeeld 16:00 tot 01:00. Met <b>Aan/uit op de zon</b> gaan ze aan bij zonsondergang en/of uit bij zonsopkomst.</p>", "tijd"],
    "Tijdvakken": ["<p>Laat op vaste tijden vanzelf een show of demo spelen, bijvoorbeeld 's avonds een rustige show en in de ochtend een demo. Maximaal 6 tijdvakken. Je stelt ze in bij <b>Maken &rarr; Wanneer</b>.</p><p>Werkt zodra de klok bekend is (via wifi), ook zonder tijdschema. Staat het tijdschema aan, dan blijven de leds buiten de aan-tijden uit. Kies je tijdens een tijdvak zelf iets anders, dan blijft jouw keuze staan tot het tijdvak voorbij is.</p>", "tijd"],
    "Voorbeeld": ["<p><b>Live meekijken</b> tekent bovenaan na wat de leds doen (ongeveer 10 keer per seconde). Uitzetten scheelt wat werk voor RopeLight en je telefoon.</p><p>Hetzelfde doet de knop <b>Live uit</b> in het voorbeeld zelf.</p>", "spelen"],
    "Helderheid volgens de klok": ["<p>Tussen twee tijden brandt RopeLight zachter, bijvoorbeeld van 23:00 tot 07:00 op 40%. Over middernacht mag.</p><p>Het gaat zacht, in ongeveer 2 minuten. Alleen de echte leds worden gedimd, het voorbeeld niet. Werkt als de tijd bekend is (wifi).</p>", "klok"],
    "Locatie": ["<p>Waar RopeLight staat, als breedte en lengte. Nodig voor <b>Aan/uit op de zon</b> en het <b>Weer</b>.</p><p><b>Zoek plaats</b> zoekt een plaatsnaam op bij Open-Meteo, vanuit je browser. De locatie wordt op RopeLight bewaard.</p>", "klok"],
    "Aan/uit op de zon": ["<p>Werkt met het tijdschema. <b>Aan bij zonsondergang</b> en <b>uit bij zonsopkomst</b> vervangen de vaste tijden; elk met een verschuiving van -120 tot 120 minuten, bv. 30 minuten na zonsondergang.</p><p>RopeLight rekent de zon zelf uit, zonder internetdienst. Een locatie is nodig.</p>", "klok"],
    "Weer": ["<p>Standaard uit. Aan: elke 30 minuten haalt RopeLight de temperatuur en het weer bij Open-Meteo (gratis, geen account). Voor de tekstscroller: <code>%temp%</code> en <code>%weer%</code>.</p><p>Alleen de locatie gaat mee, afgerond op ongeveer 1 km.</p>", "klok"],
    // Maken - ontwerpen
    "Actief ontwerp": ["<p>Het ontwerp (profiel) dat nu speelt: de vorm met het aantal leds, de datapin, de posities en de groepen, scènes, shows en paletten die erbij horen.</p><ul><li><b>Leds</b>: precies het aantal leds op de strip (max. 1000).</li><li><b>Pin</b>: de GPIO waar de datadraad op zit (standaard 5).</li><li><b>Simulatie</b>: alles wordt uitgerekend en getoond in het voorbeeld, maar er gaat niets naar de leds. Om een ander ontwerp te testen zonder ledstrip.</li></ul>", "ontwerpen"],
    "Alle ontwerpen": ["<p>Je kunt tot 8 ontwerpen bewaren. Tik <b>Gebruiken</b> om meteen te wisselen; herstarten is niet nodig.</p><p>Met <b>Exporteren</b> en <b>Importeren</b> zet je een ontwerp als tekstbestand over naar een andere RopeLight of bewaar je het als reserve.</p>", "ontwerpen"],
    "Nieuw ontwerp": ["<p>De wizard: naam, soort, aantal leds en pin. Kies <b>Raster / ledmatrix</b> om een rechthoek van leds te maken; dan worden de posities en een paar groepen (rijen, rand, midden) vanzelf uitgerekend.</p><p>Voor een eigen vorm scan je daarna de posities met je telefoon.</p>", "ontwerpen"],
    "Posities scannen": ["<p>Je filmt de lichtslang terwijl die een knipperpatroon afspeelt. Je telefoon rekent daarna uit waar elke led zit.</p><p>Nodig na verplaatsen of anders buigen, en voor elk nieuw ontwerp in een eigen vorm. Zonder posities werken animaties alleen langs de strip.</p>", "scannen"],
    "Kaart aanpassen": ["<p>Staat het voorbeeld in spiegelbeeld of op zijn kant? Spiegel of draai de hele kaart hier.</p><p>Met <b>Posities met de hand verbeteren</b> sleep je losse leds naar de juiste plek; elke verplaatsing wordt meteen opgeslagen.</p>", "scannen"],
    "Groepen maken": ["<p>Groepen zijn stukken van de slang met een naam, kleur en rollen (bv. de rand, het midden, de letters). Ze maak je bij <b>Maken &rarr; Groepen</b>.</p>", "groepen"],
    "Klaar": ["<p>Het ontwerp is klaar. Maak nu groepen en scènes, of kies gewoon een animatie bij Spelen.</p>", "ontwerpen"],
    // groepen
    "Nieuwe groep": ["<p>Kies leds door te <b>tikken</b> op het voorbeeld, een <b>rechthoek</b> te slepen of <b>van&ndash;tot</b> (alles tussen twee leds langs de slang). Nog eens tikken haalt een led weg.</p><p>Geef de groep een kleur en eventueel rollen.</p>", "groepen"],
    "Groep bewerken": ["<p>Kies leds door te <b>tikken</b> op het voorbeeld, een <b>rechthoek</b> te slepen of <b>van&ndash;tot</b> (alles tussen twee leds langs de slang). Nog eens tikken haalt een led weg.</p><p>Bij overlap wint de groep die onderaan in de lijst staat.</p>", "groepen"],
    "Leds": ["<p>Hoeveel leds er in deze groep zitten. Ze lichten op in het voorbeeld bovenaan, zodat je ziet wat je kiest.</p>", "groepen"],
    "Rollen": ["<p>Een rol vertelt animaties wat een groep <i>is</i>:</p><ul><li><b>Wiel</b>: draait rond (Wielen, Fietsen).</li><li><b>Midden</b> / <b>Focus</b>: middelpunten voor rimpels, golven, spots.</li><li><b>Top</b>: bovenkant, bv. de punt van een ster.</li><li><b>Zwaaien</b>, <b>Trappen</b>, <b>Pulseren</b>: voor de figuuranimaties.</li><li><b>Altijd uit</b>: deze leds blijven altijd donker, bv. verbindingsstukjes tussen letters.</li></ul>", "rollen"],
    "Niet in een groep": ["<p>Leds die in geen enkele groep zitten. Vaak vergeten, of het zijn stukjes die donker moeten blijven.</p><ul><li><b>Laten knipperen</b>: ze knipperen 10 seconden op RopeLight.</li><li><b>Groep maken</b>: opent een nieuwe groep met precies deze leds.</li><li><b>Altijd uit</b>: zet ze in een groep met de rol <i>Altijd uit</i>. Is die groep er al, dan komen ze erbij.</li></ul>", "groepen"],
    "Voorstellen": ["<p>RopeLight zoekt zelf naar logische groepen in de kaart (losse stukken, ronde delen). Neem over wat klopt.</p>", "groepen"],
    // scènes
    "Nieuwe scène: kies een begin": ["<p>Een sjabloon geeft een kant-en-klaar begin, zoals <b>Om de beurt pulseren</b> of <b>Verhaaltje in 3 stappen</b>. Je kunt alles daarna aanpassen. Kies <b>Leeg</b> om zelf te beginnen.</p>", "scenes"],
    "Nieuwe scène": ["<p>Een scène stapelt <b>lagen</b>. Elke laag speelt een effect of animatie op een groep (of op alles). Wat je wijzigt zie je meteen live op de leds; pas bij Opslaan wordt het bewaard.</p><p>Met &#8630; maak je de laatste wijziging ongedaan.</p>", "scenes"],
    "Scène bewerken": ["<p>Een scène stapelt <b>lagen</b>. Elke laag speelt een effect of animatie op een groep (of op alles). Wat je wijzigt zie je meteen live op de leds; pas bij Opslaan wordt het bewaard.</p><p>Met &#8630; maak je de laatste wijziging ongedaan. Annuleren zet de leds terug.</p>", "scenes"],
    "Altijd aan": ["<p>Lagen die de hele scène door spelen, bijvoorbeeld een rustige achtergrond. Ze liggen onder de lagen van de stappen.</p>", "lagen"],
    "Stappen": ["<p>Stappen spelen na elkaar, elk met een eigen duur en overvloeitijd. Na de laatste stap begint de scène opnieuw. De tijdlijn eronder laat zien wanneer elke laag speelt.</p><p>Gebruik dit voor een verhaaltje: eerst zwaaien, dan een golf, dan regenboog.</p>", "lagen"],
    "Paletten": ["<p>Een palet is een rijtje kleuren dat een laag kan gebruiken (Kleur &rarr; Palet), bijvoorbeeld voor een golf of twinkels.</p><p>Er zijn 8 vaste paletten en je kunt er 4 zelf maken.</p>", "paletten"],
    "Eigen paletten": ["<p>Maximaal 4 eigen paletten van 2 tot 8 kleuren. Ze horen bij dit ontwerp.</p>", "paletten"],
    // shows
    "Nieuwe show": ["<p>Een show speelt onderdelen na elkaar: animaties, scènes en demo's. Geef een standaardduur en eventueel per onderdeel een eigen duur.</p><ul><li><b>Willekeurig</b>: speelt de onderdelen door elkaar.</li><li><b>Overgang</b>: hard wisselen, via zwart, of mengen (in elkaar overvloeien).</li></ul>", "shows"],
    "Show bewerken": ["<p>Een show speelt onderdelen na elkaar: animaties, scènes en demo's. Geef een standaardduur en eventueel per onderdeel een eigen duur.</p><ul><li><b>Willekeurig</b>: speelt de onderdelen door elkaar.</li><li><b>Overgang</b>: hard wisselen, via zwart, of mengen (in elkaar overvloeien).</li></ul>", "shows"],
    "Onderdelen": ["<p>De volgorde van de show. Verschuif met de pijltjes; een eigen duur leeg of 0 betekent de standaardduur van de show. Maximaal 64 onderdelen.</p><p>Een <b>demo</b> met duur leeg of 0 speelt op <b>eigen tijd</b>: tot hij klaar is (een demo die altijd herhaalt stopt na de standaardduur).</p>", "shows"],
    // demo's (blocks.js)
    "Demo's": ["<p>Een demo is een eigen programma van <b>blokken</b>: speel dit, wacht, herhaal, kies willekeurig, als het weekend is&hellip; Maximaal 12 per ontwerp.</p><ul><li><b>&#9654;&#128065;</b> speelt hem in de simulatie op je telefoon, <b>&#9654;&#128161;</b> op RopeLight.</li><li><b>&#9998;</b> opent de blokkeneditor, <b>&#8942;</b> geeft dupliceren, exporteren en verwijderen.</li><li><b>Voorbeelden</b> zijn kant-en-klare demo's die bij elk ontwerp werken.</li></ul>", "demos"],
    "Voorbeelden": ["<p>Kant-en-klare demo's zonder groepen of scènes, dus ze werken bij elk ontwerp. <b>Openen</b> zet het voorbeeld in de editor; pas het aan en tik <b>Opslaan</b>.</p>", "demos"],
    "Als tekst": ["<p>Dezelfde demo als tekst, één blok per regel (bv. <code>play 18 30</code> of <code>repeat 3 {</code>). Handig om te delen of snel te plakken.</p><p>Pas de tekst aan en tik <b>Tekst overnemen</b>; klopt er iets niet, dan zie je op welke regel. Met &#8630; ga je terug.</p>", "demotekst"],
    // Systeem
    "Wifi": ["<p>Met welk netwerk RopeLight verbonden is en hoe goed het signaal is. Lukt verbinden niet, dan start RopeLight een eigen wifi-netwerk <b>RopeLight-Setup</b> (wachtwoord <b>ropelight123</b>) waarin je een nieuw netwerk kiest.</p>", "wifi"],
    "Ander wifi-netwerk": ["<p>Vul de naam en het wachtwoord van een ander netwerk in. RopeLight herstart en probeert daarna dat netwerk.</p>", "wifi"],
    "Stroom en voeding": ["<p>Beschermt je voeding. Vul in hoeveel watt je voeding levert, de spanning (WS2812B: 5 V) en wat één led op vol wit trekt (meestal 60 mA). De pagina rekent dan uit hoeveel leds tegelijk vol wit kunnen.</p><p><b>Liefst maximaal</b> is de limiet: komt het geschatte verbruik daarboven, dan wordt het beeld vanzelf iets donkerder (label <b>begrensd</b>). Neem ongeveer 80% van je voeding; 0 = geen limiet.</p>", "stroom"],
    "Wachtwoord": ["<p>Met een wachtwoord vraagt de pagina om in te loggen (gebruiker <b>ropelight</b>). Ook firmware bijwerken en de API zitten er dan achter.</p><p>Vergeten? Typ <code>wachtwoord wissen</code> in de seriële monitor (115200).</p>", "veilig"],
    "Back-up": ["<p><b>Volledig</b>: alle instellingen en alle ontwerpen met groepen, scènes, shows en posities, in één tekstbestand. Wifi en wachtwoord zitten er niet in.</p><p><b>Alleen instellingen</b>: helderheid, opties per animatie, tijdschema, dimmen, locatie, zon en weer.</p>", "backup"],
    "Alleen instellingen": ["<p>Helderheid, snelheid, opties per animatie, tijdschema, dimmen, locatie, zon en weer, zonder de ontwerpen.</p>", "backup"],
    "Firmware bijwerken": ["<p>Zet nieuwe software op RopeLight zonder kabel. Kies het .bin-bestand (Arduino IDE: Schets &rarr; Gecompileerd binair bestand exporteren). Na het uploaden herstart hij vanzelf; je instellingen blijven bewaard.</p>", "firmware"],
    "Live": ["<p>Grafiekjes van de laatste minuut: wifi-signaal (boven -60 dBm is goed), vrij geheugen, beelden per seconde en geschatte stroom.</p>", "systeem"],
    "Leds en prestaties": ["<p>Hoeveel beelden per seconde er gehaald worden en hoe lang het rekenen en versturen duurt. Zware animaties op veel leds halen minder beelden.</p>", "techniek"],
    "Logboek": ["<p>Meldingen van RopeLight zelf: opstarten, wifi, wisselen van animatie, fouten. Hetzelfde als in de seriële monitor.</p>", "systeem"],
    "Led zoeken": ["<p>Laat één led oplichten om te zien waar die zit, of tik op het voorbeeld om het nummer van een led te vinden. Handig bij het maken van groepen of als een led kapot lijkt.</p>", "systeem"],
    "Acties": ["<p><b>Testpatroon</b>: blokjes van 10 leds rood, groen, blauw over de hele strip (led 0–9 rood, 10–19 groen, ...), om te zien of alle leds werken en de richting en kleurvolgorde te controleren. Blijft staan tot je iets anders kiest. <b>Hapering resetten</b>: zet de tellers voor haperingen op nul. <b>Herstarten</b>: start RopeLight opnieuw. <b>Fabrieksinstellingen</b>: helderheid, opties en tijdschema terug naar standaard en herstarten; wifi en de ontwerpen blijven bewaard.</p>", "systeem"],
  };

  // ------------------------------------------------------------------ korte uitleg per animatie
  const A = {
    0: "Een paar leds lopen langs de strip; elke zoveelste led is rood. Om te testen of de strip klopt.",
    1: "Het knipperpatroon voor de scanner. Niet aanpassen: de scanner verwacht precies dit patroon.",
    2: "Regenboog die over de figuur schuift, langs de strip of van links naar rechts.",
    3: "Een gekleurde band die van links naar rechts over de figuur schuift.", 4: "Een gekleurde band die van boven naar onder schuift.",
    5: "Ringen die vanuit een middelpunt naar buiten (of binnen) lopen.",
    6: "Elke groep in zijn eigen kleur, eventueel langzaam ademend. De rustige basis.",
    7: "Het deel met de rol Zwaaien zwaait heen en weer (alleen als zo'n groep bestaat).", 8: "Groepen met de rol Wiel draaien rond.",
    9: "Groepen met de rol Wiel draaien, de rol Trappen gaat om de beurt en de rol Zwaaien zwaait.", 10: "Een glanzende lichtband die af en toe schuin over de figuur strijkt.",
    11: "Een vuurwerkpijl schiet omhoog en ontploft in vonken. Met salvo's.", 12: "Een draaiend vuurrad met vonkende armen.",
    13: "Een hele vuurwerkshow met pijlen, klappers en fonkels.", 14: "Lijnen die over de figuur stuiteren en kruisen.",
    15: "Een radarbundel draait rond een middelpunt; af en toe een blip.", 16: "Een band die heen en weer scant, zoals een scanner.",
    17: "Ballen die stuiteren met zwaartekracht, tot ze blijven liggen.", 18: "Vallende sneeuw met wind; blijft eventueel liggen.",
    19: "Een zachte golf van licht die over de figuur ademt.", 20: "Twinkelende sterretjes over een gedimde achtergrond.",
    21: "Een kwast verft de figuur kleur voor kleur.", 22: "Speelt een show af.", 23: "Het deel met de rol Pulseren pulseert op het ritme van ho-ho-ho.",
    24: "Vlammen die omhoog lekken, met vonken.", 25: "Bliksemflitsen met vertakkingen en naflikkeren.",
    26: "Golvend noorderlicht in groen, blauw of roze.", 27: "Flakkerende kaarsjes die af en toe uitwaaien.",
    28: "Pac-Man eet stippen over het netwerk van buur-leds, achtervolgd door spookjes.",
    29: "Vallende meteoren met een staart, eventueel met inslag.", 30: "Een ruitenwisser die rond een scharnier zwaait, van net buiten de ene kant van het ontwerp tot net buiten de andere.",
    31: "Een explosie: een ring die vanuit een middelpunt uitdijt.", 32: "Telt af en eindigt met vuurwerk.", 33: "Een klok met wijzers over de figuur.",
    34: "Een kloppend hart op de focus met gloed.", 35: "Rood-witte schuine strepen, zoals een zuurstok.", 36: "Knipperende kerstboomlampjes in groepjes.",
    37: "IJs dat langzaam bevriest en glinstert.", 38: "Fonkelende sterren met af en toe een vallende ster.", 39: "Vallende cadeautjes in kerstkleuren.",
    40: "Langzaam drijvende klodders zoals in een lavalamp.", 41: "Golvend plasma in een palet.", 42: "Kleuren draaien rond een middelpunt.",
    43: "Lichtvlekjes van een draaiende discobal.", 44: "Een spotlicht dat rondzwerft of op de focus blijft.",
    45: "Druppels in een vijver met kringen.", 46: "Snake kruipt over de figuur en eet appels.", 47: "Tetris: blokken vallen tot het veld vol is.",
    48: "Pingpong met een bal en twee batjes.", 49: "Windstrepen die over de figuur waaien.", 50: "Vallende groene tekens zoals in The Matrix.",
    51: "Speelt een scène af.",
    52: "Vuurvliegjes die zachtjes oplichten en rondzweven.", 53: "Golven die aanrollen met schuim.", 54: "Een zon komt langzaam op (en eventueel weer onder).",
    55: "Vallende herfstbladeren in de wind.", 56: "Onweer in de verte: flitsen achter wolken.", 57: "Sterren schieten langs: warp-snelheid.",
    58: "Spiraalarmen draaien een zwart gat in.", 59: "Een draaiende pulsarbundel die nagloeit.", 60: "Gespiegeld kleurpatroon zoals in een caleidoscoop.",
    61: "Mieren lopen over het netwerk en volgen elkaars spoor.", 62: "Botsautootjes rijden en botsen.", 63: "Een vuurtorenbundel draait rond.",
    64: "Een stadionwave gaat door de figuur.", 65: "Dominostenen vallen om en worden weer opgezet.", 66: "Een kanon schiet confetti de lucht in.",
    67: "Glitter flitst over de eigen kleuren.", 68: "Delen gaan flikkerend aan zoals een neonbord.",
    69: "Water stort omlaag met schuim.", 70: "Bloemen groeien en bloeien op.", 71: "Een zandloper loopt leeg en draait om.",
    72: "Het water stijgt en zakt met eb en vloed.", 73: "Radar met echo's die blijven nagloeien.", 74: "Een hartmonitor met piek en flits.",
    75: "Laserlijnen scannen over de figuur.", 76: "Digitale storing: blokjes, ruis en kleurverschuiving.", 77: "Een laadbalk die volloopt.",
    78: "Flikkerende hologramlijnen.", 79: "Tikkertje: de tikker jaagt op de lopers.", 80: "Een schilder verft led voor led de figuur vol.",
    81: "Een doolhof wordt opgelost over het buren-netwerk.", 82: "Een kettingreactie springt van led naar led.",
    83: "Memory: stukken lichten op en zoeken hun paar.", 84: "Een parade van gekleurde blokjes.", 85: "Een kloppend hart in rood en roze.",
    86: "Griezelige gloed met spookjes en een oog.", 87: "Gekleurde paaseieren verschijnen.", 88: "Oranje golven en de Nederlandse vlag.",
    90: "Kerstkleuren (rood, groen, goud, wit) stromen over de figuur, met twinkels.", 91: "Stroboscoop: reeksen korte flitsen met een pauze. Let op: flitsen is niet voor iedereen prettig.",
    92: "Licht dat vanuit de focus of het midden praat, met willekeurige uitslagen.", 93: "Vlakken die om de beurt een nieuwe kleur krijgen, als een mozaïek.",
    89: "Lopende tekst. Elk ontwerp heeft 8 teksten; de optie Tekst kiest welke. Met %tijd%, %temp%, %weer% en meer vul je iets in.",
  };
  Object.assign(A, window.ANIM_HELP || {});                // uitleg uit opts7.js..opts9.js

  // ------------------------------------------------------------------ uitlegregel per tabblad
  const TAB = {
    "t-live": "<p>Wat RopeLight <b>nu echt</b> speelt: de show en het onderdeel, met vorige en volgende in de balk onder het beeld. Kies een andere show, zet RopeLight uit of aan en regel helderheid, snelheid en kleur.</p><p>Speelt er iets <b>even</b> (vanuit Demo's), dan zie je hoe lang nog; met <b>Terug naar show</b> gaat de show meteen verder.</p><p><b>Flits</b>, <b>Zwart</b> en de <b>crossfader</b> zijn voor live gebruik; <b>Bedieningsscherm</b> maakt er een groot aanraakscherm van.</p>",
    "t-anim": "<p>Bovenin kies je het ontwerp waarin je kijkt. Tik een demo, scène of animatie: je ziet hem eerst <b>alleen op dit scherm</b>, RopeLight speelt gewoon door.</p><p>Bevalt het? <b>Op RopeLight laten zien</b> speelt het 30 seconden, 5 minuten of tot je stopt; daarna gaat de show verder bij hetzelfde onderdeel. Of zet het in een show met <b>Aan show toevoegen</b>.</p>",
    "t-set": "<p>Instellingen in tabbladen: <b>Algemeen</b> (animatiegroepen, voorbeeld), <b>Klok &amp; schema</b> (wanneer RopeLight aan is, dimmen), <b>Weer &amp; locatie</b>, <b>Wi-Fi</b> en <b>Systeem</b>.</p>",
    "t-debug": "<p>Stroom, wachtwoord, back-ups, firmware bijwerken, led zoeken en acties zoals het testpatroon. Hier kom je meestal alleen als er iets ingesteld of uitgezocht moet worden.</p>",
    "t-stats": "<p>Meetwaarden van RopeLight: wifi-signaal, vrij geheugen, beelden per seconde, geschatte stroom en het logboek. Handig als iets niet goed loopt.</p>",
    prof: "<p>Een <b>ontwerp</b> is één lichtslang met zijn vorm: aantal leds, posities, groepen, scènes en shows. Maak er een voor elke figuur, of een simulatie om te testen zonder leds.</p>",
    grp: "<p><b>Groepen</b> zijn stukken van de slang met een naam, kleur en rollen. Animaties en scènes gebruiken ze, bv. 'alleen de rand' of 'de letters twinkelen'.</p>",
    scn: "<p>Een <b>scène</b> stapelt lagen: per groep een effect of animatie. Lagen staan altijd aan of spelen in stappen na elkaar.</p>",
    shw: "<p>Een <b>show</b> speelt animaties, scènes en demo's na elkaar, met overgangen. Kies hem bij Live of laat hem op vaste tijden spelen.</p>",
    prg: "<p>Een <b>demo</b> bouw je met blokken, zoals in Scratch: speel een animatie, wacht, herhaal, kies willekeurig, kleur een groep. Tik onderaan in de <b>lade</b> een blok: het komt op de witte lijn. Tik een blok om het in te stellen en sleep aan de <b>&#8942;&#8942;</b>-greep om het te verplaatsen.</p><p>Met <b>&#9654;&#128161;</b> speelt hij op RopeLight en licht het blok dat speelt wit op. Een demo kan ook in een show of tijdvak.</p>",
  };
  const TAB_S = {"t-live": "spelen", "t-anim": "spelen", "t-set": "instellen", "t-debug": "systeem", "t-stats": "systeem", prof: "ontwerpen", grp: "groepen", scn: "scenes", shw: "shows", prg: "demos", when: "tijd"};

  // ------------------------------------------------------------------ uitleg per blok (ⓘ in het instellingenvenster van blocks.js)
  window.BLOCK_HELP = {
    main: "<p><b>bij start</b>: hier begint de demo. De blokken eronder spelen van boven naar beneden.</p>",
    tap: "<p><b>bij tik op RopeLight</b>: tikt iemand op het voorbeeld (of komt er een tik via de API), dan onderbreekt deze stapel de demo. Daarna gaat de hoofdstapel verder bij het volgende blok. Maximaal één per demo.</p>",
    ontap: "<p><b>bij tik op RopeLight</b>: tikt iemand op het voorbeeld, dan onderbreekt deze stapel de demo. Daarna gaat de hoofdstapel verder.</p>",
    play: "<p><b>speel animatie</b>: speelt een ingebouwde animatie zo lang als ingesteld. Kies eventueel een groep: dan speelt hij alleen daar.</p><p>De opties zijn eerst die van Spelen; verander je er een, dan krijgt dit blok eigen opties.</p>",
    scene: "<p><b>speel scène</b>: speelt een van je scènes. Duur 0 = precies één rondje van de scène.</p>",
    show: "<p><b>speel show</b>: speelt een show zo lang als ingesteld; daarna gaat de demo verder.</p>",
    wait: "<p><b>wacht</b>: doet even niets nieuws; wat er speelt blijft spelen. Handig tussen twee kleuren om te knipperen.</p>",
    trans: "<p><b>overgang</b>: hoe de <i>volgende</i> wissel gaat: hard, via zwart of mengen, met een duur.</p>",
    color: "<p><b>groep kleur</b>: legt een vaste kleur over een groep (of alles). Blijft staan tot <b>eigen kleur terug</b> of <b>alles weer normaal</b>.</p>",
    uncolor: "<p><b>eigen kleur terug</b>: haalt de kleur van <b>groep kleur</b> weer weg bij die groep.</p>",
    fx: "<p><b>effect</b>: legt een effect uit de scènes (twinkelen, golf, stroboscoop&hellip;) over een groep. Blijft tot <b>alles weer normaal</b>.</p>",
    bright: "<p><b>helderheid</b>: dimt de demo (100% = de gewone helderheid). Blijft tot <b>alles weer normaal</b>.</p>",
    off: "<p><b>alles uit</b>: alle leds zwart tot <b>alles weer normaal</b>. Met <b>wacht</b> erna maak je een knipper.</p>",
    clear: "<p><b>alles weer normaal</b>: haalt alle kleuren, effecten, uit en helderheid weg; de animatie eronder is weer te zien.</p>",
    stop: "<p><b>stop de demo</b>: de demo houdt op en RopeLight speelt weer wat er eerst speelde (of het volgende onderdeel van de show).</p>",
    set: "<p><b>zet teller</b>: geeft teller a, b, c of d een waarde. Tellers beginnen op 0.</p>",
    add: "<p><b>verhoog teller</b>: telt er iets bij op (een negatief getal telt af).</p>",
    repeat: "<p><b>herhaal &hellip; keer</b>: speelt de blokken in de bek zo vaak als ingesteld. In de balk zie je bv. <i>herhaal 2 van 3</i>.</p>",
    forever: "<p><b>herhaal altijd</b>: speelt de blokken in de bek steeds opnieuw, tot je stopt of iets anders kiest.</p>",
    together: "<p><b>tegelijk</b>: elk blok in de bek loopt tegelijk (als eigen draad). Klaar als alle blokken klaar zijn. Gebruik <b>na elkaar</b> om meer blokken in één draad te zetten. Maximaal 4 draden.</p>",
    random: "<p><b>kies willekeurig één</b>: speelt één van de blokken in de bek, door het lot gekozen. Wil je meer blokken in één keuze, zet ze dan in een <b>na elkaar</b>-blok.</p>",
    do: "<p><b>na elkaar</b>: houdt blokken bij elkaar, vooral binnen <b>kies willekeurig</b> en <b>tegelijk</b>.</p>",
    if: "<p><b>als &hellip; dan</b>: speelt de bek alleen als de voorwaarde klopt; anders het <b>anders</b>-deel (als dat aan staat). Voorwaarden: weekend, doordeweeks, kans in %, tussen twee tijden, een maand, of een teller (gelijk aan, groter, kleiner, elke zoveelste keer).</p>",
  };

  const more = s => s ? `<p><a data-doc="${s}">Meer in de handleiding &rarr;</a></p>` : "";
  const opened = new Set();
  const headText = h => [...h.childNodes].filter(n => n.nodeType === 3).map(n => n.textContent).join("").trim();

  function attach(h, key, html) {
    if (h.querySelector(".hlpI")) return;
    const b = document.createElement("button");
    b.className = "hlpI"; b.type = "button"; b.textContent = "i"; b.title = "Uitleg";
    const box = document.createElement("div"); box.className = "hlpBox"; box.hidden = true;
    const set = on => { box.hidden = !on; b.classList.toggle("on", on); on ? opened.add(key) : opened.delete(key); };
    box.innerHTML = window.xBtn(() => set(false)) + html;
    b.onclick = e => { e.preventDefault(); e.stopPropagation(); set(box.hidden); };
    const small = h.querySelector("small,.badge");
    small ? h.insertBefore(b, small) : h.appendChild(b);
    const p = h.parentElement;                         // kopje in een flex-rij: uitleg onder de hele rij
    (p && p.id !== "panel" && !p.classList.contains("card") && !p.classList.contains("tab") &&
      getComputedStyle(p).display.includes("flex") ? p : h).after(box);
    if (opened.has(key)) set(true);
  }

  function scan() {
    document.querySelectorAll("#panel h3").forEach(h => {
      if (h.querySelector(".hlpI")) return;
      const t = headText(h);
      if (t.startsWith("Opties:")) {
        const m = typeof curMode === "number" ? curMode : -1;
        if (A[m]) attach(h, "anim" + m, `<p>${A[m]}</p><p>De opties hieronder bewaart RopeLight per animatie. <b>Standaardopties</b> zet ze terug.</p>` + more("opties"));
        return;
      }
      const e = H[t];
      if (e) attach(h, t, e[0] + more(e[1]));
    });
  }

  // uitlegregel bovenaan elk tabblad (Maken: per onderdeel)
  function tabLine(sec, after) {
    const row = document.createElement("div"); row.className = "hlpTab";
    row.innerHTML = '<button type="button" class="tI">&#9432; Wat kan ik hier?</button><button type="button" class="tD">&#128214; Handleiding</button>';
    const box = document.createElement("div"); box.className = "hlpBox"; box.hidden = true;
    const key = () => sec.id === "t-design" ? (typeof dzSub === "string" ? dzSub : "prof")
      : sec.id === "t-set" && typeof curSub === "string" && curSub === "sys" ? "t-debug"
      : sec.id === "t-set" && typeof curSub === "string" && curSub === "stat" ? "t-stats" : sec.id;
    const fill = () => { box.innerHTML = window.xBtn(() => box.hidden = true) + TAB[key()] + more(TAB_S[key()]); };
    row.querySelector(".tI").onclick = () => { fill(); box.hidden = !box.hidden; };
    row.querySelector(".tD").onclick = () => openDoc(TAB_S[key()]);
    after ? after.after(row) : sec.prepend(row);
    row.after(box);
    if (sec.id === "t-design") document.querySelectorAll("#dSeg button").forEach(b => b.addEventListener("click", () => {
      if (!box.hidden) fill();
    }));
  }
  ["t-live", "t-anim", "t-set"].forEach(id => $(id) && tabLine($(id)));
  if ($("t-design")) tabLine($("t-design"), $("dSeg"));

  // vraagteken in het voorbeeld
  if ($("view")) {
    const q = document.createElement("button"); q.id = "hlpQ"; q.type = "button"; q.textContent = "?"; q.title = "Handleiding";
    q.onclick = () => openDoc(); $("view").appendChild(q);
  }

  document.addEventListener("click", e => {
    const a = e.target.closest && e.target.closest("a[data-doc]");
    if (a) { e.preventDefault(); openDoc(a.dataset.doc); }
  });

  let pend = false;
  new MutationObserver(() => { if (!pend) { pend = true; requestAnimationFrame(() => { pend = false; scan(); }); } })
    .observe($("panel"), {childList: true, subtree: true});
  scan();

  // ------------------------------------------------------------------ de handleiding
  const DOC = [
    ["start", "Snel beginnen", `
<p>RopeLight is een lichtslang met leds, aangestuurd door een ESP32-C3. Deze pagina draait op RopeLight zelf: open <code>http://ropelight-studio.local</code> (of het IP-adres) op een telefoon of pc in hetzelfde wifi-netwerk.</p>
<ol><li><b>Live</b> laat zien wat RopeLight nu speelt. Daar kies je een show en regel je helderheid en snelheid.</li>
<li>Bij <b>Spelen</b> tik je een demo, scène of animatie (bv. Winter &rarr; Sneeuw). Je ziet hem eerst alleen op je scherm; met <b>Op RopeLight laten zien</b> speelt hij even op de echte leds en daarna gaat de show verder.</li>
<li>Bij <b>Instellingen</b> regel je wanneer RopeLight aan is, wifi en de rest.</li>
<li>Bij <b>Maken</b> bouw je eigen scènes en shows, of een heel nieuw ontwerp.</li></ol>
<p>Achter bijna elk kopje staat een <span class="hlpI" style="display:inline-flex">i</span>-knop met korte uitleg. Bovenaan elk tabblad staat <b>Wat kan ik hier?</b>.</p>
<h3>De balk onder het voorbeeld</h3>
<p>Laat zien wat er speelt, met labels (show, scène, tijdvak), een voortgangsbalk tot het volgende onderdeel en de belangrijkste opties. Een rood label betekent een waarschuwing, bv. <b>begrensd</b> (stroomlimiet) of <b>simulatie</b>.</p>`],

    ["begrippen", "Hoe het in elkaar zit", `
<table><tr><th>Begrip</th><th>Wat is het</th></tr>
<tr><td><b>Animatie</b></td><td>Een ingebouwd bewegend patroon (90 stuks), bv. Sneeuw of Pac-Man. Heeft tot 12 opties.</td></tr>
<tr><td><b>Ontwerp</b></td><td>Eén lichtslang met zijn vorm: aantal leds, pin, posities en alles hieronder. Tot 8 ontwerpen.</td></tr>
<tr><td><b>Groep</b></td><td>Een stuk van de slang met naam, kleur en rollen (bv. Rand, Letters).</td></tr>
<tr><td><b>Rol</b></td><td>Wat een groep betekent voor animaties: wiel, midden, focus, top, zwaai, trap, puls, uit.</td></tr>
<tr><td><b>Scène</b></td><td>Lagen op elkaar: per groep een effect of animatie, altijd aan of in stappen.</td></tr>
<tr><td><b>Show</b></td><td>Een afspeellijst van animaties, scènes en demo's met overgangen.</td></tr>
<tr><td><b>Demo</b></td><td>Een eigen programma van blokken: speel, wacht, herhaal, kies willekeurig, als&hellip; dan.</td></tr>
<tr><td><b>Tijdvak</b></td><td>Een tijd waarin vanzelf een bepaalde show of demo speelt.</td></tr></table>
<p>Animaties gebruiken de <b>posities</b> van de leds (uit de scan). Daardoor beweegt sneeuw echt van boven naar onder en lopen ringen mooi rond het midden, ook al loopt de slang kriskras.</p>`],

    ["spelen", "Live en Spelen", `
<p>Onderaan (op een tablet of pc links) staan vier knoppen: <b>Live</b>, <b>Spelen</b>, <b>Maken</b> en <b>Instellingen</b>. Buiten Live zie je in een kleine balk altijd wat RopeLight echt speelt; tik erop om naar Live te gaan.</p>
<p><b>Live</b>: de echte RopeLight. Kies een show, zet hem uit of aan, en regel helderheid, snelheid en kleur. Tik op het beeld voor een rimpeling vanaf die plek.</p>
<p><b>Spelen</b>: bovenaan de knoppen <b>Demo's</b>, <b>Mijn scènes</b> en de animatiegroepen (Vorm, Winter, Vuur, Kleur, Beweging, Natuur, Ruimte, Techniek, Spel, Feest, Tekst, Overig). Bij <b>Afbeelding</b> (groep Tekst) kies je een eigen plaatje of geanimeerde GIF voor het ontwerp. Groepen die je niet gebruikt zet je uit bij Instellingen &rarr; Algemeen. Wat je aantikt speelt eerst alleen in het <b>voorbeeld</b> op je scherm.</p>
<h3 id="hd-even">Even op RopeLight</h3>
<p>Kies 30 seconden, 5 minuten of <b>Tot ik stop</b> en tik <b>Op RopeLight laten zien</b>. De show pauzeert; daarna gaat hij verder bij hetzelfde onderdeel. <b>Terug naar show</b> (bij Live of in de kleine balk) stopt het meteen. Bij een animatie gaan de opties uit het voorbeeld mee.</p>
<p>Kies je bovenin een ander ontwerp, dan bekijk je dat alleen op je scherm; RopeLight speelt gewoon door.</p>
<h3 id="hd-knoppen">Flits, Zwart en crossfader</h3>
<p>Bij Live staan knoppen voor een feest of optreden. <b>Flits</b> flitst wit zolang je hem vasthoudt (<b>Flits vast</b>: tot je hem weer aantikt; tempo met <b>Flitstempo</b>). Na 10 seconden zonder contact met de pagina stopt het flitsen vanzelf. <b>Zwart</b> zet alle leds meteen uit; de animatie loopt eronder door en zwart blijft aan als je iets anders kiest. De knop is rood zolang zwart aan staat.</p>
<p>De <b>crossfader</b> mengt wat nu speelt (A) met wat je kiest (B): een animatie, scène, demo of show. Schuif naar rechts om B erbij te mengen; het laatste beeld van A blijft daarbij staan. Helemaal naar B en B speelt verder als je nieuwe keuze, terug naar A en alles is zoals het was. Laat je de schuif een minuut staan, dan kiest RopeLight de kant waar hij het dichtst bij staat.</p>
<p>Niets hiervan wordt bewaard; na een herstart is het weg.</p>
<h3 id="hd-kiosk">Bedieningsscherm</h3>
<p>Met <b>Bedieningsscherm</b> (bij Live) of het adres <code>http://ropelight-studio.local/#bediening</code> wordt de pagina een groot aanraakscherm, handig voor een tablet aan de muur of op een feest: grote tegels voor de shows, scènes, demo's en je favoriete animaties van het actieve ontwerp, plus helderheid, Flits, Zwart en aan/uit, met het live beeld klein bovenaan. Wat speelt licht rood op.</p>
<p>Bij <b>Animaties</b> kies je met <b>Aanpassen</b> welke tegels er staan (onthouden in deze browser, per ontwerp; standaard de animaties uit je shows). De knop rechtsboven zet het volledig scherm aan of uit, het kruisje sluit het bedieningsscherm.</p>
<h3 id="hd-live">Live beeld uit</h3>
<p>Met de knop <b>Live uit</b> in het voorbeeld stopt het live beeld van de echte leds; <b>Live beeld aan</b> zet het terug. Dat scheelt data en batterij en geeft meer ruimte op een telefoon. In de simulatie heet de knop <b>Alleen simulatie</b> / <b>RopeLight live tonen</b>. Je browser onthoudt de keuze.</p>
<h3 id="hd-nav">Vooruit, terug en springen</h3>
<p>Speelt er een <b>demo</b>, een <b>show</b> of een <b>scène met stappen</b>, dan staat er in de statusbalk een rij met &#9198; (vorige), een keuzelijst en &#9197; (volgende). Bij een demo in een show zie je twee rijen: een voor de show en een voor de demo.</p>
<ul><li><b>Demo</b>: volgende stopt het huidige onderdeel meteen; vorige gaat terug naar wat hiervoor speelde. In de lijst kies je elk onderdeel van de demo. Zit het in een <i>kies willekeurig</i> of een <i>als</i>, dan wordt precies die tak gekozen.</li>
<li><b>Show</b>: vorige, volgende, of meteen naar onderdeel 1 tot en met het laatste.</li>
<li><b>Scène</b>: naar het begin van een stap.</li></ul>
<h3 id="hd-opties">Opties</h3>
<p>Elke animatie heeft eigen opties: schuiven (0–100%), aan/uit, keuzelijsten, kleuren en aantallen. De eerste paar zie je meteen, de rest onder <b>Meer opties</b>. RopeLight onthoudt ze per animatie, ook na herstarten. <b>Standaardopties</b> zet ze terug.</p>
<p>Opties als <i>middelpunt</i>, <i>top</i> en <i>focus</i> verwijzen naar groepen met die rol in het actieve ontwerp. Zonder zo'n groep wordt het midden van alle leds gebruikt.</p>
`],

    ["instellen", "Instellingen", `
<ul><li><b>Helderheid</b> en <b>Snelheid</b> gelden voor alles.</li>
<li><b>Kleur</b> is de accentkleur die animaties met de optie 'accent' gebruiken.</li>
<li><b>Bij opstarten</b>: wat RopeLight speelt na aanzetten. Niets gekozen: het testpatroon (rood, groen, blauw).</li>
<li><b>Animatiegroepen</b>: verberg groepen die je niet nodig hebt.</li>
<li><b>Voorbeeld</b>: live meekijken aan of uit.</li>
<li><b>Helderheid volgens de klok</b>, <b>Locatie</b>, <b>Aan/uit op de zon</b> en <b>Weer</b>: zie <a data-doc="klok">Klok, zon en weer</a>.</li></ul>`],

    ["tijd", "Tijdschema en tijdvakken", `
<p>Met het tijdschema gaan de leds alleen tussen twee tijden aan. De klok komt via internet, dus wifi is nodig. Over middernacht mag (16:00–01:00).</p>
<p><b>Tijdvakken</b> (Maken &rarr; Wanneer) laten op vaste tijden een bepaalde show of demo spelen, ook zonder tijdschema, bv. 17:00–20:00 'Druk' en 20:00–23:00 'Rustig'. Kies je tijdens een tijdvak zelf iets anders, dan wint jouw keuze tot het tijdvak afloopt. Daarna speelt weer wat er eerst speelde.</p>
<p>Met <b>Aan/uit op de zon</b> gaan de leds aan bij zonsondergang en/of uit bij zonsopkomst, in plaats van op een vaste tijd. Zie <a data-doc="klok">Klok, zon en weer</a>.</p>
<p>Een show speelt door: wordt het tijdschema wakker, dan gaat hij verder met het onderdeel waar hij was. Alleen als je zelf iets kiest begint hij bij onderdeel 1.</p>
<p><b>Oud en nieuw</b>: om 23:59 begint vanzelf het aftellen, met vuurwerk om middernacht.</p>`],

    ["klok", "Klok, zon en weer", `
<h3>Helderheid volgens de klok</h3>
<p>Tussen twee tijden brandt RopeLight zachter: standaard van <b>23:00 tot 07:00</b> op <b>40%</b> (5&ndash;100%). Het gaat zacht, in ongeveer 2 minuten omlaag en weer omhoog. Alleen de echte leds worden gedimd; het voorbeeld blijft vol. De tijd komt via internet, dus wifi is nodig.</p>
<h3>Locatie</h3>
<p>Breedte en lengte van de plek waar RopeLight staat; ze worden op RopeLight bewaard. Tik <b>Zoek plaats</b> en typ een plaatsnaam: je browser zoekt die op bij Open-Meteo. Je kunt de getallen ook zelf invullen.</p>
<h3>Aan/uit op de zon</h3>
<p>Werkt met het <b>tijdschema</b> aan. <b>Aan bij zonsondergang</b> en <b>uit bij zonsopkomst</b> vervangen de vaste tijden, elk met een verschuiving van -120 tot 120 minuten. Je kunt ze ook los gebruiken: aan bij zonsondergang, uit om 23:00. RopeLight rekent de zon zelf uit, zonder internetdienst; een locatie is nodig.</p>
<h3>Weer</h3>
<p>Standaard <b>uit</b>. Aan: elke 30 minuten haalt RopeLight de temperatuur en het weer bij <b>api.open-meteo.com</b> (gratis, geen account). Gebruik ze in de tekstscroller met <code>%temp%</code> (bv. 8&deg;) en <code>%weer%</code>.</p>
<p><b>Privacy</b>: alleen de locatie gaat naar Open-Meteo, afgerond op 2 decimalen (ongeveer 1 km). Staat Weer uit, dan gaat er niets heen.</p>`],

    ["tekst", "Tekstscroller", `
<p>Animatie <b>Tekstscroller</b> (groep Tekst) laat een eigen tekst lopen. Het mooist op een raster, zoals 100&times;10.</p>
<p>Elk ontwerp heeft <b>8 teksten</b>. De optie <b>Tekst</b> (Tekst 1&ndash;8) kiest welke. Zo kan een blok in een demo of een laag in een scène elk een eigen tekst spelen. Een tekst opslaan start een lopende show niet opnieuw.</p>
<p>Met <code>|</code> scheid je teksten die om de beurt komen. Vervangers:</p>
<table><tr><td><code>%tijd%</code> <code>%datum%</code> <code>%dag%</code> <code>%maand%</code> <code>%jaar%</code></td><td>de klok</td></tr>
<tr><td><code>%kerst%</code> <code>%nieuwjaar%</code></td><td>dagen tot kerst of nieuwjaar</td></tr>
<tr><td><code>%naam%</code></td><td>naam van het ontwerp</td></tr>
<tr><td><code>%hart%</code> <code>%ster%</code> <code>%boom%</code></td><td>tekentjes</td></tr>
<tr><td><code>%temp%</code></td><td>temperatuur, bv. 8&deg;</td></tr>
<tr><td><code>%weer%</code></td><td>zonnig, half bewolkt, bewolkt, mist, motregen, regen, sneeuw, buien, sneeuwbuien of onweer</td></tr></table>
<p><code>%temp%</code> en <code>%weer%</code> werken alleen met <a data-doc="klok">Weer</a> aan; anders zie je <b>?</b>.</p>`],

    ["app", "App op je beginscherm", `
<p>Zet RopeLight als app op je telefoon, met een eigen icoon:</p>
<ul><li><b>Android</b> (Chrome): menu &rarr; <b>Toevoegen aan startscherm</b>.</li>
<li><b>iPhone</b> (Safari): <b>Deel</b> &rarr; <b>Zet op beginscherm</b>.</li></ul>
<p>Omdat RopeLight gewoon http gebruikt, werkt het als snelkoppeling met een eigen icoon. Je telefoon moet in hetzelfde wifi zijn.</p>`],

    ["ontwerpen", "Ontwerpen (profielen)", `
<p>Een ontwerp hoort bij één lichtslang: RopeLight is ontwerp 0. Maak een nieuw ontwerp als je de slang in een andere vorm legt of een andere figuur aansluit. Wisselen gaat zonder herstart.</p>
<h3>Nieuw ontwerp (wizard)</h3>
<ol><li>Naam, aantal leds en pin. Of kies <b>Raster / ledmatrix</b>: breedte, hoogte, slangsgewijs bedraad en waar de eerste led zit. De posities worden dan uitgerekend.</li>
<li>Posities scannen met je telefoon (alleen bij een eigen vorm).</li>
<li>Groepen maken of laten voorstellen.</li></ol>
<h3>Simulatie</h3>
<p>Met <b>Simulatie</b> aan rekent RopeLight alles uit en tekent het in het voorbeeld, maar stuurt niets naar de leds (die blijven uit). Zo test je een ander ontwerp, bijvoorbeeld een raster van 25&times;25 of een tekst, zonder ledstrip. In de map <code>examples</code> staan voorbeelden om te importeren.</p>
<h3>Exporteren en importeren</h3>
<p>Een ontwerp is een tekstbestand met naam, leds, pin, posities, groepen, scènes, shows en paletten. Exporteer het als reserve of om op een andere RopeLight te zetten.</p>`],

    ["scannen", "Posities scannen en kaart aanpassen", `
<p>Open de <b>Scanner</b> bij Maken &rarr; Ontwerp. De leds spelen een knipperpatroon; elke led knippert zijn eigen nummer. Film de hele figuur van voren, stil en in een donkere kamer. Je telefoon zoekt in het filmpje elke led op en stuurt de kaart naar RopeLight.</p>
<ul><li>Houd de telefoon stil (statief of tegen iets aan).</li><li>Zorg dat de hele figuur in beeld is.</li><li>Leds die niet gevonden worden krijgen een plek tussen hun buren.</li></ul>
<h3>Kaart aanpassen</h3>
<p>Spiegelen en draaien gelden voor de hele kaart. Bij <b>Posities met de hand verbeteren</b> staat elke led als stip in het voorbeeld; sleep een stip naar de goede plek. Rood is de led ervoor en blauw de led erna, zo zie je of je de goede hebt.</p>`],

    ["groepen", "Groepen", `
<p>Een groep is een verzameling leds met een naam, een kleur en rollen. Maximaal 32 groepen per ontwerp.</p>
<ul><li><b>Tikken</b>: tik leds aan of uit in het voorbeeld.</li>
<li><b>Rechthoek</b>: sleep een vak; alles erin wordt gekozen.</li>
<li><b>Van&ndash;tot</b>: tik twee leds; alles daartussen langs de slang hoort erbij.</li></ul>
<p>De volgorde telt: bij overlap wint de onderste groep. De kleur wordt gebruikt door Kleuren, door scènes (Kleur &rarr; Van de groep) en door veel animaties met 'eigen kleuren'.</p>
<p><b>Voorstellen zoeken</b> kijkt naar de kaart en stelt groepen voor zoals losse stukken en ronde delen (cirkels).</p>
<h3 id="hd-rollen">Rollen</h3>
<table><tr><td><b>Wiel</b></td><td>draait rond (Wielen, Fietsen)</td></tr>
<tr><td><b>Midden</b></td><td>middelpunt voor rimpels, ringen en golven</td></tr>
<tr><td><b>Focus</b></td><td>tweede middelpunt, bv. een hart of logo (Spotlicht, Hartslag)</td></tr>
<tr><td><b>Top</b></td><td>bovenkant of punt (Ruitenwisser, Vuurtoren)</td></tr>
<tr><td><b>Zwaaien</b></td><td>deel dat zwaait (Zwaaien, Fietsen)</td></tr>
<tr><td><b>Trappen</b></td><td>twee delen die om de beurt gaan (Fietsen)</td></tr>
<tr><td><b>Pulseren</b></td><td>pulseert mee bij Ho-ho-ho</td></tr>
<tr><td><b>Altijd uit</b></td><td>blijft altijd donker, wat er ook speelt. Voor stukjes slang die je niet wilt zien, zoals de verbinding tussen twee letters.</td></tr></table>
<p>Zwaaien, Wielen, Fietsen en Ho-ho-ho werken alleen met groepen die de juiste rol hebben. Ze staan daarom niet bij Spelen, maar je gebruikt ze als laag in een scène.</p>`],

    ["scenes", "Scènes", `
<p>Een scène is je eigen animatie, gebouwd uit lagen. Bijvoorbeeld: de hele figuur zacht in groepskleuren, de rand met een looplicht en de letters die twinkelen.</p>
<p>Kies bij een nieuwe scène een <b>sjabloon</b> als begin, of Leeg. Alles wat je wijzigt zie je meteen live op de leds. Met &#8630; maak je een wijziging ongedaan; <b>Opslaan</b> bewaart, <b>Annuleren</b> zet terug. Met &#10697; (dupliceren) in de lijst maak je een variant.</p>
<p><b>Laag kopiëren</b>: open een laag en tik <b>Kopiëren</b>. Bij elke andere scène (ook in een ander ontwerp) staat dan <b>&#128203; Plakken</b> bij Altijd aan en bij elke stap. In een ander ontwerp zoekt de laag zijn groep op naam; bestaat die niet, dan werkt hij op alle leds.</p>
<p>Scènes delen: &#8681; (exporteren) geeft een klein tekstbestand dat je bij een ander ontwerp of een andere RopeLight weer importeert.</p>
<h3 id="hd-lagen">Lagen en stappen</h3>
<p><b>Altijd aan</b>: lagen die de hele tijd spelen. <b>Stappen</b>: spelen na elkaar, elk met een duur en overvloeitijd; na de laatste begint het opnieuw. Tik een laag open om hem in te stellen:</p>
<ul><li><b>Soort</b>: een eenvoudig <i>effect</i> of een hele <i>animatie</i>.</li>
<li><b>Groep</b>: op welke leds de laag speelt (of alles). Tik ook op het voorbeeld om een groep te kiezen.</li>
<li><b>Mengen</b> met de lagen eronder: <i>Bedekken</i> (eroverheen), <i>Optellen</i> (lichter, mooi voor vonken), <i>Lichtste</i> (felste kleur wint) of <i>Dimmen</i> (werkt als dimmer).</li>
<li><b>Helderheid</b> van de laag.</li>
<li><b>Uitrekken</b>: het effect vult de hele groep in plaats van de hele figuur.</li>
<li><b>Kleur</b>: eigen kleur, van de groep, regenboog of een palet.</li></ul>
<h3 id="hd-effecten">Effecten</h3>
<p>Vaste kleur, Pulseren, Looplicht, Golf, Twinkelen, Flikkeren (kaars), Knipperen, Uit, Regenboog, Vullen en leeglopen, Verloop, Vonken, Druppels, Rijder, Stroboscoop en Ademen tussen twee kleuren. Ze zijn licht en snel, dus je kunt er veel stapelen.</p>`],

    ["paletten", "Paletten", `
<p>Een palet is een rijtje kleuren voor een laag (Kleur &rarr; Palet). Ingebouwd: Kerst, IJs, Vuur, Goud, Pastel, Regenboog, Oceaan en Snoepstok. Daarnaast maximaal 4 eigen paletten van 2 tot 8 kleuren per ontwerp.</p>`],

    ["shows", "Shows", `
<p>Een show speelt onderdelen na elkaar: animaties, scènes en demo's. Je kunt meerdere shows maken, bv. 'Rustig' en 'Feest'.</p>
<ul><li><b>Duur</b>: standaardtijd per onderdeel; per onderdeel kun je een eigen duur geven.</li>
<li><b>Willekeurig</b>: speelt in willekeurige volgorde.</li>
<li><b>Overgang</b>: <i>hard wisselen</i>, <i>via zwart</i> (uit- en opkomen) of <i>mengen</i> (in elkaar overvloeien), met een eigen overgangstijd.</li></ul>
<p>Start een show bij Live, of laat hem op vaste tijden spelen met tijdvakken (Maken &rarr; Wanneer). De voortgangsbalk onder het voorbeeld laat zien hoe lang het onderdeel nog duurt.</p>`],

    ["demos", "Demo's en blokken", `
<p>Een <b>demo</b> is een klein programma dat je bouwt met blokken, zoals in Scratch. Bijvoorbeeld: <i>speel Sneeuw 30 s, laat één groep drie keer rood-wit knipperen, kies daarna willekeurig noorderlicht of kaarsjes, en dat altijd opnieuw</i>. Je maakt ze bij <b>Maken &rarr; Demo's</b>; maximaal 12 per ontwerp.</p>
<h3>De lijst</h3>
<ul><li><b>&#9654;&#128065;</b> speelt de demo in de simulatie op je telefoon (RopeLight speelt door).</li>
<li><b>&#9654;&#128161;</b> speelt hem op RopeLight; tik <b>&#9632;</b> om te stoppen.</li>
<li><b>&#9998;</b> bewerken, <b>&#8942;</b> dupliceren, exporteren (tekstbestand) of verwijderen.</li>
<li><b>Voorbeelden</b>: Kerstverhaal, Aftellen finale, Vrolijk feest en Avondverrassing. Ze werken bij elk ontwerp.</li>
<li><b>Importeren</b>: een geëxporteerd demobestand terugzetten.</li></ul>
<h3>De blokkeneditor</h3>
<ol><li>Onderaan zit de <b>lade</b> met vijf soorten blokken in kleuren: <b>Starten</b> (geel), <b>Afspelen</b> (paars), <b>Licht</b> (rood), <b>Besturing</b> (oranje) en <b>Tellen</b> (groen). Veeg de lade omhoog (of tik het streepje) om alles te zien.</li>
<li>De <b>witte lijn</b> is de plek waar een nieuw blok komt. Tik tussen twee blokken om de lijn daar te zetten, en tik dan een blok in de lade.</li>
<li>Blokken met een <b>bek</b> (herhaal, tegelijk, kies willekeurig, als) houden andere blokken vast. Een nieuw bek-blok zet de lijn meteen in zijn bek.</li>
<li><b>Tik op een blok</b> voor de instellingen: welke animatie, hoe lang, welke groep, de opties van de animatie (dezelfde knoppen als bij Spelen), kleuren en effecten. Daar zitten ook <b>Verwijderen</b>, <b>Dupliceren</b> en <b>Hieronder invoegen</b>.</li>
<li><b>Slepen</b>: pak een blok aan de greep <b>&#8942;&#8942;</b> links en sleep het naar een andere plek; een gele lijn toont waar het komt. Sleep het op de lade om het weg te gooien. Een bek-blok neemt alles in zijn bek mee.</li>
<li><b>&#8630;</b> maakt de laatste wijziging ongedaan (ook met Ctrl+Z). Pas bij <b>Opslaan</b> staat de demo op RopeLight.</li></ol>
<p>Tijdens het spelen licht het blok dat nu speelt <b>wit</b> op en worden gedane blokken vaag. In de balk onder het voorbeeld staat waar de demo is, bv. <i>herhaal 2 van 3</i>.</p>
<h3 id="hd-blokken">Alle blokken</h3>
<table><tr><th>Blok</th><th>Wat het doet</th></tr>
<tr><td colspan="2"><b style="color:#e0b830">Starten</b></td></tr>
<tr><td>bij start</td><td>Begin van de demo; staat er altijd.</td></tr>
<tr><td>bij tik op RopeLight</td><td>Tweede stapel: een tik op de figuur onderbreekt de demo, speelt deze stapel en gaat dan verder.</td></tr>
<tr><td colspan="2"><b style="color:#a07ce8">Afspelen</b></td></tr>
<tr><td>speel animatie</td><td>Een animatie, een tijd lang, eventueel op één groep en met eigen opties.</td></tr>
<tr><td>speel scène</td><td>Een scène; duur 0 = één rondje.</td></tr>
<tr><td>speel show</td><td>Een show, een tijd lang.</td></tr>
<tr><td>wacht</td><td>Even wachten (op 0,1 s nauwkeurig); wat speelt blijft spelen.</td></tr>
<tr><td>overgang</td><td>Hoe de volgende wissel gaat: hard, via zwart of mengen, met een duur.</td></tr>
<tr><td colspan="2"><b style="color:#e06a60">Licht</b> <small>(ligt bovenop wat er speelt)</small></td></tr>
<tr><td>groep kleur</td><td>Een groep (of alles) krijgt een vaste kleur.</td></tr>
<tr><td>eigen kleur terug</td><td>Die kleur weer weg bij een groep.</td></tr>
<tr><td>effect</td><td>Een scène-effect op een groep: twinkelen, golf, stroboscoop, &hellip; met kleur, snelheid en grootte.</td></tr>
<tr><td>helderheid</td><td>De demo dimmen (100% = normaal).</td></tr>
<tr><td>alles uit</td><td>Alle leds zwart.</td></tr>
<tr><td>alles weer normaal</td><td>Alle kleuren, effecten, uit en helderheid weg.</td></tr>
<tr><td colspan="2"><b style="color:#f09a3a">Besturing</b></td></tr>
<tr><td>herhaal &hellip; keer</td><td>De bek een aantal keer.</td></tr>
<tr><td>herhaal altijd</td><td>De bek steeds opnieuw.</td></tr>
<tr><td>tegelijk</td><td>Elk blok in de bek loopt tegelijk (max. 4 tegelijk); klaar als alles klaar is.</td></tr>
<tr><td>kies willekeurig één</td><td>Speelt één blok uit de bek, door het lot gekozen.</td></tr>
<tr><td>als &hellip; dan (anders)</td><td>Alleen als het weekend / doordeweeks is, met een kans, tussen twee tijden of in een maand.</td></tr>
<tr><td>na elkaar</td><td>Houdt blokken bij elkaar, voor in kies willekeurig of tegelijk.</td></tr>
<tr><td>stop de demo</td><td>De demo houdt op; RopeLight speelt weer wat er eerst speelde.</td></tr>
<tr><td colspan="2"><b style="color:#50b870">Tellen</b></td></tr>
<tr><td>zet teller</td><td>Teller a, b, c of d op een getal.</td></tr>
<tr><td>verhoog teller</td><td>Er iets bij optellen.</td></tr>
<tr><td>als teller = / &gt; / &lt;</td><td>Vergelijkt een teller met een getal.</td></tr>
<tr><td>als elke zoveelste keer</td><td>Klopt als de teller deelbaar is door het getal, bv. elke 3e ronde.</td></tr></table>
<p>Grenzen: 160 blokken, 8 niveaus diep, 4 dingen tegelijk en 2000 tekens als tekst.</p>
<h3 id="hd-demotekst">Demo's als tekst, in shows en tijdvakken</h3>
<p>Met <b>Als tekst</b> zie je dezelfde demo als tekst, één blok per regel: <code>play 18 30</code>, <code>wait 0.5</code>, <code>repeat 3 {</code> &hellip; <code>}</code>. Je kunt tekst plakken en met <b>Tekst overnemen</b> weer blokken maken. Exporteren geeft deze tekst als bestand.</p>
<p>In de show-editor staan demo's bij de onderdelen. Duur leeg of 0 is <b>eigen tijd</b>: de show gaat verder als de demo klaar is. Bij Maken &rarr; Wanneer laat je ook een demo op vaste tijden spelen.</p>`],

    ["wifi", "Wifi", `
<p>Bij de eerste start, of als het netwerk niet bereikbaar is, maakt RopeLight een eigen wifi-netwerk <b>RopeLight-Setup</b> (wachtwoord <b>ropelight123</b>). Maak daar verbinding mee; er opent vanzelf een pagina (of ga naar <code>http://192.168.4.1</code>) waar je je eigen netwerk en wachtwoord kiest. Daarna is hij bereikbaar op <code>http://ropelight-studio.local</code>.</p>
<p>Werkt <code>ropelight-studio.local</code> niet (sommige Android-telefoons)? Gebruik het IP-adres uit de router of de seriële monitor.</p>`],

    ["stroom", "Stroom en voeding", `
<p>Een WS2812B-led op vol wit trekt ongeveer 60 mA, dat is 0,3 W op 5 V. 1000 leds zijn dan samen 300 W (60 A). In de praktijk is het veel minder: de meeste animaties gebruiken 10&ndash;30% daarvan.</p>
<p>Vul bij <b>Systeem &rarr; Stroom en voeding</b> het vermogen van je voeding in en wat je <b>liefst maximaal</b> wilt gebruiken (knop <i>80% van de voeding</i>). De pagina laat zien hoeveel leds tegelijk vol wit kunnen. RopeLight schat elk beeldje het verbruik en dimt vanzelf als het boven je limiet komt.</p>
<p>Voorbeeld: een voeding van 100 W op 5 V levert 20 A. Met een limiet van 80 W kunnen ongeveer 266 leds tegelijk vol wit; bij gewone animaties merk je van de limiet weinig.</p>
<p><b>Hoeveel leds?</b> De firmware kan er 1000 aan. Een led kost 30 &micro;s per beeld, dus 1000 leds halen ongeveer 33 beelden per seconde. Boven ongeveer 1200 leds wordt het zichtbaar minder vloeiend.</p>
<p>Bij meer dan 10 A: voed de strip elke 150&ndash;300 leds bij en gebruik dikke draden, anders zakt de spanning en worden de leds aan het eind oranje.</p>`],

    ["veilig", "Wachtwoord en veiligheid", `
<p>Zonder wachtwoord kan iedereen in je wifi RopeLight bedienen. Met een wachtwoord vraagt de browser om in te loggen (gebruiker <b>ropelight</b>); dat geldt ook voor firmware bijwerken en de API.</p>
<p>Wachtwoord vergeten: sluit RopeLight met USB aan op een pc, open de seriële monitor (115200 baud) en typ <code>wachtwoord wissen</code>.</p>
<p><b>Noodstand</b>: crasht RopeLight twee keer achter elkaar kort na het opstarten, dan start hij in een veilige stand met het standaardontwerp. Zo kun je altijd nog bij de pagina om iets terug te zetten.</p>`],

    ["backup", "Back-up", `
<p>Een <b>volledige back-up</b> is één tekstbestand met alle instellingen, opties en alle ontwerpen (groepen, scènes, shows, paletten, posities). Wifi-gegevens en het wachtwoord zitten er bewust niet in. Dimmen, locatie, zon en weer gaan wel mee.</p>
<p>Terugzetten overschrijft de huidige instellingen en ontwerpen. Maak dus eerst een back-up van wat er nu op staat.</p>`],

    ["firmware", "Firmware bijwerken", `
<p>Nieuwe software zet je zonder kabel op RopeLight:</p>
<ol><li>Arduino IDE: <b>Schets &rarr; Gecompileerd binair bestand exporteren</b>. Dat geeft <code>KerstmanLeds.ino.bin</code>.</li>
<li>Systeem &rarr; Firmware bijwerken &rarr; kies het bestand.</li>
<li>Wacht tot de balk vol is; RopeLight herstart vanzelf.</li></ol>
<p>Je instellingen en ontwerpen blijven bewaard. Kan ook vanuit de Arduino IDE via de netwerkpoort, of met <code>curl -F firmware=@KerstmanLeds.ino.bin http://ropelight-studio.local/api/update</code>.</p>`],

    ["systeem", "Systeem en problemen oplossen", `
<ul><li><b>Live</b>: wifi-signaal, vrij geheugen, beelden per seconde en stroom van de laatste minuut.</li>
<li><b>Logboek</b>: meldingen van RopeLight.</li>
<li><b>Led zoeken</b>: laat een led oplichten of vind het nummer door te tikken.</li>
<li><b>Acties</b>: testpatroon, herstarten, fabrieksinstellingen.</li></ul>
<h3>Problemen</h3>
<table><tr><th>Wat zie je</th><th>Wat helpt</th></tr>
<tr><td>Leds blijven uit</td><td>Staat Simulatie aan? Is het buiten het tijdschema? Klopt de pin bij het ontwerp?</td></tr>
<tr><td>Kleuren of plekken kloppen niet</td><td>Klopt het aantal leds precies? Opnieuw scannen of de kaart spiegelen/draaien.</td></tr>
<tr><td>Voorbeeld hapert</td><td>Zwak wifi-signaal (onder -75 dBm), of zet Live meekijken uit.</td></tr>
<tr><td>Het beeld wordt vanzelf donkerder</td><td>De stroomlimiet grijpt in (label 'begrensd'), of Helderheid volgens de klok staat aan.</td></tr>
<tr><td>Bij <code>%weer%</code> staat <b>?</b></td><td>Staat Weer aan en is er een locatie? De eerste keer ophalen kan even duren.</td></tr>
<tr><td>Een animatie staat er niet bij</td><td>Is de groep uitgezet bij Instellingen &rarr; Algemeen? Figuuranimaties hebben een groep met de juiste rol nodig.</td></tr>
<tr><td>Pagina niet bereikbaar</td><td>Probeer het IP-adres; anders verbinden met RopeLight-Setup.</td></tr></table>`],

    ["techniek", "Hoe het script werkt", `
<p>De firmware draait op een ESP32-C3 en doet elk beeldje (tot ongeveer 66 per seconde) dit:</p>
<ol><li><b>Rekenen</b>: de gekozen animatie of scène rekent voor elke led een kleur uit, met de posities uit de kaart.</li>
<li><b>Nabewerken</b>: helderheid, overgangen tussen showonderdelen (via zwart of mengen), groepen met rol 'Altijd uit' worden zwart.</li>
<li><b>Stroom en voeding</b>: het verbruik wordt geschat (in watt) en zo nodig gedimd.</li>
<li><b>Versturen</b>: de led-driver stuurt de kleuren via de RMT-hardware naar de strip, op de achtergrond, terwijl het volgende beeldje al gerekend wordt.</li></ol>
<p>Daarnaast draait er een webserver (deze pagina, gecomprimeerd in de firmware), mDNS voor <code>ropelight-studio.local</code>, een NTP-klok voor het tijdschema en draadloos bijwerken.</p>
<h3>Opslag</h3>
<ul><li><b>Instellingen</b> (helderheid, opties, tijdschema, animatiegroepen) staan in het NVS-geheugen.</li>
<li><b>Ontwerpen</b> staan als tekstbestanden <code>/p0.txt</code> tot <code>/p7.txt</code> in LittleFS. Opslaan gaat via een tijdelijk bestand, zodat een stroomstoring niets kapot maakt.</li></ul>
<h3>Animaties en posities</h3>
<p>Elke led heeft een positie (x, y van 0 tot 255) uit de scan. Animaties als Sneeuw of Golf rekenen met die posities, niet met het lednummer. Spelletjes als Pac-Man en Snake gebruiken een <b>buren-netwerk</b>: welke leds dicht bij elkaar liggen, zodat ze over de figuur kunnen 'lopen' en afslaan.</p>
<h3>Bronbestanden</h3>
<table><tr><td><code>KerstmanLeds.ino</code></td><td>hoofdprogramma: wifi, webserver, modi, show, tijdschema</td></tr>
<tr><td><code>leddriver.h</code></td><td>versturen naar de leds via RMT</td></tr>
<tr><td><code>animations*.h</code></td><td>de 90 animaties</td></tr>
<tr><td><code>groups.h</code>, <code>scenes.h</code>, <code>shows.h</code></td><td>groepen en rollen, scènes met lagen, shows en tijdvakken</td></tr>
<tr><td><code>profiles.h</code></td><td>ontwerpen opslaan, wisselen, import/export</td></tr>
<tr><td><code>extras.h</code></td><td>back-up, delen, kaart aanpassen, wachtwoord</td></tr>
<tr><td><code>clock.h</code></td><td>dimmen volgens de klok, zon, locatie en weer</td></tr>
<tr><td><code>text.h</code></td><td>de tekstscroller met 8 teksten</td></tr>
<tr><td><code>web/</code></td><td>deze pagina en de scanner; <code>embed.py</code> zet ze in de firmware</td></tr></table>`],

    ["api", "Web-API", `
<p>Alles op deze pagina gaat via een eenvoudige HTTP-API, dus je kunt RopeLight ook vanuit scripts of domotica bedienen. Een paar voorbeelden:</p>
<table><tr><td><code>GET /api/status</code></td><td>wat er speelt, helderheid, stroom, enz. (JSON)</td></tr>
<tr><td><code>POST /api/mode?m=18</code></td><td>animatie kiezen (18 = Sneeuw)</td></tr>
<tr><td><code>POST /api/bright?b=80</code></td><td>helderheid 1–255</td></tr>
<tr><td><code>GET /api/design</code></td><td>het actieve ontwerp met groepen, scènes en shows</td></tr>
<tr><td><code>POST /api/dim?on=1&amp;from=23:00&amp;to=07:00&amp;pct=40</code></td><td>helderheid volgens de klok</td></tr>
<tr><td><code>GET /api/backup/full</code></td><td>volledige back-up</td></tr>
<tr><td><code>POST /api/update</code></td><td>firmware uploaden (veld <code>firmware</code>)</td></tr></table>
<p>De volledige lijst staat in <code>ONTWERP.md</code> (hoofdstuk Web-API) en de README.</p>`],
  ];

  let doc = null;
  function buildDoc() {
    doc = document.createElement("div"); doc.id = "hlpDoc"; doc.hidden = true;
    doc.innerHTML = `<header><b><span id="hlpLogo" style="display:inline-block;width:22px;height:22px;vertical-align:-5px;margin-right:6px"></span>Handleiding</b><input id="hlpFind" type="search" placeholder="zoeken"><button type="button" id="hlpClose" class="xClose" style="float:none;margin:0" title="sluiten" aria-label="sluiten">&times;</button></header>
<div class="hlpDoc" id="hlpBody"><div class="hlpToc">${DOC.map(([id, t]) => `<a data-to="${id}">${t}</a>`).join("")}</div>
${DOC.map(([id, t, h]) => `<section data-id="${id}"><h2 id="hd-${id}">${t}</h2>${h}</section>`).join("")}</div>`;
    document.body.appendChild(doc);
    if (window.RL_LOGO) $("hlpLogo").innerHTML = window.RL_LOGO.replace('viewBox="0 0 420 100"', 'viewBox="0 0 100 100" width="22" height="22"');
    $("hlpClose").onclick = closeDoc;
    doc.addEventListener("click", e => { const a = e.target.closest("a[data-to]"); if (a) { e.preventDefault(); jump(a.dataset.to); } });
    $("hlpFind").oninput = e => find(e.target.value.trim().toLowerCase());
  }
  function jump(id) {
    const h = $("hd-" + id); if (!h) return;
    h.scrollIntoView({block: "start"}); h.classList.remove("flash"); void h.offsetWidth; h.classList.add("flash");
  }
  function find(q) {
    doc.querySelectorAll("section").forEach(s => { s.hidden = !!q && !s.textContent.toLowerCase().includes(q); });
    doc.querySelector(".hlpToc").hidden = !!q;
  }
  function openDoc(id) {
    if (!doc) buildDoc();
    doc.hidden = false; $("hlpFind").value = ""; find("");
    if (id) setTimeout(() => jump(id), 30); else $("hlpBody").scrollTop = 0;
    if (location.hash !== "#handleiding") history.pushState(null, "", "#handleiding");
  }
  function closeDoc() {
    if (doc) doc.hidden = true;
    if (location.hash === "#handleiding") history.back();
  }
  window.addEventListener("popstate", () => { if (doc && location.hash !== "#handleiding") doc.hidden = true; });
  document.addEventListener("keydown", e => { if (e.key === "Escape" && doc && !doc.hidden) closeDoc(); });
  window.openDoc = openDoc;
  if (location.hash === "#handleiding") openDoc();
})();
