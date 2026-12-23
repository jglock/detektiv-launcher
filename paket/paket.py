"""Packt das fertige Programm mit allen Lizenztexten in eine ZIP-Datei.

Aufruf über "make paket", dort steht auch die Version.
"""
import os
import shutil
import subprocess
import sys
import zipfile

WURZEL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# Bibliotheken, die fest im Programm stecken, mit den Namen ihrer Lizenzordner in MSYS2
BIBLIOTHEKEN = ["freetype", "harfbuzz", "glib2", "graphite2", "brotli", "bzip2", "libpng", "libjpeg-turbo", "zlib",
                "pcre2", "gettext-runtime", "libiconv", "gcc-libs", "winpthreads", "crt"]


def main(version, lizenzen):
    name = f"Detektiv-Launcher-v{version}-Windows-x64"
    ordner = os.path.join(WURZEL, "build", "paket", name)
    shutil.rmtree(ordner, ignore_errors=True)
    os.makedirs(ordner)

    def lege(quelle, ziel):
        ziel = os.path.join(ordner, ziel)
        os.makedirs(os.path.dirname(ziel), exist_ok=True)
        shutil.copyfile(os.path.join(WURZEL, quelle), ziel)

    subprocess.run(["strip", "-o", os.path.join(ordner, "Detektiv-Launcher.exe"),
                    os.path.join(WURZEL, "build", "detektiv-launcher.exe")], check=True)
    lege("build/SDL3.dll", "SDL3.dll")
    lege("paket/recomplauncher.json", "recomplauncher.json")
    lege("paket/LIESMICH.txt", "LIESMICH.txt")
    lege("COPYING", "lizenzen/GPL-3.0.txt")
    lege("sdl3/LICENSE.txt", "lizenzen/SDL3.txt")
    lege("scummvm/COPYRIGHT", "lizenzen/scummvm/COPYRIGHT.txt")
    lege("scummvm/AUTHORS", "lizenzen/scummvm/AUTHORS.txt")
    for datei in os.listdir(os.path.join(WURZEL, "scummvm", "LICENSES")):
        lege(f"scummvm/LICENSES/{datei}", f"lizenzen/scummvm/{datei.replace('.txt', '')}.txt")
    for bibliothek in BIBLIOTHEKEN:
        for pfad, _, dateien in os.walk(os.path.join(lizenzen, bibliothek)):
            for datei in dateien:
                quelle = os.path.join(pfad, datei)
                teil = os.path.relpath(quelle, lizenzen).replace("\\", "/")
                lege(quelle, f"lizenzen/bibliotheken/{teil}")
        if not os.path.isdir(os.path.join(ordner, "lizenzen", "bibliotheken", bibliothek)):
            sys.exit(f"Lizenztext fehlt: {bibliothek}")

    ziel = ordner + ".zip"
    with zipfile.ZipFile(ziel, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as archiv:
        for pfad, _, dateien in os.walk(ordner):
            for datei in sorted(dateien):
                voll = os.path.join(pfad, datei)
                archiv.write(voll, os.path.relpath(voll, ordner))
    print(f"{ziel}: {os.path.getsize(ziel) / 1e6:.1f} MB")


main(*sys.argv[1:])
