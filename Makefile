# Builds the TKKG Launcher with GNU Make and GCC (Windows, MSYS2 UCRT64).
#   make -j8          program in build/
#   make pruefen SPIEL=FOLDER    plays the game by script and compares it with
#                                the reference (needs Python on the PATH)

CXX      ?= g++
BUILD    := build
PROGRAM  := $(BUILD)/tkkg-launcher.exe

PACKAGES := libpng zlib freetype2 libjpeg
CPPFLAGS += -DHAVE_CONFIG_H -Isrc -Isrc/compat -Iscummvm -Iscummvm/engines $(shell pkg-config --cflags $(PACKAGES))
CXXFLAGS ?= -O2 -g
CXXFLAGS += -std=gnu++11 -fno-operator-names -Wall -Wno-unused-parameter -Wno-empty-body -Wno-unknown-pragmas -Wno-reorder \
            -Wno-address-of-packed-member -Wno-stringop-overflow -Wno-stringop-truncation -Werror=return-type
LDLIBS   += $(shell pkg-config --libs $(PACKAGES))

CPPFLAGS += -DWIN32 -DUNICODE -D_UNICODE
LDLIBS   += -lole32 -luuid -lshell32

OWN      := $(sort $(wildcard src/*.cpp src/*/*.cpp))
SCUMMVM  := $(shell cat quellen.txt)
OBJECTS  := $(patsubst %.cpp,$(BUILD)/%.o,$(OWN) $(SCUMMVM))

all: $(PROGRAM)

$(PROGRAM): $(OBJECTS)
	@echo "LINK $@"
	@$(CXX) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

$(BUILD)/%.o: %.cpp
	@mkdir -p $(@D)
	@echo "CXX  $<"
	@$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c -o $@ $<

pruefen: $(PROGRAM)
	python tests/durchlauf.py "$(SPIEL)"

clean:
	rm -rf $(BUILD)

.PHONY: all pruefen clean

-include $(OBJECTS:.o=.d)
