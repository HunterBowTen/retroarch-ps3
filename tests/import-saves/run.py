#!/usr/bin/env python3
"""Runs inside the container of scripts/import-saves-test.sh: writes to /dev_hdd0 and /dev_usb000."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

RA = "/ra"
COMMON = RA + "/libretro-common"
if not os.path.exists("/.dockerenv"):
    sys.exit("run scripts/import-saves-test.sh")
sources = [f"{COMMON}/{f}.c" for f in """compat/fopen_utf8 compat/compat_strl compat/compat_strcasestr
    compat/compat_posix_string encodings/encoding_utf file/file_path file/file_path_io file/config_file
    file/config_file_io lists/dir_list lists/string_list file/retro_dirent string/stdstring
    streams/file_stream string/rstrtod vfs/vfs_implementation time/rtime""".split()]
subprocess.run(["gcc", "-O1", "-g", "-std=gnu89", "-w", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                f"-I{RA}", f"-I{COMMON}/include", "/src/tests/import-saves/test.c", f"{RA}/retrorsx/import_saves.c",
                *sources, "-o", "/tmp/import"], check=True)

HDD = Path("/dev_hdd0")
CE = HDD / "game/RETROARCH/USRDIR"
OWN = HDD / "home/00000001/retrorsx/savefiles"
failed = 0


def check(name, ok):
    global failed
    failed += not ok
    print(("ok    " if ok else "FAIL  ") + name)


def reset(root=CE):
    shutil.rmtree(HDD, ignore_errors=True)
    shutil.rmtree("/dev_usb000", ignore_errors=True)
    (root / "savefiles").mkdir(parents=True)
    OWN.mkdir(parents=True)


def put(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def start(core, content, folder=None):
    """What RetroRSX does before core loads content (a path without its extension)."""
    folder = folder or OWN / core
    folder.mkdir(parents=True, exist_ok=True)
    srm = folder / (os.path.basename(content) + ".srm")
    subprocess.run(["/tmp/import", srm, content, core], check=True)
    return folder


def files(folder):
    return {str(p.relative_to(folder)): p.read_bytes() for p in folder.rglob("*") if p.is_file()}


GAME = "/dev_usb000/ROMS/snes/Гра v1.1 (USA)"
NAME = "Гра v1.1 (USA)"

reset()
put(CE / f"savefiles/{NAME}.srm", b"sram")
put(CE / "savefiles/Another.srm", b"other")
put(CE / f"savestates/{NAME}.state", b"state")
before = files(CE)
got = files(start("Snes9x", GAME))
check("a game's save goes to the core's folder, nothing else does", got == {f"{NAME}.srm": b"sram"})
check("the old edition's files stay as they were", files(CE) == before)
check("another core gets it too", files(start("Snes9x 2010", GAME)) == {f"{NAME}.srm": b"sram"})

put(OWN / f"Snes9x/{NAME}.srm", b"newer")
check("a save the user has is kept", files(start("Snes9x", GAME)) == {f"{NAME}.srm": b"newer"})
check("a game without an old save", files(start("Snes9x", "/dev_usb000/ROMS/snes/New")) == {f"{NAME}.srm": b"newer"})
check("a netplay client imports nothing", files(start("Nestopia", GAME, OWN / "Nestopia/.netplay")) == {})

reset()
shutil.rmtree(CE)
check("without the old edition", files(start("Snes9x", GAME)) == {})
reset(HDD / "game/SSNE10000/USRDIR")
put(HDD / f"game/SSNE10000/USRDIR/savefiles/{NAME}.srm", b"own build")
check("built from source: SSNE10000", files(start("Snes9x", GAME)) == {f"{NAME}.srm": b"own build"})

reset()
put(CE / "retroarch.cfg", b'savefile_directory = "/dev_usb000/saves"\nsort_savefiles_enable = "false"\n')
put(Path(f"/dev_usb000/saves/{NAME}.srm"), b"usb")
check("its save folder moved in its settings", files(start("Snes9x", GAME)) == {f"{NAME}.srm": b"usb"})
for sort, want in ((b"true", b"sorted"), (b"false", b"flat")):
    reset()
    put(CE / "retroarch.cfg", b'savefile_directory = "default"\nsort_savefiles_enable = "' + sort + b'"\n')
    put(CE / f"savefiles/Snes9x/{NAME}.srm", b"sorted")
    put(CE / f"savefiles/{NAME}.srm", b"flat")
    check(f"saves both sorted per core and not, sorting {sort.decode()}", files(start("Snes9x", GAME)) == {f"{NAME}.srm": want})

# VBA Next keeps SRAM or flash first, then an EEPROM
flash, blank = bytes(range(256)) * 512, b"\xff" * 0x20000
eeprom = b"EEPROM12" * 1024
for core in ("mGBA", "gpSP", "VBA Next"):
    for kind, data, want in (("flash", flash + b"\xff" * 0x2000, None), ("EEPROM", blank + eeprom, eeprom),
                             ("empty", blank + b"\xff" * 0x2000, None), ("mGBA's own", eeprom, None)):
        reset()
        put(CE / "savefiles/g.srm", data)
        want = data if want is None or core == "VBA Next" else want
        check(f"Game Boy Advance, {kind} save in {core}", files(start(core, "/dev_usb000/ROMS/gba/g")) == {"g.srm": want})

for core, size in (("Gearboy", 48), ("Gambatte", 8)):
    for n in (48, 8):
        reset()
        put(CE / "savefiles/g.srm", b"ram")
        put(CE / "savefiles/g.rtc", b"t" * n)
        got = files(start(core, "/dev_usb000/ROMS/gbc/g"))
        check(f"Game Boy clock of {n} bytes in {core}", got == {"g.srm": b"ram", **({"g.rtc": b"t" * n} if n == size else {})})

for core, content, has, want in (
        ("Genesis Plus GX", "/dev_usb000/ROMS/segacd/g", ["scd_U.brm", "scd_E.brm", "g.srm"], ["scd_U.brm", "scd_E.brm", "g.srm"]),
        ("Nestopia", "/dev_usb000/ROMS/fds/g", ["g.sav", "h.sav"], ["g.sav"]),
        ("Beetle NeoPop", "/dev_usb000/ROMS/ngpc/g", ["g.flash", "h.flash"], ["g.flash"]),
        ("FB Alpha 2012", "/dev_usb000/ROMS/arcade/g", ["g.fs", "h.fs"], ["g.fs"]),
        ("MAME 2003-Plus", "/dev_usb000/ROMS/mame/g", ["mame2003-plus/hi/g.hi", "mame2003-plus/nvram/g.nv", "mame2003-plus/hi/h.hi"],
         ["mame2003-plus/hi/g.hi", "mame2003-plus/nvram/g.nv"]),
        ("NXEngine", "/dev_usb000/ROMS/cavestory/Doukutsu", ["profile.dat", "profile2.dat"], ["profile.dat", "profile2.dat"]),
        ("PrBoom", "/dev_usb000/ROMS/doom/doom1", ["doom1/prbmsav0.dsg", "doom1/prboom.cfg", "doom2/prbmsav0.dsg"], ["doom1/prbmsav0.dsg"]),
        ("TyrQuake", "/dev_usb000/ROMS/quake/id1/pak0", ["id1/s0.sav", "id1/config.cfg"], ["id1/s0.sav"])):
    reset()
    for f in has:
        put(CE / "savefiles" / f, f.encode())
    check(f"files {core} writes itself", files(start(core, content)) == {f: f.encode() for f in want})

reset()
long = "/dev_usb000/ROMS/snes/" + "a" * 5000
subprocess.run(["/tmp/import", OWN / "Snes9x/a.srm", long, "Snes9x"], check=True)
check("a name too long for the PS3 does no harm", files(OWN) == {})

print(f"{failed} failed")
sys.exit(1 if failed else 0)
