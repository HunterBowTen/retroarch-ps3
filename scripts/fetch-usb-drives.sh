#!/usr/bin/env bash
# Puts the NTFS and exFAT libraries pinned in versions.env into SRC (default build/src):
# SRC/libntfs_ext (only ManaGunZ's MGZ/lib/libntfs_ext folder, fetched) and SRC/fatfs (FatFs, from
# third_party/fatfs). libntfs_ext gets the patches of patches/libntfs_ext. A copy already at the pin,
# with those patches, is kept. scripts/build.sh and the drive tests (scripts/usb-drives-test.sh) both
# use it; it needs git, not the PS3 toolchain.
#   scripts/fetch-usb-drives.sh [SRC]
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="${1:-$ROOT/build/src}"
. "$ROOT/versions.env"
mkdir -p "$SRC"
SRC="$(cd "$SRC" && pwd)"

libntfs() {
  local dir="$SRC/libntfs_ext" pdir="$ROOT/patches/libntfs_ext" stamp p
  stamp="$LIBNTFS_COMMIT MGZ/lib/libntfs_ext $(cat "$pdir"/*.patch 2>/dev/null | git hash-object --stdin | cut -c1-16)"
  [ "$(cat "$dir/.retroarch-ps3-stamp" 2>/dev/null)" = "$stamp" ] && return 0
  rm -rf "$dir" && mkdir -p "$dir"
  git -C "$dir" init -q
  git -C "$dir" sparse-checkout set MGZ/lib/libntfs_ext
  git -C "$dir" fetch -q --depth 1 --filter=blob:none "$LIBNTFS_REPO" "$LIBNTFS_COMMIT"
  git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD
  for p in "$pdir"/*.patch; do
    [ -e "$p" ] || continue
    echo "applying $(basename "$p")"
    git -C "$dir" apply --whitespace=nowarn "$p" || { echo "$(basename "$p") does not apply" >&2; return 1; }
  done
  printf '%s\n' "$stamp" > "$dir/.retroarch-ps3-stamp"
}

fatfs() {
  local dir="$SRC/fatfs" stamp="$FATFS_SHA256 vendored"
  [ "$(cat "$dir/.retroarch-ps3-stamp" 2>/dev/null)" = "$stamp" ] && return 0
  rm -rf "$dir" && mkdir -p "$dir"
  cp -R "$ROOT/third_party/fatfs/source" "$ROOT/third_party/fatfs/LICENSE.txt" "$dir/"
  printf '%s\n' "$stamp" > "$dir/.retroarch-ps3-stamp"
}

libntfs
fatfs
