# TKKG Launcher

Eigenständige Engine für die TKKG-Abenteuer. Ziel ist ein Programm, das die Spieldaten von der eigenen CD oder ISO liest und die Spiele auf heutigen PCs ohne Zusatzprogramme abspielt.

Spieldateien sind hier nicht enthalten. Man braucht das Originalspiel.

## Stand

TKKG 1 (deutsche Fassung) läuft vom Start bis zum Abspann, bisher aber **ohne Fenster und ohne hörbaren Ton**: Bild und Ton werden berechnet, nur noch nicht ausgegeben. Der automatische Durchlauf verhält sich genau wie in ScummVM.

Als Nächstes kommen Fenster, Ton, Maus und Tastatur über SDL3, danach der Launcher.

## Aufbau

| Ordner | Inhalt |
| --- | --- |
| `src/` | eigener Code: Start, Systemschicht (`host`), Spieleliste (`game`), Testhilfe (`test`) |
| `src/compat/` | schlanke Ersatzdateien für Teile von ScummVM, die hier fehlen, etwa Menüs und Erkennung |
| `scummvm/` | Director-Engine und Bibliotheken aus ScummVM, an denselben Pfaden wie dort |
| `tests/` | automatischer Durchlauf |
| `engine-data/` | Schriften, nicht im Projekt enthalten (siehe unten) |
| `quellen.txt` | ScummVM-Dateien, die gebaut werden |

Die ScummVM-Dateien stammen aus dem Stand `3afde3e269f`. Der erste Commit enthält sie unverändert. Was seitdem geändert wurde, zeigt:

    git diff $(git rev-list --max-parents=0 HEAD) -- scummvm

## Bauen

Unter Windows mit MSYS2 (UCRT64) und den Paketen für GCC, Make, pkgconf, zlib, libpng, libjpeg-turbo und FreeType:

    make -j8

Danach `classicmacfonts.dat` und `macgui.dat` aus dem Ordner `dists/engine-data` von ScummVM nach `engine-data/` kopieren. Sie werden nicht mitgeliefert, weil noch zu klären ist, ob sie weitergegeben werden dürfen.

## Prüfen

    make pruefen SPIEL="C:/Pfad/zu/TKKG 1"

Der Test spielt TKKG 1 zweimal mit verschiedenen Zufallszahlen durch und vergleicht Spielstand, Szenenwechsel und Zufall mit der Referenz aus ScummVM. Protokolle und Bilder liegen danach in `laeufe/`.

## Lizenz

GNU General Public License, Version 3 oder neuer, siehe `COPYING`. Die Director-Engine und die Bibliotheken sind das Werk des ScummVM-Teams, siehe `scummvm/COPYRIGHT` und `scummvm/AUTHORS`. Einzelne Teile stehen unter eigenen Lizenzen, siehe `scummvm/LICENSES`.

Dieses Projekt gehört nicht zu ScummVM und steht in keiner Verbindung zu den Rechteinhabern von TKKG.
