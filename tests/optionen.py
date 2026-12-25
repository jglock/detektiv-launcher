"""Prüft die Optionen im laufenden Spiel und die Sprachwahl von TKKG 1.

Aufruf: python tests/optionen.py SPIELPFAD

Spielt unsichtbar mit Fenster vom Start bis zum Abspann und wechselt dabei an vielen Stellen die
Sprache, auch in der Szene mit der Geheimschrift. Die Handlung muss gleich bleiben, und jeder Satz
muss in der gewählten Sprache kommen. Dazu Escape, Controller, Lautstärke und der Start ohne Flaggen.
Die Bilder liegen in laeufe/optionen-*/bilder.
"""
import os
import re
import shutil
import subprocess
import sys

import durchlauf

PROJEKT = durchlauf.PROJEKT
SPIEL = os.path.abspath(sys.argv[1]) if len(sys.argv) == 2 else sys.exit(__doc__)
SPRACHE, GRAFIK, AUDIO, CONTROLS = "184,38", "268,38", "349,38", "436,38"
DEUTSCH, ENGLISCH, WEITER = "200,96", "200,128", "500,382"
FRAGEN, NOTIZBLOCK, VOLLBILD, WEICH, LAUT = "200,96", "200,160", "200,96", "200,160", "306,96"
gut = True


def pruefe(name, ok, *mehr):
    global gut
    gut &= bool(ok)
    print("GUT   " if ok else "FEHLER", name, *([] if ok else mehr), flush=True)


def starte(name, zeilen, *mehr):
    ordner = os.path.join(PROJEKT, "laeufe", "optionen-" + name)
    shutil.rmtree(ordner, ignore_errors=True)
    for unter in ("spielstand", "bilder"):
        os.makedirs(os.path.join(ordner, unter))
    skript = os.path.join(ordner, "skript.txt")
    with open(skript, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(durchlauf.entfalten("\n".join(zeilen))) + "\n")
    return ordner, subprocess.Popen(
        [durchlauf.PROGRAMM, "--game", SPIEL, "--data", os.path.join(ordner, "spielstand"), "--engine-data", durchlauf.SCHRIFTEN,
         "--log", os.path.join(ordner, "log.txt"), "--test-script", skript, "--pictures", os.path.join(ordner, "bilder"),
         "--seed", "1234", "--fast", *mehr], env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))


def ergebnis(lauf):
    ordner, prozess = lauf
    ende = prozess.wait(durchlauf.FRIST)
    with open(os.path.join(ordner, "log.txt"), encoding="utf-8", errors="replace") as f:
        text = f.read().splitlines()
    fehler = [x for x in text if "TKKGFEHLER" in x or x.startswith("ERROR") or "Lingo error" in x]
    try:
        with open(os.path.join(ordner, "spielstand", "einstellungen.ini"), encoding="utf-8") as f:
            werte = f.read()
    except FileNotFoundError:
        werte = ""
    return ende == 0 and not fehler, text, fehler + [f"Ende {ende}"], werte


def oeffne(*eingaben, bild="-", taste="taste 27"):
    return ["optionen " + bild + " " + "|".join(eingaben), taste, "zeit 200"]


def saetze(text, sprache):
    """Sprachdateien, die nicht in der gerade gewählten Sprache abgespielt wurden, und die Zahl aller"""
    falsch, zahl = [], 0
    for x in text:
        if x.startswith("Language: "):
            sprache = x.split()[1]
        m = re.search(r"TKKGTON .*_TON.([de])\w+\.aif", x, re.I)
        if m:
            zahl += 1
            falsch += [x] * (m[1].lower() != sprache)
    return falsch, zahl


with open(os.path.join(PROJEKT, "tests", "durchlauf.txt"), encoding="utf-8") as f:
    kurz = [x for x in f.read().split("\n") if not x.startswith("bild")]

# Vor jeder zweiten Karte die Sprache wechseln, vor der Geheimschrift zurück zu Deutsch
wechsel, englisch, zaehler = [], False, 0
scheibe = kurz.index("film sz28")
for i, zeile in enumerate(kurz):
    wechsel.append(zeile)
    if zeile.startswith("geh ") and i < scheibe - 12:
        zaehler += 1
        if zaehler % 2:
            englisch = not englisch
            wechsel += oeffne(SPRACHE, ENGLISCH if englisch else DEUTSCH, WEITER)
    if i == scheibe - 1 and englisch:
        wechsel[-1:] = oeffne(SPRACHE, DEUTSCH, WEITER) + [zeile]
    if i == scheibe:  # wartet bis zum Verlassen
        wechsel += ["zeit 1000"] + oeffne(SPRACHE, ENGLISCH, WEITER)
laeufe = {"wechsel": starte("wechsel", wechsel),
          "deutsch": starte("deutsch", kurz[:kurz.index("klick 6")] + kurz[kurz.index("film ausweis"):kurz.index("karte") + 1] + ["ende"], "--language", "d"),
          "englisch": starte("englisch", kurz[:kurz.index("klick 6")] + kurz[kurz.index("film ausweis"):kurz.index("karte") + 1] + ["ende"], "--language", "e")}
bis = kurz[:kurz.index("frage links")]
laeufe["fragen"] = starte("fragen", bis + ["bild vorher"]
                          + oeffne(FRAGEN, NOTIZBLOCK, bild="enhancements") + oeffne(SPRACHE, bild="sprache")
                          + oeffne(GRAFIK, WEICH, VOLLBILD, bild="grafik") + oeffne(AUDIO, LAUT, bild="audio") + oeffne(CONTROLS, bild="controls")
                          + oeffne("Escape") + ["frage links", "zeit 1000", "marke 0", "taste 9", "zeit 300", "bild notizen", "taste 27", "zeit 300",
                                                "klick 3", "frage rechts", "zeit 1000", "marke 0"]
                          + oeffne(FRAGEN) + ["karte", "geh Tim Kiosk", "ende"])
laeufe["controller"] = starte("controller", bis + oeffne("Pad rightshoulder", "Pad dpdown", "Pad dpdown", "Pad a", "Pad b", bild="pad", taste="knopf 4")
                              + ["frage links", "zeit 1500", "ende"], "--test-pad")

ok, text, fehler, werte = ergebnis(laeufe["wechsel"])
zustand = [re.sub(r" gSprache=\w", " gSprache=d", re.sub(r".*TKKGSTATE t=\d+ frame=\d+ ", "", x)) for x in text if "TKKGSTATE" in x]
zustand = [x for i, x in enumerate(zustand) if i == 0 or x != zustand[i - 1]]
with open(os.path.join(PROJEKT, "laeufe", "durchlauf-1234", "zustand.txt")) as f:
    normal = f.read().split("\n")
normal = [x for i, x in enumerate(normal) if i == 0 or x != normal[i - 1]]
zahl = sum(x.startswith("Language: ") for x in text)
pruefe(f"Durchlauf mit {zahl} Sprachwechseln endet im Abspann", ok and zahl > 10, *fehler[:5])
pruefe("Handlung bleibt gleich", zustand == normal, [(a, b) for a, b in zip(zustand, normal) if a != b][:2], len(zustand), len(normal))
falsch, zahl = saetze(text, "d")
pruefe(f"Alle {zahl} Sätze kommen in der gewählten Sprache", zahl > 50 and not falsch, falsch[:5])
nach = [x for x in text if x.startswith("Language: ") or "TKKGBEFEHL" in x]
letzter = max(i for i, x in enumerate(nach) if x.startswith("Language: e"))
pruefe("In der Geheimschrift wartet der Wechsel bis zum Verlassen",
       "[Sz28e3.Dxr" in nach[letzter - 1] and "[Sz28e3.Dxr" not in nach[letzter + 1], nach[letzter - 1:letzter + 2])
pruefe("Wer über die Flaggen wählt, wird wieder gefragt", "sprache=fragen" in werte)
for name in ("deutsch", "englisch"):
    ok, text, fehler, _ = ergebnis(laeufe[name])
    falsch, zahl = saetze(text, name[0])
    pruefe(f"Start in {name} ohne Flaggen", ok and zahl and not falsch, *fehler[:3], falsch[:3])
ok, text, fehler, werte = ergebnis(laeufe["fragen"])
pruefe("Mehrere Fragen im Spiel ein- und ausschalten", ok, *fehler[:3])
pruefe("Änderungen werden gemerkt", all(x in werte for x in ("mehrfragen=nein", "notizblock=ja", "weich=ja", "vollbild=ja", "lautstaerke=50")), werte)
ok, text, fehler, werte = ergebnis(laeufe["controller"])
pruefe("Controller öffnet die Optionen und stellt die Sprache um", ok and "Language: e" in text and not saetze(text, "d")[0], *fehler[:3])
sys.exit(0 if gut else 1)
