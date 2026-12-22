#!/usr/bin/env python3
"""Spielt die Wege, die der Durchlauf auslässt: Zeit abgelaufen, falsches Gleis, zweiter Versuch.

Aufruf: python tests/wege.py SPIELPFAD
"""
import os
import shutil
import subprocess
import sys

import durchlauf

PROJEKT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FINALE = ["film sz29", "frist 400000", "film sz32", "film sz33", "film outro", "bild outro", "ende"]


def wege():
    with open(os.path.join(PROJEKT, "tests", "durchlauf.txt"), encoding="utf-8") as f:
        z = [x for x in f.read().split("\n") if not x.startswith("bild")]
    hotel, scheibe = z.index("geh - Hotel"), z.index("film sz28")
    geloest, beute = z.index("status #Dechiffriert"), z.index("status #Beute")
    passwort = z.index("marke Passwort")
    # Beim zweiten Versuch ist der Geheimtext schon gelöst
    teil3 = z[hotel:scheibe + 1] + z[geloest + 1:beute + 1]
    # Der Weg vom Laden bis an den Computer
    laden = max(i for i in range(passwort) if z[i] == "geh Gaby Laeden")
    computer = max(i for i in range(passwort) if z[i] == "frage links")
    zum_gleis = ["marke SchliessC", "klick 15", "marke HalleC"]
    nochmal = teil3 + zum_gleis + ["klick 7", "marke 3C", "klick 4"] + FINALE
    return {
        "bahnhof-zeit": z[:beute + 1] + ["frist 200000", "zeit 135000", "klick 41", "film hme", "frist 90000"] + nochmal,
        "falsches-gleis": z[:beute + 1] + zum_gleis + ["klick 7", "zeit 20000", "bild gleis", "kanaele", "status", "ende"],
        "computer-zeit": z[:passwort + 1] + ["frist 200000", "zeit 70000", "bild ertappt", "film hme", "bild karte"]
                         # Die Frage nach dem Computer kommt erst wieder, wenn auch die rechte gestellt ist
                         + z[laden:computer] + ["frage rechts", "karte"]
                         + z[laden:z.index("status gPhase=3") + 1] + ["ende"],
    }


def starten(name, zeilen, spiel):
    ordner = os.path.join(PROJEKT, "laeufe", "wege-" + name)
    shutil.rmtree(ordner, ignore_errors=True)
    for unter in ("spielstand", "bilder"):
        os.makedirs(os.path.join(ordner, unter))
    skript = os.path.join(ordner, "skript.txt")
    with open(skript, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(durchlauf.entfalten("\n".join(zeilen))) + "\n")
    log = os.path.join(ordner, "log.txt")
    return log, subprocess.Popen([
        durchlauf.PROGRAMM, "--game", spiel,
        "--data", os.path.join(ordner, "spielstand"), "--engine-data", durchlauf.SCHRIFTEN,
        "--log", log, "--test-script", skript, "--pictures", os.path.join(ordner, "bilder"),
        "--seed", "1234", "--fast", "--headless"])


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    laeufe = {n: starten(n, z, os.path.abspath(sys.argv[1])) for n, z in wege().items()}
    gut = True
    for name, (log, prozess) in laeufe.items():
        ende = prozess.wait(300)
        with open(log, encoding="utf-8", errors="replace") as f:
            text = f.read().splitlines()
        fehler = [x for x in text if "TKKGFEHLER" in x or x.startswith("ERROR")]
        fertig = any(x.startswith("TKKGBEFEHL") and ": ende" in x for x in text)
        ok = ende == 0 and fertig and not fehler
        gut &= ok
        print("GUT   " if ok else "FEHLER", name, *fehler[:3])
    sys.exit(0 if gut else 1)


if __name__ == "__main__":
    main()
