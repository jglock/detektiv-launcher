"""Schreibt den Mitgliedsnamen mit der Tastatur im Bild, bedient von einem nachgebauten Controller.

    python tests/tastatur.py [SPIELORDNER]

Geprüft werden Auswählen, Tippen, Löschen, Groß und Klein, der Klick auf eine Taste
und dass "Fertig" nichts im Spiel anklickt. Bilder liegen danach in laeufe/tastatur/bilder.
"""
import os
import re
import shutil
import subprocess
import sys

from durchlauf import PROGRAMM, PROJEKT, SCHRIFTEN

A, B, Y, RB, HOCH, RUNTER, LINKS, RECHTS = 0, 1, 3, 10, 11, 12, 13, 14


def knoepfe(*nummern):
    return [f"knopf {n}" for n in nummern]


SKRIPT = """film intro.dxr
frist 90000
zeit 1000
xy 320 240
film intro_t
ab 10
klick 6
film ausweis
zeit 1000
klick 5
zeit 500""".split("\n")
SKRIPT += knoepfe(Y) + ["bild offen"]
SKRIPT += knoepfe(A, RECHTS, A)  # Qw, nach dem ersten Buchstaben klein
SKRIPT += knoepfe(B, B, B)  # alles weg, einmal zu viel
SKRIPT += knoepfe(RUNTER, LINKS, LINKS, A)  # über den Rand auf "Groß"
SKRIPT += knoepfe(RECHTS, A)  # A
SKRIPT += ["maus 164 106"] + knoepfe(RB)  # Klick auf das D
SKRIPT += ["kanaele", "bild getippt"]
SKRIPT += knoepfe(RUNTER, *[RECHTS] * 6, A)  # Fertig
SKRIPT += ["bild zu", "zeit 300", "kanaele", "ende"]


def main():
    angaben = [a for a in sys.argv[1:] if not a.startswith("--")]
    spiel = angaben[0] if angaben else os.environ["TKKG_SPIEL"]
    ordner = os.path.join(PROJEKT, "laeufe", "tastatur")
    if os.path.exists(ordner):
        shutil.rmtree(ordner)
    os.makedirs(os.path.join(ordner, "spielstaende"))
    os.makedirs(os.path.join(ordner, "bilder"))
    skript = os.path.join(ordner, "skript.txt")
    with open(skript, "w", encoding="utf-8") as f:
        f.write("\n".join(SKRIPT) + "\n")
    umgebung = dict(os.environ)
    if os.name == "nt":
        umgebung["PATH"] = os.environ.get("UCRT64", r"C:\Repo\msys64\ucrt64\bin") + os.pathsep + umgebung["PATH"]
    ende = subprocess.run(
        [PROGRAMM, "--game", spiel, "--data", os.path.join(ordner, "spielstaende"), "--engine-data", SCHRIFTEN,
         "--log", os.path.join(ordner, "log.txt"), "--test-script", skript, "--test-pad",
         "--pictures", os.path.join(ordner, "bilder"), "--seed", "1", "--fast"],
        env=umgebung, stdin=subprocess.DEVNULL, cwd=ordner, timeout=120).returncode
    with open(os.path.join(ordner, "log.txt"), errors="replace") as f:
        log = f.read()
    texte = re.findall(r"TKKGTEXT 15 text='([^']*)'", log)
    gut = ende == 0 and "TKKGFEHLER" not in log and texte == ["Ad", "Ad"]
    print("OK" if gut else "FEHLER", f"Ende {ende}, Name {texte}")
    return gut


if __name__ == "__main__":
    sys.exit(0 if main() else 1)
