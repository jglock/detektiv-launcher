# Builds the Detektiv Launcher with GNU Make and GCC (Windows, MSYS2 UCRT64).
# On macOS paket/mac.sh calls it once for every kind of processor, on Linux
# paket/linux.sh calls it.
#   make -j8          program in build/
#   make exe         Detektiv-Launcher.exe in this folder, ready for a double click
#   make paket       ZIP file for other PCs in build/paket/
#   make pruefen SPIEL=FOLDER    plays the game by script and compares it with
#                                the reference (needs Python on the PATH)

CXX      ?= g++
BUILD    := build
VERSION  := $(shell sed -n 's/.define TKKG_VERSION "\(.*\)"/\1/p' src/version.h)

WARNINGS := -Wall -Wno-unused-parameter -Wno-empty-body -Wno-unknown-pragmas -Wno-reorder -Werror=return-type
CPPFLAGS += -DHAVE_CONFIG_H -Isrc -Isrc/compat -Iscummvm -Iscummvm/engines
CXXFLAGS ?= -O2 -g
SCUMMVM  := $(shell cat quellen.txt)

SYSTEM   := $(shell uname -s)

ifeq ($(SYSTEM),Darwin)

# LIBS is the folder with the libraries that paket/mac.sh has built
PROGRAM  := $(BUILD)/detektiv-launcher
CPPFLAGS += -DPOSIX -DMACOSX -isystem $(LIBS)/include -isystem $(LIBS)/include/freetype2
CXXFLAGS += -std=gnu++11 -fno-operator-names $(WARNINGS) -Wno-undefined-var-template
LDLIBS   += $(LIBS)/lib/libSDL3.a $(LIBS)/lib/libfreetype.a $(LIBS)/lib/libpng16.a $(LIBS)/lib/libjpeg.a -lz -lcurl \
            $(filter-out -lSDL3 -L%,$(shell sed -n 's/^Libs[.a-z]*://p' $(LIBS)/lib/pkgconfig/sdl3.pc))
# Only for Windows or for Intel processors
SCUMMVM  := $(filter-out %/windows-fs.cpp %/windows-fs-factory.cpp %/win32_wrapper.cpp %/blit-sse2.cpp %/blit-avx2.cpp,$(SCUMMVM)) \
            $(wildcard scummvm/backends/fs/posix/*.cpp)

else ifeq ($(SYSTEM),Linux)

# LIBS is the folder with the libraries that paket/linux.sh has built. They go
# into the program, only what every Linux has stays outside (tests/linux.py).
PROGRAM  := $(BUILD)/detektiv-launcher
CPPFLAGS += -DPOSIX -isystem $(LIBS)/include -isystem $(LIBS)/include/freetype2
CXXFLAGS += -std=gnu++11 -fno-operator-names $(WARNINGS) \
            -Wno-address-of-packed-member -Wno-stringop-overflow -Wno-stringop-truncation
LDFLAGS  += -static-libstdc++ -static-libgcc
LDLIBS   += $(LIBS)/lib/libSDL3.a $(LIBS)/lib/libfreetype.a $(LIBS)/lib/libpng16.a $(LIBS)/lib/libjpeg.a -lz \
            -ldl -lpthread -lm
# Only for Windows
SCUMMVM  := $(filter-out %/windows-fs.cpp %/windows-fs-factory.cpp %/win32_wrapper.cpp %/blit-sse2.cpp %/blit-avx2.cpp,$(SCUMMVM)) \
            $(wildcard scummvm/backends/fs/posix/*.cpp)

else

PROGRAM  := $(BUILD)/detektiv-launcher.exe
PACKAGES := libpng zlib freetype2 libjpeg
SDL      := sdl3
CPPFLAGS += -isystem $(SDL)/include $(shell pkg-config --cflags $(PACKAGES))
CXXFLAGS += -std=gnu++11 -fno-operator-names $(WARNINGS) \
            -Wno-address-of-packed-member -Wno-stringop-overflow -Wno-stringop-truncation
# Everything but SDL3 goes into the program itself
LDFLAGS  += -static -mwindows
LDLIBS   += $(SDL)/lib/libSDL3.dll.a $(shell pkg-config --static --libs $(PACKAGES))

CPPFLAGS += -DWIN32 -DUNICODE -D_UNICODE
LDLIBS   += -lole32 -luuid -lshell32 -lwinhttp -lbcrypt

endif

OWN      := $(sort $(wildcard src/*.cpp src/*/*.cpp))
OBJECTS  := $(patsubst %.cpp,$(BUILD)/%.o,$(OWN) $(SCUMMVM))

ifneq ($(filter Darwin Linux,$(SYSTEM)),)
all: $(PROGRAM)
else
all: $(PROGRAM) $(BUILD)/SDL3.dll
endif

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
	python tests/tastatur.py "$(SPIEL)"
	python tests/durchlauf.py "$(SPIEL)" --englisch
	python tests/wege.py "$(SPIEL)"
	python tests/mehrfragen.py "$(SPIEL)"
	python tests/notizen.py "$(SPIEL)"
	python tests/optionen.py "$(SPIEL)"
	python tests/tipps.py "$(SPIEL)"

pruefen-teil2: all
	python tests/teil2.py "$(SPIEL)"

pruefen-teile: all
	TKKG_FRIST=14000 python tests/teile.py $(NUMMER) "$(SPIEL)"
	[ $(NUMMER) -lt 5 ] || python tests/speichern.py $(NUMMER) "$(SPIEL)"

# The update test copies the program a lot, so it takes the small one of the package
pruefen-update: paket
	TKKG_PROGRAMM="$(BUILD)/paket/Detektiv-Launcher-v$(VERSION)-Windows-x64/Detektiv-Launcher.exe" python tests/update.py
	TKKG_PROGRAMM="$(BUILD)/paket/Detektiv-Launcher-v$(VERSION)-Windows-x64/Detektiv-Launcher.exe" python tests/update.py belegt
	TKKG_PROGRAMM="$(BUILD)/paket/Detektiv-Launcher-v$(VERSION)-Windows-x64/Detektiv-Launcher.exe" python tests/update.py abbruch

exe: all
	strip -o Detektiv-Launcher.exe $(PROGRAM)
	cp $(BUILD)/SDL3.dll SDL3.dll

paket: all
	python paket/paket.py $(VERSION) "$(shell cygpath -m /ucrt64/share/licenses)"

clean:
	rm -rf $(BUILD)

.PHONY: all exe paket pruefen pruefen-teil2 pruefen-teile pruefen-update clean

-include $(OBJECTS:.o=.d)
