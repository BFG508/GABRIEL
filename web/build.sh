#!/bin/sh
# Builds the game for browsers, from Windows or Linux. Run it with "make web".
#
#   dist/GABRIEL.html   the whole game in one file. It opens with a double click
#                       and needs neither a server nor the Internet
#   dist/GABRIEL-Historical.html    the same with the historical edition
#   build/web/site/     the same page for a server, which GitHub Actions publishes.
#                       A browser keeps it after the first visit
#
# The page for a server only has the usual edition, because every country sees it.
#
# The first time it downloads Emscripten into third_party/web (360 to 640 MB)
# and checks it against the sums below. It also needs Python 3.8 and Node.js.
set -e
cd "$(dirname "$0")/.."

fail() { echo "web/build.sh: $1" >&2; exit 1; }

RAYLIB="${RAYLIB_PATH:-vendor/raylib}/src"
[ -f "$RAYLIB/raylib.h" ] || fail "raylib 5.5 not found. Set RAYLIB_PATH."
TOOLS=third_party/web
VERSION=$(tr -d '[:space:]' < VERSION)
OUT=build/web
mkdir -p "$TOOLS/downloads" "$OUT/raylib" "$OUT/game" "$OUT/historical" "$OUT/site" dist

# --- Tools ---

# On Windows, python3 may be a program that only opens the store.
PYTHON=""
for name in python3 python; do
    [ -n "$PYTHON" ] || ! "$name" -c 'import sys; sys.exit(sys.version_info < (3, 8))' >/dev/null 2>&1 || PYTHON=$name
done
[ -n "$PYTHON" ] || fail "Python 3.8 or newer not found."
node --version >/dev/null 2>&1 || fail "Node.js not found."

# Emscripten 4.0.23, the same files that its own installer takes.
NUMBER=4.0.23
SOURCE=https://storage.googleapis.com/webassembly/emscripten-releases-builds
BUILD=aaa43392544d695232b70eda706d751f18980c2a
EMSCRIPTEN="$TOOLS/emscripten-$NUMBER/install"
if [ ! -f "$TOOLS/emscripten-$NUMBER/ready" ]; then
    case $(uname) in
        Linux) system=linux file=wasm-binaries.tar.xz sum=5f1565fe45a1223cedf3b0300f5089c2c64954d2895b2aaedc85043c719be965;;
        Darwin) fail "this script needs Windows or Linux.";;
        *) system=win file=wasm-binaries.zip sum=c2e1b9a2eed20f9d5903780b559ce2b384132713f07936512e6d962dd5a5dae6;;
    esac
    archive="$TOOLS/downloads/$system-$NUMBER-$file"
    if [ ! -f "$archive" ]; then
        curl -sSfL --connect-timeout 15 --retry 2 --retry-connrefused -o "$archive.part" "$SOURCE/$system/$BUILD/$file" || fail "could not download Emscripten."
        mv "$archive.part" "$archive"
    fi
    echo "$sum  $archive" | sha256sum -c >/dev/null 2>&1 || { rm -f "$archive"; fail "Emscripten was damaged. Run it again."; }
    mkdir -p "$TOOLS/emscripten-$NUMBER"
    case $file in
        *.zip) unzip -q -o "$archive" -d "$TOOLS/emscripten-$NUMBER";;
        *) tar xf "$archive" -C "$TOOLS/emscripten-$NUMBER";;
    esac
    rm -f "$archive"
    touch "$TOOLS/emscripten-$NUMBER/ready"
fi

# It reads where its parts are from a file of its own.
HERE=$("$PYTHON" -c 'import os; print(os.getcwd().replace(os.sep, "/"))' | tr -d '\r')
export EM_CONFIG="$HERE/$TOOLS/config.py"
cat > "$TOOLS/config.py" <<CONFIG
LLVM_ROOT = '$HERE/$EMSCRIPTEN/bin'
BINARYEN_ROOT = '$HERE/$EMSCRIPTEN'
NODE_JS = 'node'
CONFIG

# --- Game ---

emcc() { "$PYTHON" "$EMSCRIPTEN/emscripten/emcc.py" "$@"; }

count=0
background() { "$@" & count=$((count + 1)); [ $((count % 8)) -ne 0 ] || wait; }
compile_raylib() {     # file of raylib, object
    emcc -std=gnu99 -O2 -DGRAPHICS_API_OPENGL_ES3 -DSUPPORT_CUSTOM_FRAME_CONTROL -I"$RAYLIB" -c "$1" -o "$2" || rm -f "$2"
}
compile_game() {     # source, object, standard, flags
    emcc -std="$3" $4 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wstrict-prototypes -Wmissing-prototypes -Werror \
        -DGAME_VERSION="$VERSION" -DPLATFORM_WEB -DGRAPHICS_API_OPENGL_ES3 -DSUPPORT_CUSTOM_FRAME_CONTROL -Iinclude -isystem "$RAYLIB" -c "$1" -o "$2" || rm -f "$2"
}
# Only what changed is compiled again. A new header compiles everything.
is_newer() { [ -n "$(find "$1" -newer "$2" 2>/dev/null)" ]; }     # file, than this one
NEWEST=$(ls -t web/build.sh include/*.h levels/*.h web/*.h VERSION | head -n 1)
is_ready() { is_newer "$2" "$1" && is_newer "$2" "$NEWEST"; }     # source, object

# raylib, without the two files that native.c and sound.c replace.
OBJECTS="$OUT/objects.txt" HISTORICAL="$OUT/historical.txt"
: > "$OBJECTS"
for name in rshapes rtextures rtext rmodels utils; do
    object="$OUT/raylib/$name.o"
    echo "$object" >> "$OBJECTS"
    is_newer "$object" web/build.sh || background compile_raylib "$RAYLIB/$name.c" "$object"
done
cp "$OBJECTS" "$HISTORICAL"
for source in src/*.c web/*.c; do
    name=${source##*/}
    object="$OUT/game/${name%.c}.o" standard=c99
    case $source in web/*) object="$OUT/game/web-${name%.c}.o" standard=gnu99;; esac
    echo "$object" >> "$OBJECTS"
    is_ready "$source" "$object" || background compile_game "$source" "$object" "$standard" ""
    # The historical edition only changes the files that name it.
    if grep -q GABRIEL_HISTORICAL "$source"; then
        object="$OUT/historical/${name%.c}.o"
        is_ready "$source" "$object" || background compile_game "$source" "$object" "$standard" -DGABRIEL_HISTORICAL
    fi
    echo "$object" >> "$HISTORICAL"
done
wait
while read -r object; do [ -f "$object" ] || fail "$object was not built."; done < "$HISTORICAL"
while read -r object; do [ -f "$object" ] || fail "$object was not built."; done < "$OBJECTS"

# --- Pages ---

# The game stops in the middle of its work to give the browser its turn, and
# goes on later (ASYNCIFY). No pointer to a function leads to such a place,
# except for the one that starts a job and the one in RunJob().
link() {     # list of objects, page
    emcc "@$1" -O2 -o "$2" --shell-file web/page.html --js-library web/browser.js \
    -sSINGLE_FILE -sSINGLE_FILE_BINARY_ENCODE=0 -sMINIFY_HTML=0 -sENVIRONMENT=web -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sFORCE_FILESYSTEM \
    -sSTACK_SIZE=2MB -sINITIAL_MEMORY=128MB -sALLOW_MEMORY_GROWTH \
    -sASYNCIFY -sASYNCIFY_IGNORE_INDIRECT -sASYNCIFY_ADD=RunJob,dynCall_vi -sASYNCIFY_STACK_SIZE=65536 || rm -f "$2"
}
link "$HISTORICAL" "$OUT/historical.html" &
link "$OBJECTS" "$OUT/game.html"
wait
for page in game historical; do [ -f "$OUT/$page.html" ] || fail "$page.html was not built."; done

# The pages only differ in where their icon is, and in what a server adds. All of
# them show the logo of the studio while the browser prepares the game.
sed -n '/^ *<g /p' brand/zoriox.svg > "$OUT/mark.svg"
sed -n '/^ *<path /p' brand/zoriox.svg > "$OUT/name.svg"
finish() {     # game, links, script, page
    sed -e 's|<script id="mainScript">|<script id="mainScript" type="text/plain">|' -e "/^<!-- mark -->/r $OUT/mark.svg" -e "/^<!-- mark -->/d" -e "/^<!-- name -->/r $OUT/name.svg" -e "/^<!-- name -->/d" -e "s|<!-- links -->|$2|" -e "s|<!-- offline -->|$3|" "$OUT/$1.html" > "$4"
    grep -q '<script id="mainScript" type="text/plain">' "$4" || fail "$4 has no game inside."
}
ICON="<link rel=\"icon\" href=\"data:image/svg+xml;base64,$(base64 -w0 brand/logo.svg)\">"
finish game "$ICON" "" dist/GABRIEL.html
finish historical "$ICON" "" dist/GABRIEL-Historical.html
finish game '<link rel="icon" href="logo.svg"><link rel="manifest" href="app.webmanifest">' \
    "<script>if ('serviceWorker' in navigator) navigator.serviceWorker.register('offline.js').catch(() => {});</script>" "$OUT/site/index.html"
cp web/app.webmanifest web/offline.js brand/logo.svg LICENSE "$OUT/site/"
cp licenses/raylib.txt "$OUT/site/raylib-license.txt"
cp licenses/emscripten.txt "$OUT/site/emscripten-license.txt"

echo "Ready: dist/GABRIEL.html, dist/GABRIEL-Historical.html and $OUT/site"
