#!/bin/sh
# Builds dist/GABRIEL.x86_64 and dist/GABRIEL-Historical.x86_64 from Windows, for
# any 64-bit Linux since 2014 (glibc 2.17). Run it with "make linux". On Linux
# itself "make" is enough. "make linux-arm" builds the same two for aarch64, for
# boards such as Raspberry Pi.
# The first time it downloads the Zig compiler and the X11 headers (100 MB)
# into third_party/linux, and checks them against the sums below.
set -e
cd "$(dirname "$0")/.."

fail() { echo "linux/build.sh: $1" >&2; exit 1; }

RAYLIB="${RAYLIB_PATH:-vendor/raylib}/src"
[ -f "$RAYLIB/raylib.h" ] || fail "raylib 5.5 not found. Set RAYLIB_PATH."
TOOLS=third_party/linux
ARCH="${1:-x86_64}"
VERSION=$(tr -d '[:space:]' < VERSION)
OUT=build/linux-$ARCH
mkdir -p "$TOOLS/downloads" "$OUT/raylib" "$OUT/game" "$OUT/historical" dist

# --- Tools ---

download() {     # address, SHA-256
    file="$TOOLS/downloads/$(basename "$1")"
    [ -f "$file" ] || { curl -sSfL -o "$file.part" "$1" && mv "$file.part" "$file"; } || fail "could not download $1"
    echo "$2  $file" | sha256sum -c >/dev/null 2>&1 || { rm -f "$file"; fail "$(basename "$1") was damaged. Run it again."; }
}

ZIG="$TOOLS/zig-windows-x86_64-0.13.0/zig.exe"
if [ ! -f "$ZIG" ]; then
    download https://ziglang.org/download/0.13.0/zig-windows-x86_64-0.13.0.zip d859994725ef9402381e557c60bb57497215682e355204d754ee3df75ee3c158
    unzip -q -o "$file" -d "$TOOLS"
fi

HEADERS="$TOOLS/include"
if [ ! -f "$HEADERS/ready" ]; then
    rm -rf "$HEADERS" "$TOOLS/unpacked"
    mkdir -p "$HEADERS/X11" "$TOOLS/unpacked"
    while read -r name sum; do
        case $name in xorgproto*) kind=proto;; *) kind=lib;; esac
        download "https://www.x.org/releases/individual/$kind/$name.tar.gz" "$sum"
        tar xzf "$file" -C "$TOOLS/unpacked"
        cp -R "$TOOLS/unpacked/$name/include/." "$HEADERS/"
    done <<LIST
xorgproto-2024.1 4f6b9b4faf91e5df8265b71843a91fc73dc895be6210c84117a996545df296ce
libX11-1.8.10 b7a1a90d881bb7b94df5cf31509e6b03f15c0972d3ac25ab0441f5fbc789650f
libXext-1.3.6 1a0ac5cd792a55d5d465ced8dbf403ed016c8e6d14380c0ea3646c4415496e3d
libXrender-0.9.12 0fff64125819c02d1102b6236f3d7d861a07b5216d8eea336c3811d31494ecf7
libXrandr-1.5.4 c72c94dc3373512ceb67f578952c5d10915b38cc9ebb0fd176a49857b8048e22
libXinerama-1.1.5 2efa855cb42dc620eff3b77700d8655695e09aaa318f791f201fa60afa72b95c
libXcursor-1.2.3 74e72da27e61cc2cfd2e267c14f500ea47775850048ee0b00362a55c9b60ee9b
libXi-1.8.2 5542daec66febfeb6f51d57abfa915826efe2e3af57534f4105b82240ea3188d
libXfixes-6.0.1 e69eaa321173c748ba6e2f15c7cf8da87f911d3ea1b6af4b547974aef6366bec
LIST
    # The two headers that their own installers would write.
    printf '#define XTHREADS 1\n#define XUSE_MTSAFE_API 1\n' > "$HEADERS/X11/XlibConf.h"
    sed -e 's/^#undef XCURSOR_LIB_MAJOR.*/#define XCURSOR_LIB_MAJOR 1/' -e 's/^#undef XCURSOR_LIB_MINOR.*/#define XCURSOR_LIB_MINOR 2/' \
        -e 's/^#undef XCURSOR_LIB_REVISION.*/#define XCURSOR_LIB_REVISION 3/' "$HEADERS/X11/Xcursor/Xcursor.h.in" > "$HEADERS/X11/Xcursor/Xcursor.h"
    rm -rf "$TOOLS/unpacked"
    touch "$HEADERS/ready"
fi

# --- Game ---

export ZIG_GLOBAL_CACHE_DIR="$TOOLS/cache" ZIG_LOCAL_CACHE_DIR="$TOOLS/cache"
COMPILE="$ZIG cc -target $ARCH-linux-gnu.2.17 -O2"
WARNINGS="-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wstrict-prototypes -Wmissing-prototypes -Werror"
HEADER=$(ls -t include/*.h levels/*.h | head -n 1)

# The whole program is made of independent files: eight at a time.
count=0
background() { "$@" & count=$((count + 1)); [ $((count % 8)) -ne 0 ] || wait; }
compile_raylib() { $COMPILE -std=gnu99 -fno-sanitize=undefined -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_21 -DSUPPORT_CUSTOM_FRAME_CONTROL -D_GLFW_X11 -isystem "$HEADERS" -I"$RAYLIB" -I"$RAYLIB/external/glfw/include" -c "$RAYLIB/$1.c" -o "$OUT/raylib/$1.o" || rm -f "$OUT/raylib/$1.o"; }
compile_game() { $COMPILE -std=c99 $WARNINGS -DGAME_VERSION="$VERSION" -DPLATFORM_DESKTOP -Iinclude -isystem "$RAYLIB" $3 -c "$1" -o "$2" || rm -f "$2"; }
# Only what changed is compiled again. A new header compiles everything.
is_ready() { [ "$2" -nt "$1" ] && [ "$2" -nt "$HEADER" ] && [ "$2" -nt VERSION ] && [ "$2" -nt linux/build.sh ]; }

objects="" historical=""       # What the two editions share, and then what each one has.
plain=""
for name in rcore rshapes rtextures rtext rmodels raudio utils rglfw; do
    object="$OUT/raylib/$name.o"
    objects="$objects $object"
    [ "$object" -nt linux/build.sh ] || background compile_raylib $name
done
for source in src/*.c; do
    name=$(basename "$source" .c).o
    is_ready "$source" "$OUT/game/$name" || background compile_game "$source" "$OUT/game/$name" ""
    if grep -q GABRIEL_HISTORICAL "$source"; then
        plain="$plain $OUT/game/$name"
        historical="$historical $OUT/historical/$name"
        is_ready "$source" "$OUT/historical/$name" || background compile_game "$source" "$OUT/historical/$name" -DGABRIEL_HISTORICAL
    else
        objects="$objects $OUT/game/$name"
    fi
done
wait
for object in $objects $plain $historical; do [ -f "$object" ] || fail "$object was not built."; done
# X11, OpenGL and the sound system are looked for when the game starts.
$COMPILE -s $objects $plain -lm -lpthread -ldl -lrt -o "dist/GABRIEL.$ARCH"
$COMPILE -s $objects $historical -lm -lpthread -ldl -lrt -o "dist/GABRIEL-Historical.$ARCH"
echo "Ready: dist/GABRIEL.$ARCH and dist/GABRIEL-Historical.$ARCH"
