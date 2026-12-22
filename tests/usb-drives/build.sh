#!/bin/sh
# Builds the synthetic drive tests on Linux (scripts/usb-drives-test.sh runs it, in Docker on a Mac):
# src/usb-drives with libntfs_ext and FatFs, compiled unchanged from the pinned sources (fetched into build/src
# by scripts/fetch-usb-drives.sh when missing), with
# only the PS3's system calls served from disk images (shim/). Also builds the two helpers make-images.sh fills
# the images with. Output: $USB_TESTS_BUILD (default build/usb-drives-test).
set -eu
cd "$(dirname "$0")/../.."
out="${USB_TESTS_BUILD:-build/usb-drives-test}"
ntfs=build/src/libntfs_ext/MGZ/lib/libntfs_ext
fatfs=build/src/fatfs/source
scripts/fetch-usb-drives.sh build/src
shim=tests/usb-drives/shim
rm -rf "$out" && mkdir -p "$out/obj" "$out/fatfs" "$out/fatfs-rw"

# FatFs twice: beside our read-only ffconf.h (what the PS3 runs), and writable for the image helper.
for f in ff.c ff.h ffunicode.c ffsystem.c diskio.h; do cp "$fatfs/$f" "$out/fatfs/"; cp "$fatfs/$f" "$out/fatfs-rw/"; done
cp src/usb-drives/ffconf.h "$out/fatfs/"
sed -e 's/^#define FF_FS_READONLY[[:space:]].*/#define FF_FS_READONLY 0/' src/usb-drives/ffconf.h > "$out/fatfs-rw/ffconf.h"

compat="-include $shim/host_compat.h"
# libntfs_ext: every source but ps3_io.c, which ntfsinternal.c includes. No -DBIGENDIAN: the host is
# little-endian (the one difference from the PS3 build). Eight at a time.
ntfs_flags="-std=gnu17 -O1 -g -fgnu89-inline -D__lv2ppu__ -DPS3_GEKKO -DHAVE_CONFIG_H -w $compat -I$shim \
  -I$ntfs/include -I$ntfs/source"
export out ntfs_flags
ls "$ntfs"/source/*.c | grep -v '/ps3_io\.c$' |
    xargs -P 8 -I{} sh -c 'gcc $ntfs_flags -c -o "$out/obj/ntfs_$(basename {} .c).o" {}'

own="-std=gnu17 -O1 -g -Wall -Werror -D__lv2ppu__ $compat -I$shim -I$out/fatfs -I$ntfs/include -iquote $ntfs/source \
  -Isrc/usb-drives"
for f in ff ffunicode ffsystem; do gcc -std=gnu17 -O1 -g -w -I"$out/fatfs" -c -o "$out/obj/fatfs_$f.o" "$out/fatfs/$f.c"; done
for f in usb_drives usb_exfat diskio; do gcc $own -c -o "$out/obj/$f.o" "src/usb-drives/$f.c"; done
gcc -std=gnu17 -O1 -g -Wall -Werror -I$shim -c -o "$out/obj/lv2_host.o" $shim/lv2_host.c
gcc -std=gnu17 -O1 -g -Wall -Werror $compat -I$shim -c -o "$out/obj/host_syscalls.o" $shim/host_syscalls.c
gcc -std=gnu17 -O1 -g -Wall -Werror -c -o "$out/obj/host_dir.o" $shim/host_dir.c
gcc $own -c -o "$out/obj/drive_tests.o" tests/usb-drives/drive_tests.c
# -no-pie keeps .bss and the brk heap under 2 GB: ps3_io.c keeps pointers in int file handles, as the PS3 can.
gcc -no-pie -o "$out/drive_tests" "$out"/obj/*.o -lpthread

# The image helpers (not code under test): NTFS through ntfs-3g's own library, exFAT through writable FatFs.
gcc -std=gnu17 -O1 -g -Wall -o "$out/ntfs-put" tests/usb-drives/tools/ntfs-put.c -lntfs-3g
gcc -std=gnu17 -O1 -g -w -I"$out/fatfs-rw" -o "$out/exfat-put" tests/usb-drives/tools/exfat-put.c \
    "$out/fatfs-rw/ff.c" "$out/fatfs-rw/ffunicode.c" "$out/fatfs-rw/ffsystem.c"
echo "drive tests: built $out/drive_tests"
