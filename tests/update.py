"""Prüft die Updates des Launchers mit einem nachgebauten GitHub auf diesem PC.

Aufruf: python tests/update.py [belegt | abbruch [ANZAHL [NUMMER]]]

Ohne Angabe prüft er Suche und Installation, mit "belegt" ein zweites geöffnetes
Programm, und mit "abbruch" beendet er das Programm mitten im Update. Alles kann gleichzeitig laufen, die Abbrüche auch
mehrmals mit verschiedener Nummer.

Das Programm wird dafür zweimal in einen Ordner in laeufe/ gelegt, einmal als
installierte Version und einmal mit der Nummer 9.9.9 als Update. Ins Internet
geht der Test nicht.
"""
import ctypes
import hashlib
import http.server
import json
import os
import random
import re
import shutil
import subprocess
import sys
import threading
import time
import zipfile

import durchlauf

TEIL = sys.argv[1] if len(sys.argv) > 1 else "test"
SAAT = sys.argv[3] if len(sys.argv) > 3 else ""
WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZIEL = os.path.join(WURZEL, "laeufe", f"update-{TEIL}{SAAT}")
ORDNER = os.path.join(ZIEL, "TKKG für Übung")
PROGRAMM = os.path.join(ORDNER, "Detektiv-Launcher.exe")
BIBLIOTHEK = os.path.join(ORDNER, "SDL3.dll")
TEMP = os.path.join(ORDNER, "tkkg-update-temp")
UPDATE, SUCHEN, NOTIZEN = "540,34", "112,386|520,38|200,96", "540,386"  # Mitte der Knöpfe
fehler = 0
KERNEL = ctypes.WinDLL("kernel32")
KERNEL.OpenProcess.restype = ctypes.c_void_p
KERNEL.CloseHandle.argtypes = [ctypes.c_void_p]
KERNEL.TerminateProcess.argtypes = [ctypes.c_void_p, ctypes.c_uint]
KERNEL.QueryFullProcessImageNameW.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_wchar_p, ctypes.c_void_p]


def lies(pfad):
    with open(pfad, "rb") as datei:
        return datei.read()


def schreib(pfad, inhalt):
    os.makedirs(os.path.dirname(pfad), exist_ok=True)
    with open(pfad, "wb") as datei:
        datei.write(inhalt)


ALT = lies(durchlauf.PROGRAMM)
VERSION = re.search(rb"Detektiv-Launcher/([0-9.]+)\0", ALT).group(1)
assert len(VERSION) == 5 and ALT.count(b"Detektiv-Launcher/" + VERSION) == 1, "Der Test braucht eine Version wie 1.0.0"
NEU = ALT.replace(b"Detektiv-Launcher/" + VERSION, b"Detektiv-Launcher/9.9.9")
DLL_ALT = lies(os.path.join(os.path.dirname(durchlauf.PROGRAMM), "SDL3.dll"))
DLL_NEU = DLL_ALT + b"neu"
DATEN = {"spielstaende/einstellungen.ini": "[tkkg1]\r\ncd=C:\\Spiele\\Müller\\TKKG 1.iso\r\n[anzeige]\r\nvollbild=ja\r\n".encode(),
         "spielstaende/tkkg1-SCORE.DXR": bytes(range(256)) * 500,
         "Eigene Notiz.txt": b"bleibt"}


NEUES = """## Größere Änderungen\r\n\r\n- **Fett** und `Code` und ein [Verweis](https://example.com/x) in einem Punkt, der lang genug ist, um in die nächste Zeile zu rutschen\r\n  - Unterpunkt 🎉\r\n\r\n\r\nEin Absatz.\r\n""" + "".join(f"- Punkt {i}\r\n" for i in range(1, 30))


class GitHub(http.server.BaseHTTPRequestHandler):
    status, antwort, paket, haenger, anfragen = 200, b"", b"", False, []

    def do_GET(self):
        GitHub.anfragen.append((self.path, self.headers["User-Agent"]))
        if self.path == "/latest":
            self.send_response(GitHub.status)
            self.end_headers()
            self.wfile.write(GitHub.antwort)
        elif self.path == "/paket":
            self.send_response(302)  # wie bei GitHub
            self.send_header("Location", "/datei")
            self.end_headers()
        else:
            self.send_response(200)
            self.send_header("Content-Length", str(len(GitHub.paket)))
            self.end_headers()
            halb = len(GitHub.paket) // 2
            self.wfile.write(GitHub.paket[:halb])
            if not GitHub.haenger:
                self.wfile.write(GitHub.paket[halb:])

    def log_message(self, *_):
        pass


server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), GitHub)
threading.Thread(target=server.serve_forever, daemon=True).start()
ADRESSE = f"http://127.0.0.1:{server.server_port}"


def paket(*mehr, version="9.9.9", ohne=(), pruefsumme=None):
    dateien = {"Detektiv-Launcher.exe": NEU, "SDL3.dll": DLL_NEU, "LIESMICH.txt": b"neu", "lizenzen/neu/x.txt": b"neu"}
    dateien.update(mehr)
    datei = os.path.join(ZIEL, "paket.zip")
    with zipfile.ZipFile(datei, "w", zipfile.ZIP_DEFLATED, compresslevel=1) as archiv:
        for name, inhalt in dateien.items():
            if name not in ohne:
                archiv.writestr(name, inhalt)
    GitHub.paket = lies(datei)
    GitHub.status, GitHub.haenger = 200, False
    GitHub.antwort = json.dumps({"tag_name": "v" + version, "name": "Ä", "body": NEUES, "assets": [
        {"name": "Quelltext.zip", "size": 1, "browser_download_url": "x"},
        {"name": f"Detektiv-Launcher-v{version}-Windows-x64.zip", "size": len(GitHub.paket), "browser_download_url": ADRESSE + "/paket",
         "digest": "sha256:" + (pruefsumme or hashlib.sha256(GitHub.paket).hexdigest())}]}).encode()


def installiere():
    for _ in range(50):
        shutil.rmtree(ORDNER, ignore_errors=True)
        if not os.path.exists(ORDNER):
            break
        time.sleep(0.1)
    for name, inhalt in {"Detektiv-Launcher.exe": ALT, "SDL3.dll": DLL_ALT, "LIESMICH.txt": b"alt", **DATEN}.items():
        schreib(os.path.join(ORDNER, name), inhalt)


def starte(eingaben, bild="bild.png", **umgebung):
    return subprocess.Popen(
        [PROGRAMM, "--update-url", ADRESSE + "/latest", "--launcher-input", "|".join(eingaben),
         "--launcher-picture", os.path.join(ZIEL, bild)],
        env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", **umgebung))


def laufende(teil=""):
    """Nur die Programme dieses Tests, nicht das Spiel, das vielleicht gerade läuft."""
    nummern, groesse = (ctypes.c_ulong * 4096)(), ctypes.c_ulong()
    ctypes.windll.psapi.EnumProcesses(nummern, ctypes.sizeof(nummern), ctypes.byref(groesse))
    gefunden = []
    for nummer in nummern[:groesse.value // 4]:
        prozess = KERNEL.OpenProcess(0x1000, False, nummer)
        if prozess:
            pfad, laenge = ctypes.create_unicode_buffer(1000), ctypes.c_ulong(1000)
            if KERNEL.QueryFullProcessImageNameW(prozess, 0, pfad, ctypes.byref(laenge)) and pfad.value.startswith(os.path.join(ORDNER, teil)):
                gefunden.append(nummer)
            KERNEL.CloseHandle(prozess)
    return gefunden


def beende():
    for _ in range(5):
        for nummer in laufende():
            prozess = KERNEL.OpenProcess(1, False, nummer)
            if prozess:
                KERNEL.TerminateProcess(prozess, 1)
                KERNEL.CloseHandle(prozess)


def ruhe():
    leer = 0
    for _ in range(600):
        # Beim Wechsel zum neuen Programm ist einen Moment lang keins zu sehen
        leer = 0 if laufende() else leer + 1
        if leer == 8:
            return True
        time.sleep(0.05)
    return False


def lauf(eingaben, **mehr):
    GitHub.anfragen = []
    starte(eingaben, **mehr).wait(60)
    return ruhe()


def stand():
    exe, dll = lies(PROGRAMM), lies(BIBLIOTHEK)
    return ("alt" if exe == ALT else "neu" if exe == NEU else "kaputt",
            "alt" if dll == DLL_ALT else "neu" if dll == DLL_NEU else "kaputt")


def bild(name):
    return lies(os.path.join(ZIEL, name))


def daten_gut():
    # Seine eigenen Einstellungen darf der Launcher ergänzen, aber keine verlieren
    def gleich(name, inhalt):
        jetzt = lies(os.path.join(ORDNER, name))
        return set(inhalt.split()) <= set(jetzt.split()) if name.endswith(".ini") else jetzt == inhalt
    return all(gleich(name, inhalt) for name, inhalt in DATEN.items())


def pruefe(name, gut):
    global fehler
    fehler += not gut
    print("GUT   " if gut else "FEHLER", name, "" if gut else stand(), flush=True)


ruhe()
shutil.rmtree(ZIEL, ignore_errors=True)
os.makedirs(ZIEL)


def funktionen():
    installiere()
    paket()
    lauf(["Wait"], bild="verfuegbar.png")
    lauf(["Wait", NOTIZEN], bild="notizen.png")
    lauf(["Wait", NOTIZEN, "End"], bild="notizen-ende.png")
    lauf(["Wait", NOTIZEN, "Escape"], bild="notizen-zu.png")
    pruefe("Neuigkeiten öffnen, blättern und schließen", bild("notizen.png") != bild("notizen-ende.png")
           and bild("notizen-zu.png") == bild("verfuegbar.png"))
    pruefe("Neue Version wird nur gemeldet", stand() == ("alt", "alt") and [a for a, _ in GitHub.anfragen] == ["/latest"])
    pruefe("Anfrage enthält nur Programm und Version", GitHub.anfragen[0][1] == "Detektiv-Launcher/" + VERSION.decode())
    lauf(["Wait", UPDATE, "Wait"], bild="danach.png")
    pruefe("Update wird installiert", stand() == ("neu", "neu") and lies(os.path.join(ORDNER, "lizenzen/neu/x.txt")) == b"neu"
           and lies(os.path.join(ORDNER, "LIESMICH.txt")) == b"neu")
    pruefe("Neues Programm startet danach und sucht selbst", GitHub.anfragen[-1] == ("/latest", "Detektiv-Launcher/9.9.9"))
    pruefe("Spielstände, Einstellungen und eigene Dateien unverändert", daten_gut())
    pruefe("Temporärer Ordner ist weg", not os.path.exists(TEMP))

    lauf(["Wait"], bild="spaeter.png")
    schreib(os.path.join(ORDNER, "spielstaende/einstellungen.ini"), DATEN["spielstaende/einstellungen.ini"])
    lauf(["Wait"], bild="erster-start.png")
    lauf(["Wait"], bild="zweiter-start.png")
    pruefe("Neuigkeiten erscheinen nach dem Update genau einmal", bild("erster-start.png") != bild("zweiter-start.png")
           and bild("spaeter.png") == bild("zweiter-start.png") and b"gesehen=9.9.9" in lies(os.path.join(ORDNER, "spielstaende/einstellungen.ini")))

    installiere()
    for name, version in ("Gleiche Version", VERSION.decode()), ("Ältere Version", "0.9.12"):
        paket(version=version)
        lauf(["Wait", UPDATE, "Wait"])
        pruefe(f"{name} wird nicht installiert", stand() == ("alt", "alt") and "/paket" not in [a for a, _ in GitHub.anfragen])
    paket(version="1.10.0")
    lauf(["Wait", UPDATE, "Wait"])
    pruefe("1.10.0 gilt als neuer", "/paket" in [a for a, _ in GitHub.anfragen])

    installiere()
    for name, aendere in {
            "Kein Release (404)": lambda: setattr(GitHub, "status", 404),
            "Unsinnige Antwort": lambda: setattr(GitHub, "antwort", b"<html>{{{"),
            "Antwort ohne Inhalt": lambda: setattr(GitHub, "antwort", b""),
            "Abgebrochener Download": lambda: setattr(GitHub, "haenger", True),
            "Falsche Prüfsumme": lambda: paket(pruefsumme="0" * 64),
            "Paket ohne SDL3.dll": lambda: paket(ohne=("SDL3.dll",)),
            "Paket mit Pfad nach außen": lambda: paket(("../boese.txt", b"x")),
            "Paket mit Spielständen": lambda: paket(("spielstaende/tkkg1-SCORE.DXR", b"x")),
            "Paket ist kein ZIP": lambda: None}.items():
        paket()
        aendere()
        if name == "Paket ist kein ZIP":
            GitHub.paket = os.urandom(5000)
            GitHub.antwort = re.sub(rb'"size": \d{3,}', b'"size": 5000', GitHub.antwort)
            GitHub.antwort = re.sub(rb"sha256:\w+", b"sha256:" + hashlib.sha256(GitHub.paket).hexdigest().encode(), GitHub.antwort)
        ruhig = lauf(["Wait", UPDATE, "Wait"])
        pruefe(f"{name}: alles bleibt, wie es war", ruhig and stand() == ("alt", "alt") and daten_gut()
               and not os.path.exists(os.path.join(ORDNER, "boese.txt")) and not os.path.exists(os.path.join(TEMP, "boese.txt")))

    paket()
    lauf(["Wait", UPDATE, "Wait"], RECOMPLAUNCHER="1", bild="recomplauncher.png")
    pruefe("Unter RecompLauncher ist alles aus", stand() == ("alt", "alt") and not GitHub.anfragen)

    lauf([SUCHEN])
    pruefe("Suche beim Start abschalten", b"suchen=nein" in lies(os.path.join(ORDNER, "spielstaende/einstellungen.ini")))
    lauf(["Wait"])
    pruefe("Danach keine Anfrage beim Start", not GitHub.anfragen)
    lauf(["Wait", UPDATE, "Wait", UPDATE, "Wait"])
    pruefe("Von Hand suchen und installieren geht trotzdem", stand() == ("neu", "neu"))


def belegt():
    installiere()
    paket()
    with open(PROGRAMM, "rb"):  # hält die EXE fest wie ein zweites geöffnetes Programm
        starte(["Wait", UPDATE, "Wait"])
        while not laufende("tkkg-update-temp"):
            time.sleep(0.05)
        while laufende("tkkg-update-temp"):
            time.sleep(0.05)
        time.sleep(0.3)
        pruefe("Benutzte EXE: alte Version bleibt vollständig und startet wieder", stand() == ("alt", "alt") and daten_gut() and laufende())
        beende()
    lauf(["Wait", UPDATE, "Wait"])
    pruefe("Nächster Versuch klappt", stand() == ("neu", "neu") and daten_gut())


def abbrueche():
    # Abbruch zu zufälligen Zeiten, danach muss das Programm starten und das Update gelingen
    random.seed(SAAT)
    paket()
    ergebnisse = {}
    gut = True
    for i in range(int(sys.argv[2]) if len(sys.argv) > 2 else 12):
        installiere()
        starte(["Wait", UPDATE, "Wait"])
        if i % 3 == 1:
            # Genau zwischen den beiden wichtigen Dateien
            while os.path.getsize(BIBLIOTHEK) == len(DLL_ALT) and laufende():
                pass
        elif i % 3:
            # Sobald das neue Programm die Dateien ersetzt
            while not laufende("tkkg-update-temp") and laufende():
                pass
            time.sleep(random.uniform(0, 0.6))
        else:
            time.sleep(random.uniform(0.1, 1.5))
        beende()
        ruhe()
        nach = stand()
        ergebnisse[nach] = ergebnisse.get(nach, 0) + 1
        gut &= "kaputt" not in nach and nach != ("neu", "alt") and daten_gut()
        lauf(["Wait", UPDATE, "Wait"])
        lauf(["Wait"])
        gut &= stand() == ("neu", "neu") and daten_gut() and not os.path.exists(TEMP)
    pruefe(f"Abbrüche: immer ein ganzes Programm, zweiter Versuch gelingt {ergebnisse}", gut)


{"abbruch": abbrueche, "belegt": belegt}.get(TEIL, funktionen)()
sys.exit(1 if fehler else 0)
