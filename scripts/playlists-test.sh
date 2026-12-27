#!/usr/bin/env bash
# Tests that game lists follow a drive whose path changed (patch 0032): runs the PS3 build's own list code
# (retrorsx/playlists.c) in a throwaway Docker container, on folders named like the PS3's drives.
# Needs Docker and build/src/RetroArch, which scripts/build.sh makes. A few seconds.
#   scripts/playlists-test.sh [LISTS]     LISTS: also try a copy of these real .lpl files (never changed)
# LISTS_C=file tests another playlists.c, for example an older one.
# RA=dir tests the list code of another RetroArch than the build's, for example ../RetroArch with changes that
# are not built yet (the core info and the rest still come from build/).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE=retrorsx-usb-drives-test
RA_OTHER="${RA:-}"
RA="$ROOT/build/src/RetroArch"
[ -f "$RA/frontend/drivers/platform_ps3_paths.c" ] || { echo "run scripts/build.sh first" >&2; exit 1; }
docker build -q -t "$IMAGE" "$ROOT/tests/usb-drives" > /dev/null
args=(-v "$ROOT:/src:ro")
[ -n "${1:-}" ] && args+=(-v "$(cd "$1" && pwd):/real:ro")
[ -n "${RA_DIR:=${RA_OTHER:-}}" ] && args+=(-v "$(cd "$RA_DIR" && pwd):/ra:ro")
[ -n "${LISTS_C:-}" ] && args+=(-v "$(cd "$(dirname "$LISTS_C")" && pwd)/$(basename "$LISTS_C"):/lists.c:ro")
docker run --rm "${args[@]}" "$IMAGE" python3 -I /src/tests/playlists/run.py
