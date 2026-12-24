#!/usr/bin/env bash
# Tests where the CRT TV Picture (patch 0043) puts games on 480 and 576 row screens.
# Runs on the computer; needs the RetroArch tree that scripts/build.sh prepares.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$ROOT/build/src/RetroArch/gfx/drivers"
[ -f "$SRC/rsx_crt_tv.h" ] || { echo "run scripts/build.sh first: $SRC/rsx_crt_tv.h is missing" >&2; exit 1; }
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
"${CC:-cc}" -std=gnu99 -Wall -Wextra -Werror -I"$SRC" "$ROOT/tests/crt-tv/test.c" -o "$tmp/test"
"$tmp/test"
