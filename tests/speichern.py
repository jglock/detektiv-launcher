"""Prüft Speichern und Laden in TKKG 5 bis 9: neuer Spieler, ein Besuch, Verlassen über EXIT, wieder da?

    python tests/speichern.py NUMMER SPIELPFAD
"""
import os
import re
import shutil
import subprocess
import sys

import durchlauf

PROJEKT = durchlauf.PROJEKT
NUMMER, SPIEL = sys.argv[1], os.path.abspath(sys.argv[2])
ORDNER = os.path.join(PROJEKT, "laeufe", f"speichern{NUMMER}")
START = "frist 600000; zeit 1500; xy 320 240; film intro_t; ab 8; klick 6; zeit 300; taste 32; film ausweis; zeit 1500; "


def spiele(name, befehle):
    d = os.path.join(ORDNER, name)
    os.makedirs(os.path.join(d, "bilder"))
    with open(os.path.join(d, "skript.txt"), "w", encoding="latin-1") as f:
        f.write("\n".join(x.strip() for x in befehle.split(";")) + "\n")
    with open(os.path.join(d, "log.txt"), "w") as log:
        ende = subprocess.run([durchlauf.PROGRAMM, "--game", SPIEL, "--data", os.path.join(ORDNER, "spielstand"), "--engine-data", durchlauf.SCHRIFTEN,
                               "--test-script", os.path.join(d, "skript.txt"), "--pictures", os.path.join(d, "bilder"), "--seed", "1234", "--fast", "--headless"],
                              stdout=log, stderr=subprocess.STDOUT, timeout=durchlauf.FRIST).returncode
    with open(os.path.join(d, "log.txt"), encoding="latin-1") as f:
        text = f.read()
    return ende, text, [x for x in text.splitlines() if "TKKGFEHLER" in x]


def zustand(text):
    return re.findall(r"mClousliste=(.*)", text)[-1]


shutil.rmtree(ORDNER, ignore_errors=True)
os.makedirs(os.path.join(ORDNER, "spielstand"))
hin = {"5": 12, "6": 13, "7": 10, "8": 10, "9": 9}[NUMMER]
# In TKKG 5 führt der erste Ort von selbst zurück zur Karte
zurueck = "" if NUMMER == "5" else "maus 320 300; zeit 200; maus 320 470; zeit 400; klicke 100; "
zurueck += "film hme; zeit 2500; "
klicks = "zeit 1000; xy 320 240; " + ("marke V1; zeit 3000; xy 320 240; " if NUMMER in "78" else "")
schluss = "klick 30; zeit 1500; bild ende; klick 112; film outro; marke Vorschau; " + klicks + "film score; zeit 60000"
ende, text, fehler = spiele("neu", START + "klicke 5; zeit 800; tippe JUPP; zeit 800; klicke 7; film sz01; film hme; zeit 2500; "
                            f"klick {hin}; film sz; zeit 30000; {zurueck}kanaele; {schluss}")
print("GUT   " if ende == 0 and not fehler else "FEHLER", "Neuer Spieler, ein Besuch, Verlassen über EXIT", ende, *fehler[:2])
vorher = zustand(text)
ende, text, fehler = spiele("wieder", START + "klicke 6; zeit 1500; bild liste; xy 225 163; zeit 1000; bild gewaehlt; klicke 7; film hme; zeit 2500; kanaele; bild karte; ende")
nachher = zustand(text) if "mClousliste" in text else None
print("GUT   " if ende == 0 and not fehler and nachher == vorher else "FEHLER", "Beim nächsten Start ist der Spieler mit seinen Hinweisen wieder da", ende, *fehler[:2], vorher, nachher)
