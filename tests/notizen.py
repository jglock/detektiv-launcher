"""Prüft den Notizblock von TKKG 1.

Aufruf: python tests/notizen.py SPIELPFAD

Fragt an jedem Ort mit jeder Figur und schaut, ob jede Notiz erreichbar ist. Der normale
Durchlauf muss mit Notizblock genauso ablaufen wie ohne. Danach öffnet er den Notizblock in
einem unsichtbaren Fenster, meldet denselben Spieler noch einmal an und dann einen neuen.
Die Bilder liegen in laeufe/notizen-*/bilder.
"""
import os
import re
import shutil
import subprocess
import sys

import durchlauf
import mehrfragen

PROJEKT = durchlauf.PROJEKT
SPIEL = os.path.abspath(sys.argv[1]) if len(sys.argv) == 2 else sys.exit(__doc__)
gut = True


def pruefe(name, ok, *mehr):
    global gut
    gut &= bool(ok)
    print("GUT   " if ok else "FEHLER", name, *([] if ok else mehr), flush=True)


def starte(name, zeilen, *mehr, daten=None, **umgebung):
    ordner = os.path.join(PROJEKT, "laeufe", "notizen-" + name)
    shutil.rmtree(ordner, ignore_errors=True)
    for unter in ("spielstand", "bilder"):
        os.makedirs(os.path.join(ordner, unter))
    skript, log = os.path.join(ordner, "skript.txt"), os.path.join(ordner, "log.txt")
    zeilen = [x.replace("PLATZ", f"{i:04}") for i, x in enumerate(zeilen)]
    with open(skript, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(durchlauf.entfalten("\n".join(zeilen))) + "\n")
    return log, subprocess.Popen(
        [durchlauf.PROGRAMM, "--game", SPIEL, "--notebook", "--data", daten or os.path.join(ordner, "spielstand"),
         "--engine-data", durchlauf.SCHRIFTEN, "--log", log, "--test-script", skript,
         "--pictures", os.path.join(ordner, "bilder"), "--seed", "1234", "--fast", *mehr], env=dict(os.environ, **umgebung))


def ergebnis(lauf):
    log, prozess = lauf
    ende = prozess.wait(durchlauf.FRIST)
    with open(log, encoding="utf-8", errors="replace") as f:
        text = f.read().splitlines()
    fehler = [x for x in text if "TKKGFEHLER" in x or x.startswith("ERROR") or "Lingo error" in x]
    return ende == 0 and not fehler, [x.split("Note: ")[1].strip() for x in text if "Note: " in x], text, fehler


def notizen(daten):
    with open(os.path.join(daten, "notizen.ini"), encoding="utf-8") as f:
        return dict(re.findall(r"\[(spieler-\w+)\]\s*notizen=(.*)", f.read()))


with open(os.path.join(PROJEKT, "src", "game", "notes-tkkg1.cpp"), encoding="utf-8") as f:
    alle = re.findall(r'^\t\{ "([\w-]+)"', f.read(), re.M)
with open(os.path.join(PROJEKT, "tests", "durchlauf.txt"), encoding="utf-8") as f:
    z = f.read().split("\n")
kurz = [x for x in z if not x.startswith("bild")]
laeufe = {"teil1": starte("teil1", mehrfragen.orte_teil1(kurz), "--more-questions", "--headless"),
          "teil2": starte("teil2", mehrfragen.orte_teil2(kurz, False), "--more-questions", "--headless"),
          "teil2-papier": starte("teil2-papier", mehrfragen.orte_teil2(kurz, True), "--more-questions", "--headless"),
          "durchlauf": starte("durchlauf", kurz, "--headless")}
gefunden = set()
for name, lauf in laeufe.items():
    ok, neu, text, fehler = ergebnis(lauf)
    pruefe(f"{name}: {len(neu)} Notizen", ok and neu and len(neu) == len(set(neu)), *fehler[:3])
    gefunden |= set(neu)
    if name == "durchlauf":
        zustand = [re.sub(r".*TKKGSTATE t=\d+ frame=\d+ ", "", x) for x in text if "TKKGSTATE" in x]
        pruefe("Handlung bleibt gleich", durchlauf.summe(zustand) == durchlauf.REFERENZ[1234][1])
        komplett = neu
pruefe(f"Alle {len(alle)} Notizen sind erreichbar", gefunden == set(alle), sorted(set(alle) - gefunden))

# Anmelden wie im Durchlauf, aber als schon bekannter Spieler
daten = os.path.join(PROJEKT, "laeufe", "notizen-durchlauf", "spielstand")
vorher = notizen(daten)
pruefe("Notizen sind gespeichert", set(next(iter(vorher.values())).split()) == set(komplett))
anfang = kurz[:kurz.index("film ausweis") + 1]
unsichtbar = {"SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}
AUF = ["taste 9", "zeit 300"]
bekannt = anfang + ["zeit 1000", "klick 6", "zeit 500", "xy 230 168", "zeit 500", "klick 7", "film sz02", "zeit 2000"]
ok, neu, _, fehler = ergebnis(starte("bekannt", bekannt + AUF + ["bild auf"] + ["taste 9", "zeit 300", "bild zu", "ende"], daten=daten, **unsichtbar))
pruefe("Bekannter Spieler behält seine Notizen", ok and notizen(daten) == vorher, *fehler[:3])
bilder = os.path.join(PROJEKT, "laeufe", "notizen-bekannt", "bilder")
pruefe("Tabulatortaste öffnet und schließt", os.path.getsize(os.path.join(bilder, "auf-fenster.png")) != os.path.getsize(os.path.join(bilder, "zu-fenster.png")))

# X öffnet, B schließt
pad = kurz[:kurz.index("frage links") + 1] + ["zeit 1500", "knopf 2", "bild auf", "knopf 1", "bild zu", "ende"]
geladen = os.path.join(PROJEKT, "laeufe", "notizen-pad-daten")
shutil.rmtree(geladen, ignore_errors=True)
os.makedirs(geladen)
ok, neu, _, fehler = ergebnis(starte("controller", pad, "--test-pad", daten=geladen, **unsichtbar))
groesse = [os.path.getsize(os.path.join(PROJEKT, "laeufe", "notizen-controller", "bilder", x + "-fenster.png")) for x in ("auf", "zu")]
pruefe("Controller öffnet und schließt", ok and neu and groesse[0] != groesse[1], *fehler[:3])

# Ein neuer Spieler: Meldung nach der Antwort, ein Klick darauf öffnet, der Knopf schließt
neuer = kurz[:kurz.index("frage links") + 1]
neuer[neuer.index("tippe TEST")] = "tippe ANNA"
ok, neu, _, fehler = ergebnis(starte("neu", neuer + ["zeit 1500", "bild meldung", "xy 560 22", "zeit 300", "bild auf", "xy 510 52", "zeit 300",
                                                       "bild zu", "karte", "geh Tim Kiosk", "ende"], daten=daten, **unsichtbar))
danach = notizen(daten)
pruefe("Neuer Spieler fängt leer an, der andere bleibt", ok and len(danach) == 2 and danach.items() >= vorher.items()
       and min(danach.values(), key=len).split() == neu, fehler[:3], danach)
sys.exit(0 if gut else 1)
