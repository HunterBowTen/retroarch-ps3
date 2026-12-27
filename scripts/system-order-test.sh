#!/usr/bin/env bash
# Tests the order of the systems in the menu and the names it shows (retrorsx/system_order.c): runs the PS3 build's
# own code in a throwaway Docker container, on a made-up playlist folder.
# Needs Docker and a RetroArch: build/src/RetroArch, which scripts/build.sh makes, or DIR. A few seconds.
#   scripts/system-order-test.sh [DIR]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE=retrorsx-usb-drives-test
RA="$(cd "${1:-$ROOT/build/src/RetroArch}" && pwd)" || { echo "run scripts/build.sh first" >&2; exit 1; }
[ -f "$RA/retrorsx/system_order.c" ] || { echo "skip  order of the systems: not in this RetroArch"; exit 0; }
docker build -q -t "$IMAGE" "$ROOT/tests/usb-drives" > /dev/null
docker run --rm -v "$ROOT:/src:ro" -v "$RA:/ra:ro" "$IMAGE" python3 -I /src/tests/system-order/run.py
