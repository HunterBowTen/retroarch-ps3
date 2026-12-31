#!/usr/bin/env bash
# Compiles the shader programs of the PlayStation core's RSX renderer into third_party/psxonps3-shaders:
# 3 vertex programs and 35 fragment programs. Their Cg sources come with the core's patches (in the core as
# frontend/ps3rsx/shaders); the compiler is Nvidia's Cg toolkit, which only exists for x86 Linux, with
# PSL1GHT's cgcomp from the commit in versions.env, in a throwaway Docker container. Run it after a change
# to those sources, then build again: scripts/build.sh only links the compiled programs.
# Needs Docker and the core's patched source: build/src/cores/pcsx_rearmed, which scripts/build.sh psx makes,
# or DIR. About a minute; the first run also builds the container.
#   scripts/ps1-rsx-shaders.sh [DIR]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE=retrorsx-ps1-rsx-shaders
OUT="$ROOT/third_party/psxonps3-shaders"
CORE="$(cd "${1:-$ROOT/build/src/cores/pcsx_rearmed}" && pwd)" || { echo "run scripts/build.sh psx first" >&2; exit 1; }
[ -f "$CORE/frontend/ps3rsx/shaders/hwr.fcg" ] || { echo "no RSX renderer in $CORE" >&2; exit 1; }
command -v docker >/dev/null && docker info >/dev/null 2>&1 || { echo "shaders: need Docker" >&2; exit 3; }
# shellcheck disable=SC1091
. "$ROOT/versions.env"
docker build -q --platform linux/amd64 --build-arg "PSL1GHT_COMMIT=$PSL1GHT_COMMIT" -t "$IMAGE" \
  "$ROOT/scripts/ps1-rsx-shaders" > /dev/null
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
docker run --rm --platform linux/amd64 -v "$CORE/frontend/ps3rsx/shaders:/shaders:ro" \
  -v "$ROOT/scripts/ps1-rsx-shaders/compile.sh:/compile.sh:ro" -v "$TMP:/out" "$IMAGE" sh /compile.sh
n="$(find "$TMP" -name '*.vpo' -o -name '*.fpo' | wc -l | tr -d ' ')"
[ "$n" = 38 ] || { echo "shaders: $n programs compiled, 38 expected" >&2; exit 1; }
rm -f "$OUT"/*.vpo "$OUT"/*.fpo
cp "$TMP"/*.vpo "$TMP"/*.fpo "$OUT/"
echo "shaders: 38 programs in third_party/psxonps3-shaders"
