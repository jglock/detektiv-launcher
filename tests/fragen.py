"""Prüft nach jedem Klick auf ein Fragezeichen, dass die Fragezeichen sofort verschwinden.

Aufruf: python tests/fragen.py ORDNER_MIT_TKKG1
"""
import os
import re
import subprocess
import sys

import durchlauf

wurzel = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ziel = os.path.join(wurzel, "laeufe", "fragen")
os.makedirs(os.path.join(ziel, "spielstaende"), exist_ok=True)
# Mit einem alten Ausweis fragt das Spiel nach, ob es ihn überschreiben soll
for name in os.listdir(os.path.join(ziel, "spielstaende")):
    if name.startswith("tkkg1-"):
        os.remove(os.path.join(ziel, "spielstaende", name))

with open(os.path.join(wurzel, "tests", "durchlauf.txt"), encoding="utf-8") as datei:
    schritte = durchlauf.entfalten(datei.read())
skript, fragen = [], 0
for schritt in schritte:
    if schritt.startswith("bild"):
        continue
    skript.append(schritt)
    if re.match(r"klick 4[01] Finger", schritt):
        fragen += 1
        skript += ["zeit 20", "kanaele"]
with open(os.path.join(ziel, "skript.txt"), "w", encoding="utf-8") as datei:
    datei.write("\n".join(skript) + "\n")

protokoll = os.path.join(ziel, "log.txt")
ende = subprocess.run([os.path.join(wurzel, "build", "tkkg-launcher.exe"), "--game", sys.argv[1],
                       "--data", os.path.join(ziel, "spielstaende"),
                       "--engine-data", os.path.join(wurzel, "engine-data"), "--log", protokoll,
                       "--test-script", os.path.join(ziel, "skript.txt"),
                       "--seed", "1234", "--fast", "--headless"], timeout=300).returncode
with open(protokoll, encoding="utf-8", errors="replace") as datei:
    text = datei.read()
lagen = re.split(r"(?=TKKGLAGE t=)", text)[1:]
stehen = [lage.splitlines()[0] for lage in lagen if re.search(r"TKKGKANAL 4[012] '[^']*\?", lage)]
for zeile in stehen:
    print("Fragezeichen noch da:", zeile)
gut = ende == 0 and fragen > 0 and len(lagen) == fragen and not stehen and "TKKGFEHLER" not in text
print("GUT" if gut else "FEHLER", f"{fragen} Fragen geprüft, {len(stehen)} Mal blieben Fragezeichen stehen")
sys.exit(0 if gut else 1)
