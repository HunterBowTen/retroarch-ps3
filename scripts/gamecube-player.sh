#!/usr/bin/env bash
# Build the separate GPLv2 player and add it to a full package's USRDIR.
set -euo pipefail
cd "$(dirname "$0")/.."
. versions.env
out=build/gamecube-public
dest="${1:?expected the full stage USRDIR}"
[ "$TITLE_ID" = RRSX00001 ] && [ -f "$dest/EBOOT.BIN" ] || exit 1
mkdir -p "$out"
archive="$out/$HARISSACUBE_COMMIT.tar.gz"
if [ ! -f "$archive" ]; then
  curl -fLsS --retry 3 "https://codeload.github.com/kernel64/HarissaCube/tar.gz/$HARISSACUBE_COMMIT" -o "$archive.part"
  mv "$archive.part" "$archive"
fi
echo "$HARISSACUBE_SHA256  $archive" | shasum -a 256 -c -
src="$out/$HARISSACUBE_COMMIT"
mkdir -p "$src"
tar -xzf "$archive" -C "$src" --strip-components=1
GAMECUBE_STANDALONE=1 bash scripts/gamecube-core.sh "$src"
cp "$out/external_harissacube_libretro_psl1ght.SELF" "$dest/cores/"
cp src/gamecube-player/external_harissacube_libretro.info "$dest/info/"
mkdir -p "$dest/gamecube/gc"
cp "$src"/data/sys/font* "$dest/gamecube/gc/"
cp "$src"/{LICENSE,CREDITS.md,THIRD_PARTY_NOTICES.txt} "$dest/gamecube/"
for icons in ozone/png/icons xmb/monochrome/png; do
  cp build/src/retroarch-assets/"$icons/Nintendo - GameCube"{,-content}.png "$dest/assets/$icons/"
done
python3 -I -B - "$src" "$dest" "$TITLE_ID" <<'PY'
import sys
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
sys.path.insert(0, 'scripts')
import playlists

source, dest = map(Path, sys.argv[1:3])
playlists.write(dest / 'defaults/playlists', *playlists.gamecube_player(sys.argv[3]))
(dest / 'info/core_info.refresh').write_text('1\n')

# Include the complete inputs and build recipe with the executable, even for offline installs.
with ZipFile(dest / 'gamecube/source.zip', 'w', ZIP_DEFLATED) as z:
    for folder in ('core', 'data/sys'):
        for p in sorted((source / folder).rglob('*')):
            if p.is_file():
                z.write(p, 'upstream/' + str(p.relative_to(source)))
    for name in ('LICENSE', 'CREDITS.md', 'THIRD_PARTY_NOTICES.txt', 'VERSION'):
        z.write(source / name, 'upstream/' + name)
    for folder in ('src/gamecube-player', 'src/gamecube-core'):
        for p in sorted(Path(folder).rglob('*')):
            if p.suffix in ('.h', '.cpp', '.info'):
                z.write(p)
    for name in ('libretro.h', 'libretro_rsx.h'):
        z.write(Path('build/src/RetroArch/libretro-common/include') / name)
    z.write('scripts/gamecube-core.sh')
    # The NTFS and exFAT library the player links: our part, libntfs_ext as patched, FatFs, and how they are built.
    for p in sorted(Path('src/usb-drives').iterdir()) + sorted(Path('patches/libntfs_ext').glob('*.patch')):
        z.write(p)
    for name in ('scripts/build.sh', 'scripts/fetch-usb-drives.sh', 'versions.env'):
        z.write(name)
    for folder, top in (('build/src/libntfs_ext/MGZ/lib/libntfs_ext', 'libntfs_ext'), ('build/src/fatfs', 'fatfs')):
        for p in sorted(Path(folder).rglob('*')):
            if p.is_file() and not p.name.startswith('.'):
                z.write(p, top + '/' + str(p.relative_to(folder)))
    z.writestr('README.txt', 'HarissaCube PS3 player, GPL-2.0-only. With PSL1GHT, GNU make, rsync, Python 3 and PS3DEV set, run\n'
               'GAMECUBE_STANDALONE=1 bash scripts/gamecube-core.sh upstream\n'
               'The player is in build/gamecube-public. Fonts go in USRDIR/gamecube/gc.\n'
               'It links libps3usbdrives.a (NTFS and exFAT USB drives, read-only): src/usb-drives with libntfs_ext\n'
               '(GPL-2.0-or-later, patched as in patches/libntfs_ext) and fatfs (its LICENSE.txt). build_usb_drives in\n'
               'scripts/build.sh shows the compiler options; set USB_DRIVES to the folder with the library and include/.\n')
PY
