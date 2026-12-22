# TKKG Launcher

Eigenständige Engine für die TKKG-Abenteuer. Ziel ist ein Programm, das die Spieldaten von der eigenen CD oder ISO liest und die Spiele auf heutigen PCs ohne Zusatzprogramme abspielt.

Spieldateien sind hier nicht enthalten. Man braucht das Originalspiel.

## Stand

TKKG 1 (deutsche Fassung) läuft vom Start bis zum Abspann in einem eigenen Fenster mit Bild, Ton, Maus und Tastatur. Der automatische Durchlauf verhält sich genau wie in ScummVM.

Es fehlen noch der Launcher, das Lesen direkt aus der ISO und das Drucken. Bis dahin braucht das Programm einen Ordner mit den Dateien der CD.

## Spielen

    build\tkkg-launcher.exe --game "C:\Pfad\zu\TKKG 1"

F11 oder Alt+Eingabe schaltet das Vollbild um. Spielstände liegen im Benutzerordner unter `AppData\Roaming\TKKG Launcher`, mit `--data ORDNER` woanders. Ein Start ohne Angaben zeigt alle Schalter.

## Aufbau

| Ordner | Inhalt |
| --- | --- |
| `src/` | eigener Code: Start, Fenster, Ton, Eingabe und Dateien (`host`), Spieleliste (`game`), Testhilfe (`test`) |
| `src/compat/` | schlanke Ersatzdateien für Teile von ScummVM, die hier fehlen, etwa Menüs und Erkennung |
| `scummvm/` | Director-Engine und Bibliotheken aus ScummVM, an denselben Pfaden wie dort |
| `tests/` | automatischer Durchlauf |
| `engine-data/` | Schriften, nicht im Projekt enthalten (siehe unten) |
| `sdl3/` | SDL3-Entwicklerpaket, nicht im Projekt enthalten (siehe unten) |
| `quellen.txt` | ScummVM-Dateien, die gebaut werden |

Die ScummVM-Dateien stammen aus dem Stand `3afde3e269f`. Der erste Commit enthält sie unverändert. Was seitdem geändert wurde, zeigt:

    git diff $(git rev-list --max-parents=0 HEAD) -- scummvm

## Bauen

Unter Windows mit MSYS2 (UCRT64) und den Paketen für GCC, Make, pkgconf, zlib, libpng, libjpeg-turbo und FreeType. Dazu kommt SDL3 ab Version 3.4: Aus `SDL3-devel-…-mingw.tar.gz` von den [SDL-Releases](https://github.com/libsdl-org/SDL/releases) den Inhalt von `x86_64-w64-mingw32` nach `sdl3/` kopieren.

    make -j8

Das Programm braucht zum Laufen nur `SDL3.dll` neben sich und den Ordner `engine-data/`, der dort oder über `--engine-data` gefunden wird.

Für die Schriften `classicmacfonts.dat` und `macgui.dat` aus dem Ordner `dists/engine-data` von ScummVM nach `engine-data/` kopieren. Sie werden nicht mitgeliefert, weil noch zu klären ist, ob sie weitergegeben werden dürfen.

## Prüfen

    make pruefen SPIEL="C:/Pfad/zu/TKKG 1"

Der Test spielt TKKG 1 zweimal mit verschiedenen Zufallszahlen durch und vergleicht Spielstand, Szenenwechsel und Zufall mit der Referenz aus ScummVM. Protokolle und Bilder liegen danach in `laeufe/`.

`python tests/durchlauf.py ORDNER --fenster` macht dasselbe mit echten Fenstern. Bild und Eingaben gehen dann durch SDL3.

## Lizenz

GNU General Public License, Version 3 oder neuer, siehe `COPYING`. Die Director-Engine und die Bibliotheken sind das Werk des ScummVM-Teams, siehe `scummvm/COPYRIGHT` und `scummvm/AUTHORS`. Einzelne Teile stehen unter eigenen Lizenzen, siehe `scummvm/LICENSES`. SDL3 steht unter der zlib-Lizenz.

Dieses Projekt gehört nicht zu ScummVM und steht in keiner Verbindung zu den Rechteinhabern von TKKG.
