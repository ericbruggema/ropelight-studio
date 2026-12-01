// Opties (zelfde formaat als opts.js) en korte uitleg voor animaties 104..109 (firmware: animations9.h).
Object.assign(OPTS, {
  104: [["Snelheid", "S", 30], ["Zoom", "S", 40], ["Detail", "S", 60], ["Palet", "K", 0, ["Vuur", "IJs", "Regenboog", "Accent"]],
        ["Draaien", "A", 1], ["Kleuren laten lopen", "S", 30]],
  105: [["Snelheid", "S", 40], ["Spoorlengte", "S", 60], ["Verhouding", "K", 4, ["1:2", "2:3", "3:4", "3:5", "Wisselend"]],
        ["Lijndikte", "S", 40], ["Kleur", "K", 0, ["Regenboog langs het spoor", "Accent", "Wit"]], ["Aantal punten", "N", 2, [1, 3]]],
  106: [["Draaisnelheid", "S", 40], ["Windingen", "S", 40], ["Breedte", "S", 75], ["Kleur streng 1", "C", 0],
        ["Kleur streng 2", "C", 150], ["Sporten", "A", 1], ["Richting", "K", 0, ["Staand", "Liggend"]]],
  107: [["Palet", "K", 0, ["Kerst rood-groen", "Blauw-groen", "Rood-zwart", "Tinten accent"]], ["Ruitgrootte", "S", 50],
        ["Schuifsnelheid", "S", 30], ["Richting", "K", 0, ["Schuin", "Horizontaal", "Stil"]], ["Weefstructuur", "A", 1]],
  108: [["Middelpunt", "K", 1, ["Focus", "Middelpunt", "Midden figuur"]], ["Aantal stralen", "N", 12, [3, 24]],
        ["Draaisnelheid", "S", 30], ["Straalbreedte", "S", 45], ["Kleur", "K", 0, ["Regenboog", "Warm", "Kerst", "Accent"]],
        ["Pulseren", "S", 50], ["Vullen tot", "S", 100]],
  109: [["Hoe vaak scènewissel", "S", 50], ["Flakkeren", "S", 50], ["Kleurtint", "K", 0, ["Koel", "Warm", "Kleurrijk"]],
        ["Licht vanaf", "K", 0, ["Links", "Rechts", "Onder", "Overal"]], ["Helderheid", "S", 80]],
});
window.ANIM_HELP = Object.assign(window.ANIM_HELP || {}, {
  104: "Een langzaam veranderende Julia-fractal over de hele figuur, met lopende kleuren.",
  105: "Lichtpunten tekenen een Lissajous-figuur met een lang nagloeiend spoor.",
  106: "Een draaiende dubbele helix met diepte en sporten tussen de strengen.",
  107: "Een geweven Schotse ruit die langzaam verschuift.",
  108: "Draaiende, pulserende kleurstralen vanuit een gloeiende kern.",
  109: "Het flakkerende licht van een tv in een donkere kamer, met scènewissels.",
});
