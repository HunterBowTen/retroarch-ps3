#!/bin/sh
# Makes the disk images for the synthetic drive tests in $1 (Linux, no mounting, so no root or FUSE). Each image
# is one USB drive; $2 holds the helpers tests/usb-drives/build.sh made (ntfs-put, exfat-put).
#   ntfs-mbr.img    MBR, NTFS "RRSX NTFS": the full set of files (below), and a 5 GiB sparse file
#   ntfs-gpt.img    GPT, NTFS "RRSX GPT"
#   ntfs-gpt2.img   GPT, two NTFS partitions "RRSX A" and "RRSX B", each with which.txt saying which
#   ntfs-4k.img     MBR in 4096-byte sectors, NTFS with 4096-byte sectors
#   ntfs-hiber.img  MBR, NTFS left hibernated by Windows (hiberfil.sys starting "hibr")
#   ntfs-2tb.img    MBR, NTFS whose boot sector claims 2^32 sectors: past 2 TiB, must stay hidden
#   ntfs-odd.img    MBR, NTFS "RRSX ODD": folders with entries a listing cannot read, or once could not (below)
#   exfat-mbr.img   MBR, exFAT "RRSX EXFAT": the full set of files
#   exfat-sfd.img   exFAT "RRSX SFD" on the whole drive, no partition table: the full set of files
#   fat32.img       MBR, FAT32: the PS3 mounts it itself
#   mixed.img       MBR: FAT32, NTFS "RRSX MIXED" and exFAT "RRSX MIX EX" on one drive
# The full set: ROMS/nes/test.nes, ROMS/psx/<a name in three scripts>/game.bin (3 MB),
# ROMS/a/b/c/d/e/f/g/h/deep.txt and ROMS/many/f000.txt to f149.txt. ref/ holds the originals.
set -eu
dir="$1"
tools="$(cd "$2" && pwd)"
mkdir -p "$dir/ref"
cd "$dir"
MB=$((1024 * 1024))
UNI="Ünïcødé 日本 Привіт"

python3 - <<'EOF'
open("ref/test.nes", "wb").write(b"NES\x1a" + bytes(12) + bytes((i * 7 + 1) & 0xFF for i in range(1024)))
open("ref/game.bin", "wb").write(bytes((i * 31 + 7) & 0xFF for i in range(3 * 1024 * 1024)))
open("ref/tail.bin", "wb").write(bytes((i * 13 + 5) & 0xFF for i in range(65536)))
open("ref/deep.txt", "wb").write(b"eight folders down\n")
open("ref/hiberfil.sys", "wb").write(b"hibr" + bytes(4092))
open("ref/a.txt", "wb").write(b"A")
open("ref/b.txt", "wb").write(b"B")
for i in range(150):
    open("ref/f%03d.txt" % i, "wb").write(b"file %d\n" % i)
EOF

# part TABLE IMAGE SIZE_MB START:SIZE:TYPE...: an image with an MBR (dos) or GPT partition table, in 512-byte sectors.
part() {
    table="$1" image="$2" size="$3"
    shift 3
    truncate -s $((size * MB)) "$image"
    if [ "$table" = gpt ]; then
        n=1
        for p in "$@"; do
            sgdisk -n "$n:$(echo "$p" | cut -d: -f1):+$(echo "$p" | cut -d: -f2)" -t "$n:$(echo "$p" | cut -d: -f3)" \
                "$image" >/dev/null 2>&1
            n=$((n + 1))
        done
    else
        {
            echo "label: dos"
            for p in "$@"; do
                echo "start=$(echo "$p" | cut -d: -f1), size=$(echo "$p" | cut -d: -f2), type=$(echo "$p" | cut -d: -f3)"
            done
        } | sfdisk -q "$image" >/dev/null
    fi
}
# put IMAGE START FILE SECTOR_SIZE: writes a file system made in FILE into the image at that sector.
put() {
    dd if="$3" of="$1" bs="$4" seek="$2" conv=notrunc status=none
    rm -f "$3"
}
# ntfs FILE SIZE_MB START LABEL [SECTOR]: an NTFS file system for a partition starting at sector START.
ntfs() {
    truncate -s $(($2 * MB)) "$1"
    mkntfs -q -F -Q -L "$4" -p "$3" -H 255 -S 63 -s "${5:-512}" "$1" >/dev/null 2>&1
}
# full PUT VOLUME: the full set of files, through ntfs-put or exfat-put.
full() {
    "$tools/$1" "$2" ref/test.nes /ROMS/nes/test.nes
    "$tools/$1" "$2" ref/game.bin "/ROMS/psx/$UNI/game.bin"
    "$tools/$1" "$2" ref/deep.txt /ROMS/a/b/c/d/e/f/g/h/deep.txt
    i=0
    while [ $i -lt 150 ]; do
        f="$(printf 'f%03d.txt' $i)"
        "$tools/$1" "$2" "ref/$f" "/ROMS/many/$f"
        i=$((i + 1))
    done
}

# NTFS on MBR: the full set, and big.bin: 64 KiB of data at 5 GiB, a sparse hole before it.
ntfs p1 62 2048 "RRSX NTFS"
full ntfs-put p1
"$tools/ntfs-put" p1 ref/tail.bin /big/big.bin $((5 * 1024 * MB))
part dos ntfs-mbr.img 64 "2048:126976:7"
put ntfs-mbr.img 2048 p1 512

# NTFS on GPT, one partition and two.
ntfs p1 62 2048 "RRSX GPT"
"$tools/ntfs-put" p1 ref/test.nes /ROMS/nes/test.nes
part gpt ntfs-gpt.img 64 "2048:126976:0700"
put ntfs-gpt.img 2048 p1 512
part gpt ntfs-gpt2.img 64 "2048:61440:0700" "63488:61440:0700"
ntfs p1 30 2048 "RRSX A"
"$tools/ntfs-put" p1 ref/a.txt /which.txt
put ntfs-gpt2.img 2048 p1 512
ntfs p1 30 63488 "RRSX B"
"$tools/ntfs-put" p1 ref/b.txt /which.txt
put ntfs-gpt2.img 63488 p1 512

# NTFS on a 4096-byte-sector drive: the MBR counts in 4 KiB sectors.
ntfs p1 62 256 "RRSX 4K" 4096
"$tools/ntfs-put" p1 ref/test.nes /ROMS/nes/test.nes
truncate -s $((64 * MB)) ntfs-4k.img
python3 - <<'EOF'
import struct
mbr = bytearray(4096)
mbr[446:462] = bytes([0, 0, 0, 0, 7, 0, 0, 0]) + struct.pack("<II", 256, 62 * 1024 * 1024 // 4096)
mbr[510:512] = b"\x55\xaa"
with open("ntfs-4k.img", "r+b") as f:
    f.write(mbr)
EOF
put ntfs-4k.img 256 p1 4096

# NTFS left hibernated. hiberfil.sys goes last: ntfs-3g refuses to write to a hibernated volume.
ntfs p1 62 2048 "RRSX HIBER"
"$tools/ntfs-put" p1 ref/test.nes /ROMS/nes/test.nes
"$tools/ntfs-put" p1 ref/hiberfil.sys /hiberfil.sys
part dos ntfs-hiber.img 64 "2048:126976:7"
put ntfs-hiber.img 2048 p1 512

# NTFS whose boot sector says it holds 2^32 sectors: it would reach past 2 TiB.
ntfs p1 62 2048 "RRSX 2TB"
"$tools/ntfs-put" p1 ref/test.nes /ROMS/nes/test.nes
part dos ntfs-2tb.img 64 "2048:126976:7"
put ntfs-2tb.img 2048 p1 512
python3 - <<'EOF'
import struct
with open("ntfs-2tb.img", "r+b") as f:
    f.seek(2048 * 512 + 0x28)
    f.write(struct.pack("<Q", 1 << 32))
EOF

# NTFS with odd entries, each folder with ordinary files (ok1.txt, ok2.txt) beside them:
#   odd/names   five names no path can spell: a slash in it, a NUL in it, halves of a surrogate pair
#   odd/record  "gone", an entry whose file record is not in use (as a copy that was cut short can leave)
#   odd/colon   "a:b", a colon in the name (what a Mac stores for a slash typed in the Finder)
#   odd/fine    names that are unusual but must list: two that differ in case only, a dot and a space at the
#               end, a Mac's service files, an emoji, 255 characters of three bytes each in UTF-8
ntfs p1 62 2048 "RRSX ODD"
for d in names record colon fine; do
    "$tools/ntfs-put" p1 ref/a.txt "/odd/$d/ok1.txt"
    "$tools/ntfs-put" p1 ref/b.txt "/odd/$d/ok2.txt"
done
"$tools/ntfs-put" p1 --raw /odd/names 0061 002f 0062 >/dev/null
"$tools/ntfs-put" p1 --raw /odd/names 0061 0000 0062 >/dev/null
"$tools/ntfs-put" p1 --raw /odd/names d800 0078 >/dev/null
"$tools/ntfs-put" p1 --raw /odd/names dc00 >/dev/null
"$tools/ntfs-put" p1 --raw /odd/names 007a 002f >/dev/null
gone="$("$tools/ntfs-put" p1 --raw /odd/record 0067 006f 006e 0065)"
"$tools/ntfs-put" p1 ref/test.nes "/odd/colon/a:b"
for n in Read READ "dot." "s " .DS_Store ._ok1.txt "😀" "$(python3 -c 'print("日" * 255)')"; do
    "$tools/ntfs-put" p1 ref/a.txt "/odd/fine/$n"
done
# The file record of "gone" marked not in use; its entry stays in the folder's index.
python3 - "$gone" <<'EOF'
import struct, sys
n = int(sys.argv[1])
with open("p1", "r+b") as f:
    boot = f.read(512)
    sector, per_cluster = struct.unpack_from("<HB", boot, 0x0B)
    at = struct.unpack_from("<Q", boot, 0x30)[0] * per_cluster * sector + n * 1024
    f.seek(at)
    record = f.read(1024)
    # the MFT of a new, small volume is in one piece, so record n is n records in
    assert record[:4] == b"FILE" and struct.unpack_from("<I", record, 0x2C)[0] == n
    f.seek(at + 0x16)
    f.write(struct.pack("<H", struct.unpack_from("<H", record, 0x16)[0] & ~1))
EOF
part dos ntfs-odd.img 64 "2048:126976:7"
put ntfs-odd.img 2048 p1 512

# exFAT on MBR, and on the whole drive, with the full set.
truncate -s $((62 * MB)) p1
mkfs.exfat -q -L "RRSX EXFAT" p1 >/dev/null
full exfat-put p1
part dos exfat-mbr.img 64 "2048:126976:7"
put exfat-mbr.img 2048 p1 512
truncate -s $((64 * MB)) exfat-sfd.img
mkfs.exfat -q -L "RRSX SFD" exfat-sfd.img >/dev/null
full exfat-put exfat-sfd.img

# FAT32 on MBR.
truncate -s $((62 * MB)) p1
mkfs.vfat -F 32 -n "RRSX FAT32" p1 >/dev/null
part dos fat32.img 64 "2048:126976:c"
put fat32.img 2048 p1 512

# FAT32, NTFS and exFAT on one drive.
truncate -s $((40 * MB)) p1
mkfs.vfat -F 32 -n "RRSX FAT32" p1 >/dev/null
part dos mixed.img 128 "2048:81920:c" "83968:20480:7" "104448:20480:7"
put mixed.img 2048 p1 512
ntfs p1 10 83968 "RRSX MIXED"
"$tools/ntfs-put" p1 ref/test.nes /ROMS/nes/test.nes
put mixed.img 83968 p1 512
truncate -s $((10 * MB)) p1
mkfs.exfat -q -L "RRSX MIX EX" p1 >/dev/null
put mixed.img 104448 p1 512

ls -1 *.img | tr '\n' ' '
echo
