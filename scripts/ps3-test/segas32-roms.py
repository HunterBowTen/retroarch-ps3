#!/usr/bin/env python3
"""Checks Sega System 32 ROM sets against FinalBurn Neo's own list, before they go to the PS3.

  segas32-roms.py check ZIP...    each ZIP must be named after its set (ga2.zip); a clone also finds
                                  files in its parent's ZIP when that is in the same folder
  segas32-roms.py no-game DIR     writes DIR/ga2.zip with no ROMs in it, for the test without a game
  segas32-roms.py list            the sets the core knows, with the size of their ROMs

Files are compared by CRC, as the core does. The list is read from the core's source in build/src/cores
(any fbneo_* core built before), or from the d_segas32.cpp in SEGAS32_DRIVER.
"""
import os
import re
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def driver():
    if os.environ.get("SEGAS32_DRIVER"):
        return Path(os.environ["SEGAS32_DRIVER"])
    found = sorted((ROOT / "build/src/cores").glob("fbneo*/src/burn/drv/sega/d_segas32.cpp"))
    if not found:
        sys.exit("no FinalBurn Neo source in build/src/cores: build an fbneo core first")
    return found[0]


def sets():
    """{set: (parent or None, [(file, size, crc, optional)])}"""
    src = driver().read_text(errors="replace")
    roms = {}
    for name, body in re.findall(r"static struct BurnRomInfo (\w+)RomDesc\[\] = \{(.*?)\n\};", src, re.S):
        roms[name] = [(f, int(size, 16), int(crc, 16), "BRF_OPT" in flags) for f, size, crc, flags in
                      re.findall(r'\{\s*"([^"]+)",\s*(0x[0-9a-fA-F]+),\s*(0x[0-9a-fA-F]+),\s*([^}]*)\}', body)]
    out = {}
    for name, parent, rom_info in re.findall(
            r'struct BurnDriver BurnDrv\w+ = \{\s*"(\w+)",\s*(NULL|"\w+"),.*?(\w+)RomInfo,', src, re.S):
        out[name] = (None if parent == "NULL" else parent.strip('"'), roms[rom_info])
    return out


def crcs(path):
    with zipfile.ZipFile(path) as z:
        return {(i.file_size, i.CRC) for i in z.infolist()}


def check(path, known):
    name = path.stem
    if path.suffix.lower() != ".zip" or name not in known:
        print(f"{path.name}: not a System 32 set name (see: segas32-roms.py list)")
        return False
    try:
        have = crcs(path)
        parent, files = known[name]
        if parent and (path.parent / f"{parent}.zip").is_file():
            have |= crcs(path.parent / f"{parent}.zip")
    except (OSError, zipfile.BadZipFile) as e:
        print(f"{path.name}: cannot read it: {e}")
        return False
    missing = [f for f in files if (f[1], f[2]) not in have and not f[3]]
    for f, size, crc, _ in missing:
        print(f"  missing {f}, {size} bytes, CRC {crc:08x}")
    print(f"{path.name}: " + (f"{len(missing)} of {len(files)} ROMs missing or different" if missing
                              else f"OK, all {len(files)} ROMs"))
    return not missing


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    action, args = sys.argv[1], sys.argv[2:]
    if action == "check" and args:
        known = sets()
        sys.exit(0 if all([check(Path(a), known) for a in args]) else 1)
    if action == "no-game" and len(args) == 1:
        dest = Path(args[0]) / "ga2.zip"
        if dest.exists():
            sys.exit(f"{dest} exists: not overwritten")
        with zipfile.ZipFile(dest, "w") as z:
            z.writestr("no-game.txt", "Test file with no ROMs: the core must show its missing files screen.\n")
        print(dest)
    elif action == "list":
        for name, (parent, files) in sorted(sets().items()):
            print(f"{name:10} {parent or '-':9} {sum(f[1] for f in files) / 2**20:5.1f} MB")
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
