#!/usr/bin/env bash
# Tests the one reset of the DOS core's saved options after an update from 0.2.56 or earlier, and the one copy of a
# core's default controls (retrorsx/default_remap.c): runs the PS3
# build's own code (retrorsx/dos_options.c) in a throwaway Docker container, on copies of real options files.
# Needs Docker and a RetroArch: build/src/RetroArch, which scripts/build.sh makes, or DIR. A few seconds.
#   scripts/dos-options-test.sh [DIR]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE=retrorsx-usb-drives-test
RA="$(cd "${1:-$ROOT/build/src/RetroArch}" && pwd)" || { echo "run scripts/build.sh first" >&2; exit 1; }
[ -f "$RA/retrorsx/dos_options.c" ] || { echo "skip  DOS options: not in this RetroArch"; exit 0; }
docker build -q -t "$IMAGE" "$ROOT/tests/usb-drives" > /dev/null
docker run --rm -v "$ROOT:/src:ro" -v "$RA:/ra:ro" "$IMAGE" python3 -I /src/tests/dos-options/run.py
