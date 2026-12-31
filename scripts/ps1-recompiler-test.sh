#!/usr/bin/env bash
# Tests the PowerPC code that the PlayStation core's recompiler writes (GNU Lightning with the patches in
# patches/cores/pcsx_rearmed): builds Lightning for big-endian 64-bit PowerPC, the PS3's processor family and
# calling convention, and runs our emitter tests (tests/ps1-recompiler) and Lightning's own test programs in
# QEMU, in a throwaway Docker container. It does not run Lightrec or a game: speed and games need a PS3.
# Needs Docker and the core's patched source: build/src/cores/pcsx_rearmed, which scripts/build.sh psx makes,
# or DIR. About a minute; the first run also builds the container.
#   scripts/ps1-recompiler-test.sh [DIR]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE=retrorsx-ps1-recompiler-test
CORE="$(cd "${1:-$ROOT/build/src/cores/pcsx_rearmed}" && pwd)" || { echo "run scripts/build.sh psx first" >&2; exit 1; }
[ -f "$CORE/deps/lightning/lib/jit_ppc-cpu.c" ] || { echo "no GNU Lightning in $CORE" >&2; exit 1; }
command -v docker >/dev/null && docker info >/dev/null 2>&1 || { echo "recompiler tests: need Docker" >&2; exit 3; }
# Debian has the PowerPC cross compiler for x86-64 hosts only
docker build -q --platform linux/amd64 -t "$IMAGE" "$ROOT/tests/ps1-recompiler" > /dev/null
docker run --rm --platform linux/amd64 -v "$ROOT:/src:ro" -v "$CORE:/core:ro" "$IMAGE" sh /src/tests/ps1-recompiler/run.sh
