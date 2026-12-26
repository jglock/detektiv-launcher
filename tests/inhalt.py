"""Vergleicht die Tipps und Notizen eines Teils mit einem Durchlauf; gehört zu teil2.py und teile.py."""
import configparser
import os
import re

import durchlauf


def kennungen(art, nummer):
    """Die Namen aller Tipps oder Notizen in ihrer Reihenfolge"""
    with open(os.path.join(durchlauf.PROJEKT, "src", "game", f"{art}-tkkg{nummer}.cpp"), encoding="utf-8") as f:
        return re.findall(r'^\t\{ (?:\{ )?"([\w-]+)",', f.read(), re.M)


def tipps(text):
    return [m[1] for m in (re.search(r"TKKGTIPP t=\d+ (\S+)", x) for x in text) if m]


def pruefe_alles(pruefe, name, nummer, ordner, text):
    """Mit jedem Schritt gilt ein späterer Tipp, am Ende keiner mehr, und jede Notiz ist einmal zu hören."""
    alle, gezeigt = kennungen("hints", nummer), tipps(text)
    folge = [alle.index(x) for x in gezeigt if x in alle]
    zurueck = [alle[b] for a, b in zip(folge, folge[1:]) if b < a and alle[a] in alle[:b + 1]]
    pruefe(f"{name}: die Tipps begleiten den Fall bis zum Schluss", alle and gezeigt and gezeigt[-1] == "ende" and not zurueck,
           f"{len(alle)} Tipps", zurueck, gezeigt[-3:])
    ini = configparser.ConfigParser()
    ini.read(os.path.join(ordner, "spielstand", "notizen.ini"), encoding="utf-8")
    abschnitt = f"notizen-tkkg{nummer}"
    gelernt = " ".join(ini[abschnitt].values()).split() if abschnitt in ini else []
    fehlen = [x for x in kennungen("notes", nummer) if x not in gelernt]
    pruefe(f"{name}: der Notizblock hat {len(gelernt)} Einträge", gelernt and not fehlen, "fehlen:", fehlen)
