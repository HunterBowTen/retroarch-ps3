#!/usr/bin/env python3
"""Runs inside the container of scripts/playlists-test.sh: writes to /dev_usb*, /ntfs*, /lists."""
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

RA = "/src/build/src/RetroArch"
COMMON = RA + "/libretro-common"
# The list code; before retrorsx/ existed it was in platform_ps3_paths.c
LISTS_C = next(f for f in ("/lists.c", RA + "/retrorsx/playlists.c", RA + "/frontend/drivers/platform_ps3_paths.c")
               if os.path.exists(f))
if not os.path.exists("/.dockerenv"):
    sys.exit("run scripts/playlists-test.sh")
sources = [f"{COMMON}/{f}.c" for f in """compat/fopen_utf8 compat/compat_strl compat/compat_strcasestr
    compat/compat_posix_string encodings/encoding_utf file/file_path file/file_path_io file/config_file
    file/config_file_io lists/dir_list lists/string_list file/retro_dirent string/stdstring
    streams/file_stream string/rstrtod vfs/vfs_implementation time/rtime""".split()]
subprocess.run(["gcc", "-O1", "-g", "-std=gnu89", "-w", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                "-DHAVE_PS3_USB_DRIVES", f"-I{RA}", f"-I{RA}/frontend/drivers", f"-I{RA}/retrorsx", f"-I{COMMON}/include",
                "-I/src/src/usb-drives", "-idirafter", "/src/tests/usb-drives/shim", "/src/tests/playlists/follow_drive_test.c", LISTS_C, *sources,
                "-o", "/tmp/follow"], check=True)

LISTS = Path("/lists")
failed = 0


def reset():
    for d in ("/dev_usb000", "/dev_usb001", "/ntfs0a:", "/ntfs1a:", "/exfat1:", "/dev_hdd0", "/pkg", "/lists"):
        shutil.rmtree(d, ignore_errors=True)
    os.makedirs("/pkg/defaults/playlists")
    os.makedirs("/lists/builtin")


def games(root, folder, names):
    os.makedirs(f"{root}/ROMS/{folder}", exist_ok=True)
    for n in names:
        Path(f"{root}/ROMS/{folder}/{n}").touch()


def playlist(path, paths, scan=None):
    d = {"version": "1.5"}
    if scan:
        d["scan_content_dir"] = scan
    d["items"] = [{"path": p, "label": "x", "core_path": "DETECT"} for p in paths]
    path.write_text(json.dumps(d, indent=2, ensure_ascii=False))


def follow(*mounted):
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=1")
    subprocess.run(["/tmp/follow", *mounted], check=True, env=env)


def paths(path):
    d = json.loads(path.read_text())
    return d.get("scan_content_dir"), [i["path"] for i in d["items"]]


def check(name, ok):
    global failed
    failed += not ok
    print(("ok    " if ok else "FAIL  ") + name)


ten = [f"Гра {i} (USA).sfc" for i in range(10)]
snes = LISTS / "snes.lpl"
history = LISTS / "builtin/content_history.lpl"


def on(root, names=ten):
    return [f"{root}/ROMS/snes/{n}" for n in names]


for old, new, mounted in (("/dev_usb001", "/ntfs1a:", ["/ntfs1a:/"]), ("/ntfs0a:", "/ntfs1a:", ["/ntfs1a:/"]),
                          ("/ntfs1a:", "/dev_usb000", []), ("/dev_usb001", "/exfat1:", ["/exfat1:/"])):
    reset()
    games(new, "snes", ten)
    playlist(snes, on(old), f"{old}/ROMS/snes")
    playlist(history, on(old, ten[:2]) + ["/dev_hdd0/ROMS/nes/a.nes"])
    follow(*mounted)
    check(f"{old} moved to {new}: list", paths(snes) == (f"{new}/ROMS/snes", on(new)))
    check(f"{old} moved to {new}: history", paths(history)[1] == on(new, ten[:2]) + ["/dev_hdd0/ROMS/nes/a.nes"])

reset()
games("/ntfs1a:", "snes", ["pack.zip", "a#1.sfc"])
playlist(snes, ["/dev_usb001/ROMS/snes/pack.zip#g.sfc", "/dev_usb001/ROMS/snes/a#1.sfc"], "/dev_usb001/ROMS/snes")
follow("/ntfs1a:/")
check("games in archives, and # in a name", paths(snes)[1] == ["/ntfs1a:/ROMS/snes/pack.zip#g.sfc", "/ntfs1a:/ROMS/snes/a#1.sfc"])


def unchanged(name, setup, *mounted):
    reset()
    playlist(snes, on("/dev_usb001"), "/dev_usb001/ROMS/snes")
    setup()
    before = snes.read_bytes()
    follow(*mounted)
    check(name, snes.read_bytes() == before)


unchanged("no drive plugged in: list kept", lambda: None)
unchanged("old drive still there: list kept", lambda: (games("/dev_usb001", "snes", ten), games("/ntfs1a:", "snes", ten)), "/ntfs1a:/")
unchanged("another drive with a few of the games: list kept", lambda: games("/ntfs1a:", "snes", ten[:4]), "/ntfs1a:/")

reset()
games("/dev_usb000", "snes", ten[:5])
games("/ntfs1a:", "snes", ten)
playlist(snes, on("/dev_usb001"), "/dev_usb001/ROMS/snes")
follow("/ntfs1a:/")
check("two drives: the one with all the games", paths(snes)[1] == on("/ntfs1a:"))

reset()
games("/ntfs1a:", "snes", ten)
playlist(history, on("/dev_usb006", ["gone.sfc"]) + on("/dev_usb001") + on("/dev_usb007", ["lost.sfc"]))
follow("/ntfs1a:/")
check("history over three gone drives: only the found one moves",
      paths(history)[1] == on("/dev_usb006", ["gone.sfc"]) + on("/ntfs1a:") + on("/dev_usb007", ["lost.sfc"]))


def seed(files, *mounted):
    """The list made of Nintendo - GameCube, an external emulator's system, with these games."""
    reset()
    for f in files:
        os.makedirs(os.path.dirname(f), exist_ok=True)
        Path(f).touch()
    name = "Nintendo - GameCube.lpl"
    d = {"version": "1.5", "default_core_path": "/x/external_playcube_libretro_psl1ght.SELF",
         "scan_content_dir": "@ROMS@/gamecube", "internal_content_dir": "/dev_hdd0/GCISO", "items": []}
    Path("/pkg/defaults/playlists", name).write_text(json.dumps(d, indent=2))
    follow(*mounted)
    return paths(LISTS / name)[0] if (LISTS / name).exists() else None


# An older RetroArch has no external emulators
if "internal_content_dir" in Path(LISTS_C).read_text():
    usb, hdd, ntfs = "/dev_usb000/ROMS/gamecube/a.iso", "/dev_hdd0/GCISO/a.iso", "/ntfs1a:/ROMS/gamecube/a.iso"
    check("external emulator: games on USB", seed([usb, hdd]) == "/dev_usb000/ROMS/gamecube")
    check("external emulator: its own folder on the internal drive", seed([hdd]) == "/dev_hdd0/GCISO")
    check("external emulator: no list for ROMS on the internal drive", seed(["/dev_hdd0/ROMS/gamecube/a.iso"]) is None)
    check("external emulator: no list for an NTFS drive", seed([ntfs], "/ntfs1a:/") is None)
    check("external emulator: no games, no list", seed([]) is None)
else:
    print("skip  external emulators: not in this RetroArch")

# Exercise the package generator and RetroArch's real startup code together.
reset()
templates = Path("/pkg/defaults/playlists")
n64 = "Nintendo - Nintendo 64.lpl"
Path("/pkg/cores").mkdir()
Path("/pkg/cores/external_salsa64_libretro_psl1ght.SELF").touch()
generate = [sys.executable, "-I", "/src/scripts/playlists.py", "/tmp", "/src/cores.txt", "RRSX00001", str(templates)]
subprocess.run(generate, check=True)
app = json.loads((templates / n64).read_text())
check("release keeps the Salsa64 launcher", app["default_core_path"].endswith("/external_salsa64_libretro_psl1ght.SELF")
      and app["internal_content_dir"] == "/dev_hdd0/salsa64")
check("no lists for Dreamcast and GameCube, left for later",
      not [n for n in ("Sega - Dreamcast", "Nintendo - GameCube") if (templates / f"{n}.lpl").exists()])
subprocess.run(generate + ["salsa64"], check=True)
games("/ntfs1a:", "n64", ["Example.z64"])
follow("/ntfs1a:/")
native = json.loads((LISTS / n64).read_text())
check("the N64 core wins over the external launcher on NTFS",
      native["scan_content_dir"] == "/ntfs1a:/ROMS/n64" and "internal_content_dir" not in native
      and native["default_core_path"] == "/dev_hdd0/game/RRSX00001/USRDIR/cores/salsa64_libretro_psl1ght.SELF"
      and native["default_core_name"] == "Nintendo - Nintendo 64 (Salsa64)")
check("the N64 core scans only its games", native["scan_file_exts"] == "z64|n64|v64"
      and native["scan_search_recursively"] and not native["scan_search_archives"])

# Systems whose list uses a core that another system brought in, and the cores that came back
reset()
templates = Path("/pkg/defaults/playlists")
generate[3] = "/src/build/src/libretro-core-info"
subprocess.run(generate + ["genesis_plus_gx", "bluemsx", "pokemini", "gw"], check=True)
for name, folder, game, core in (
        ("Sega - Mega-CD - Sega CD", "segacd", "a.cue", "genesis_plus_gx"),
        ("Sega - SG-1000", "sg1000", "a.sg", "genesis_plus_gx"),
        ("Coleco - ColecoVision", "colecovision", "a.col", "bluemsx"),
        ("Nintendo - Pokemon Mini", "pokemini", "a.min", "pokemini"),
        ("Handheld Electronic Game", "gameandwatch", "a.mgw", "gw")):
    games("/dev_usb000", folder, [game])
    follow()
    made = LISTS / f"{name}.lpl"
    d = json.loads(made.read_text()) if made.exists() else {}
    check(f"{name}: made for {folder}/, starts in {core}",
          d.get("scan_content_dir") == f"/dev_usb000/ROMS/{folder}"
          and d["default_core_path"].endswith(f"/{core}_libretro_psl1ght.SELF")
          and game.split(".")[1] in d["scan_file_exts"].split("|"))

if os.path.isdir("/real"):
    reset()
    before = {}
    for f in sorted(Path("/real").glob("*.lpl")):
        shutil.copy(f, LISTS / f.name)
        before[f.name] = f.read_text()
        for p in paths(f)[1]:
            m = re.match(r"/dev_usb001(/.*)", p)
            if m:
                t = Path("/ntfs1a:" + m.group(1).split("#")[0])
                t.parent.mkdir(parents=True, exist_ok=True)
                t.touch()
    follow("/ntfs1a:/")
    n = 0
    for name, text in before.items():
        if not paths(Path("/real") / name)[1]:
            continue
        n += 1
        check(f"real list: {name}", (LISTS / name).read_text() == text.replace('"/dev_usb001/', '"/ntfs1a:/'))
    print(f"{n} real lists with games")

print(f"{failed} failed")
sys.exit(1 if failed else 0)
