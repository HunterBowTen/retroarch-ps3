#!/usr/bin/env bash
# Fetches the NTFS and exFAT libraries pinned in versions.env into SRC (default build/src):
# SRC/libntfs_ext (only ManaGunZ's MGZ/lib/libntfs_ext folder) and SRC/fatfs (FatFs's release zip,
# checked against its SHA-256). A copy already at the pin is kept. scripts/build.sh and the drive tests
# (scripts/usb-drives-test.sh) both use it; it needs git, curl and unzip, not the PS3 toolchain.
#   scripts/fetch-usb-drives.sh [SRC]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="${1:-$ROOT/build/src}"
. "$ROOT/versions.env"
mkdir -p "$SRC"
SRC="$(cd "$SRC" && pwd)"

libntfs() {
  local dir="$SRC/libntfs_ext" stamp="$LIBNTFS_COMMIT MGZ/lib/libntfs_ext"
  [ "$(cat "$dir/.retroarch-ps3-stamp" 2>/dev/null)" = "$stamp" ] && return 0
  rm -rf "$dir" && mkdir -p "$dir"
  git -C "$dir" init -q
  git -C "$dir" sparse-checkout set MGZ/lib/libntfs_ext
  git -C "$dir" fetch -q --depth 1 --filter=blob:none "$LIBNTFS_REPO" "$LIBNTFS_COMMIT"
  git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD
  printf '%s\n' "$stamp" > "$dir/.retroarch-ps3-stamp"
}

fatfs() {
  local dir="$SRC/fatfs" stamp="$FATFS_SHA256" sum
  [ "$(cat "$dir/.retroarch-ps3-stamp" 2>/dev/null)" = "$stamp" ] && return 0
  rm -rf "$dir" && mkdir -p "$dir"
  curl -sSfL -o "$dir/ff.zip" "$FATFS_URL"
  sum="$(shasum -a 256 "$dir/ff.zip" 2>/dev/null || sha256sum "$dir/ff.zip")"
  sum="${sum%% *}"
  [ "$sum" = "$FATFS_SHA256" ] || { echo "$FATFS_URL: SHA-256 $sum, not the pinned $FATFS_SHA256" >&2; exit 1; }
  unzip -q "$dir/ff.zip" 'source/*' LICENSE.txt -d "$dir"
  printf '%s\n' "$stamp" > "$dir/.retroarch-ps3-stamp"
}

libntfs
fatfs
