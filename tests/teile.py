"""Spielt TKKG 3 bis 9 unsichtbar nach tests/teilN.txt durch, auf Deutsch und Englisch,
und prüft dabei, welche Tipps gelten und was im Notizblock steht.

Aufruf: python tests/teile.py NUMMER SPIELPFAD

Die Bilder und Protokolle liegen in laeufe/teilN-*.
"""
import os
import re
import shutil
import subprocess
import sys

import durchlauf
import inhalt

PROJEKT = durchlauf.PROJEKT
NUMMER, SPIEL = (sys.argv[1], os.path.abspath(sys.argv[2])) if len(sys.argv) == 3 else sys.exit(__doc__)
gut = True


def pruefe(name, ok, *mehr):
    global gut
    gut &= bool(ok)
    print("GUT   " if ok else "FEHLER", name, *([] if ok else mehr), flush=True)


def starte(name, text, *mehr):
    ordner = os.path.join(PROJEKT, "laeufe", f"teil{NUMMER}-{name}")
    shutil.rmtree(ordner, ignore_errors=True)
    for unter in ("spielstand", "bilder"):
        os.makedirs(os.path.join(ordner, unter))
    skript = os.path.join(ordner, "skript.txt")
    zeilen = [y.strip() for x in text.splitlines() if not x.startswith("#") for y in x.split(";") if y.strip()]
    with open(skript, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(zeilen) + "\n")
    umgebung = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    if os.name == "nt":
        umgebung["PATH"] = os.environ.get("UCRT64", r"C:\Repo\msys64\ucrt64\bin") + os.pathsep + umgebung["PATH"]
    return ordner, subprocess.Popen(
        [durchlauf.PROGRAMM, "--game", SPIEL, "--data", os.path.join(ordner, "spielstand"), "--engine-data", durchlauf.SCHRIFTEN,
         "--log", os.path.join(ordner, "log.txt"), "--test-script", skript, "--pictures", os.path.join(ordner, "bilder"),
         "--seed", "1234", "--fast", "--headless", *mehr], env=umgebung)


def ergebnis(lauf):
    ordner, prozess = lauf
    ende = prozess.wait(durchlauf.FRIST)
    with open(os.path.join(ordner, "log.txt"), encoding="utf-8", errors="replace") as f:
        text = f.read().splitlines()
    fehler = [x for x in text if "TKKGFEHLER" in x or x.startswith("ERROR") or "Lingo error" in x]
    return ende == 0 and not fehler, text, fehler[:3] + [f"Ende {ende}"]


def zustaende(text):
    return [re.sub(r".*TKKGSTATE t=\d+ frame=\d+ ", "", x) for x in text if "TKKGSTATE" in x]


with open(os.path.join(PROJEKT, "tests", f"teil{NUMMER}.txt"), encoding="utf-8") as f:
    weg = f.read()
def englisch(weg):
    """Die englischen Sätze dauern oft länger, das Finale von TKKG 4 hat eine Uhr."""
    anfang, uhr, ende = weg.partition("klicke 28; film sz80")
    if NUMMER == "4":
        anfang = re.sub(r"zeit (\d{4,})", lambda m: f"zeit {int(m[1]) * 3 // 2}", anfang)
    if NUMMER == "9":  # die Telefontasten des Zahlenschlosses stehen für ein anderes Wort
        vier = "klick 53; zeit 2500; " * 4
        assert vier in anfang
        anfang = anfang.replace(vier + "klick 54; zeit 2500; ", "klick 54; zeit 2500; " + vier.replace("53", "55"))
    return (anfang + uhr + ende).replace("ab 8; klick 6", "ab 15")


laeufe = {"Deutsch": starte("deutsch", weg), "Englisch": starte("englisch", englisch(weg), "--language", "e")}
for name, lauf in laeufe.items():
    ok, text, fehler = ergebnis(lauf)
    z = zustaende(text)
    pruefe(f"{name}: vom Start bis zum Abspann, das Spiel beendet sich selbst", ok and z[-1].upper().startswith("MOVIE=SCORE"), fehler, z[-1][:200])
    pruefe(f"{name}: der Fall ist gelöst", "gPhase=3" in z[-1] or "mLevel=3" in z[-1] and any("movie=outro" in x.lower() for x in z), z[-1][:200])
    inhalt.pruefe_alles(pruefe, name, NUMMER, lauf[0], text)
sys.exit(not gut)
