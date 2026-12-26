"""Prüft das Linux-Paket ohne Spieldateien: Bibliotheken, Fenster, Ton, Einstellungen, Updates.

    python3 tests/linux.py ORDNER/detektiv-launcher ZIELORDNER

Im Zielordner liegen danach die Bilder und Protokolle des Launchers. Das Fenster
braucht einen Bildschirm, ohne echten geht: xvfb-run -a python3 tests/linux.py ...
Das Spiel selbst prüfen durchlauf.py und die anderen Tests mit TKKG_PROGRAMM.
"""
import http.server
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import threading

PROGRAMM = os.path.abspath(sys.argv[1])
ZIEL = os.path.abspath(sys.argv[2])
GITHUB = "https://api.github.com/repos/jglock/detektiv-launcher/releases/latest"
# Gehören zu jedem Linux. Alles andere muss im Programm stecken.
UEBERALL = {"libc.so.6", "libm.so.6", "libdl.so.2", "libpthread.so.0", "ld-linux-x86-64.so.2", "libz.so.1"}
GLIBC = (2, 35)  # Ubuntu 22.04
fehler = 0


def pruefe(name, gut, mehr=""):
    global fehler
    fehler += not gut
    print("GUT   " if gut else "FEHLER", name, "" if gut else mehr, flush=True)


def lauf(name, eingaben, *mehr, sichtbar=False):
    umgebung = dict(os.environ, SDL_AUDIO_DRIVER="dummy")
    if not sichtbar:
        umgebung["SDL_VIDEO_DRIVER"] = "dummy"
    log = os.path.join(ZIEL, name + ".log")
    ende = subprocess.run([PROGRAMM, "--data", os.path.join(ZIEL, "daten"), "--log", log, "--launcher-input", "|".join(eingaben),
                           "--launcher-picture", os.path.join(ZIEL, name + ".png"), *mehr], env=umgebung, timeout=60).returncode
    with open(log, encoding="utf-8", errors="replace") as datei:
        return ende, datei.read()


def bild(name):
    pfad = os.path.join(ZIEL, name + ".png")
    return os.path.exists(pfad) and os.path.getsize(pfad) > 5000


class GitHub(http.server.BaseHTTPRequestHandler):
    paket = "Linux-x64.tar.gz"

    def do_GET(self):
        antwort = json.dumps({"tag_name": "v9.0.0", "body": "## Test\n\n- Für **Linux**", "assets": [{
            "name": f"Detektiv-Launcher-v9.0.0-{self.paket}", "size": 1000, "digest": "sha256:" + "0" * 64,
            "browser_download_url": f"http://127.0.0.1/TKKG-{self.paket}"}]}).encode()
        self.send_response(200)
        self.end_headers()
        self.wfile.write(antwort)

    def log_message(self, *angaben):
        pass


shutil.rmtree(ZIEL, ignore_errors=True)
os.makedirs(ZIEL)
print(platform.platform(), platform.machine())

kopf = subprocess.run(["objdump", "-p", PROGRAMM], capture_output=True, text=True, check=True).stdout
fremd = set(re.findall(r"NEEDED\s+(\S+)", kopf)) - UEBERALL
pruefe("Braucht nur, was jedes Linux hat", not fremd, fremd)
neu = {v for v in re.findall(r"GLIBC_(\d+\.\d+)", kopf) if tuple(map(int, v.split("."))) > GLIBC}
pruefe("Läuft ab Ubuntu 22.04", not neu, neu)
with open(PROGRAMM, "rb") as datei:
    inhalt = datei.read()
# SDL lädt diese Bibliotheken erst beim Start und lässt beim Bauen still weg, was fehlt
for name in ("libX11.so", "libwayland-client.so", "libpulse.so", "libpipewire-0.3.so", "libasound.so", "libdbus-1.so"):
    pruefe(f"SDL kennt {name}", name.encode() in inhalt)

ende, log = lauf("start", ["Down"])
pruefe("Launcher startet ohne Bildschirm", ende == 0 and bild("start"), (ende, log))
ende, log = lauf("fenster", ["Down"], sichtbar=True)
pruefe("Launcher öffnet ein echtes Fenster", ende == 0 and bild("fenster"), (ende, log))

lauf("weich", ["112,386", "268,38", "200,160"])  # Optionen, Grafik, Weiches Bild
with open(os.path.join(ZIEL, "daten", "einstellungen.ini"), encoding="utf-8") as datei:
    pruefe("Einstellungen werden gespeichert", "weich=ja" in datei.read())

# Unter Linux kann derselbe Dateiname auf manchen CDs klein geschrieben sein
os.makedirs(os.path.join(ZIEL, "cd"))
with open(os.path.join(ZIEL, "cd", "tkkg1_95.ex_"), "wb") as datei:
    datei.write(b"x" * 9000)
ende, log = lauf("ordner", ["=" + os.path.join(ZIEL, "cd")])
pruefe("Ordner wird gelesen (ordner.png: unbekannte Fassung)", ende == 0 and bild("ordner"), (ende, log))

server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), GitHub)
threading.Thread(target=server.serve_forever, daemon=True).start()
adresse = f"http://127.0.0.1:{server.server_port}/"
ende, log = lauf("update", ["Wait", "540,34"], "--update-url", adresse)
pruefe("Update lädt das Linux-Paket", ende == 0 and "Update: http://127.0.0.1/TKKG-Linux-x64.tar.gz" in log, (ende, log))
GitHub.paket = "macOS.zip"
ende, log = lauf("update-mac", ["Wait", "540,34"], "--update-url", adresse)
pruefe("Das Mac-Paket wird nicht angeboten", ende == 0 and "Update: " not in log and "failed" not in log, (ende, log))
ende, log = lauf("update-github", ["Wait"], "--update-url", GITHUB)
# 403 und 429 heißen, dass von dieser Adresse schon zu viele Anfragen kamen
pruefe("Das echte GitHub antwortet", ende == 0 and "libcurl" not in log
       and ("failed" not in log or "status 403" in log or "status 429" in log), (ende, log))
sys.exit(1 if fehler else 0)
