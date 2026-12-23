# Builds the TKKG Launcher with GNU Make and GCC (Windows, MSYS2 UCRT64).
#   make -j8          program in build/
#   make exe         TKKG-Launcher.exe in this folder, ready for a double click
#   make paket       ZIP file for other PCs in build/paket/
#   make pruefen SPIEL=FOLDER    plays the game by script and compares it with
#                                the reference (needs Python on the PATH)

CXX      ?= g++
BUILD    := build
VERSION  := $(shell sed -n 's/.define TKKG_VERSION "\(.*\)"/\1/p' src/version.h)
PROGRAM  := $(BUILD)/tkkg-launcher.exe

PACKAGES := libpng zlib freetype2 libjpeg
SDL      := sdl3
CPPFLAGS += -DHAVE_CONFIG_H -Isrc -Isrc/compat -Iscummvm -Iscummvm/engines -isystem $(SDL)/include $(shell pkg-config --cflags $(PACKAGES))
CXXFLAGS ?= -O2 -g
CXXFLAGS += -std=gnu++11 -fno-operator-names -Wall -Wno-unused-parameter -Wno-empty-body -Wno-unknown-pragmas -Wno-reorder \
            -Wno-address-of-packed-member -Wno-stringop-overflow -Wno-stringop-truncation -Werror=return-type
# Everything but SDL3 goes into the program itself
LDFLAGS  += -static -mwindows
LDLIBS   += $(SDL)/lib/libSDL3.dll.a $(shell pkg-config --static --libs $(PACKAGES))

CPPFLAGS += -DWIN32 -DUNICODE -D_UNICODE
LDLIBS   += -lole32 -luuid -lshell32 -lwinhttp -lbcrypt

OWN      := $(sort $(wildcard src/*.cpp src/*/*.cpp))
SCUMMVM  := $(shell cat quellen.txt)
OBJECTS  := $(patsubst %.cpp,$(BUILD)/%.o,$(OWN) $(SCUMMVM))

all: $(PROGRAM) $(BUILD)/SDL3.dll

$(BUILD)/SDL3.dll: $(SDL)/bin/SDL3.dll
	@mkdir -p $(@D)
	@cp $< $@

$(PROGRAM): $(OBJECTS)
	@echo "LINK $@"
	@$(CXX) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

$(BUILD)/%.o: %.cpp
	@mkdir -p $(@D)
	@echo "CXX  $<"
	@$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c -o $@ $<

pruefen: all
	python tests/durchlauf.py "$(SPIEL)"
	python tests/fragen.py "$(SPIEL)"
	python tests/durchlauf.py "$(SPIEL)" --englisch
	python tests/wege.py "$(SPIEL)"
	python tests/mehrfragen.py "$(SPIEL)"

# The update test copies the program a lot, so it takes the small one of the package
pruefen-update: paket
	TKKG_PROGRAMM="$(BUILD)/paket/TKKG-Launcher-v$(VERSION)-Windows-x64/TKKG-Launcher.exe" python tests/update.py
	TKKG_PROGRAMM="$(BUILD)/paket/TKKG-Launcher-v$(VERSION)-Windows-x64/TKKG-Launcher.exe" python tests/update.py belegt
	TKKG_PROGRAMM="$(BUILD)/paket/TKKG-Launcher-v$(VERSION)-Windows-x64/TKKG-Launcher.exe" python tests/update.py abbruch

exe: all
	strip -o TKKG-Launcher.exe $(PROGRAM)
	cp $(BUILD)/SDL3.dll SDL3.dll

paket: all
	python paket/paket.py $(VERSION) "$(shell cygpath -m /ucrt64/share/licenses)"

clean:
	rm -rf $(BUILD)

.PHONY: all exe paket pruefen pruefen-update clean

-include $(OBJECTS:.o=.d)
