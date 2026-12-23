#!/bin/bash
# Baut das Linux-Paket nach build/paket/ (oder $BAU/paket/). Gebaut wird auf
# Ubuntu 22.04: Das Programm läuft dann auf allem, was mindestens so neu ist,
# auch auf dem Steam Deck. Die nötigen Ubuntu-Pakete stehen in der README.
set -euo pipefail
cd "$(dirname "$0")/.."

WURZEL=$PWD
BAU=${BAU:-$WURZEL/build}
QUELLEN=$BAU/quellen
LIBS=$BAU/linux/libs
VERSION=$(sed -n 's/.define TKKG_VERSION "\(.*\)"/\1/p' src/version.h)
KERNE=${KERNE:-$(nproc)}

# Dieselben Stände wie in paket/mac.sh. Der Commit legt den Inhalt genau fest.
hole() { # NAME ADRESSE COMMIT
	[ -e "$QUELLEN/$1/.git/fertig" ] && return
	rm -rf "${QUELLEN:?}/$1"
	git init -q "$QUELLEN/$1"
	git -C "$QUELLEN/$1" fetch -q --depth 1 "https://github.com/$2" "$3"
	git -C "$QUELLEN/$1" checkout -q FETCH_HEAD
	[ "$(git -C "$QUELLEN/$1" rev-parse HEAD)" = "$3" ]
	touch "$QUELLEN/$1/.git/fertig"
}
baue() { # NAME [CMAKE-SCHALTER ...]
	local name=$1; shift
	cmake -S "$QUELLEN/$name" -B "$BAU/linux/bibliotheken/$name" -DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_INSTALL_PREFIX="$LIBS" -DCMAKE_INSTALL_LIBDIR=lib "$@" > "$BAU/linux/$name.log" 2>&1 \
		&& cmake --build "$BAU/linux/bibliotheken/$name" --target install -j "$KERNE" >> "$BAU/linux/$name.log" 2>&1 \
		|| { tail -50 "$BAU/linux/$name.log"; return 1; }
}
alle() { # wartet auf alle Aufträge im Hintergrund und scheitert, wenn einer scheitert
	local auftrag
	for auftrag in $(jobs -p); do wait "$auftrag"; done
}

mkdir -p "$BAU/linux" "$QUELLEN"
hole SDL libsdl-org/SDL 4efb4a0d95e8187a77f2574d197e6843e483c5bf &                         # 3.4.22
hole libpng pnggroup/libpng 3061454d980de7d53608f594194cfac722721d2a &                      # 1.6.58
hole freetype freetype/freetype 0a0221a1347e2f1e07c395263540026e9a0aa7c7 &                  # 2.14.3
hole libjpeg-turbo libjpeg-turbo/libjpeg-turbo c85e6b905bf237038faa936dab160ebfc5da0344 &   # 3.2.0
alle
if [ ! -e "$LIBS/fertig" ]; then
	# SDL bricht ab, wenn ein Paket für X11 oder Wayland fehlt. Was es sonst nicht
	# findet, lässt es still weg, deshalb prüft tests/linux.py den Ton.
	baue SDL -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DSDL_X11=ON -DSDL_WAYLAND=ON &
	baue libpng -DPNG_SHARED=OFF -DPNG_TESTS=OFF -DPNG_TOOLS=OFF &
	baue freetype -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON &
	baue libjpeg-turbo -DENABLE_SHARED=OFF -DWITH_SIMD=OFF -DWITH_TURBOJPEG=OFF -DWITH_TOOLS=OFF -DWITH_TESTS=OFF &
	alle
	touch "$LIBS/fertig"
fi
make -j "$KERNE" BUILD="$BAU/linux/programm" LIBS="$LIBS"

NAME=Detektiv-Launcher-v$VERSION-Linux-x64
ORDNER=$BAU/paket/$NAME
rm -rf "$ORDNER" "$ORDNER.tar.gz"
mkdir -p "$ORDNER/lizenzen/scummvm" "$ORDNER/lizenzen/bibliotheken"
strip -o "$ORDNER/detektiv-launcher" "$BAU/linux/programm/detektiv-launcher"

cp paket/LIESMICH-Linux.txt "$ORDNER/LIESMICH.txt"
cp COPYING "$ORDNER/lizenzen/GPL-3.0.txt"
cp scummvm/COPYRIGHT "$ORDNER/lizenzen/scummvm/COPYRIGHT.txt"
cp scummvm/AUTHORS "$ORDNER/lizenzen/scummvm/AUTHORS.txt"
for DATEI in scummvm/LICENSES/*; do
	cp "$DATEI" "$ORDNER/lizenzen/scummvm/$(basename "$DATEI" .txt).txt"
done
cp "$QUELLEN/SDL/LICENSE.txt" "$ORDNER/lizenzen/SDL3.txt"
cp "$QUELLEN/libpng/LICENSE" "$ORDNER/lizenzen/bibliotheken/libpng.txt"
cp "$QUELLEN/freetype/docs/FTL.TXT" "$ORDNER/lizenzen/bibliotheken/freetype.txt"
cp "$QUELLEN/libjpeg-turbo/LICENSE.md" "$ORDNER/lizenzen/bibliotheken/libjpeg-turbo.txt"

# Unter /mnt/c sind alle Dateien ausführbar, im Paket soll es nur das Programm sein
find "$ORDNER" -type d -exec chmod 755 {} + -o -type f -exec chmod 644 {} +
chmod 755 "$ORDNER/detektiv-launcher"
tar -C "$BAU/paket" --owner=0 --group=0 --sort=name -czf "$ORDNER.tar.gz" "$NAME"
ls -l "$ORDNER.tar.gz"
