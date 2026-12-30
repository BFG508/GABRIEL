# GABRIEL
#
#   make            the game for this computer: dist/GABRIEL.exe or dist/GABRIEL.x86_64,
#                   and its historical edition: dist/GABRIEL-Historical.exe or .x86_64.
#                   On a Mac, dist/GABRIEL.dmg and dist/GABRIEL-Historical.dmg
#   make run        builds and starts the game
#   make test       runs the automatic tests
#   make fly LEVEL=the-orbit    flies one mission by computer and shows the times
#   make android    the two editions for Android: .apk
#   make linux      the two for Linux, from Windows: .x86_64
#   make linux-arm  the two for Linux on ARM, from Windows: .aarch64
#   make web        the two for browsers: .html, and a page for a server
#   make release    the files for Windows, Linux and Android at once
#   make deps       initializes the raylib 6.2 submodule in submodules/raylib
#   make clean
#
# On Windows everything needed comes with the raylib installer (C:/raylib).

RAYLIB_PATH ?= $(patsubst %/src/raylib.h,%,$(firstword $(wildcard \
    submodules/raylib/src/raylib.h third_party/raylib/src/raylib.h C:/raylib/raylib/src/raylib.h $(HOME)/raylib/src/raylib.h)))

ifeq ($(OS),Windows_NT)
    W64DEVKIT ?= C:/raylib/w64devkit/bin
    export PATH := $(W64DEVKIT);$(PATH)
    SHELL := $(W64DEVKIT)/sh.exe
    CC := gcc
    OUTPUT := dist/GABRIEL.exe
    HISTORICAL := dist/GABRIEL-Historical.exe
    TEST := build/tests.exe
    TEST_HISTORICAL := build/tests-historical.exe
    # Static, and without a console window: one file is the whole game.
    LDFLAGS := -static -s -Wl,--subsystem,windows
    LDLIBS := -lopengl32 -lgdi32 -lwinmm
    RESOURCE := build/gabriel.res.o
else ifeq ($(shell uname),Darwin)
    # Each program works on Macs with Apple and with Intel processors.
    CC := cc -arch arm64 -arch x86_64 -mmacosx-version-min=11.0
    ARCHIVE := libtool -static -o
    OUTPUT := build/macos/GABRIEL
    HISTORICAL := build/macos/GABRIEL-Historical
    TEST := build/tests
    TEST_HISTORICAL := build/tests-historical
    LDLIBS := -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -framework CoreAudio -framework QuartzCore
    # Apple marks OpenGL and sprintf as old, and raylib 6.2 uses both. This is
    # only for raylib.
    GLFW_FLAGS := -Wno-deprecated-declarations
else
    OUTPUT := dist/GABRIEL.$(shell uname -m)
    HISTORICAL := dist/GABRIEL-Historical.$(shell uname -m)
    TEST := build/tests
    TEST_HISTORICAL := build/tests-historical
    LDFLAGS := -s
    LDLIBS := -lm -lpthread -ldl -lrt
    # Ubuntu asks every program to look at what fgets and read return, and
    # raylib 6.2 does not. This is only for raylib: the game looks at them.
    # Reading clipboard images would link X11 directly. The game never reads them.
    GLFW_FLAGS := -D_GLFW_X11 -DSUPPORT_CLIPBOARD_IMAGE=0 -Wno-unused-result
endif

ARCHIVE ?= ar rcs

WARNINGS := -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wstrict-prototypes -Wmissing-prototypes -Werror
CFLAGS = -std=c99 -O2 $(WARNINGS) -DGAME_VERSION=$(VERSION) -Iinclude -isystem $(RAYLIB_PATH)/src -DPLATFORM_DESKTOP
RAYLIB_FLAGS := -std=gnu99 -O2 -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_21 -DSUPPORT_CUSTOM_FRAME_CONTROL -I$(RAYLIB_PATH)/src -I$(RAYLIB_PATH)/src/external/glfw/include $(GLFW_FLAGS)

# GLFW speaks to macOS in its own language.
ifeq ($(shell uname),Darwin)
build/raylib/rglfw.o: RAYLIB_FLAGS += -x objective-c
endif

# The number of the version is only written in the file VERSION, such as 2.1.0.
VERSION := $(strip $(shell cat VERSION))
VERSION_PARTS := $(subst ., ,$(VERSION))
COMMA := ,
VERSION_FLAGS := -DGAME_VERSION=$(VERSION) -DGAME_NUMBERS=$(word 1,$(VERSION_PARTS))$(COMMA)$(word 2,$(VERSION_PARTS))$(COMMA)$(word 3,$(VERSION_PARTS))$(COMMA)0

SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)
# The historical edition shows the flag that the Hindenburg had. Only the files
# that name it are compiled twice, and the two editions share the rest.
EDITION_SOURCES := $(shell grep -l GABRIEL_HISTORICAL src/*.c)
HISTORICAL_OBJECTS := $(filter-out $(EDITION_SOURCES:src/%.c=build/%.o),$(OBJECTS)) $(EDITION_SOURCES:src/%.c=build/historical/%.o)
RAYLIB_OBJECTS := $(addprefix build/raylib/,rcore.o rshapes.o rtextures.o rtext.o rmodels.o raudio.o rglfw.o)
TEST_SOURCES := tests/tests.c
# Many short parts keep the processor busy until the end. "make" runs seven at a time.
TEST_PARTS := $(shell seq 1 21)
TEST_GROUPS := units historical $(TEST_PARTS)

.PHONY: all run test fly android web linux linux-arm macos release deps clean check-raylib $(TEST_GROUPS:%=test-%)

all: $(OUTPUT) $(HISTORICAL)
ifeq ($(shell uname),Darwin)
all: macos
endif

$(OUTPUT): $(OBJECTS)
$(HISTORICAL): $(HISTORICAL_OBJECTS)
$(OUTPUT) $(HISTORICAL): build/libraylib.a $(RESOURCE) | $(patsubst %/,%,$(dir $(OUTPUT)))
	$(CC) $(filter-out build/gabriel.res.o,$(filter build/%.o,$^)) $(RESOURCE) build/libraylib.a $(LDFLAGS) $(LDLIBS) -o $@
	@echo "Ready: $@"

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

build/historical/%.o: src/%.c | build/historical
	$(CC) $(CFLAGS) -DGABRIEL_HISTORICAL -MMD -MP -c $< -o $@

build/app.o build/historical/app.o: VERSION

build/raylib/%.o: Makefile | build/raylib check-raylib
	$(CC) $(RAYLIB_FLAGS) -c $(RAYLIB_PATH)/src/$*.c -o $@

build/libraylib.a: $(RAYLIB_OBJECTS)
	$(ARCHIVE) $@ $^

build/gabriel.res.o: brand/gabriel.rc $(wildcard brand/gabriel.ico) VERSION | build
	windres $(VERSION_FLAGS) $< -O coff -o $@

$(TEST): $(filter-out build/main.o,$(OBJECTS))
$(TEST_HISTORICAL): $(filter-out build/main.o,$(HISTORICAL_OBJECTS))
$(TEST) $(TEST_HISTORICAL): $(TEST_SOURCES) build/libraylib.a
	$(CC) $(CFLAGS) $(TEST_SOURCES) $(filter %.o,$^) build/libraylib.a $(LDLIBS) -o $@

run: $(OUTPUT)
	./$(OUTPUT)

# Each part flies different missions, so they run at the same time.
test: $(TEST) $(TEST_HISTORICAL)
	@$(MAKE) --no-print-directory $(if $(filter -j%,$(MAKEFLAGS)),,-j7) $(TEST_GROUPS:%=test-%)
	@echo "All tests passed"

$(filter-out test-historical,$(TEST_GROUPS:%=test-%)): test-%: $(TEST)
	@APPDATA=build/test-data XDG_DATA_HOME=build/test-data $(TEST) $(if $(filter units,$*),units,part $* $(words $(TEST_PARTS)))

# The shapes and the texts that change with the edition.
test-historical: $(TEST_HISTORICAL) | build/test-data/historical
	@APPDATA=build/test-data/historical XDG_DATA_HOME=build/test-data/historical $(TEST_HISTORICAL) units

# A computer pilot flies one mission with every aircraft and shows its times.
fly: $(TEST)
	@$(TEST) fly $(LEVEL)

android: | build dist check-raylib
	RAYLIB_PATH="$(RAYLIB_PATH)" sh android/build.sh

# From Windows or Linux. The first time it downloads Emscripten.
web: | build dist check-raylib
	RAYLIB_PATH="$(RAYLIB_PATH)" sh web/build.sh

# On a Mac, "make" does this too.
macos: $(OUTPUT) $(HISTORICAL)
	sh macos/build.sh

# On Linux the game is built by "make" itself.
ifeq ($(OS),Windows_NT)
linux: | build dist check-raylib
	RAYLIB_PATH="$(RAYLIB_PATH)" sh linux/build.sh x86_64

# After the other one, because both share the compiler that the first one downloads.
linux-arm: | linux
	RAYLIB_PATH="$(RAYLIB_PATH)" sh linux/build.sh aarch64

release: all android linux linux-arm
else
linux: all

release: all android
endif

deps:
	git submodule update --init --depth 1 submodules/raylib

check-raylib:
	@test -n "$(RAYLIB_PATH)" || { echo "raylib 6.2 was not found. Run 'make deps' or set RAYLIB_PATH."; exit 1; }

build build/raylib build/historical build/macos build/test-data/historical dist:
	mkdir -p $@

clean:
	rm -rf build dist

-include $(OBJECTS:.o=.d) $(EDITION_SOURCES:src/%.c=build/historical/%.d)
