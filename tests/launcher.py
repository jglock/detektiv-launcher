"""Prüft den Launcher unsichtbar: CD wählen, Fehler erkennen, Einstellungen merken, Spiel starten.

Aufruf: python tests/launcher.py CD-ABBILD [ORDNER ODER CD-ABBILD VON TKKG 2]
"""
import os
import re
import shutil
import subprocess
import sys

import durchlauf

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZIEL = os.path.join(WURZEL, "laeufe", "launcher-test")
# Mitte der Knöpfe, erst im Hauptfenster, dann im Fenster der Optionen
SPIELEN, OPTIONEN = "544,144", "112,386"
TEIL1, TEIL2 = "58,91", "128,91"
SPRACHE, GRAFIK, AUDIO, CONTROLS, UPDATES, SCHLIESSEN = "184,38", "268,38", "349,38", "436,38", "530,38", "500,382"
FRAGEN, NOTIZBLOCK, VOLLBILD, WEICH, LAUT, SUCHEN = "200,96", "200,160", "200,96", "200,160", "306,96", "200,96"
TASTEN = ["Down", "Down", "Down", "Return"]  # öffnet die Optionen
PAD = ["Pad dpdown", "Pad dpdown", "Pad dpdown", "Pad a"]
fehler = 0


def lauf(eingaben, *mehr, **werte):
    umgebung = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", **werte)
    log = os.path.join(ZIEL, "log.txt")
    ende = subprocess.run([durchlauf.PROGRAMM, "--data", os.path.join(ZIEL, "daten"),
                           "--engine-data", durchlauf.SCHRIFTEN, "--log", log,
                           "--launcher-input", "|".join(eingaben), *mehr], env=umgebung, timeout=60).returncode
    with open(log, encoding="utf-8", errors="replace") as datei:
        text = datei.read()
    return ende, 2 if "Starting v602 Director game" in text else "Starting v501 Director game" in text


def einstellungen():
    try:
        with open(os.path.join(ZIEL, "daten", "einstellungen.ini"), encoding="utf-8") as datei:
            return datei.read()
    except FileNotFoundError:
        return ""


def pruefe(name, gut, *mehr):
    global fehler
    fehler += not gut
    print("GUT   " if gut else "FEHLER", name, *([] if gut else mehr))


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
lauf([OPTIONEN, GRAFIK, VOLLBILD])
pruefe("Vollbild wird gemerkt", "vollbild=ja" in einstellungen())
lauf(TASTEN + ["Right", "Right", "Down", "Space"])
pruefe("Vollbild mit der Tastatur wieder aus", "vollbild=nein" in einstellungen())
lauf([OPTIONEN, FRAGEN])
pruefe("Mehrere Fragen werden gemerkt", "mehrfragen=ja" in einstellungen())
lauf(TASTEN + ["Down", "Space"])
pruefe("Mehrere Fragen mit der Tastatur wieder aus", "mehrfragen=nein" in einstellungen())
lauf([OPTIONEN, NOTIZBLOCK])
pruefe("Notizblock wird gemerkt", "notizblock=ja" in einstellungen())
lauf(PAD + ["Pad dpdown", "Pad dpdown", "Pad a"])
pruefe("Notizblock mit dem Controller wieder aus", "notizblock=nein" in einstellungen())
lauf([OPTIONEN, GRAFIK, WEICH, AUDIO, LAUT])
pruefe("Weiches Bild wird gemerkt", "weich=ja" in einstellungen())
pruefe("Lautstärke mit der Maus", "lautstaerke=50" in einstellungen())
lauf(TASTEN + ["PageDown", "PageDown", "PageDown", "Down", "Left", "Left", "Down"])
pruefe("Lautstärke mit der Tastatur", "lautstaerke=40" in einstellungen())
lauf(PAD + ["Pad dpdown", "Pad a"])
pruefe("Mehrere Fragen mit dem Controller an", "mehrfragen=ja" in einstellungen())
lauf(PAD + ["Pad rightshoulder", "Pad dpright", "Pad dpright", "Pad dpdown", "Pad dpright", "Pad dpdown"])
pruefe("Lautstärke mit dem Controller", "lautstaerke=45" in einstellungen())
lauf([OPTIONEN, SPRACHE, "200,128"])
pruefe("Sprache wird gemerkt", "sprache=englisch" in einstellungen())
lauf(TASTEN + ["Right", "Down", "Down", "Down", "Space"])
pruefe("Sprache wieder beim Start wählen", "sprache=fragen" in einstellungen())
lauf([OPTIONEN, UPDATES, SUCHEN])
pruefe("Update-Suche lässt sich abschalten", "suchen=nein" in einstellungen())
lauf(TASTEN + ["Left", "Down", "Space"])
pruefe("Update-Suche mit der Tastatur wieder an", "suchen=ja" in einstellungen())
KLEINER, GROESSER = "186,128", "472,128"


def fenster(bildschirm, *eingaben):
    """Größe des Spielfensters, wenn das Spiel auf diesem Bildschirm startet"""
    lauf([OPTIONEN, GRAFIK, *eingaben, SCHLIESSEN, SPIELEN], *spiel, "--test-screen", bildschirm)
    with open(os.path.join(ZIEL, "log.txt"), encoding="utf-8", errors="replace") as datei:
        treffer = re.search(r"Window: (\d+) x (\d+)", datei.read())
    return treffer and (int(treffer[1]), int(treffer[2]))


# Bildschirm: automatische und größte Höhe. Taskleiste und Titelzeile gehen ab, mit der Skalierung mehr.
for bildschirm, automatisch, groesste in (("1920x1080", 960, 996), ("1366x768", 600, 684), ("1280x800@1.25", 600, 696), ("2560x1600@1.5", 1440, 1476),
                                          ("2560x1440", 1200, 1356), ("3840x2160@1.5", 1920, 2040), ("3440x1440", 1200, 1356), ("1080x1920", 600, 792)):
    breite = int(bildschirm.split("x")[0]) - 20
    erwartet = [(max(h * 4 // 3, min(breite, h * 16 // 9)), h) for h in (automatisch, groesste)]
    gefunden = [fenster(bildschirm, *[KLEINER] * 15), fenster(bildschirm, *[GROESSER] * 15)]
    pruefe(f"Passende Fenstergrößen auf {bildschirm}", gefunden == erwartet, gefunden, erwartet)
fenster("1920x1080", *[KLEINER] * 15)
pruefe("Automatische Größe wird gemerkt", "fenster=automatisch" in einstellungen())
pruefe("Feste Größe", fenster("1920x1080", *[GROESSER] * 3) == (1280, 720) and "fenster=720" in einstellungen())
pruefe("Zu groß für einen kleineren Bildschirm", fenster("1024x768") == (1004, 684) and "fenster=720" in einstellungen())
pruefe("Von dort geht es mit den Größen weiter, die passen", fenster("1024x768", KLEINER)[1] == 600)
pruefe("Mit der Tastatur", lauf(TASTEN + ["Right", "Right", "Down", "Down", "Down", "Space"], "--test-screen", "1920x1080") and "fenster=720" in einstellungen())
lauf([OPTIONEN, GRAFIK, VOLLBILD, GROESSER], "--test-screen", "2560x1600", "--launcher-picture", os.path.join(ZIEL, "vollbild.png"))
pruefe("Im Vollbild gibt es keine Fenstergröße", "fenster=720" in einstellungen())
lauf([OPTIONEN, GRAFIK, VOLLBILD, *[KLEINER] * 15])
vorher = einstellungen()
lauf(["300,220", WEICH, "306,220", GRAFIK, AUDIO])
pruefe("Ohne offene Optionen ändert ein Klick nichts", einstellungen() == vorher)
pruefe("Bei offenen Optionen startet kein Spiel", lauf([OPTIONEN, SPIELEN], *spiel) == (0, False))
pruefe("Schließen führt zurück", lauf([OPTIONEN, SCHLIESSEN, SPIELEN], *spiel) == (0, True))
pruefe("Escape schließt nur die Optionen", lauf([OPTIONEN, "Escape", SPIELEN], *spiel) == (0, True))
pruefe("B schließt nur die Optionen", lauf(PAD + ["Pad b", SPIELEN], *spiel) == (0, True))
pruefe("Nur ein Fenster auf dem Steam Deck", lauf([OPTIONEN, "162,58", "Escape", SPIELEN], *spiel, SteamGamepadUI="1") == (0, True))
bilder = {"hauptfenster": [], "enhancements": [OPTIONEN], "sprache": [OPTIONEN, SPRACHE], "grafik": [OPTIONEN, GRAFIK], "audio": [OPTIONEN, AUDIO],
          "controls": [OPTIONEN, CONTROLS], "updates": [OPTIONEN, UPDATES], "tastatur": TASTEN + ["Down"]}
for name, eingaben in bilder.items():
    lauf(eingaben, "--launcher-picture", os.path.join(ZIEL, name + ".png"))
lauf([OPTIONEN], "--launcher-picture", os.path.join(ZIEL, "steamdeck.png"), SteamGamepadUI="1")
pruefe("Bilder aller Reiter in " + ZIEL, all(os.path.exists(os.path.join(ZIEL, name + ".png")) for name in [*bilder, "steamdeck"]))
pruefe("Controller startet das Spiel, B beendet nichts", lauf(["Pad b", "Pad a"], *spiel) == (0, True))
pruefe("Escape beendet", lauf(["Escape", "Return"], *spiel) == (0, False))
if len(sys.argv) > 2:
    zwei = os.path.abspath(sys.argv[2])
    pruefe("Ohne CD von TKKG 2 startet nichts", lauf([TEIL2, SPIELEN], *spiel) == (0, False))
    pruefe("Der gewählte Teil wird gemerkt", "spiel=tkkg2" in einstellungen() and lauf([SPIELEN], *spiel) == (0, False))
    lauf([TEIL1, "=" + zwei, OPTIONEN, SPRACHE, "200,128"])
    teil1, teil2 = (re.search(r"\[%s\][^\[]*" % x, einstellungen())[0] for x in ("tkkg1", "tkkg2"))
    pruefe("Die CD von TKKG 2 wird erkannt und eigens gemerkt", zwei in teil2 and umlaut in teil1)
    pruefe("Die Sprache gilt nur für diesen Teil", "sprache=englisch" in teil2 and "sprache=fragen" in teil1)
    pruefe("Mehrere Fragen gelten für alle Teile", "mehrfragen=ja" in teil1 and "mehrfragen" not in teil2)
    lauf([OPTIONEN, FRAGEN])
    pruefe("Mehrere Fragen lassen sich bei TKKG 2 abschalten", "mehrfragen=nein" in einstellungen())
    pruefe("TKKG 2 startet beim nächsten Mal sofort", lauf(["Return"], *spiel) == (0, 2))
    pruefe("Zurück zu TKKG 1 mit der Tastatur", lauf(["Up"] * 9 + ["Return"] + ["Down"] * 9 + ["Return"], *spiel) == (0, True))
os.remove(umlaut)
pruefe("Verschwundenes Abbild startet nicht", lauf(["Return", SPIELEN], *spiel) == (0, False))
os.remove(kaputt)
sys.exit(1 if fehler else 0)
