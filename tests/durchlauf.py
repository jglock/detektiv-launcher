"""Spielt TKKG 1 per Skript vom Start bis zum Abspann und vergleicht mit der Referenz.

    python tests/durchlauf.py [SPIELORDNER] [--fenster | --controller]

Ohne Angabe wird der Ordner aus der Umgebungsvariable TKKG_SPIEL genommen. Die
Ergebnisse liegen danach in laeufe/. Mit --fenster laufen Bild und Eingaben
durch echte Fenster statt nur im Speicher. Mit --controller bewegt dazu ein
nachgebauter Controller den Zeiger und klickt. Auf dem Weg streift er andere Orte
der Karte, und das Spiel merkt sich den letzten, deshalb zählt der Ort dort nicht. Die Referenz stammt aus ScummVM: Alle
Spielstandswerte müssen in derselben Reihenfolge durchlaufen werden und alle
Zufallszahlen gleich sein.
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time

PROJEKT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# TKKG_PROGRAMM prüft ein anderes Programm, zum Beispiel das fertige Paket ohne Schriftordner
PROGRAMM = os.environ.get("TKKG_PROGRAMM") or os.path.join(PROJEKT, "build", "detektiv-launcher" + (".exe" if os.name == "nt" else ""))
SCHRIFTEN = os.path.join(os.path.dirname(PROGRAMM) if "TKKG_PROGRAMM" in os.environ else PROJEKT, "engine-data")
# Ein angeschlossener Controller darf nicht mitspielen, nur der nachgebaute ohne Herstellernummer
os.environ["SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT"] = "0x0000/0x0000"
FRIST = int(os.environ.get("TKKG_FRIST", 300))  # Sekunden, ohne Grafikkarte dauert --fenster länger
ENGLISCH = "--englisch" in sys.argv
CONTROLLER = "--controller" in sys.argv
ZUSATZ = ["--test-pad"] if CONTROLLER else [] if "--fenster" in sys.argv else ["--headless"]

# Startzahl für den Zufall: (Szenenwechsel, Prüfsumme Zustand, Prüfsumme Zufall)
REFERENZ = {
    1234: (182, "8ef7e6ef", "6e3e5c21"),
    77: (182, "8ef7e6ef", "52cfd7e2"),
}
# Dieselbe Handlung ohne den Ort, den der Zeiger auf der Karte berührt
REFERENZ_CONTROLLER = {zahl: (160, "218e98c7", zufall) for zahl, (_, _, zufall) in REFERENZ.items()}

PERSON = {"Tim": (6, "t"), "Karl": (7, "k"), "Kloesschen": (8, "w"), "Gaby": (9, "g")}
ORT = {"Kiosk": 21, "Peter": 22, "Oma": 23, "Schule": 24, "Bootshaus": 25,
       "Laeden": 26, "Sauerlich": 27, "Hotel": 28, "Bahnhof": 29}


def entfalten(text):
    """Übersetzt die Kurzbefehle in einzelne Schritte: geh PERSON|- ORT, frage links|rechts, karte"""
    aus = []
    for zeile in re.split(r"[;\n]", text):
        zeile = zeile.split("#")[0].strip()
        wort = zeile.split()
        if not wort:
            continue
        if wort[0] == "geh":
            aus += ["film hme", "marke Plan" + ("3" if wort[1] == "-" else "")]
            if wort[1] != "-":
                knopf, kuerzel = PERSON[wort[1]]
                aus += [f"klick {knopf}", f"status gPerson={kuerzel}"]
            aus += [f"klick {ORT[wort[2]]}", "film sz", "zeit 1000"]
        elif wort[0] == "frage":
            knopf = {"links": 40, "rechts": 41}[wort[1]]
            aus += [f"zeige {knopf}", f"klick {knopf} Finger"]
        elif wort[0] == "karte":
            aus += ["maus 320 465", "klick 46 Finger", "film hme"]
        elif wort[0] == "film" and wort[1] != "hme":
            aus += [zeile, "zeit 1200"]
        else:
            aus.append(zeile)
    return aus


# Buchstaben der Lösung (A = 0), aus dem Skript der Szene 28
GEHEIMTEXT_ENGLISCH = [10, 4, 24, 5, 14, 17, 11, 14, 14, 19, 8, 13, 7, 14, 19, 4, 11, 9, 14, 4]


def scheibe(loesung):
    """Dreht die Scheibe durch das Alphabet und klickt bei jedem Buchstaben seine Felder an"""
    aus, stellung = [], 0
    for buchstabe in sorted(set(loesung)):
        aus += ["klick 6", "zeit 600"] * (buchstabe - stellung)
        stellung = buchstabe
        aus += [f"klick {13 + i}" for i, b in enumerate(loesung) if b == buchstabe]
    return aus


def starten(spiel, zahl):
    ordner = os.path.join(PROJEKT, "laeufe", f"durchlauf-{zahl}")
    if os.path.exists(ordner):
        shutil.rmtree(ordner)
    os.makedirs(os.path.join(ordner, "spielstaende"))
    os.makedirs(os.path.join(ordner, "bilder"))
    skript = os.path.join(ordner, "skript.txt")
    with open(os.path.join(PROJEKT, "tests", "durchlauf.txt"), encoding="utf-8") as f:
        zeilen = f.read().split("\n")
    if ENGLISCH:
        zeilen[zeilen.index("klick 6")] = "klick 7"  # die britische Flagge
        # Der Geheimtext auf der Scheibe ist ein anderer
        zeilen[zeilen.index("film sz28") + 1:zeilen.index("status #Dechiffriert")] = scheibe(GEHEIMTEXT_ENGLISCH)
    schritte = entfalten("\n".join(zeilen))
    with open(skript, "w", encoding="utf-8") as f:
        f.write("\n".join(schritte) + "\n")
    umgebung = dict(os.environ)
    if os.name == "nt":
        umgebung["PATH"] = os.environ.get("UCRT64", r"C:\Repo\msys64\ucrt64\bin") + os.pathsep + umgebung["PATH"]
    ausgabe = open(os.path.join(ordner, "ausgabe.txt"), "w")
    return ordner, subprocess.Popen(
        [PROGRAMM, "--game", spiel, "--data", os.path.join(ordner, "spielstaende"),
         "--engine-data", SCHRIFTEN, "--log", os.path.join(ordner, "log.txt"),
         "--test-script", skript, "--pictures", os.path.join(ordner, "bilder"), "--seed", str(zahl), "--fast"] + ZUSATZ,
        env=umgebung, stdout=ausgabe, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, cwd=ordner)


def summe(zeilen):
    return hashlib.md5("\n".join(zeilen).encode()).hexdigest()[:8]


def auswerten(ordner, zahl, ende):
    with open(os.path.join(ordner, "log.txt"), errors="replace") as f:
        log = f.read().splitlines()
    zustand = [re.sub(r".*TKKGSTATE t=\d+ frame=\d+ ", "", z) for z in log if "TKKGSTATE" in z]
    if ENGLISCH:  # bis auf die Sprache muss alles gleich ablaufen
        zustand = [z.replace(" gSprache=e ", " gSprache=d ") for z in zustand]
    if CONTROLLER:
        zustand = [re.sub(r" gPlace=\w*", "", z) for z in zustand]
        zustand = [z for i, z in enumerate(zustand) if i == 0 or z != zustand[i - 1]]
    zufall = [re.sub(r".*TKKGRANDOM t=\d+ ", "", z) for z in log if "TKKGRANDOM" in z]
    fehler = [z for z in log if "TKKGFEHLER" in z]
    with open(os.path.join(ordner, "zustand.txt"), "w") as f:
        f.write("\n".join(zustand))
    ergebnis = (len(zustand), summe(zustand), summe(zufall))
    gut = ende == 0 and not fehler and ergebnis == (REFERENZ_CONTROLLER if CONTROLLER else REFERENZ)[zahl]
    print(f"{'GLEICH    ' if gut else 'ABWEICHUNG'} Zufall {zahl}: Ende {ende}, {ergebnis[0]} Szenenwechsel, "
          f"Zustand {ergebnis[1]}, Zufall {ergebnis[2]}, {len(fehler)} Fehler")
    if not gut:
        print(f"           Referenz: {REFERENZ[zahl]}, Protokoll: {ordner}")
        print("\n".join("           " + z for z in fehler[:5]))
    return gut


def main():
    angaben = [a for a in sys.argv[1:] if not a.startswith("--")]
    spiel = angaben[0] if angaben else os.environ.get("TKKG_SPIEL")
    if not spiel:
        sys.exit("Bitte den Ordner mit den Spieldateien angeben oder TKKG_SPIEL setzen.")
    beginn = time.time()
    laeufe = {zahl: starten(os.path.abspath(spiel), zahl) for zahl in REFERENZ}
    gut = True
    for zahl, (ordner, prozess) in laeufe.items():
        try:
            ende = prozess.wait(max(1, FRIST - (time.time() - beginn)))
        except subprocess.TimeoutExpired:
            prozess.kill()
            prozess.wait()
            ende = "ZEIT ABGELAUFEN"
        gut = auswerten(ordner, zahl, ende) and gut
    print(f"Dauer: {time.time() - beginn:.0f} s")
    sys.exit(0 if gut else 1)


if __name__ == "__main__":
    main()
