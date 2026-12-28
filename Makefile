# GABRIEL
#
#   make            the game for this computer: dist/GABRIEL.exe or dist/GABRIEL.x86_64
#   make run        builds and starts the game
#   make test       runs the automatic tests
#   make fly LEVEL=the-orbit    flies one mission by computer and shows the times
#   make android    dist/GABRIEL.apk
#   make linux      dist/GABRIEL.x86_64, from Windows
#   make linux-arm  dist/GABRIEL.aarch64, from Windows
#   make release    every file at once
#   make deps       downloads raylib 5.5 into third_party/ if it is not installed
#   make clean
#
# On Windows everything needed comes with the raylib installer (C:/raylib).

RAYLIB_PATH ?= $(patsubst %/src/raylib.h,%,$(firstword $(wildcard \
    third_party/raylib/src/raylib.h C:/raylib/raylib/src/raylib.h $(HOME)/raylib/src/raylib.h)))

ifeq ($(OS),Windows_NT)
    W64DEVKIT ?= C:/raylib/w64devkit/bin
    export PATH := $(W64DEVKIT);$(PATH)
    SHELL := $(W64DEVKIT)/sh.exe
    CC := gcc
    OUTPUT := dist/GABRIEL.exe
    TEST := build/tests.exe
    # Static, and without a console window: one file is the whole game.
    LDFLAGS := -static -s -Wl,--subsystem,windows
    LDLIBS := -lopengl32 -lgdi32 -lwinmm
    RESOURCE := build/gabriel.res.o
else ifeq ($(shell uname),Darwin)
    OUTPUT := dist/gabriel
    TEST := build/tests
    LDLIBS := -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -framework CoreAudio
    GLFW_FLAGS := -x objective-c
else
    OUTPUT := dist/GABRIEL.$(shell uname -m)
    TEST := build/tests
    LDFLAGS := -s
    LDLIBS := -lm -lpthread -ldl -lrt
    # Ubuntu asks every program to look at what fgets and read return, and
    # raylib 5.5 does not. This is only for raylib: the game looks at them.
    GLFW_FLAGS := -D_GLFW_X11 -Wno-unused-result
endif

WARNINGS := -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wstrict-prototypes -Wmissing-prototypes -Werror
CFLAGS := -std=c99 -O2 $(WARNINGS) -Iinclude -isystem $(RAYLIB_PATH)/src -DPLATFORM_DESKTOP
RAYLIB_FLAGS := -std=gnu99 -O2 -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_21 -DSUPPORT_CUSTOM_FRAME_CONTROL -I$(RAYLIB_PATH)/src -I$(RAYLIB_PATH)/src/external/glfw/include $(GLFW_FLAGS)

SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)
RAYLIB_OBJECTS := $(addprefix build/raylib/,rcore.o rshapes.o rtextures.o rtext.o rmodels.o raudio.o utils.o rglfw.o)
TEST_SOURCES := tests/tests.c
TEST_PARTS := 1 2 3 4
TEST_GROUPS := units $(TEST_PARTS)

.PHONY: all run test fly android linux linux-arm release deps clean check-raylib $(TEST_GROUPS:%=test-%)

all: $(OUTPUT)

$(OUTPUT): $(OBJECTS) build/libraylib.a $(RESOURCE) | dist
	$(CC) $(OBJECTS) $(RESOURCE) build/libraylib.a $(LDFLAGS) $(LDLIBS) -o $@
	@echo "Ready: $@"

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

build/raylib/%.o: Makefile | build/raylib check-raylib
	$(CC) $(RAYLIB_FLAGS) -c $(RAYLIB_PATH)/src/$*.c -o $@

build/libraylib.a: $(RAYLIB_OBJECTS)
	ar rcs $@ $^

build/gabriel.res.o: brand/gabriel.rc $(wildcard brand/gabriel.ico) | build
	windres $< -O coff -o $@

$(TEST): $(TEST_SOURCES) $(filter-out build/main.o,$(OBJECTS)) build/libraylib.a
	$(CC) $(CFLAGS) $(TEST_SOURCES) $(filter-out build/main.o,$(OBJECTS)) build/libraylib.a $(LDLIBS) -o $@

run: $(OUTPUT)
	./$(OUTPUT)

# Each part flies different missions, so they run at the same time.
test: $(TEST)
	@$(MAKE) --no-print-directory $(if $(filter -j%,$(MAKEFLAGS)),,-j5) $(TEST_GROUPS:%=test-%)
	@echo "All tests passed"

$(TEST_GROUPS:%=test-%): test-%:
	@APPDATA=build/test-data XDG_DATA_HOME=build/test-data $(TEST) $(if $(filter units,$*),units,part $* $(words $(TEST_PARTS)))

# A computer pilot flies one mission with every aircraft and shows its times.
fly: $(TEST)
	@$(TEST) fly $(LEVEL)

android: | build dist check-raylib
	RAYLIB_PATH="$(RAYLIB_PATH)" sh android/build.sh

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
	mkdir -p third_party
	git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib third_party/raylib

check-raylib:
	@test -n "$(RAYLIB_PATH)" || { echo "raylib 5.5 was not found. Run 'make deps' or set RAYLIB_PATH."; exit 1; }

build build/raylib dist:
	mkdir -p $@

clean:
	rm -rf build dist

-include $(OBJECTS:.o=.d)
