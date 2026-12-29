#!/bin/sh
# Puts the two programs that the Makefile leaves in build/macos into
# dist/GABRIEL.dmg and dist/GABRIEL-Historical.dmg. Run it with "make" on a Mac.
# Both run on Macs with Apple or Intel processors, from macOS 11.
# The signature has no name behind it, because that needs a paid account at
# Apple. That is why macOS asks for a confirmation the first time.
set -e
cd "$(dirname "$0")/.."

fail() { echo "macos/build.sh: $1" >&2; exit 1; }

[ "$(uname)" = Darwin ] || fail "this only works on a Mac."
VERSION=$(tr -d '[:space:]' < VERSION)
mkdir -p dist

pack() {     # name, identifier
    name="$1"
    program="build/macos/$name"
    stage="build/macos/disk-$name"
    app="$stage/$name.app"
    [ -f "$program" ] || fail "$program is missing. Run make."
    lipo "$program" -verify_arch arm64 x86_64 || fail "$program is not for the two processors."

    rm -rf "$stage"
    mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
    strip -o "$app/Contents/MacOS/$name" "$program"
    chmod 755 "$app/Contents/MacOS/$name"
    cp brand/gabriel.icns "$app/Contents/Resources/"
    sed -e "s/@NAME@/$name/" -e "s/@IDENTIFIER@/$2/" -e "s/@VERSION@/$VERSION/" macos/Info.plist > "$app/Contents/Info.plist"
    plutil -lint -s "$app/Contents/Info.plist"
    codesign --force --sign - "$app"
    codesign --verify --strict "$app"

    # The window of the disk shows the game next to the folder where it goes.
    ln -s /Applications "$stage/Applications"
    tries=1
    until hdiutil create -quiet -ov -volname "$name" -srcfolder "$stage" -fs HFS+ -format UDZO "dist/$name.dmg"; do
        [ "$tries" -lt 3 ] || fail "hdiutil could not write dist/$name.dmg."
        tries=$((tries + 1))        # The system sometimes still holds the disk.
        sleep 3
    done
    echo "Ready: dist/$name.dmg"
}

pack GABRIEL com.bfg508.gabriel
pack GABRIEL-Historical com.bfg508.gabriel.historical
