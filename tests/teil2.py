"""Spielt TKKG 2 unsichtbar nach der Komplettlösung vom Start bis zum Abspann, auf Deutsch und Englisch.

Aufruf: python tests/teil2.py SPIELPFAD

Prüft außerdem Speichern und Laden, die Sprachwahl in den Optionen und dass Notizblock und Tipps,
die zu TKKG 1 gehören, hier nicht auftauchen. Die Bilder liegen in laeufe/teil2-*/bilder.
"""
import os
import re
import shutil
import subprocess
import sys

import durchlauf

PROJEKT = durchlauf.PROJEKT
SPIEL = os.path.abspath(sys.argv[1]) if len(sys.argv) == 2 else sys.exit(__doc__)
PERSON = {"Tim": ("591 111", "t"), "Karl": ("589 192", "k"), "Kloesschen": ("590 279", "w"), "Gaby": ("590 362", "g")}
ORT = {"Kiosk": 20, "Villa": 21, "Fabrik": 22, "Apotheke": 23, "Zimmer": 24, "Golfplatz": 25, "Burg": 26}
STUFEN = ("#S1", "#S2", "#S3", "#E1", "#E2", "#F1", "#F2", "#F3", "#F4", "#I1", "#C3", "#K1", "#G1", "#BB")
gut = True


def pruefe(name, ok, *mehr):
    global gut
    gut &= bool(ok)
    print("GUT   " if ok else "FEHLER", name, *([] if ok else mehr), flush=True)


def entfalten(text):
    """Wie in durchlauf.py, aber mit den Knöpfen von TKKG 2"""
    aus = []
    for zeile in re.split(r"[;\n]", text):
        zeile = zeile.split("#")[0].strip()
        wort = zeile.split()
        if not wort:
            continue
        if wort[0] == "geh":
            stelle, kuerzel = PERSON[wort[1]]
            aus += ["film hme", "marke Plan", "zeit 600", f"xy {stelle}", f"status gPerson={kuerzel}",
                    f"klick {ORT[wort[2]]}", "film sz", "zeit 1000"]
        elif wort[0] == "frage":
            knopf = {"links": 101, "rechts": 102}[wort[1]]
            aus += [f"zeige {knopf}", f"klick {knopf} Finger"]
        elif wort[0] == "karte":
            aus += ["zeit 300", "maus 320 465", "klick 110 Finger", "film hme"]
        elif wort[0] == "film" and wort[1] != "hme":
            aus += [zeile, "zeit 1200"]
        else:
            aus.append(zeile)
    return aus


def starte(name, text, *mehr, daten=None, fenster=False):
    ordner = os.path.join(PROJEKT, "laeufe", "teil2-" + name)
    shutil.rmtree(ordner, ignore_errors=True)
    for unter in ("spielstand", "bilder"):
        os.makedirs(os.path.join(ordner, unter))
    skript = os.path.join(ordner, "skript.txt")
    with open(skript, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(entfalten(text)) + "\n")
    umgebung = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    if os.name == "nt":
        umgebung["PATH"] = os.environ.get("UCRT64", r"C:\Repo\msys64\ucrt64\bin") + os.pathsep + umgebung["PATH"]
    return ordner, subprocess.Popen(
        [durchlauf.PROGRAMM, "--game", SPIEL, "--data", daten or os.path.join(ordner, "spielstand"), "--engine-data", durchlauf.SCHRIFTEN,
         "--log", os.path.join(ordner, "log.txt"), "--test-script", skript, "--pictures", os.path.join(ordner, "bilder"),
         "--seed", "1234", "--fast", *([] if fenster else ["--headless"]), *mehr], env=umgebung)


def ergebnis(lauf):
    ordner, prozess = lauf
    ende = prozess.wait(durchlauf.FRIST)
    with open(os.path.join(ordner, "log.txt"), encoding="utf-8", errors="replace") as f:
        text = f.read().splitlines()
    fehler = [x for x in text if "TKKGFEHLER" in x or x.startswith("ERROR") or "Lingo error" in x]
    return ende == 0 and not fehler, text, fehler[:3] + [f"Ende {ende}"]


def saetze(text):
    """Die Sprachen der abgespielten Sätze in ihrer Reihenfolge"""
    return [m[1].lower() for m in (re.search(r"TKKGTON .*_TON.([de])\w+\.aif", x, re.I) for x in text) if m]


def zustaende(text):
    zustand = [re.sub(r" gSprache=\w?", "", re.sub(r".*TKKGSTATE t=\d+ frame=\d+ ", "", x)) for x in text if "TKKGSTATE" in x]
    return [x for i, x in enumerate(zustand) if i == 0 or x != zustand[i - 1]]


with open(os.path.join(PROJEKT, "tests", "teil2.txt"), encoding="utf-8") as f:
    weg = f.read()
start = weg[:weg.index("# Apotheke")]
labor = weg[weg.index("# Fabrik mit Tim"):weg.index("geh Karl Fabrik")]
raus = "film hme; zeit 1000; klick 5; zeit 500; klick 43; zeit 500; klick 5; zeit 500; klick 42; film outro; ab 39; zeit 1000; xy 320 240; zeit 60000"
wieder = start[:start.index("klick 5")] + "klick 6; zeit 500; bild ausweis; xy 260 166; zeit 500; klick 7; "


def optionen(knopf):
    return f"optionen - 66,38|{knopf}|500,382\ntaste 27\nzeit 1500\n"


ohne_flaggen = start.replace("ab 8; klick 6", "ab 15")
laeufe = {
    "deutsch": starte("deutsch", weg),
    "englisch": starte("englisch", weg.replace("ab 8; klick 6", "ab 15"), "--language", "e"),
    "speichern": starte("speichern", start + labor + raus),
    "sprache": starte("sprache", start + "zeit 1500\noptionen optionen 66,38\ntaste 27\nzeit 500\n" + optionen("200,128") + "bild karte\ngeh Tim Apotheke\n"
                      + optionen("200,96") + "klick 5; frage links; karte; zeit 1500; bild danach; geh Tim Apotheke; klick 5; frage rechts; "
                      "taste 9; zeit 300; bild tasten; ende", "--notebook", "--more-questions", "--borders", "dark", fenster=True)}

ok, text, fehler = ergebnis(laeufe["deutsch"])
deutsch = zustaende(text)
pruefe("Vom Start bis zum Abspann, das Spiel beendet sich selbst", ok and deutsch[-1].startswith("movie=SCORE"), fehler)
pruefe("Der Fall ist gelöst", all(x in deutsch[-1] for x in STUFEN) and "gPhase=3" in deutsch[-1], deutsch[-1])
pruefe("Alle Sätze sind deutsch", set(saetze(text)) == {"d"})
ok, text, fehler = ergebnis(laeufe["englisch"])
englisch = zustaende(text)
pruefe("Auf Englisch bis zum Abspann, ohne die Seite mit den Flaggen", ok, fehler)
pruefe("Alle Sätze sind englisch", set(saetze(text)) == {"e"})
pruefe("Die Handlung ist dieselbe", englisch == deutsch, next((x for x in zip(deutsch, englisch) if x[0] != x[1]), ""))
ok, text, fehler = ergebnis(laeufe["speichern"])
vorher = zustaende(text)[-1]
pruefe("Verlassen über die Tür, erst Nein, dann Ja", ok and "movie=SCORE" in vorher, fehler)

daten = os.path.join(laeufe["speichern"][0], "spielstand")
weiter = starte("laden", wieder + "film sz01; zeit 1000; klicke 105; film hme; zeit 500; klick 6; film kiste; zeit 1000; bild kiste; ende", daten=daten)
schluss = starte("laden-schluss", wieder + "film sz04; zeit 1000; bild plan; ende", daten=os.path.join(laeufe["deutsch"][0], "spielstand"))
ok, text, fehler = ergebnis(weiter)
stufe = re.search(r"mLevel1=.*", vorher)[0]
pruefe("Der Spielstand ist beim nächsten Start da", ok and "#S2" in stufe and stufe in zustaende(text)[-1], fehler, vorher)
ok, text, fehler = ergebnis(schluss)
pruefe("Auch der Spielstand vom Ende lässt sich laden", ok, fehler)

ok, text, fehler = ergebnis(laeufe["sprache"])
folge = "".join(saetze(text))
pruefe("Sprache in den Optionen, bei einem Besuch erst danach", ok and re.fullmatch("d+e+d+", folge), fehler, folge)
pruefe("Kein Notizblock und keine Tipps von TKKG 1", not os.path.exists(os.path.join(laeufe["sprache"][0], "spielstand", "notizen.ini"))
       and not any("TKKGTIPP" in x for x in text))
sys.exit(not gut)
