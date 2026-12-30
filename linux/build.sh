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

RAYLIB="${RAYLIB_PATH:-submodules/raylib}/src"
[ -f "$RAYLIB/raylib.h" ] || fail "raylib 6.2 not found. Set RAYLIB_PATH."
TOOLS=third_party/linux
ARCH="${1:-x86_64}"
VERSION=$(tr -d '[:space:]' < VERSION)
OUT=build/linux-$ARCH
mkdir -p "$TOOLS/downloads" "$OUT/raylib" "$OUT/game" "$OUT/historical" dist

# --- Tools ---

fetch() { curl -sSfL --connect-timeout 15 --retry 2 --retry-connrefused -o "$file.part" "$1" && mv "$file.part" "$file"; }
download() {     # address, SHA-256, second address
    file="$TOOLS/downloads/$(basename "$1")"
    [ -f "$file" ] || fetch "$1" || { [ -n "$3" ] && fetch "$3"; } || fail "could not download $1"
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
        # The Yocto Project keeps the files of X.Org, whose own server often does not answer.
        download "https://downloads.yoctoproject.org/mirror/sources/$name.tar.xz" "$sum" "https://www.x.org/releases/individual/$kind/$name.tar.xz"
        tar xf "$file" -C "$TOOLS/unpacked"
        cp -R "$TOOLS/unpacked/$name/include/." "$HEADERS/"
    done <<LIST
xorgproto-2024.1 372225fd40815b8423547f5d890c5debc72e88b91088fbfb13158c20495ccb59
libX11-1.8.10 2b3b3dad9347db41dca56beb7db5878f283bde1142f04d9f8e478af435dfdc53
libXext-1.3.6 edb59fa23994e405fdc5b400afdf5820ae6160b94f35e3dc3da4457a16e89753
libXrender-0.9.12 b832128da48b39c8d608224481743403ad1691bf4e554e4be9c174df171d1b97
libXrandr-1.5.4 1ad5b065375f4a85915aa60611cc6407c060492a214d7f9daf214be752c3b4d3
libXinerama-1.1.5 5094d1f0fcc1828cb1696d0d39d9e866ae32520c54d01f618f1a3c1e30c2085c
libXcursor-1.2.3 fde9402dd4cfe79da71e2d96bb980afc5e6ff4f8a7d74c159e1966afb2b2c2c0
libXi-1.8.2 d0e0555e53d6e2114eabfa44226ba162d2708501a25e18d99cfb35c094c6c104
libXfixes-6.0.1 b695f93cd2499421ab02d22744458e650ccc88c1d4c8130d60200213abc02d58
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
compile() { "$ZIG" cc -target "$ARCH-linux-gnu.2.17" -O2 "$@"; }

# The whole program is made of independent files: eight at a time.
count=0
background() { "$@" & count=$((count + 1)); [ $((count % 8)) -ne 0 ] || wait; }
compile_raylib() {     # file of raylib, object
    compile -std=gnu99 -fno-sanitize=undefined -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_21 -DSUPPORT_CUSTOM_FRAME_CONTROL -D_GLFW_X11 -DSUPPORT_CLIPBOARD_IMAGE=0 \
        -isystem "$HEADERS" -I"$RAYLIB" -I"$RAYLIB/external/glfw/include" -c "$1" -o "$2" || rm -f "$2"
}
compile_game() {     # source, object, edition
    compile -std=c99 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wstrict-prototypes -Wmissing-prototypes -Werror \
        -DGAME_VERSION="$VERSION" -DPLATFORM_DESKTOP -Iinclude -isystem "$RAYLIB" ${3:+"$3"} -c "$1" -o "$2" || rm -f "$2"
}
# Only what changed is compiled again. A new header compiles everything.
is_ready() { [ -f "$2" ] && [ -z "$(find "$1" include levels VERSION linux/build.sh -type f ! -name '*.md' -newer "$2")" ]; }

# What the two editions share, and then what each one has. The linker reads these lists.
SHARED="$OUT/shared.txt" PLAIN="$OUT/plain.txt" HISTORICAL="$OUT/historical.txt"
: > "$SHARED"; : > "$PLAIN"; : > "$HISTORICAL"
for name in rcore rshapes rtextures rtext rmodels raudio rglfw; do
    object="$OUT/raylib/$name.o"
    echo "$object" >> "$SHARED"
    if [ ! -f "$object" ] || [ -n "$(find linux/build.sh -newer "$object")" ]; then background compile_raylib "$RAYLIB/$name.c" "$object"; fi
done
for source in src/*.c; do
    name=$(basename "$source" .c).o
    is_ready "$source" "$OUT/game/$name" || background compile_game "$source" "$OUT/game/$name"
    if grep -q GABRIEL_HISTORICAL "$source"; then
        echo "$OUT/game/$name" >> "$PLAIN"
        echo "$OUT/historical/$name" >> "$HISTORICAL"
        is_ready "$source" "$OUT/historical/$name" || background compile_game "$source" "$OUT/historical/$name" -DGABRIEL_HISTORICAL
    else
        echo "$OUT/game/$name" >> "$SHARED"
    fi
done
wait
cat "$SHARED" "$PLAIN" "$HISTORICAL" > "$OUT/all.txt"
while read -r object; do [ -f "$object" ] || fail "$object was not built."; done < "$OUT/all.txt"
# X11, OpenGL and the sound system are looked for when the game starts.
compile -s "@$SHARED" "@$PLAIN" -lm -lpthread -ldl -lrt -o "dist/GABRIEL.$ARCH"
compile -s "@$SHARED" "@$HISTORICAL" -lm -lpthread -ldl -lrt -o "dist/GABRIEL-Historical.$ARCH"
echo "Ready: dist/GABRIEL.$ARCH and dist/GABRIEL-Historical.$ARCH"
