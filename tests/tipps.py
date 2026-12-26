"""Prüft die Tipps und die Ränder neben dem Bild von TKKG 1.

Aufruf: python tests/tipps.py SPIELPFAD

Spielt mehrere Wege und vergleicht, welcher Tipp zu welchem Zeitpunkt gilt, auch wenn etwas Wichtiges
fehlt oder die Zeit abläuft. Dazu ein unsichtbares Fenster im Format 16:9, in dem die Knöpfe auf den
Rändern, Tasten und Controller die Tipps öffnen. Die Bilder liegen in laeufe/tipps-*/bilder.
"""
import os
import re
import shutil
import struct
import subprocess
import sys

import durchlauf
import wege

PROJEKT = durchlauf.PROJEKT
SPIEL = os.path.abspath(sys.argv[1]) if len(sys.argv) == 2 else sys.exit(__doc__)
# Mitten auf den Knöpfen; das Bild des Spiels geht von 0 bis 640
NOTIZBLOCK, TIPP, OPTIONEN, VOLLBILD = "xy -53 84", "xy -53 195", "xy 693 84", "xy 693 195"
gut = True


def pruefe(name, ok, *mehr):
    global gut
    gut &= bool(ok)
    print("GUT   " if ok else "FEHLER", name, *([] if ok else mehr), flush=True)


def starte(name, zeilen, *mehr):
    ordner = os.path.join(PROJEKT, "laeufe", "tipps-" + name)
    shutil.rmtree(ordner, ignore_errors=True)
    for unter in ("spielstand", "bilder"):
        os.makedirs(os.path.join(ordner, unter))
    skript = os.path.join(ordner, "skript.txt")
    with open(skript, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(durchlauf.entfalten("\n".join(zeilen))) + "\n")
    return ordner, subprocess.Popen(
        [durchlauf.PROGRAMM, "--game", SPIEL, "--data", os.path.join(ordner, "spielstand"), "--engine-data", durchlauf.SCHRIFTEN,
         "--log", os.path.join(ordner, "log.txt"), "--test-script", skript, "--pictures", os.path.join(ordner, "bilder"),
         "--seed", "1234", "--fast", *(mehr or ["--headless"])], env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))


def ergebnis(lauf):
    ordner, prozess = lauf
    ende = prozess.wait(durchlauf.FRIST)
    with open(os.path.join(ordner, "log.txt"), encoding="utf-8", errors="replace") as f:
        text = f.read().splitlines()
    fehler = [x for x in text if "TKKGFEHLER" in x or x.startswith("ERROR") or "Lingo error" in x]
    return ende == 0 and not fehler, text, fehler + [f"Ende {ende}"]


def tipps(text):
    """Die Tipps in ihrer Reihenfolge. Was nur einen Augenblick galt, sieht niemand."""
    alle = [(int(m[1]), m[2]) for m in (re.search(r"TKKGTIPP t=(\d+) (\S+)", x) for x in text) if m]
    lange = [name for i, (zeit, name) in enumerate(alle) if i + 1 == len(alle) or alle[i + 1][0] - zeit > 1000]
    return [x for i, x in enumerate(lange) if i == 0 or x != lange[i - 1]]


with open(os.path.join(PROJEKT, "tests", "durchlauf.txt"), encoding="utf-8") as f:
    kurz = [x for x in f.read().split("\n") if not x.startswith("bild")]
TEIL1 = ["anfang", "zeitung", "sandra", "oma"]
TEIL2 = ["bootshaus", "papier", "vater", "brief"]
RAUM = ["sweetdream", "passwort", "zimmer", "wasser", "ohrring"]
SCHLUSS = ["telefon", "portier", "schliessfach"]
BIS_GLEIS = TEIL1 + TEIL2 + RAUM + ["scheibe", "geheimtext"] + SCHLUSS

mahnung, brief = kurz.index("klick 16 Kiste"), kurz.index("klick 15 Kiste")
wasser = kurz[:kurz.index("status #Wasser") + 1]
ablaufen = ["karte", "geh - Bahnhof", "zeit 3000", "frist 200000", "zeit 135000", "klick 41", "film hme", "frist 90000", "zeit 2000", "ende"]
hotel = kurz[kurz.index("geh - Hotel"):len(wasser)]
faelle = {
    "durchlauf": (kurz, BIS_GLEIS + ["gleis4", "ende"]),
    "bahnhof-zeit": (wege.wege()["bahnhof-zeit"], BIS_GLEIS + ["gleis4", "abfahrt", "zimmer", "wasser", "ohrring"] + SCHLUSS + ["gleis3", "ende"]),
    "computer-zeit": (wege.wege()["computer-zeit"], TEIL1 + TEIL2 + ["sweetdream", "passwort", "sweetdream", "passwort", "zimmer"]),
    # Die Mahnung bei Peter liegen lassen (und die Nahaufnahme nicht schließen)
    "mahnung": (kurz[:mahnung] + kurz[mahnung + 3:kurz.index("# Bootshaus: die Tuer ist frei")] + ["zeit 2000", "ende"], TEIL1 + ["mahnung"]),
    # Den Brief bei Sports & More übersehen: Teil 2 kommt noch einmal
    "ohne-brief": (kurz[:brief] + kurz[brief + 3:len(wasser)] + ablaufen, TEIL1 + TEIL2 + ["passwort", "ohne-brief", "papier"]),
    # Zu früh zum Bahnhof
    "zu-frueh": (wasser + ablaufen, TEIL1 + TEIL2 + RAUM + ["zimmer", "zu-frueh", "zimmer"]),
    # Nach dem Anruf ist der Schlüssel weg, die Tür geht dafür einfach auf
    "ohne-ohrring": (wasser + ["klick 12", "klick 24", "status #Glockner", "klick 25", "karte", "geh - Hotel", "zeit 15000", "klick 4", "film sz25",
                               "zeit 3000", "ende"], TEIL1 + TEIL2 + RAUM + ["zimmer-offen", "ohrring"]),
}
laeufe = {name: starte(name, zeilen) for name, (zeilen, _) in faelle.items()}
gesehen = set()
for name, (_, soll) in faelle.items():
    ok, text, fehler = ergebnis(laeufe[name])
    ist = tipps(text)
    gesehen |= set(ist)
    pruefe(f"{name}: {len(ist)} Tipps in der richtigen Reihenfolge", ok and ist == soll, *fehler[:3], ist)
with open(os.path.join(PROJEKT, "src", "game", "hints.cpp"), encoding="utf-8") as f:
    alle = re.findall(r'^\t\{ "([\w-]+)",$', f.read(), re.M)
pruefe(f"Alle {len(alle)} Tipps kommen vor", gesehen == set(alle), sorted(set(alle) ^ gesehen))


def bild(lauf, name):
    with open(os.path.join(lauf[0], "bilder", name + "-fenster.png"), "rb") as f:
        return f.read()


def oeffnungen(text):
    return [x[6:] for x in text if x.startswith("Hint: ")]


# Knöpfe: Notizblock auf und zu, Tipp in drei Stufen, wieder zu, Optionen. Das Spiel steht so lange still.
anfang = kurz[:kurz.index("geh Tim Kiosk") + 1] + ["zeit 2000"]
knoepfe = anfang + ["maus 5 470", "zeit 300", "bild leer", NOTIZBLOCK, "zeit 200", "bild block", NOTIZBLOCK, "zeit 200",
                    TIPP, "zeit 200", "bild frage", "xy 550 290", "zeit 200", TIPP, "zeit 200", "xy 190 290", "zeit 200", "bild hinweis",
                    "xy 450 290", "zeit 200", "bild loesung", TIPP, "zeit 200", TIPP, "zeit 200", "taste 27", "zeit 200",
                    "optionen optionen", OPTIONEN, "zeit 200", VOLLBILD, "zeit 300", "bild vollbild", "xy -53 400", "xy 693 400", "karte", "geh Tim Kiosk", "ende"]
fenster = {art: starte(art, knoepfe, "--borders", art, "--notebook") for art in ("dark", "picture")}
for art, lauf in fenster.items():
    ok, text, fehler = ergebnis(lauf)
    pruefe(f"Knöpfe auf den Rändern ({art})", ok and oeffnungen(text) == ["zeitung 0", "zeitung 0", "zeitung 1", "zeitung 2", "zeitung 2"], *fehler, oeffnungen(text))
    pruefe("Das Fenster hat 16:9", struct.unpack(">II", bild(lauf, "leer")[16:24]) == (853, 480))
    pruefe("Notizblock und Tipp sind zu sehen", len({bild(lauf, x) for x in ("leer", "block", "frage", "hinweis", "loesung")}) == 5)
    pruefe("Die Optionen öffnen sich", os.path.exists(os.path.join(lauf[0], "bilder", "optionen.png")))

# Dasselbe mit der Tastatur, ohne Ränder, und mit LB, A und B am Controller
tasten = anfang + ["taste F1", "zeit 200", "taste 13", "zeit 200", "taste Rechts", "taste 13", "zeit 200", "taste 13", "zeit 200", "bild zu",
                   "taste F1", "zeit 200", "taste F1", "karte", "geh Tim Kiosk", "ende"]
pad = anfang + ["knopf 9", "zeit 200", "knopf 0", "zeit 200", "knopf 14", "knopf 0", "zeit 200", "knopf 1", "zeit 200", "knopf 9", "zeit 200", "knopf 9",
                "zeit 200", "karte", "geh Tim Kiosk", "ende"]
for name, lauf in {"Tastatur": starte("tastatur", tasten, "--notebook"), "Controller": starte("controller", pad, "--borders", "dark", "--test-pad")}.items():
    ok, text, fehler = ergebnis(lauf)
    pruefe(f"{name} öffnet, wählt und schließt", ok and oeffnungen(text) == ["zeitung 0", "zeitung 1", "zeitung 2", "zeitung 2"], *fehler, oeffnungen(text))

# In den Optionen wechseln: Das Fenster passt sich an
wechsel = anfang + ["bild ohne", "optionen - 268,38|200,244|500,382", "taste 27", "zeit 300", "bild dunkel", "optionen - 268,38|200,272|500,382", "taste 27", "zeit 300",
                    "bild spielbild", "optionen - 268,38|200,300|500,382", "taste 27", "zeit 300", "bild schwarz", "ende"]
lauf = starte("wechsel", wechsel, "--notebook")
ok, text, fehler = ergebnis(lauf)
breiten = [struct.unpack(">II", bild(lauf, x)[16:24]) for x in ("ohne", "dunkel", "spielbild", "schwarz")]
pruefe("Die Option wirkt im laufenden Spiel", ok and breiten == [(640, 480), (853, 480), (853, 480), (640, 480)], *fehler, breiten)
with open(os.path.join(lauf[0], "spielstand", "einstellungen.ini"), encoding="utf-8") as f:
    pruefe("und wird gemerkt", "raender=aus" in f.read())

# Die Fenstergröße gilt nach dem Schließen der Optionen und bleibt auf dem Bildschirm
groesse = anfang + ["bild auto", "optionen - 268,38|472,128|472,128|472,128|500,382", "taste 27", "zeit 300", "bild fest",
                    "optionen gross 268,38" + "|472,128" * 15, "taste 27", "zeit 300", "bild groesste", "ende"]
lauf = starte("groesse", groesse, "--borders", "dark", "--test-screen", "1366x768")
ok, text, fehler = ergebnis(lauf)
groessen = [struct.unpack(">II", bild(lauf, x)[16:24]) for x in ("auto", "fest", "groesste")]
pruefe("Die Fenstergröße ändert sich im laufenden Spiel", ok and groessen == [(1066, 600), (1216, 684), (1216, 684)], *fehler, groessen)
sys.exit(0 if gut else 1)
