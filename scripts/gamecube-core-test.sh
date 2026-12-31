#!/usr/bin/env bash
# Tests of the GameCube core's RSX programs on this computer: random colour stages and random vertices go through the
# RSX programs (in an interpreter of its instructions) and through the engine's own arithmetic, and must agree.
#   scripts/gamecube-core-test.sh HARISSACUBE_SOURCE
# See docs/internal/gamecube-core-next.md.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ $# = 1 ] && [ -f "$1/core/hw/cx_system.cpp" ] || { sed -n '2,6p' "$0" | cut -c3-; exit 2; }
E="$(cd "$1" && pwd)/core" OUT="$ROOT/build/gamecube-core-test"
export E OUT
JOBS="${JOBS:-$(( ($(sysctl -n hw.ncpu 2>/dev/null || nproc) + 1) / 2 ))}"
mkdir -p "$OUT/obj"
# The engine for this computer, without what needs zlib or zstd (the test has stand-ins).
find "$E" -name '*.cpp' ! -name cx_zip.cpp ! -name cx_png.cpp ! -name cx_gcz.cpp ! -name cx_rvz.cpp ! -name cx_wia_codecs.cpp -print0 |
  xargs -0 -P "$JOBS" -I{} bash -c 'o="$OUT/obj/$(basename "$(dirname "$1")")-$(basename "$1" .cpp).o"; [ "$o" -nt "$1" ] || ${CXX:-c++} -std=c++14 -O1 -w -I"$E" -c "$1" -o "$o"' _ {}
rm -f "$OUT/engine.a"
ar rcs "$OUT/engine.a" "$OUT"/obj/*.o
F="-std=c++14 -O1 -g -fsanitize=address,undefined -Wall -I$ROOT/src/gamecube-core -I$E"
cd "$ROOT"
${CXX:-c++} $F tests/gamecube-core/shader.cpp src/gamecube-core/rsx_shader.cpp -o "$OUT/shader"
${CXX:-c++} $F tests/gamecube-core/vertex.cpp src/gamecube-core/rsx_vertex.cpp "$OUT/engine.a" -o "$OUT/vertex"
${CXX:-c++} $F tests/gamecube-core/audio.cpp -o "$OUT/audio"
"$OUT/audio"
"$OUT/shader" 100000
"$OUT/vertex" 60000
