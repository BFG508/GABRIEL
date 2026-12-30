#!/usr/bin/env bash
# Checks the rules of the repository that a compiler cannot see. GitHub Actions
# and your computer run this same file: bash .github/checks.sh
set -euo pipefail
cd "$(dirname "$0")/.."

fail=0
report() {      # title, findings
  [ -n "$2" ] || return 0
  echo "::error::$1"
  echo "$2"
  fail=1
}

# What Git has, plus the new files that it would accept. submodules/ is not ours.
files() { git ls-files --cached --others --exclude-standard --deduplicate -- "$@" ':(exclude)submodules'; }

report "Built or private files are in the repository" \
  "$(files dist build third_party android/signing .vscode .idea .agents .codex .gemini .cursor .claude '*.exe' '*.x86_64' '*.aarch64' '*.apk' '*.dmg' '*.app/*' '*.wasm' '*.o' '*.a' '*.jks' '*.keystore' '*.pem' '*.key' '.env*')"

report "The code makes every model, sound and letter: no external assets" \
  "$(files '*.obj' '*.glb' '*.gltf' '*.fbx' '*.blend' '*.iqm' '*.wav' '*.mp3' '*.ogg' '*.flac' '*.ttf' '*.otf' '*.hdr')"

report "Personal folders are in the files" \
  "$(git grep --untracked -nIE '(/home/|[/\\]Users[/\\])[A-Za-z]' -- . ':(exclude)submodules' ':(exclude).github/checks.sh' || true)"

report "Files with Windows line endings" \
  "$(git ls-files --cached --others --exclude-standard --eol -- . ':(exclude)submodules' | grep -E 'w/(crlf|mixed)' || true)"

report "Actions without a fixed commit" \
  "$(grep -rnE 'uses:' .github/workflows .github/actions | grep -vE 'uses: (\./|[^@ ]+@[0-9a-f]{40} )' || true)"

# Dependabot reports updates, but it never creates branches.
updates=$(grep -c 'package-ecosystem:' .github/dependabot.yml)
zeros=$(grep -cE '^ *open-pull-requests-limit: 0$' .github/dependabot.yml || true)
[ "$updates" -eq "$zeros" ] || report "Dependabot could create branches" "$updates kinds of updates, $zeros with a limit of 0"

# The name of a mission file says its place in the game and its key: 01_flight-training.h
place=0
while read -r name; do
  place=$((place + 1))
  key=$(sed -n 's/.*\.key = "\([^"]*\)".*/\1/p' "levels/$name")
  [ "$name" = "$(printf '%02d' "$place")_$key.h" ] || report "A mission file does not match its place or its key" "$name is number $place, with the key $key"
done < <(sed -n 's/^#include "\(.*\)"$/\1/p' levels/all.h)

for name in .github/assets/social-preview.png brand/logo.svg LICENSE licenses/raylib.txt licenses/emscripten.txt; do
  [ -s "$name" ] || report "A file is missing" "$name"
done

grep -qE '^[0-9]+\.[0-9]{1,2}\.[0-9]{1,2}$' VERSION || report "VERSION must be a number such as 2.1.0" "$(cat VERSION 2>&1 || true)"

report "Spaces at the end of a line, or conflict marks" \
  "$(git diff --check "$(git hash-object -t tree --stdin < /dev/null)" -- . ':(exclude)licenses' || true)"

[ "$fail" -eq 0 ] || exit 1
echo "The repository follows its rules."
