#!/bin/sh
# Builds dist/GABRIEL.apk and dist/GABRIEL-Historical.apk, each one signed and for
# every phone since Android 5.0. A phone has one or the other, with the same times.
# Run it with "make android". It needs the Android SDK (platform 35, build
# tools and NDK) and a JDK, but no Gradle and no Android Studio project.
set -e
cd "$(dirname "$0")/.."

fail() { echo "android/build.sh: $1" >&2; exit 1; }
newest() { find "$1" -mindepth 1 -maxdepth 1 2>/dev/null | sort -V | tail -n 1; }
slashes() { echo "$1" | sed 's|\\|/|g'; }

# --- Tools ---

SDK=$(slashes "${ANDROID_HOME:-$ANDROID_SDK_ROOT}")
[ -d "$SDK" ] || SDK=$(slashes "$LOCALAPPDATA/Android/Sdk")
[ -d "$SDK" ] || SDK="$HOME/Android/Sdk"
[ -d "$SDK" ] || fail "Android SDK not found. Set ANDROID_HOME."
NDK=$(slashes "${ANDROID_NDK_HOME:-$(newest "$SDK/ndk")}")
[ -d "$NDK" ] || fail "Android NDK not found. Install it with the SDK manager."
TOOLS="$SDK/build-tools/35.0.0"
[ -d "$TOOLS" ] || TOOLS=$(newest "$SDK/build-tools")
PLATFORM="$SDK/platforms/android-35/android.jar"
[ -f "$PLATFORM" ] || fail "Android platform 35 not found. Install it with the SDK manager."
CLANG=""
for file in "$NDK"/toolchains/llvm/prebuilt/*/bin/clang "$NDK"/toolchains/llvm/prebuilt/*/bin/clang.exe; do
    [ -n "$CLANG" ] || [ ! -f "$file" ] || CLANG=$file
done
[ -n "$CLANG" ] || fail "clang not found in $NDK."
if [ -n "$JAVA_HOME" ]; then JAVA="$(slashes "$JAVA_HOME")/bin/"; else JAVA=""; fi
"${JAVA}java" -version >/dev/null 2>&1 || fail "JDK not found. Set JAVA_HOME."
RAYLIB="${RAYLIB_PATH:-submodules/raylib}/src"
[ -f "$RAYLIB/raylib.h" ] || fail "raylib 6.2 not found. Set RAYLIB_PATH."

VERSION=$(tr -d '[:space:]' < VERSION)
# 2.1.0 is the number 20100 for Android, which only accepts an update with a higher one.
CODE=$(echo "$VERSION" | awk -F. '{ print $1 * 10000 + $2 * 100 + $3 }')
OUT=build/android
mkdir -p "$OUT" dist
rm -rf "$OUT/package" "$OUT/package-historical"

# --- Native library, for the four kinds of processor at the same time ---

GLUE="$NDK/sources/android/native_app_glue"
compile() {     # flags
    "$CLANG" --target="$target" -std=gnu99 -O2 -fPIC -DGAME_VERSION="$VERSION" -ffunction-sections -fdata-sections -fvisibility=hidden -fno-strict-aliasing \
        -DPLATFORM_ANDROID -DGRAPHICS_API_OPENGL_ES2 -DSUPPORT_CUSTOM_FRAME_CONTROL -DNDEBUG "$@"
}

compile_game() {     # source, object, edition
    # Only what changed is compiled again. A new header compiles everything.
    [ -f "$2" ] && [ -z "$(find "$1" include levels VERSION android/build.sh -type f ! -name '*.md' -newer "$2")" ] && return 0
    compile -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wstrict-prototypes -Wmissing-prototypes -Werror \
        -Iinclude -isystem "$RAYLIB" -isystem "$GLUE" ${3:+"$3"} -c "$1" -o "$2" || { rm -f "$2"; return 1; }
}

link_library() {     # folder, lists of objects
    folder=$1; shift
    # 16 KB pages are needed by the newest phones, and older ones accept them.
    "$CLANG" --target="$target" -shared -s -Wl,--gc-sections -Wl,--no-undefined -Wl,--wrap=fopen -Wl,-z,max-page-size=16384 -Wl,-soname,libgabriel.so \
        "$@" -llog -landroid -lEGL -lGLESv2 -lOpenSLES -ldl -lm -o "$folder/libgabriel.so"
}

build_library() {
    abi=$1; target=$2; dir="$OUT/$abi"
    mkdir -p "$dir/raylib" "$dir/game" "$dir/historical" "$OUT/package/lib/$abi" "$OUT/package-historical/lib/$abi"
    # What the two editions share, and then what each one has. The linker reads these lists.
    shared="$dir/shared.txt" plain="$dir/plain.txt" historical="$dir/historical.txt"
    : > "$shared"; : > "$plain"; : > "$historical"
    # raylib, without the two files that native.c and sound.c already include.
    for name in rshapes rtextures rtext rmodels; do
        object="$dir/raylib/$name.o"
        echo "$object" >> "$shared"
        [ -f "$object" ] && [ -z "$(find android/build.sh -newer "$object")" ] && continue
        compile -I"$RAYLIB" -c "$RAYLIB/$name.c" -o "$object" || { rm -f "$object"; return 1; }
    done
    for file in src/*.c android/*.c; do
        name=$(basename "$file" .c).o
        compile_game "$file" "$dir/game/$name" || return 1
        if grep -q GABRIEL_HISTORICAL "$file"; then
            echo "$dir/game/$name" >> "$plain"
            echo "$dir/historical/$name" >> "$historical"
            compile_game "$file" "$dir/historical/$name" -DGABRIEL_HISTORICAL || return 1
        else
            echo "$dir/game/$name" >> "$shared"
        fi
    done
    link_library "$OUT/package/lib/$abi" "@$shared" "@$plain" && link_library "$OUT/package-historical/lib/$abi" "@$shared" "@$historical"
}

build_library arm64-v8a aarch64-linux-android21 &
build_library armeabi-v7a armv7a-linux-androideabi21 &
build_library x86 i686-linux-android21 &
build_library x86_64 x86_64-linux-android21 &
wait
for abi in arm64-v8a armeabi-v7a x86 x86_64; do
    for package in package package-historical; do [ -f "$OUT/$package/lib/$abi/libgabriel.so" ] || fail "the library for $abi was not built."; done
done

# --- Resources ---

"$TOOLS/aapt2" compile --dir android/res -o "$OUT/resources.zip"

# --- Key of the signature ---

# The key is made once and stays on this computer. Keep a copy somewhere safe:
# phones only accept updates signed with the same key.
KEYS=android/signing
if [ ! -f "$KEYS/release.jks" ]; then
    mkdir -p "$KEYS"
    if [ -r /dev/urandom ]; then od -An -N16 -tx1 /dev/urandom | tr -d ' \n' > "$KEYS/password.txt"
    else powershell -NoProfile -Command "[guid]::NewGuid().ToString('N')" | tr -d '\r\n' > "$KEYS/password.txt"; fi
    [ -s "$KEYS/password.txt" ] || fail "could not make a random password."
    "${JAVA}keytool" -genkeypair -keystore "$KEYS/release.jks" -storepass:file "$KEYS/password.txt" -alias gabriel \
        -keyalg RSA -keysize 2048 -validity 20000 -dname "CN=GABRIEL" 2>/dev/null
    echo "A new signing key was saved in $KEYS. Keep a copy of that folder, and never publish it."
fi

# --- Packages ---

make_package() {     # libraries, file
    "$TOOLS/aapt2" link -o "$OUT/base.apk" -I "$PLATFORM" --manifest android/AndroidManifest.xml --version-name "$VERSION" --version-code "$CODE" "$OUT/resources.zip"
    "${JAVA}jar" uf "$OUT/base.apk" -C "$OUT/$1" lib
    "$TOOLS/zipalign" -f -p 4 "$OUT/base.apk" "$OUT/aligned.apk"
    "${JAVA}java" -jar "$TOOLS/lib/apksigner.jar" sign --ks "$KEYS/release.jks" --ks-pass "file:$KEYS/password.txt" --ks-key-alias gabriel \
        --v1-signing-enabled true --v2-signing-enabled true --v4-signing-enabled false --out "$2" "$OUT/aligned.apk"
    "${JAVA}java" -jar "$TOOLS/lib/apksigner.jar" verify --min-sdk-version 21 "$2"
    echo "Ready: $2"
}

make_package package dist/GABRIEL.apk
make_package package-historical dist/GABRIEL-Historical.apk
