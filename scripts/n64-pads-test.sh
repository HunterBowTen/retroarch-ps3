#!/usr/bin/env bash
# Tests what a game sees of the Nintendo 64 core's controllers, their accessories and the cartridge's clock, and that
# the save file keeps a Controller Pak and the clock: compiles src/n64-core/libretro.c and Salsa64's engine for this
# computer, without the recompiler and the RSX, and runs the test program of n64-core-testrom.py --pads in them.
# Needs clang and build/src/cores/salsa64, which scripts/build.sh n64 makes. No game is needed. Half a minute.
#   scripts/n64-pads-test.sh [DIR]     DIR: another Salsa64 source with the patches applied
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$(cd "${1:-$ROOT/build/src/cores/salsa64}" 2>/dev/null && pwd)" || { echo "run scripts/build.sh n64 first" >&2; exit 1; }
RA="${RETROARCH:-$ROOT/build/src/RetroArch}"
CORE="$ROOT/src/n64-core"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
python3 -I "$ROOT/scripts/n64-core-testrom.py" "$OUT/pads.z64" --pads
files=("$ROOT/tests/n64-pads/test.c" "$CORE/libretro.c" "$CORE/left_out.c" "$SRC/src/host/raster.c"
  "$SRC"/src/rdp/{targets,mask32,vmatch,layer8,gfxdump,blackbox}.c)
for f in "$SRC"/src/core/*.c "$SRC"/src/cpu/*.c "$SRC"/src/rsp/{gfx,audio,jpeg,lle}/*.c; do
  case "$f" in */f3dex2acclaim.c|*/f5rogue.c|*/f5indy.c) ;; *) files+=("$f") ;; esac  # as in Makefile.libretro
done
# N64_RSX: the options are compiled only with it. The functions of the RSX side are never called: no RSX here.
"${CC:-clang}" -std=gnu11 -O1 -g -w -fsanitize=address -DN64_RSX -I"$ROOT/tests/n64-pads/stubs" -I"$CORE" -I"$SRC/src" -I"$SRC/lib/spukit/include" \
  -I"$SRC/lib/rsxkit/include" -I"$RA/libretro-common/include" "${files[@]}" -lm -Wl,-undefined,dynamic_lookup -o "$OUT/pads-test"
"$OUT/pads-test" "$OUT/pads.z64" ${LOUD:+loud}
