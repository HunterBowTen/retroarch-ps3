#!/usr/bin/env bash
# Tests the Dreamcast core's choice of region, language and TV system for a disc, and that a save of the flash
# leaves it in place (patches/cores/NotDC-PS3 0003 and 0004): compiles NotDC's own dc/flash_fix.cpp for this
# computer and runs it on a flash built in memory. No BIOS, no flash file and no game is needed.
# Needs a C++ compiler and build/src/cores/notdc, which scripts/build.sh dreamcast makes. A second.
#   scripts/dreamcast-flash-test.sh [DIR]     DIR: another NotDC source with the patches applied
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$(cd "${1:-$ROOT/build/src/cores/notdc}" 2>/dev/null && pwd)" || { echo "run scripts/build.sh dreamcast first" >&2; exit 1; }
T="$ROOT/tests/dreamcast-flash"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
"${CXX:-c++}" -std=c++11 -O1 -g -Wall -Wno-unused-function -Wno-attributes -Wno-unknown-attributes -I"$T/stubs" -I"$SRC" "$T/test.cpp" "$SRC/dc/flash_fix.cpp" -o "$OUT/flash-test"
"$OUT/flash-test" > "$OUT/log" || { cat "$OUT/log"; exit 1; }
