# Detektiv Launcher

Inoffizielle, eigenständige Engine für die TKKG-Spiele 1 bis 9, von Katjas Geheimnis bis Voodoozauber. Ziel ist ein Programm, das die Spieldaten von der eigenen CD oder ISO liest und die Spiele auf heutigen PCs ohne Zusatzprogramme abspielt.

Spieldateien sind hier nicht enthalten. Man braucht das Originalspiel.

## Herunterladen

Die fertigen Programme liegen unter [Releases](https://github.com/jglock/detektiv-launcher/releases/latest) im Abschnitt "Assets":

- **Windows 10 oder neuer:** `Detektiv-Launcher-v…-Windows-x64.zip` laden, alles in einen eigenen Ordner entpacken und `Detektiv-Launcher.exe` starten. Windows kann beim ersten Start warnen, weil das Programm nicht signiert ist.
- **Mac:** `Detektiv-Launcher-v…-macOS.zip` laden. macOS blockiert den ersten Start, die Freigabe erklärt `LIESMICH.txt` in der ZIP. Das Spiel selbst wurde noch nicht auf einem echten Mac getestet.
- **Linux (64 Bit, ab Ubuntu 22.04 oder ähnlich neu):** `Detektiv-Launcher-v…-Linux-x64.tar.gz` laden, entpacken und `detektiv-launcher` starten. Hinweise zum Steam Deck stehen in `LIESMICH.txt`, auf einem echten Deck wurde es noch nicht getestet.

Danach wählst du im Launcher das Abbild deiner eigenen Spiel-CD aus. "Source code" ist nur der Quelltext und zum Spielen nicht nötig.

## Stand

TKKG 1 läuft auf Deutsch und Englisch vom Start bis zum Abspann in einem eigenen Fenster mit Bild, Ton, Maus und Tastatur. Der automatische Durchlauf verhält sich genau wie in ScummVM.

TKKG 2 läuft ebenfalls auf Deutsch und Englisch vom Start bis zum Abspann, mit Speichern und Laden.

TKKG 3 bis 9 laufen auf Deutsch und Englisch vom Start bis zum Abspann. TKKG 6 bis 9 zeigt das Programm in echten Farben statt mit 256 Farben. Auch hier wechselt die Sprache auf der Karte, und gespeichert wird beim Verlassen über EXIT. Ist eine Szene der CD beschädigt, nennt das Programm die Datei und kehrt zur Karte zurück.

Notizblock, Tipps, mehrere Fragen bei einem Besuch, die Optionen im laufenden Spiel und die Ränder für breite Bildschirme gibt es in allen neun Teilen.

Das Programm liest direkt aus dem Abbild der CD, es muss nichts entpackt werden. Es fehlt noch das Drucken.

## Spielen

Nach dem Start öffnet sich der Launcher. Dort wählst du oben das Spiel und dann das Abbild deiner Spiel-CD aus, er merkt es sich. Es gehen ISO-Dateien und vollständige Abbilder wie BIN/CUE, IMG und MDF, dazu ein Ordner oder das CD-Laufwerk.

Ohne den Launcher startet das Spiel so:

    build\detektiv-launcher.exe --game "C:\Pfad\zu\TKKG 1.iso"

Der Knopf "Optionen" im Launcher öffnet ein Fenster mit den Reitern "Enhancements", "Sprache", "Grafik", "Audio", "Controls" und "Updates". Im laufenden Spiel öffnet und schließt Escape dieselben Optionen, am Controller die Zurück-Taste (Back, View). Das Spiel steht so lange still, und jede Änderung gilt sofort.

Die Sprache lässt sich so mitten im Spiel wechseln, der Spielstand bleibt dabei erhalten. Der nächste Satz kommt in der neuen Sprache. Schilder und Texte im Bild wechseln beim nächsten Öffnen, und in den zwei Szenen mit der Geheimschrift und dem Computer gilt der Wechsel erst nach dem Verlassen. Wer im Launcher schon eine Sprache wählt, überspringt die Seite mit den Flaggen. Ab TKKG 2 gilt ein Wechsel, sobald du auf der Karte bist. Jedes Spiel merkt sich seine eigene Sprache.

Mit "Mehrere Fragen bei einem Besuch stellen" kannst du Personen mehrmals befragen, ohne den Ort neu zu besuchen. Ohne den Haken verhält sich das Spiel wie das Original.

Der Notizblock schreibt mit, was die Gespräche Wichtiges verraten, für jedes Spiel und jeden Spieler einzeln. Im Spiel öffnet und schließt ihn die Tabulatortaste, am Controller X. Gesammelt wird auch bei abgeschaltetem Notizblock, in `notizen.ini` bei den Spielständen.

Auf breiten Bildschirmen füllen Ränder den Platz links und rechts neben dem Bild, entweder ruhig dunkel oder als unscharfes Spielbild. Darauf liegen Knöpfe für Notizblock, Tipp, Optionen und Vollbild. Unter "Grafik" lässt sich beides wechseln oder abschalten. Das Bild des Spiels bleibt dabei vollständig und unverzerrt.

Wer nicht weiterkommt, klickt auf "Tipp" oder drückt F1, am Controller LB. Das Spiel fragt erst nach, gibt dann einen Hinweis in die richtige Richtung und zeigt nur auf Wunsch, was wirklich als Nächstes zu tun ist. Die Tipps richten sich nach dem Spielstand.

Das Spiel lässt sich auch mit einem Controller bedienen: Der linke Stick bewegt den Mauszeiger schnell, der rechte und das Steuerkreuz langsam. Die untere Taste (A), der rechte Trigger und RB klicken, B ist die rechte Maustaste, Y öffnet und schließt eine Tastatur im Bild, X den Notizblock, LB den Tipp, die Zurück-Taste die Optionen, und Start schaltet das Vollbild um. Im Launcher wählt das Steuerkreuz oder der linke Stick aus.

Lautstärke, Vollbild, Fenstergröße und ein weiches statt scharfes Bild stellst du in den Optionen ein. Zur Auswahl stehen nur Fenstergrößen, die auf den Bildschirm passen, auf dem das Fenster liegt. Das Vollbild nutzt immer dessen volle Auflösung. F11 oder Alt+Eingabe schaltet das Vollbild auch im Spiel um, auf dem Mac Cmd+F. Spielstände liegen im Benutzerordner unter `AppData\Roaming\Detektiv Launcher` oder in einem Ordner `spielstaende` neben der EXE, falls es ihn gibt, mit `--data ORDNER` woanders. Auf dem Mac ist es `~/Library/Application Support/Detektiv Launcher`, unter Linux `~/.local/share/Detektiv Launcher`. Den Ordner `TKKG Launcher` aus Versionen bis 1.1.0 übernimmt das Programm beim ersten Start. Alle Schalter stehen in `src/main.cpp`.

## Updates

Der Launcher fragt beim Start auf GitHub nach dem neuesten Release. Gibt es eine neuere Version, erscheint oben rechts ein grüner Knopf, der sie lädt, installiert und den Launcher neu startet. Die Suche beim Start lässt sich im Launcher abschalten. Dabei wird nur der Name und die Version des Programms übertragen. Startet RecompLauncher das Programm, ist die Funktion aus, denn dann kümmert der sich um Updates.

Der Launcher prüft die geladene Datei mit der Prüfsumme von GitHub. Ersetzt werden nur Dateien aus dem Paket, jede in einem Schritt und das Programm zuletzt. Nach einem Abbruch startet also immer eine vollständige Version, und das Update wird wieder angeboten. Spielstände und Einstellungen fasst es nicht an.

Auf dem Mac lädt der Knopf die neue Version mit dem Browser, und der Spieler ersetzt die App selbst. Unter Linux ist es genauso mit dem entpackten Ordner. Jedes System bietet nur sein eigenes Paket an.

So entsteht ein Release, das der Launcher findet (nur in einem öffentlichen Repository, denn er meldet sich nicht an):

1. Version in `src/version.h` erhöhen und `paket/NEUES.md` neu schreiben.
2. `make paket` ausführen.
3. Auf GitHub ein Release mit dem Tag `v` und der Version anlegen, zum Beispiel `v1.2.0`, und die ZIP-Datei unter ihrem Namen anhängen. Als Beschreibung den Text aus `paket/NEUES.md` einfügen. Vorabversionen bietet der Launcher nicht an.
4. Für den Mac zusätzlich `Detektiv-Launcher-v…-macOS.zip` unter ihrem Namen anhängen, sonst bietet der Launcher dort kein Update an. Dasselbe gilt für Linux und `Detektiv-Launcher-v…-Linux-x64.tar.gz`.

Den Text des Releases zeigt der Launcher unter "Neu in Version ..." an, nach einem Update einmal von selbst. Er versteht einfaches Markdown: Überschriften, Listen, Fettdruck und Links. Der Text für die aktuelle Version steht in `paket/NEUES.md`.

`python tests/ausprobieren.py` startet den Launcher mit einem nachgebauten GitHub, das die Version aus `build/paket/` anbietet. So lässt sich ein Update ohne Release von Hand ausprobieren.

## Aufbau

| Ordner | Inhalt |
| --- | --- |
| `src/` | eigener Code: Start, Fenster, Ton, Eingabe und Dateien (`host`), Spieleliste (`game`), Auswahlfenster (`launcher`), Testhilfe (`test`) |
| `src/compat/` | schlanke Ersatzdateien für Teile von ScummVM, die hier fehlen, etwa Menüs und Erkennung |
| `scummvm/` | Director-Engine und Bibliotheken aus ScummVM, an denselben Pfaden wie dort |
| `tests/` | automatischer Durchlauf |
| `engine-data/` | Mac-Schriften für Vergleiche mit ScummVM, nicht im Projekt enthalten (siehe unten) |
| `resources/` | Schrift für Launcher und Spiel (Liberation Sans) |
| `paket/` | Dateien und Skript für das Paket |
| `sdl3/` | SDL3-Entwicklerpaket, nicht im Projekt enthalten (siehe unten) |
| `quellen.txt` | ScummVM-Dateien, die gebaut werden |

Die ScummVM-Dateien stammen aus dem Stand `3afde3e269f`. Der erste Commit enthält sie unverändert. Was seitdem geändert wurde, zeigt:

    git diff $(git rev-list --max-parents=0 HEAD) -- scummvm

## Bauen

Unter Windows mit MSYS2 (UCRT64) und den Paketen für GCC, Make, pkgconf, zlib, libpng, libjpeg-turbo und FreeType. Dazu kommt SDL3 ab Version 3.4: Aus `SDL3-devel-…-mingw.tar.gz` von den [SDL-Releases](https://github.com/libsdl-org/SDL/releases) den Inhalt von `x86_64-w64-mingw32` nach `sdl3/` kopieren.

    make -j8

Das Programm braucht zum Laufen nur `SDL3.dll` neben sich.

    make exe

legt `Detektiv-Launcher.exe` zum Doppelklicken in den Projektordner.

    make paket

packt daraus die ZIP-Datei für andere PCs nach `build/paket/`, mit Lizenztexten und der `recomplauncher.json` für RecompLauncher. Die Version steht in `src/version.h`. Zu jeder Veröffentlichung gehört der passende Quelltext. Die Quellen der Bibliotheken stehen in `paket/QUELLEN.txt`, die Datei gehört zu jedem Release und muss zu den verwendeten Versionen passen.

Wer genau dieselbe Schrift wie in ScummVM sehen will, kopiert `classicmacfonts.dat` und `macgui.dat` aus dessen Ordner `dists/engine-data` nach `engine-data/` und übergibt den Ordner mit `--engine-data`. Ohne sie nimmt das Programm Liberation Sans. Mitgeliefert werden sie nicht, weil unklar ist, ob sie weitergegeben werden dürfen.

### Mac

`paket/mac.sh` baut auf einem Mac die ZIP-Datei `Detektiv-Launcher-v…-macOS.zip`. Die App darin läuft auf Apple Silicon (ab macOS 11) und Intel (ab macOS 10.13). Das Skript lädt die Bibliotheken selbst als Quelltext und braucht nur die Befehlszeilenwerkzeuge von Xcode und CMake.

Ohne eigenen Mac baut GitHub das Paket, danach liegt es bei dem Lauf unter "Artifacts":

    gh workflow run mac.yml --ref ZWEIG

Das geht, sobald `mac.yml` im Hauptzweig liegt. In einem privaten Repository zählt jede Minute zum Freikontingent von GitHub, deshalb startet der Bau nur von Hand.

Die App ist nicht von Apple geprüft. Wie man sie beim ersten Start freigibt, steht in `paket/LIESMICH-Mac.txt`.

### Linux

`paket/linux.sh` baut unter Ubuntu 22.04 das Archiv `Detektiv-Launcher-v…-Linux-x64.tar.gz`, auch in WSL. Ein neueres System geht auch, dann läuft das Programm aber nicht mehr auf älteren. SDL3, FreeType, libpng und libjpeg-turbo lädt das Skript selbst als Quelltext. Diese Pakete müssen vorher da sein:

    apt-get install --no-install-recommends build-essential cmake git ca-certificates pkg-config python3 xvfb xauth zlib1g-dev libcurl4-openssl-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev libxkbcommon-dev libwayland-dev wayland-protocols libdecor-0-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libdrm-dev libgbm-dev libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev

## Prüfen

    make pruefen SPIEL="C:/Pfad/zu/TKKG 1"

Der Test spielt TKKG 1 zweimal mit verschiedenen Zufallszahlen durch und vergleicht Spielstand, Szenenwechsel und Zufall mit der Referenz aus ScummVM. Protokolle und Bilder liegen danach in `laeufe/`.

`python tests/durchlauf.py ORDNER --fenster` macht dasselbe mit echten Fenstern. Statt des Ordners geht überall auch ein CD-Abbild. Bild und Eingaben gehen dann durch SDL3.

`python tests/durchlauf.py ORDNER --controller` spielt mit einem nachgebauten Controller. `python tests/tastatur.py ORDNER` prüft die Tastatur im Bild.

`python tests/durchlauf.py ORDNER --englisch` spielt die englische Fassung. `python tests/wege.py ORDNER` spielt abgelaufene Zeit, falsches Gleis und den zweiten Versuch.

`python tests/mehrfragen.py ORDNER` stellt an jedem Ort mehrere Fragen und prüft, dass die Handlung mit dieser Option gleich bleibt. `python tests/notizen.py ORDNER` prüft den Notizblock und ob jede Notiz erreichbar ist. `python tests/optionen.py ORDNER` wechselt mitten im Spiel Sprache und Optionen und prüft, dass die Handlung gleich bleibt (nach `durchlauf.py`, dessen Ergebnis er vergleicht). `python tests/tipps.py ORDNER` prüft, dass an jeder Stelle der passende Tipp kommt, und die Knöpfe auf den Rändern.

Mit der Umgebungsvariable `TKKG_PROGRAMM` prüfen alle Tests ein anderes Programm, zum Beispiel das entpackte Paket.

`make pruefen-teil2 SPIEL="C:/Pfad/zu/TKKG 2"` spielt TKKG 2 nach der Komplettlösung auf Deutsch und Englisch durch und prüft Speichern, Laden, die Sprachwahl, die Tipps und den Notizblock.

`make pruefen-teile NUMMER=5 SPIEL="C:/Pfad/zu/TKKG 5"` spielt einen der Teile 3 bis 9 auf Deutsch und Englisch bis zum Abspann und vergleicht dabei Tipps und Notizblock mit dem Verlauf des Falls. Die langen Teile brauchen dafür Stunden. In den Teilen 5 bis 9 prüft `tests/speichern.py` danach Speichern und Laden.

`python tests/launcher.py ABBILD [TKKG 2]` prüft den Launcher, ohne ein Fenster zu zeigen.

`make pruefen-update` prüft die Updates mit einem nachgebauten GitHub auf dem eigenen PC, auch mit kaputten Paketen und Abbrüchen mittendrin.

`python3 tests/mac.py APP ORDNER` prüft auf einem Mac das fertige Paket ohne Spieldateien. GitHub macht das nach jedem Bau auf beiden Prozessoren.

`xvfb-run -a python3 tests/linux.py PROGRAMM ORDNER` prüft das fertige Linux-Paket ohne Spieldateien. Mit `TKKG_PROGRAMM` laufen dort auch alle Tests, die das Spiel brauchen.

## Lizenz

GNU General Public License, Version 3 oder neuer, siehe `COPYING`. Die Director-Engine und die Bibliotheken sind das Werk des ScummVM-Teams, siehe `scummvm/COPYRIGHT` und `scummvm/AUTHORS`. Einzelne Teile stehen unter eigenen Lizenzen, siehe `scummvm/LICENSES`. SDL3 steht unter der zlib-Lizenz, Liberation Sans unter der SIL Open Font License (`scummvm/LICENSES/COPYING.OFL`).

Die ScummVM-Dateien wurden seit Dezember 2026 für dieses Projekt geändert.

Dies ist ein inoffizielles Fanprojekt. TKKG und andere Namen gehören ihren jeweiligen Inhabern und sagen hier nur, für welches Spiel das Programm gedacht ist. Dieses Projekt gehört nicht zu ScummVM und steht in keiner Verbindung zu den Rechteinhabern von TKKG.
