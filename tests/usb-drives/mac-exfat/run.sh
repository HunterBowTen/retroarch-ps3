#!/usr/bin/env bash
# Tests the exFAT side of src/usb-drives (usb_exfat.c with FatFs and our ffconf.h) on a Mac:
# makes a 96 MB exFAT disk image with an MBR (hdiutil), puts a 40 MB file with a UTF-8 name on
# it, and reads it back through usb_exfat.c, built for the Mac with AddressSanitizer and UBSan.
# Needs a build first (scripts/build.sh), for FatFs's sources in build/usb-drives-obj/fatfs.
# The image comes from macOS's own exFAT code, independent of anything in the Linux suite
# (scripts/usb-drives-test.sh runs both).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
HERE="$ROOT/tests/usb-drives/mac-exfat"
# FatFs beside our read-only ffconf.h, as the drive tests or scripts/build.sh left it
FATFS="$ROOT/build/usb-drives-test/linux/fatfs"
[ -f "$FATFS/ff.c" ] || FATFS="$ROOT/build/usb-drives-obj/fatfs"
[ -f "$FATFS/ff.c" ] || { echo "no $FATFS/ff.c: run scripts/build.sh or scripts/usb-drives-test.sh first" >&2; exit 1; }
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

# hdiutil's deprecation warnings go to stderr
hdiutil create -quiet -size 96m -fs ExFAT -volname RRSXTEST -layout MBRSPUD -type UDIF "$WORK/img.dmg" 2>/dev/null
dev="$(hdiutil attach -nobrowse -mountpoint "$WORK/mnt" "$WORK/img.dmg" 2>/dev/null | head -n 1 | awk '{print $1}')"
game="$WORK/mnt/ROMS/psx/Long Name Ünïcode Game"
mkdir -p "$WORK/mnt/ROMS/nes" "$game" "$WORK/src"
head -c 40000000 /dev/urandom > "$WORK/src/game.bin"
cp "$WORK/src/game.bin" "$game/game.bin"
printf 'NES\032 test' > "$WORK/mnt/ROMS/nes/test.nes"
hdiutil detach -quiet "$dev" 2>/dev/null

cc -O1 -g -fsanitize=address,undefined -Wall -I"$FATFS" -I"$ROOT/src/usb-drives" -o "$WORK/t" \
  "$HERE/test.c" "$HERE/host_diskio.c" "$ROOT/src/usb-drives/usb_exfat.c" \
  "$FATFS/ff.c" "$FATFS/ffunicode.c" "$FATFS/ffsystem.c"
cd "$WORK" && ASAN_OPTIONS=detect_leaks=0 IMG="$WORK/img.dmg" ./t
