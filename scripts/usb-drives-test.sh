#!/usr/bin/env bash
# Synthetic drive tests for NTFS and exFAT (tests/usb-drives): src/usb-drives with libntfs_ext and FatFs, as
# built for the PS3, run on disk images instead of USB drives. On Linux with the disk tools it runs here;
# elsewhere (the Mac) in Docker, and then, on a Mac, also the exFAT test on an image macOS made.
#   scripts/usb-drives-test.sh [TEST-NAME]
# Fetches libntfs_ext and FatFs into build/src when missing (scripts/fetch-usb-drives.sh).
set -euo pipefail
cd "$(dirname "$0")/.."

tools=(mkntfs ntfsfix ntfsls mkfs.exfat fsck.exfat mkfs.vfat sfdisk sgdisk gcc python3)
local_ok=1
[ "$(uname)" = Linux ] || local_ok=0
for t in "${tools[@]}"; do command -v "$t" >/dev/null || local_ok=0; done
[ -f /usr/include/ntfs-3g/volume.h ] || local_ok=0

if [ "$local_ok" = 0 ] && [ "${USB_TESTS_INSIDE:-}" != 1 ]; then
    command -v docker >/dev/null && docker info >/dev/null 2>&1 ||
        { echo "drive tests: need Linux with ${tools[*]} and ntfs-3g-dev, or Docker" >&2; exit 3; }
    image=retrorsx-usb-drives-test
    docker build -q -t "$image" tests/usb-drives >/dev/null
    docker run --rm -e USB_TESTS_INSIDE=1 -e USB_TESTS_BUILD=build/usb-drives-test/linux \
        -v "$PWD:/src" -w /src "$image" scripts/usb-drives-test.sh "$@"
    if [ "$(uname)" = Darwin ] && [ -z "${1:-}" ]; then
        echo "exFAT on an image macOS made"
        tests/usb-drives/mac-exfat/run.sh | tail -n 1
    fi
    exit 0
fi

export USB_TESTS_BUILD="${USB_TESTS_BUILD:-build/usb-drives-test}"
# ntfs-3g's tools print names in the locale's charset: UTF-8 for the name in three scripts
export LC_ALL=C.UTF-8
sh tests/usb-drives/build.sh
images="$(mktemp -d)"
trap 'rm -rf "${images:?}"' EXIT
sh tests/usb-drives/make-images.sh "$images" "$USB_TESTS_BUILD" >/dev/null

# The images first, by tools that share no code with ours: a broken image would fail the tests for the
# wrong reason.
fail=0
check() {  # check NAME COMMAND...
    if out="$("${@:2}" 2>&1)"; then
        echo "ok    $1"
    else
        echo "FAIL  $1"
        echo "$out" | tail -n 5 | sed 's/^/      /'
        fail=1
    fi
}
cut_part() { dd if="$images/$1" of="$images/$2" bs=512 skip="$3" count="$4" status=none; }
cut_part ntfs-mbr.img ntfs.part 2048 126976
cut_part exfat-mbr.img exfat.part 2048 126976
check "image: NTFS is consistent (ntfsfix -n)" ntfsfix -n "$images/ntfs.part"
check "image: ntfs-3g lists the name in three scripts" \
    sh -c "ntfsls -p /ROMS/psx '$images/ntfs.part' | grep -qx 'Ünïcødé 日本 Привіт'"
check "image: exFAT on MBR is consistent (fsck.exfat -n)" fsck.exfat -n "$images/exfat.part"
check "image: exFAT with no partition table is consistent" fsck.exfat -n "$images/exfat-sfd.img"
rm -f "$images/ntfs.part" "$images/exfat.part"

before="$(cd "$images" && sha256sum *.img)"
# A time limit: a drive the code can't handle may hang it (libntfs_ext loops forever on an NTFS volume past
# 2 TiB, which src/usb-drives refuses for that reason); a hang fails the run instead of stalling it.
rc=0
timeout 300 "$USB_TESTS_BUILD/drive_tests" "$images" ${1:+"$1"} || rc=$?
[ $rc -eq 0 ] || fail=1
[ $rc -ne 124 ] || echo "FAIL  the tests hung (5 minutes)"
# Read-only: every image is byte for byte as it was made
check "images unchanged after the tests" sh -c "[ \"\$(cd '$images' && sha256sum *.img)\" = '$before' ]"
exit $fail
