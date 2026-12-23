"""Prüft die Option "Mehrere Fragen bei einem Besuch stellen".

Aufruf: python tests/mehrfragen.py SPIELPFAD

Stellt an jedem Ort mit jeder Figur mehrere Fragen, ohne den Ort zu verlassen, und
spielt den normalen Durchlauf mit eingeschalteter Option: Die Handlung muss gleich bleiben.
"""
import os
import re
import shutil
import subprocess
import sys

import durchlauf

PROJEKT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALLE = ["Tim", "Karl", "Kloesschen", "Gaby"]


def fragen(figur=3, seiten=("links", "rechts", "links", "rechts", "links")):
    aus = []
    for seite in seiten:
        aus += [f"klick {figur} Finger", f"frage {seite}"]
    aus += [f"zeige {figur}", "bild PLATZ"]
    return aus + [f"klick {figur} Finger", "zeit 1000"]  # auch danach geht noch eine Frage


def orte_teil1(z):
    peter = z.index(next(x for x in z if x.startswith("# Peter: jeder vierte")))
    aus = z[:peter]
    for wer in ALLE:
        # Die Zeitung muss nach einer Frage offen bleiben
        aus += [f"geh {wer} Kiosk"] + fragen()[:-2] + ["klick 17", "zeit 3000", "klick 22", "klick 3 Finger", "karte"]
        if wer == "Gaby":  # beim vierten Besuch ist Peter nicht da
            aus += ["geh Gaby Peter", "film sz05e1", "klick 16 Kiste", "status #Mahnung", "klick 11", "karte"]
        aus += [f"geh {wer} Peter"] + fragen() + ["karte"]
        aus += [f"geh {wer} Schule"] + fragen() + ["karte"]
    for wer in ALLE:
        aus += [f"geh {wer} Hotel"] + fragen() + ["karte"]
        aus += [f"geh {wer} Sauerlich", "klick 3"] + fragen(15) + ["karte"]
    for wer in ALLE[:3]:
        aus += [f"geh {wer} Laeden", "klick 3", "film sz17"] + fragen() + ["karte"]
    for wer in ALLE[2:]:
        aus += [f"geh {wer} Oma"] + ["klick 20", "zeit 2500"] * 3 + ["klick 20", "film sz08"] + fragen() + ["karte"]
    return aus + ["status #GQC10", "ende"]


def orte_teil2(z, papier):
    if papier:
        aus = z[:z.index(next(x for x in z if x.startswith("# Villa Sauerlich")))]
        for wer in ALLE[:3]:
            # Mit dem Papier führen beide Fragen ins Haus, links zum Vater, rechts zur Mutter
            for seite in ("links", "rechts"):
                aus += [f"geh {wer} Sauerlich", "klick 3"]
                if wer != "Kloesschen" and seite == "links":  # erst die beiden Fragen an der Tür
                    aus += ["klick 15 Finger", "frage links", "klick 15 Finger", "frage rechts"]
                aus += ["klick 15 Finger", f"frage {seite}", "film sz20"] + fragen() + ["karte"]
        aus += ["status #WC20"]
        for wer in ALLE[:3]:
            aus += [f"geh {wer} Laeden", "klick 4", "film sz21"] + fragen() + ["karte"]
        # Gabys Frage nach dem Computer kommt jetzt schon beim ersten Besuch
        aus += ["geh Gaby Laeden", "klick 4", "film sz21", "klick 3", "frage links", "klick 3 Finger", "frage links",
                "film sz22", "marke Passwort", "zeit 2000", "marke Passwort"]
    else:
        aus = z[:z.index(next(x for x in z if x.startswith("# Teil 2")))]
        # Ohne das Papier wird Klößchen mit der dritten Frage an der Tür abgewiesen und kann weiter fragen
        aus += ["geh Kloesschen Sauerlich", "klick 3"] + fragen(15, ("links", "rechts", "links", "links")) + [
            "frage rechts", "film sz20"] + fragen() + ["karte"]
        for wer in ALLE:
            aus += [f"geh {wer} Peter"] + fragen() + ["karte"]
            aus += [f"geh {wer} Schule"] + fragen() + ["karte"]
            aus += [f"geh {wer} Hotel"] + fragen() + ["karte"]
            # Jacken und Fragen beim selben Besuch, in beiden Reihenfolgen
            aus += [f"geh {wer} Laeden", "klick 3", "film sz17"] + fragen()[:-2] + ["klick 16 Finger"] + fragen() + ["karte"]
            aus += [f"geh {wer} Laeden", "klick 3", "film sz17"]
            if wer == "Gaby":  # beim zweiten Besuch liegt der Brief in der Handtasche
                aus += ["klick 15 Kiste", "status #Botschaft", "klick 21", "karte"]
            else:
                aus += ["klick 16 Finger"] + fragen(seiten=["links"]) + ["karte"]
    return aus + ["ende"]


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    with open(os.path.join(PROJEKT, "tests", "durchlauf.txt"), encoding="utf-8") as f:
        z = f.read().split("\n")
    kurz = [x for x in z if not x.startswith("bild")]
    laeufe = {}
    for name, zeilen in {"teil1": orte_teil1(kurz), "teil2": orte_teil2(kurz, False),
                         "teil2-papier": orte_teil2(kurz, True), "durchlauf": z}.items():
        ordner = os.path.join(PROJEKT, "laeufe", "mehrfragen-" + name)
        shutil.rmtree(ordner, ignore_errors=True)
        for unter in ("spielstand", "bilder"):
            os.makedirs(os.path.join(ordner, unter))
        skript = os.path.join(ordner, "skript.txt")
        zeilen = [x.replace("PLATZ", f"{i:04}") for i, x in enumerate(zeilen)]
        with open(skript, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(durchlauf.entfalten("\n".join(zeilen))) + "\n")
        log = os.path.join(ordner, "log.txt")
        laeufe[name] = log, subprocess.Popen([
            durchlauf.PROGRAMM, "--game", os.path.abspath(sys.argv[1]), "--more-questions",
            "--data", os.path.join(ordner, "spielstand"), "--engine-data", durchlauf.SCHRIFTEN,
            "--log", log, "--test-script", skript, "--pictures", os.path.join(ordner, "bilder"),
            "--seed", "1234", "--fast", "--headless"])
    gut = True
    for name, (log, prozess) in laeufe.items():
        ende = prozess.wait(300)
        with open(log, encoding="utf-8", errors="replace") as f:
            text = f.read().splitlines()
        fehler = [x for x in text if "TKKGFEHLER" in x or x.startswith("ERROR") or "Lingo error" in x]
        ok = ende == 0 and not fehler
        if name == "durchlauf":
            zustand = [re.sub(r".*TKKGSTATE t=\d+ frame=\d+ ", "", x) for x in text if "TKKGSTATE" in x]
            summe = durchlauf.summe(zustand)
            ok = ok and summe == durchlauf.REFERENZ[1234][1]
            print(f"       Handlung {summe}, Referenz {durchlauf.REFERENZ[1234][1]}")
        else:
            ok = ok and any(x.startswith("TKKGBEFEHL") and ": ende" in x for x in text)
        gut &= ok
        print("GUT   " if ok else "FEHLER", name, *fehler[:3])
    sys.exit(0 if gut else 1)


if __name__ == "__main__":
    main()
