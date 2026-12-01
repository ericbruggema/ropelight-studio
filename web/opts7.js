// Opties (zelfde formaat als opts.js) en korte uitleg voor animaties 94..97 (firmware: animations7.h).
Object.assign(OPTS, {
  94: [["Hoeveelheid", "S", 60], ["Schudden om de … s", "S", 22], ["Schudkracht", "S", 60], ["Valsnelheid", "S", 40],
       ["Sneeuwkleur", "K", 0, ["Wit", "Goud", "Zilverblauw", "Glitter regenboog"]], ["Achtergrond", "S", 15], ["Blijft liggen", "A", 1]],
  95: [["Lampafstand", "S", 40], ["Lampgrootte", "S", 50], ["Tempo", "S", 40], ["Hoeveel tegelijk aan", "S", 60],
       ["Kleurenset", "K", 0, ["Klassiek", "Warm wit", "Pastel", "Accent"]], ["Nagloeien", "S", 50],
       ["Plaatsing", "K", 0, ["Langs de strip", "Over het vlak"]], ["Haperende lamp", "A", 1]],
  96: [["Snelheid", "S", 50], ["Kleur", "K", 0, ["Regenboog per ronde", "Willekeurig per led", "Accent", "Kerst", "Ontwerpkleuren"]],
       ["Pauze vol", "S", 30], ["Pauze leeg", "S", 20], ["Korrels", "K", 0, ["Losse leds", "Klontjes"]], ["Zacht overgaan", "A", 1],
       ["Leegmaken", "K", 0, ["Naar zwart", "Meteen volgende kleur"]]],
  97: [["Aantal paren", "N", 4, [1, 8]], ["Hoe vaak", "S", 50], ["Oogafstand/grootte", "S", 40], ["Knipperen", "A", 1],
       ["Kleur", "K", 0, ["Kattenogen (geel/groen)", "Rood", "Wit", "Accent"]], ["Achtergrond", "S", 5], ["Hoe lang open", "S", 50]],
});
window.ANIM_HELP = Object.assign(window.ANIM_HELP || {}, {
  94: "Een geschudde sneeuwbol: vlokken wervelen rond, dwarrelen neer en blijven op randen liggen.",
  95: "Ouderwetse gekleurde kerstlampen die traag aan- en uitgloeien, soms hapert er één.",
  96: "Leds vullen zich in willekeurige volgorde met kleur en lossen daarna weer op.",
  97: "Paren ogen gaan open in het donker, knipperen, kijken opzij en sluiten weer.",
});
