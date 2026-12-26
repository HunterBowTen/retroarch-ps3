#!/usr/bin/env bash
# Tests that games find the saves of RetroArch PSX-Place Community Edition: runs the PS3 build's own code
# (retrorsx/import_saves.c) in a throwaway Docker container, on folders named like the PS3's.
# Needs Docker and a RetroArch: build/src/RetroArch, which scripts/build.sh makes, or DIR. A few seconds.
#   scripts/import-saves-test.sh [DIR]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE=retrorsx-usb-drives-test
RA="$(cd "${1:-$ROOT/build/src/RetroArch}" && pwd)" || { echo "run scripts/build.sh first" >&2; exit 1; }
[ -f "$RA/retrorsx/import_saves.c" ] || { echo "skip  old saves: not in this RetroArch"; exit 0; }
docker build -q -t "$IMAGE" "$ROOT/tests/usb-drives" > /dev/null
docker run --rm -v "$ROOT:/src:ro" -v "$RA:/ra:ro" "$IMAGE" python3 -I /src/tests/import-saves/run.py
