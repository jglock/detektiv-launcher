"""Prüft das Mac-Paket ohne Spieldateien: Start, Fenster, CD-Abbild lesen, Einstellungen, Updates.

Aufruf auf einem Mac: python3 tests/mac.py "PFAD/Detektiv Launcher.app" ZIELORDNER

Im Zielordner liegen danach die Bilder des Launchers. Ein kleines selbst gemachtes
Abbild ersetzt die CD. Ob das Spiel läuft, lässt sich so nicht prüfen.
"""
import http.server
import json
import os
import platform
import shutil
import subprocess
import sys
import threading

APP = os.path.abspath(sys.argv[1])
ZIEL = os.path.abspath(sys.argv[2])
PROGRAMM = os.path.join(APP, "Contents", "MacOS", "Detektiv Launcher")
GITHUB = "https://api.github.com/repos/jglock/detektiv-launcher/releases/latest"
fehler = 0


def pruefe(name, gut, mehr=""):
    global fehler
    fehler += not gut
    print("GUT   " if gut else "FEHLER", name, "" if gut else mehr, flush=True)


def lauf(name, eingaben, *mehr, sichtbar=False):
    umgebung = dict(os.environ)
    if not sichtbar:
        umgebung.update(SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    log = os.path.join(ZIEL, name + ".log")
    ende = subprocess.run([PROGRAMM, "--data", os.path.join(ZIEL, "daten"), "--log", log, "--launcher-input", "|".join(eingaben),
                           "--launcher-picture", os.path.join(ZIEL, name + ".png"), *mehr], env=umgebung, timeout=60).returncode
    with open(log, encoding="utf-8", errors="replace") as datei:
        return ende, datei.read()


def bild(name):
    pfad = os.path.join(ZIEL, name + ".png")
    return os.path.exists(pfad) and os.path.getsize(pfad) > 5000


class GitHub(http.server.BaseHTTPRequestHandler):
    paket = "macOS"

    def do_GET(self):
        antwort = json.dumps({"tag_name": "v9.0.0", "body": "## Test\n\n- Für den **Mac**", "assets": [{
            "name": f"Detektiv-Launcher-v9.0.0-{self.paket}.zip", "size": 1000, "digest": "sha256:" + "0" * 64,
            "browser_download_url": f"http://127.0.0.1/TKKG-{self.paket}.zip"}]}).encode()
        self.send_response(200)
        self.end_headers()
        self.wfile.write(antwort)

    def log_message(self, *angaben):
        pass


shutil.rmtree(ZIEL, ignore_errors=True)
os.makedirs(os.path.join(ZIEL, "cd", "Ordner"))
print(platform.platform(), platform.machine())

arten = subprocess.run(["lipo", "-archs", PROGRAMM], capture_output=True, text=True).stdout.split()
pruefe("Für beide Prozessoren", sorted(arten) == ["arm64", "x86_64"], arten)
fremd = [z.split()[0] for z in subprocess.run(["otool", "-L", PROGRAMM], capture_output=True, text=True).stdout.splitlines()
         if z.startswith("\t") and not z.strip().startswith(("/usr/lib/", "/System/"))]
pruefe("Braucht nur, was jeder Mac hat", not fremd, fremd)

ende, log = lauf("start", ["Down"])
pruefe("Launcher startet ohne Bildschirm", ende == 0 and bild("start"), (ende, log))
ende, log = lauf("fenster", ["Down"], sichtbar=True)
pruefe("Launcher öffnet ein echtes Fenster", ende == 0 and bild("fenster"), (ende, log))

# Eine Datei mit dem Namen des Spiels genügt, damit der Launcher eine unbekannte Fassung meldet
with open(os.path.join(ZIEL, "cd", "TKKG1_95.EX_"), "wb") as datei:
    datei.write(b"x" * 9000)
abbild = os.path.join(ZIEL, "Übung für TKKG.iso")
subprocess.run(["hdiutil", "makehybrid", "-quiet", "-iso", "-joliet", "-o", abbild, os.path.join(ZIEL, "cd")], check=True)
ende, log = lauf("abbild", ["=" + abbild])
pruefe("CD-Abbild wird gelesen (abbild.png: unbekannte Fassung)", ende == 0 and "Disc image: 2048 bytes per sector, Joliet" in log, (ende, log))
ende, log = lauf("ordner", ["=" + os.path.join(ZIEL, "cd")])
pruefe("Ordner wird gelesen (ordner.png: unbekannte Fassung)", ende == 0 and bild("ordner"), (ende, log))

lauf("weich", ["112,386", "268,38", "200,160"])  # Optionen, Grafik, Weiches Bild
with open(os.path.join(ZIEL, "daten", "einstellungen.ini"), encoding="utf-8") as datei:
    pruefe("Einstellungen werden gespeichert", "weich=ja" in datei.read())

server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), GitHub)
threading.Thread(target=server.serve_forever, daemon=True).start()
adresse = f"http://127.0.0.1:{server.server_port}/"
ende, log = lauf("update", ["Wait", "540,34"], "--update-url", adresse)
pruefe("Update lädt das Mac-Paket", ende == 0 and "Update: http://127.0.0.1/TKKG-macOS.zip" in log, (ende, log))
GitHub.paket = "Windows-x64"
ende, log = lauf("update-windows", ["Wait", "540,34"], "--update-url", adresse)
pruefe("Das Windows-Paket wird nicht angeboten", ende == 0 and "Update: " not in log and "failed" not in log, (ende, log))
ende, log = lauf("update-github", ["Wait"], "--update-url", GITHUB)
# 403 und 429 heißen, dass von dieser Adresse schon zu viele Anfragen kamen. Die Rechner von GitHub teilen sich ihre.
pruefe("Das echte GitHub antwortet", ende == 0 and ("failed" not in log or "status 403" in log or "status 429" in log), (ende, log))
sys.exit(1 if fehler else 0)
