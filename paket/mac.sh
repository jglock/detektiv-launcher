#!/bin/bash
# Baut das Mac-Paket für Apple Silicon und Intel nach build/paket/.
# Braucht einen Mac mit den Xcode-Befehlszeilenwerkzeugen, CMake und Git.
set -euo pipefail
cd "$(dirname "$0")/.."

WURZEL=$PWD
QUELLEN=$WURZEL/build/quellen
VERSION=$(sed -n 's/.define TKKG_VERSION "\(.*\)"/\1/p' src/version.h)
KERNE=$(sysctl -n hw.ncpu)

# Dieselben Versionen wie im Windows-Paket. Der Commit legt den Inhalt genau fest.
hole() { # NAME ADRESSE COMMIT
	[ -d "$QUELLEN/$1" ] && return
	git init -q "$QUELLEN/$1"
	git -C "$QUELLEN/$1" fetch -q --depth 1 "https://github.com/$2" "$3"
	git -C "$QUELLEN/$1" checkout -q FETCH_HEAD
	[ "$(git -C "$QUELLEN/$1" rev-parse HEAD)" = "$3" ]
}
hole SDL libsdl-org/SDL 4efb4a0d95e8187a77f2574d197e6843e483c5bf                         # 3.4.22
hole libpng pnggroup/libpng 3061454d980de7d53608f594194cfac722721d2a                      # 1.6.58
hole freetype freetype/freetype 0a0221a1347e2f1e07c395263540026e9a0aa7c7                  # 2.14.3
hole libjpeg-turbo libjpeg-turbo/libjpeg-turbo c85e6b905bf237038faa936dab160ebfc5da0344   # 3.2.0

PROGRAMME=()
for ART in arm64 x86_64; do
	# Die ältesten Systeme, für die SDL3 und die Apple-Werkzeuge noch bauen
	[ $ART = arm64 ] && export MACOSX_DEPLOYMENT_TARGET=11.0 || export MACOSX_DEPLOYMENT_TARGET=10.13
	BAU=$WURZEL/build/$ART
	LIBS=$BAU/libs
	baue() { # NAME [CMAKE-SCHALTER ...]
		local name=$1; shift
		cmake -S "$QUELLEN/$name" -B "$BAU/bibliotheken/$name" -DCMAKE_BUILD_TYPE=Release \
			-DCMAKE_OSX_ARCHITECTURES=$ART -DCMAKE_SYSTEM_NAME=Darwin -DCMAKE_SYSTEM_PROCESSOR=$ART \
			-DCMAKE_INSTALL_PREFIX="$LIBS" -DCMAKE_INSTALL_LIBDIR=lib "$@" > "$BAU/$name.log" \
			&& cmake --build "$BAU/bibliotheken/$name" --target install -j "$KERNE" >> "$BAU/$name.log" \
			|| { tail -50 "$BAU/$name.log"; return 1; }
	}
	mkdir -p "$BAU"
	if [ ! -e "$LIBS/fertig" ]; then
		baue SDL -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF
		baue libpng -DPNG_SHARED=OFF -DPNG_FRAMEWORK=OFF -DPNG_TESTS=OFF -DPNG_TOOLS=OFF
		baue freetype -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON
		baue libjpeg-turbo -DENABLE_SHARED=OFF -DWITH_SIMD=OFF -DWITH_TURBOJPEG=OFF -DWITH_TOOLS=OFF -DWITH_TESTS=OFF
		touch "$LIBS/fertig"
	fi
	make -j "$KERNE" BUILD="build/$ART" LIBS="$LIBS" CXX="clang++ -arch $ART"
	PROGRAMME+=("$BAU/detektiv-launcher")
done

NAME=Detektiv-Launcher-v$VERSION-macOS
ORDNER=$WURZEL/build/paket/$NAME
APP="$ORDNER/Detektiv Launcher.app"
rm -rf "$ORDNER" "$ORDNER.zip"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources" "$ORDNER/lizenzen/scummvm" "$ORDNER/lizenzen/bibliotheken"
lipo -create "${PROGRAMME[@]}" -output "$APP/Contents/MacOS/Detektiv Launcher"
strip -S -x "$APP/Contents/MacOS/Detektiv Launcher"
sed "s/@VERSION@/$VERSION/g" paket/Info.plist > "$APP/Contents/Info.plist"
plutil -lint "$APP/Contents/Info.plist"

cp paket/LIESMICH-Mac.txt "$ORDNER/LIESMICH.txt"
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

# Ohne diese Unterschrift startet auf Apple Silicon gar nichts. Sie ersetzt keine von Apple.
codesign --force --sign - "$APP"
codesign --verify --strict --verbose "$APP"
ditto -c -k --keepParent "$ORDNER" "$ORDNER.zip"
ls -l "$ORDNER.zip"
