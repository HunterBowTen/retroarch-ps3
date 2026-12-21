#!/usr/bin/env bash
# Tests that game lists follow a drive whose path changed (patch 0032): runs the PS3 build's own list code
# (platform_ps3_paths.c) in a throwaway Docker container, on folders named like the PS3's drives.
# Needs Docker and build/src/RetroArch, which scripts/build.sh makes. A few seconds.
#   scripts/playlists-test.sh [LISTS]     LISTS: also try a copy of these real .lpl files (never changed)
# PATHS_C=file tests another platform_ps3_paths.c, for example one without the patch.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE=retrorsx-usb-drives-test
RA="$ROOT/build/src/RetroArch"
[ -f "$RA/frontend/drivers/platform_ps3_paths.c" ] || { echo "run scripts/build.sh first" >&2; exit 1; }
docker build -q -t "$IMAGE" "$ROOT/tests/usb-drives" > /dev/null
args=(-v "$ROOT:/src:ro")
[ -n "${1:-}" ] && args+=(-v "$(cd "$1" && pwd):/real:ro")
[ -n "${PATHS_C:-}" ] && args+=(-v "$(cd "$(dirname "$PATHS_C")" && pwd)/$(basename "$PATHS_C"):/paths.c:ro")
docker run --rm "${args[@]}" "$IMAGE" python3 -I /src/tests/playlists/run.py
