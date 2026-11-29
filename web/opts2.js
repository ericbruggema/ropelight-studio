// Opties voor animaties 69..88 (firmware: animations5.h). Zelfde formaat als opts.js;
// de volgorde (index) MOET gelijk zijn aan P(k, ..) in de firmware. Zie OPTIES.md.
Object.assign(OPTS, {
  69: [["Hoeveelheid stromen", "S", 50], ["Valsnelheid", "S", 50], ["Kleur", "K", 0, ["Blauw", "Turquoise", "Accent"]], ["Schuim", "S", 50], ["Achtergrond", "S", 20]],
  70: [["Aantal bloemen", "S", 50], ["Groeisnelheid", "S", 50], ["Bloemgrootte", "S", 50], ["Kleur bloem", "K", 0, ["Roze", "Rood", "Geel", "Paars", "Willekeurig"]], ["Achtergrond", "S", 15]],
  71: [["Looptijd", "S", 40], ["Zandkleur", "C", 28], ["Glas zichtbaar", "A", 1], ["Omdraaien laten zien", "A", 1]],
  72: [["Getijdeduur", "S", 40], ["Golfhoogte", "S", 40], ["Hoogste stand", "S", 75], ["Laagste stand", "S", 20], ["Waterkleur", "K", 0, ["Zee", "Tropisch", "Accent"]]],
  73: [["Draaisnelheid", "S", 40], ["Bundelbreedte", "S", 40], ["Aantal echo's", "N", 5, [1, 8]], ["Echo's blijven", "S", 50], ["Middelpunt", "K", 0, ["Midden figuur", "Middelpunt", "Focus"]]],
  74: [["Slagen per minuut", "N", 70, [40, 160]], ["Snelheid spoor", "S", 50], ["Weergave", "K", 0, ["Strip-volgorde", "Lijn over de figuur"]], ["Flits bij piek", "A", 1], ["Kleur", "C", 85]],
  75: [["Snelheid", "S", 50], ["Lijndikte", "S", 30], ["Kleur", "K", 0, ["Rood", "Groen", "Blauw", "Accent", "Regenboog"]], ["Nagloeien", "S", 50], ["Lijnen", "K", 0, ["Beide", "Alleen liggend", "Alleen staand"]]],
  76: [["Hoeveelheid", "S", 40], ["Heftigheid", "S", 50], ["Basis", "K", 0, ["Eigen kleuren", "Accent", "Regenboog"]], ["Ruis", "A", 1], ["Kleurverschuiving", "A", 1]],
  77: [["Laadtijd", "S", 40], ["Richting", "K", 1, ["Strip-volgorde", "Onder naar boven", "Links naar rechts", "Vanuit middelpunt"]], ["Kleur", "K", 0, ["Rood-geel-groen", "Accent", "Regenboog"]], ["Flits als vol", "A", 1], ["In stapjes (10%)", "A", 0]],
  78: [["Lijnafstand", "S", 40], ["Scansnelheid", "S", 50], ["Flikkeren", "S", 40], ["Kleur", "K", 0, ["Blauw", "Cyaan", "Groen", "Accent"]], ["Eigen kleuren meemengen", "A", 0]],
  79: [["Snelheid", "S", 50], ["Aantal lopers", "N", 3, [1, 6]], ["Spoorlengte", "S", 50], ["Kleur tikker", "C", 0], ["Kleur lopers", "C", 170]],
  80: [["Snelheid", "S", 50], ["Kwast", "K", 1, ["Alleen de led", "Met buren"]], ["Kleuren", "K", 0, ["Willekeurig", "Regenboog op volgorde", "Accent en wit"]], ["Vol bij", "S", 90]],
  81: [["Snelheid", "S", 50], ["Kleur spoor", "C", 30], ["Doodlopend zichtbaar", "A", 1], ["Regenboog spoor", "A", 0]],
  82: [["Snelheid", "S", 50], ["Kleur", "K", 0, ["Vuur", "Accent", "Willekeurig per ronde", "Regenboog"]], ["Nagloeien", "S", 50], ["Overslagkans", "S", 90]],
  83: [["Toontijd", "S", 40], ["Stukken zonder groepen", "N", 8, [4, 16]], ["Kleuren", "K", 0, ["Regenboog", "Pastel", "Kerst"]], ["Rest zichtbaar", "S", 10]],
  84: [["Snelheid", "S", 40], ["Bloklengte", "N", 5, [1, 30]], ["Tussenruimte", "N", 3, [0, 30]], ["Kleuren", "K", 0, ["Regenboog", "Kerst", "Feest", "Accent en wit"]], ["Richting", "K", 0, ["Vooruit", "Achteruit"]]],
  85: [["Slagen per minuut", "N", 70, [40, 160]], ["Hartgrootte", "S", 50], ["Kleur", "K", 2, ["Rood", "Roze", "Rood-roze"]], ["Vorm", "K", 0, ["Hartvorm", "Rond"]], ["Fonkels", "S", 30]],
  86: [["Gloedtempo", "S", 40], ["Spookjes", "S", 40], ["Oog", "A", 1], ["Oogkleur", "K", 0, ["Geel", "Rood", "Groen"]], ["Helderheid gloed", "S", 60]],
  87: [["Aantal eieren", "S", 50], ["Grootte", "S", 50], ["Levensduur", "S", 50], ["Streepjes", "A", 1], ["Achtergrond", "S", 10]],
  88: [["Golfsnelheid", "S", 50], ["Vlag om de ...", "S", 40], ["Vlaggrootte", "S", 60], ["Golflengte", "S", 50]],
});
