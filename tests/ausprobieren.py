"""Lässt ein Update von Hand ausprobieren, ohne ein Release auf GitHub.

Aufruf: python tests/ausprobieren.py [ORDNER]

Startet den Launcher im ORDNER (ohne Angabe im Projektordner) mit einem
nachgebauten GitHub, das die Version aus build/paket anbietet. Vorher "make
paket" ausführen. Das Skript endet mit dem Launcher.
"""
import ctypes
import hashlib
import http.server
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORDNER = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else WURZEL
PROGRAMM = os.path.join(ORDNER, "Detektiv-Launcher.exe")
SICHERUNG = os.path.join(ORDNER, "laeufe", "alte-version")
DATEIEN = ["Detektiv-Launcher.exe", "SDL3.dll"]
KERNEL = ctypes.WinDLL("kernel32")
KERNEL.OpenProcess.restype = ctypes.c_void_p
KERNEL.CloseHandle.argtypes = [ctypes.c_void_p]
KERNEL.QueryFullProcessImageNameW.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_wchar_p, ctypes.c_void_p]


def lies(*pfad):
    with open(os.path.join(*pfad), "rb") as datei:
        return datei.read()


def melde(text, frage=False):
    return ctypes.windll.user32.MessageBoxW(None, text, "Detektiv Launcher: Update ausprobieren", 0x24 if frage else 0x40) == 6


def laeuft():
    nummern, groesse = (ctypes.c_ulong * 4096)(), ctypes.c_ulong()
    ctypes.windll.psapi.EnumProcesses(nummern, ctypes.sizeof(nummern), ctypes.byref(groesse))
    pfade = [PROGRAMM, os.path.join(ORDNER, "tkkg-update-temp", "neu", "Detektiv-Launcher.exe")]
    gefunden = False
    for nummer in nummern[:groesse.value // 4]:
        prozess = KERNEL.OpenProcess(0x1000, False, nummer)
        if prozess:
            pfad, laenge = ctypes.create_unicode_buffer(1000), ctypes.c_ulong(1000)
            if KERNEL.QueryFullProcessImageNameW(prozess, 0, pfad, ctypes.byref(laenge)):
                gefunden |= pfad.value.lower() in [p.lower() for p in pfade]
            KERNEL.CloseHandle(prozess)
    return gefunden


def version(pfad):
    return re.search(rb"Detektiv-Launcher/([0-9.]+)\0", lies(pfad)).group(1).decode()


NEU = re.search(r'TKKG_VERSION "(.*)"', lies(WURZEL, "src", "version.h").decode()).group(1)
NAME = f"Detektiv-Launcher-v{NEU}-Windows-x64.zip"
if laeuft():
    melde("Der Detektiv Launcher ist schon geöffnet. Schließe ihn und versuche es noch einmal.")
    sys.exit(1)
if not os.path.exists(os.path.join(WURZEL, "build", "paket", NAME)):
    melde(f"Das Paket {NAME} fehlt. Es entsteht mit \"make paket\".")
    sys.exit(1)
if version(PROGRAMM) != NEU:
    os.makedirs(SICHERUNG, exist_ok=True)
    for datei in DATEIEN:
        shutil.copy2(os.path.join(ORDNER, datei), os.path.join(SICHERUNG, datei))
elif os.path.exists(os.path.join(SICHERUNG, DATEIEN[0])):
    alt = version(os.path.join(SICHERUNG, DATEIEN[0]))
    if melde(f"Du hast schon Version {NEU}. Soll ich zum Ausprobieren wieder Version {alt} einsetzen?\n\n"
             "Spielstände und Einstellungen bleiben unverändert.", True):
        for datei in DATEIEN:
            shutil.copy2(os.path.join(SICHERUNG, datei), os.path.join(ORDNER, datei))

paket = lies(WURZEL, "build", "paket", NAME)


class GitHub(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        inhalt = paket if self.path == "/paket" else antwort
        self.send_response(200)
        self.send_header("Content-Length", str(len(inhalt)))
        self.end_headers()
        self.wfile.write(inhalt)

    def log_message(self, *_):
        pass


server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), GitHub)
adresse = f"http://127.0.0.1:{server.server_port}"
antwort = json.dumps({"tag_name": "v" + NEU, "body": lies(WURZEL, "paket", "NEUES.md").decode(), "assets": [
    {"name": NAME, "size": len(paket), "browser_download_url": adresse + "/paket",
     "digest": "sha256:" + hashlib.sha256(paket).hexdigest()}]}).encode()
threading.Thread(target=server.serve_forever, daemon=True).start()
subprocess.Popen([PROGRAMM, "--update-url", adresse + "/latest", *sys.argv[2:]], cwd=ORDNER)
leer = 0
while leer < 10:  # beim Wechsel zur neuen Version ist kurz kein Programm da
    time.sleep(0.3)
    leer = 0 if laeuft() else leer + 1
