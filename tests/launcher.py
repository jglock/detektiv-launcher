"""Prüft den Launcher unsichtbar: CD wählen, Fehler erkennen, Einstellungen merken, Spiel starten.

Aufruf: python tests/launcher.py CD-ABBILD
"""
import os
import shutil
import subprocess
import sys

import durchlauf

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZIEL = os.path.join(WURZEL, "laeufe", "launcher-test")
SPIELEN, FRAGEN, VOLLBILD, WEICH, LAUT = "544,144", "200,310", "60,388", "200,388", "530,388"  # Mitte der Knöpfe
fehler = 0


def lauf(eingaben, *mehr):
    umgebung = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    log = os.path.join(ZIEL, "log.txt")
    ende = subprocess.run([durchlauf.PROGRAMM, "--data", os.path.join(ZIEL, "daten"),
                           "--engine-data", durchlauf.SCHRIFTEN, "--log", log,
                           "--launcher-input", "|".join(eingaben), *mehr], env=umgebung, timeout=60).returncode
    with open(log, encoding="utf-8", errors="replace") as datei:
        return ende, "Starting v501 Director game" in datei.read()


def einstellungen():
    try:
        with open(os.path.join(ZIEL, "daten", "einstellungen.ini"), encoding="utf-8") as datei:
            return datei.read()
    except FileNotFoundError:
        return ""


def pruefe(name, gut):
    global fehler
    fehler += not gut
    print("GUT   " if gut else "FEHLER", name)


abbild = os.path.abspath(sys.argv[1])
if os.path.exists(ZIEL):
    shutil.rmtree(ZIEL)
os.makedirs(ZIEL)
skript = os.path.join(ZIEL, "skript.txt")
with open(skript, "w") as datei:
    datei.write("zeit 500\nende\n")
spiel = ["--test-script", skript, "--fast"]
kaputt = os.path.join(ZIEL, "halb.iso")
with open(abbild, "rb") as quelle, open(kaputt, "wb") as ziel:
    ziel.write(quelle.read(20000000))
umlaut = os.path.join(ZIEL, "TKKG für Übung" + os.path.splitext(abbild)[1])
os.link(abbild, umlaut)

pruefe("Ohne CD startet nichts", lauf([SPIELEN, "Return"], *spiel) == (0, False))
pruefe("Unvollständiges Abbild startet nicht", lauf(["=" + kaputt, SPIELEN], *spiel) == (0, False))
pruefe("Unvollständiges Abbild wird nicht gemerkt", kaputt not in einstellungen())
pruefe("Abbild wählen und mit der Maus starten", lauf(["=" + umlaut, SPIELEN], *spiel) == (0, True))
pruefe("Abbild wird gemerkt", umlaut in einstellungen())
pruefe("Nächster Start nur mit der Eingabetaste", lauf(["Return"], *spiel) == (0, True))
lauf([VOLLBILD])
pruefe("Vollbild wird gemerkt", "vollbild=ja" in einstellungen())
lauf(["Down", "Down", "Down", "Down", "Space"])
pruefe("Vollbild mit der Tastatur wieder aus", "vollbild=nein" in einstellungen())
lauf([FRAGEN])
pruefe("Mehrere Fragen werden gemerkt", "mehrfragen=ja" in einstellungen())
lauf(["Down", "Down", "Down", "Space"])
pruefe("Mehrere Fragen mit der Tastatur wieder aus", "mehrfragen=nein" in einstellungen())
lauf([WEICH, LAUT])
pruefe("Weiches Bild wird gemerkt", "weich=ja" in einstellungen())
pruefe("Lautstärke mit der Maus", "lautstaerke=50" in einstellungen())
lauf(["Up", "Up", "Up", "Left", "Left", "Down"])
pruefe("Lautstärke mit der Tastatur", "lautstaerke=40" in einstellungen())
lauf(["Pad dpdown", "Pad dpdown", "Pad dpdown", "Pad a"])
pruefe("Mehrere Fragen mit dem Controller an", "mehrfragen=ja" in einstellungen())
lauf(["Pad dpup", "Pad dpup", "Pad dpup", "Pad dpright", "Pad dpdown"])
pruefe("Lautstärke mit dem Controller", "lautstaerke=45" in einstellungen())
pruefe("Controller startet das Spiel, B beendet nichts", lauf(["Pad b", "Pad a"], *spiel) == (0, True))
pruefe("Escape beendet", lauf(["Escape", "Return"], *spiel) == (0, False))
os.remove(umlaut)
pruefe("Verschwundenes Abbild startet nicht", lauf(["Return", SPIELEN], *spiel) == (0, False))
os.remove(kaputt)
sys.exit(1 if fehler else 0)
