// Opties (zelfde formaat als opts.js) en korte uitleg voor animaties 98..103 (firmware: animations8.h).
Object.assign(OPTS, {
  98: [["Aantal", "N", 6, [1, 16]], ["Grootte van", "S", 30], ["Grootte tot", "S", 70], ["Stijgsnelheid", "S", 40],
       ["Wiebelen", "S", 50], ["Glans", "K", 0, ["Regenboog", "Zilver", "Accent"]], ["Knappen", "A", 1],
       ["Vullen van (knaphoogte)", "S", 40], ["Vullen tot (knaphoogte)", "S", 100]],
  99: [["Palet", "K", 0, ["Pastel", "Avondrood", "Kerst", "Tinten accent"]],
       ["Windrichting", "K", 0, ["Naar rechts", "Naar links", "Omhoog", "Omlaag", "Schuin"]],
       ["Windsnelheid", "S", 30], ["Wolkgrootte", "S", 50], ["Contrast (donkere gaten)", "S", 35], ["Helderheid", "S", 80]],
  100: [["Aantal vlekken", "N", 5, [2, 10]], ["Grootte", "S", 45], ["Snelheid", "S", 40],
        ["Kleuren", "K", 0, ["Warm", "Regenboog", "Eigen kleuren", "Accent"]], ["Achtergrond", "S", 10],
        ["Omgekeerd (donkere schaduwen)", "A", 0]],
  101: [["Hoeveelheid", "S", 45], ["Vullen van (hoogte)", "S", 30], ["Vullen tot (hoogte)", "S", 90], ["Zwaartekracht", "S", 50],
        ["Kleur", "K", 0, ["Popcorn", "Regenboog", "Accent"]], ["Korrelgrootte", "S", 40], ["Pan zichtbaar", "A", 1]],
  102: [["Rastergrootte", "N", 24, [8, 48]], ["Tempo", "S", 35], ["Kleur", "K", 0, ["Leeftijd", "Regenboog", "Accent", "Groen"]],
        ["Nagloeien", "S", 50], ["Startdichtheid", "S", 35], ["Opnieuw na stilstand", "A", 1]],
  103: [["Groentijd", "S", 30], ["Oranjetijd", "S", 30], ["Roodtijd", "S", 30],
        ["Indeling", "K", 0, ["Banden boven-onder", "Banden links-rechts", "Drie lampen"]],
        ["Knipperend oranje (nachtstand)", "A", 0], ["Groen knippert voor oranje", "A", 0], ["Achtergrond (uit-lampen)", "S", 12]],
});
window.ANIM_HELP = Object.assign(window.ANIM_HELP || {}, {
  98: "Zeepbellen met een glanzende regenboogrand stijgen wiebelend op en knappen met een spatje.",
  99: "Zachte kleurwolken die langzaam met de wind over de figuur drijven.",
  100: "Lichtvlekken schuiven heen en weer en mengen hun kleuren, als zon door bladeren.",
  101: "Popcorn plopt onderaan open, vliegt in een boog omhoog en valt terug.",
  102: "Conway's Game of Life op een raster; jonge en oude cellen hebben eigen kleuren.",
  103: "Een stoplicht met echte tijden: groen, oranje en rood, of knipperend oranje.",
});
