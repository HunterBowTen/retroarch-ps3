#!/usr/bin/env python3
"""Runs inside the container of scripts/playlists-test.sh: writes to /dev_usb*, /ntfs*, /lists."""
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

BUILT = "/src/build/src/RetroArch"
RA = "/ra" if os.path.isdir("/ra") else BUILT   # scripts/playlists-test.sh, RA=dir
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

# The GameCube player reads every drive, and its list stays in the menu with no games. An older RetroArch has no such list.
if "keep_when_empty" in Path(LISTS_C).read_text():
    sys.path.insert(0, "/src/scripts")
    import playlists
    name, template = playlists.gamecube_player("RRSX00001")
    path = LISTS / (name + ".lpl")

    def player(root):
        reset()
        if root:
            games(root, "gamecube", ["Disc.iso"])
        playlists.write(Path("/pkg/defaults/playlists"), name, template)
        follow("/ntfs1a:/", "/exfat1:/")
        return paths(path)[0] if path.exists() else None

    for root in ("/dev_hdd0", "/dev_usb000", "/ntfs1a:", "/exfat1:"):
        check("GameCube player: " + root, player(root) == root + "/ROMS/gamecube"
              and json.loads(path.read_text())["default_core_path"].endswith("/external_harissacube_libretro_psl1ght.SELF"))
    check("GameCube player: no games, the list is there", player(None) == "/dev_hdd0/ROMS/gamecube")
    games("/ntfs1a:", "gamecube", ["Disc.iso"])
    follow("/ntfs1a:/", "/exfat1:/")
    check("GameCube player: the empty list moves to a drive that got games", paths(path)[0] == "/ntfs1a:/ROMS/gamecube")
else:
    print("skip  GameCube player's list: not in this RetroArch")

# Exercise the package generator and RetroArch's real startup code together.
reset()
templates = Path("/pkg/defaults/playlists")
n64 = "Nintendo - Nintendo 64.lpl"
generate = [sys.executable, "-I", "/src/scripts/playlists.py", "/tmp", "/src/cores.txt", "RRSX00001", str(templates)]
subprocess.run(generate, check=True)
check("portable: the N64 list asks for a core, and is no external emulator's",
      json.loads((templates / n64).read_text())["default_core_path"] == "DETECT"
      and "internal_content_dir" not in (templates / n64).read_text())
check("portable: no GameCube player", not (templates / "Nintendo - GameCube.lpl").exists())
check("portable: the Dreamcast list asks for a core",
      json.loads((templates / "Sega - Dreamcast.lpl").read_text())["default_core_path"] == "DETECT")
subprocess.run(generate + ["salsa64"], check=True)
games("/ntfs1a:", "n64", ["Example.z64"])
follow("/ntfs1a:/")
native = json.loads((LISTS / n64).read_text())
check("the N64 core's list, with games on NTFS",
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

# One entry for a disc: a .cue beside a .gdi of the same name is left out of a list that takes both, by the scan
# (new files) and by its clean-up of the list (entries of an earlier scan). The rule is retrorsx/scan_rules.h.
RULES = RA + "/retrorsx/scan_rules.h"
TASK = Path(RA + "/tasks/task_database.c").read_text()
if not os.path.exists(RULES):
    check("a .cue beside its .gdi is listed once: no such rule in this RetroArch", False)
else:
    subprocess.run(["gcc", "-O1", "-g", "-std=gnu89", "-w", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                    f"-I{RA}", f"-I{RA}/retrorsx", f"-I{COMMON}/include", "/src/tests/playlists/scan_rules_test.c",
                    *sources, "-o", "/tmp/scanrules"], check=True)
    reset()
    DC = "gdi|cue|cdi|chd|mds|nrg"
    disc = "/ntfs1a:/ROMS/dreamcast"
    found = [f"{disc}/Both (USA)/Both (USA).gdi", f"{disc}/Both (USA)/Both (USA).cue",
             f"{disc}/Sheet only (Europe).cue", f"{disc}/Other name/Game.cue", f"{disc}/Other name/Game (Disc 1).gdi",
             f"{disc}/Upper/Upper.cue", f"{disc}/Upper/Upper.GDI", f"{disc}/Image.cdi", f"{disc}/a.b/Dots v1.2.CUE",
             f"{disc}/a.b/Dots v1.2.gdi", f"{disc}/Elsewhere/Game.cue", f"{disc}/Game.gdi"]
    for f in found + [f"{disc}/Both (USA)/Both (USA) (Track 1).bin"]:
        os.makedirs(os.path.dirname(f), exist_ok=True)
        Path(f).touch()

    def listed(exts, files):
        env = dict(os.environ, ASAN_OPTIONS="detect_leaks=1")
        out = subprocess.run(["/tmp/scanrules", exts, *files], check=True, env=env, capture_output=True, text=True).stdout.split()
        return [f for f, verdict in zip(files, out) if verdict == "list"]

    twins = {f"{disc}/Both (USA)/Both (USA).cue", f"{disc}/Upper/Upper.cue", f"{disc}/a.b/Dots v1.2.CUE"}
    check("a .cue beside a .gdi of the same name is left out; one alone, or beside another name, is listed",
          listed(DC, found) == [f for f in found if f not in twins])
    check("the same in a scan of every file", listed("", found) == [f for f in found if f not in twins])
    check("a list that takes no .gdi keeps every .cue", listed("cue|chd|pbp|m3u", found) == found)
    check("a .cue on a drive that is not there stays in its list",
          listed(DC, ["/dev_usb003/ROMS/dreamcast/Both (USA)/Both (USA).cue"]) == ["/dev_usb003/ROMS/dreamcast/Both (USA)/Both (USA).cue"])
    check("the scan and its clean-up both ask the rule", TASK.count("retrorsx_scan_cue_has_gdi(") == 2)

# Lists of a PS3 Net Server share (/ps3net:/): the start must not open, list or stat anything on the share,
# or it waits for a server that is switched off. The share's own code (src/net-share) is linked in and set to
# a server; the test counts the calls that reach it and its tries to connect.
SHIM = "/src/tests/usb-drives/shim"
share_flags = ["-std=gnu17", "-O1", "-g", "-w", "-fsanitize=address,undefined", "-include", f"{SHIM}/host_compat.h",
               f"-I{SHIM}", "-I/src/src/net-share", "-I/src/tests/net-share"]
share_objs = []
for f in ("/src/src/net-share/netiso.c", "/src/src/net-share/ns_port.c", "/src/src/net-share/net_share.c",
          "/src/src/net-share/net_hook.c", f"{SHIM}/host_syscalls.c", "/src/tests/net-share/host_calls.c"):
    share_objs.append(f"/tmp/share_{Path(f).stem}.o")
    subprocess.run(["gcc", *share_flags, "-c", f, "-o", share_objs[-1]], check=True)
share_objs.append("/tmp/share_host_dir.o")
subprocess.run(["gcc", "-O1", "-g", "-w", "-fsanitize=address,undefined", "-c", f"{SHIM}/host_dir.c", "-o", share_objs[-1]], check=True)


def start_binary(lists_c, out):
    subprocess.run(["gcc", "-O1", "-g", "-std=gnu89", "-w", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                    "-DHAVE_PS3_USB_DRIVES", f"-I{RA}", f"-I{RA}/frontend/drivers", f"-I{RA}/retrorsx", f"-I{COMMON}/include",
                    "-I/src/src/usb-drives", "-idirafter", SHIM, "/src/tests/playlists/net_start_test.c", lists_c,
                    *sources, *share_objs, "-lpthread", "-ldl", "-o", out], check=True)


def network_lists():
    """What a user of the share has: 25 systems' lists with games of a drive and of the share, 5 systems' lists
    with games of the share only (no drive has games of them), 5 empty lists whose folder is on the share,
    5 "(Network)" lists of an earlier build, and a history with games of the share."""
    reset()
    subprocess.run(generate + ["genesis_plus_gx"], check=True)
    names = sorted(f.stem for f in templates.glob("*.lpl"))[:35]
    for i, name in enumerate(names):
        share = [f"/ps3net:/ROMS/s{i}/game{n}.bin" for n in range(3)]
        if i < 25:
            games("/dev_usb000", f"s{i}", ["a.bin", "b.bin"])
            playlist(LISTS / f"{name}.lpl", [f"/dev_usb000/ROMS/s{i}/a.bin", *share, f"/dev_usb000/ROMS/s{i}/b.bin"],
                     f"/dev_usb000/ROMS/s{i}")
        elif i < 30:
            playlist(LISTS / f"{name}.lpl", share, f"/dev_hdd0/ROMS/s{i}")
        else:
            playlist(LISTS / f"{name}.lpl", [], f"/ps3net:/ROMS/s{i}")
    for i, name in enumerate(names[:5]):
        playlist(LISTS / f"{name} (Network).lpl", [f"/ps3net:/ROMS/s{i}/game0.bin"], f"/ps3net:/ROMS/s{i}")
    playlist(history, ["/ps3net:/ROMS/s0/game0.bin", "/ps3net:/PSXISO/disc.cue"])
    return len(names), {f.name: f.read_bytes() for f in LISTS.rglob("*.lpl")}


def start(binary):
    out = subprocess.run([binary], check=True, env=dict(os.environ, ASAN_OPTIONS="detect_leaks=1"),
                         capture_output=True, text=True).stdout
    return tuple(int(n) for n in re.match(r"calls=(\d+) connects=(\d+)", out).groups())


# An older RetroArch has no rule for the share
if "ps3_path_on_network" not in Path(LISTS_C).read_text():
    print("skip  lists of a PS3 Net Server share: not in this RetroArch")
else:
    start_binary(LISTS_C, "/tmp/netstart")
    count, before = network_lists()
    calls, connects = start("/tmp/netstart")
    check(f"start with the share's games in {count} lists: no call reaches the share ({calls}), no try to connect ({connects})",
          count == 35 and calls == 0 and connects == 0)
    check("start with the share's games in the lists: every list is as it was",
          {f.name: f.read_bytes() for f in LISTS.rglob("*.lpl")} == before)
    if "retrorsx_net_share_mix" not in Path(LISTS_C).read_text():
        print("skip  a list with only the share's games: not in this RetroArch")
    else:
        # The share's scan made a list for a system no drive had games of: its folder is the internal drive's.
        # Once a drive has the system's games, the start makes the list again for that drive, the share's games in it.
        reset()
        subprocess.run(generate + ["genesis_plus_gx"], check=True)
        name = "Sega - Mega Drive - Genesis"
        made = LISTS / f"{name}.lpl"
        folder = json.loads((templates / f"{name}.lpl").read_text())["scan_content_dir"].split("/", 1)[1]
        share = [f"/ps3net:/ROMS/GENESIS/game{n}.md" for n in range(3)]

        def share_only():
            d = json.loads((templates / f"{name}.lpl").read_text())
            d["scan_content_dir"] = f"/dev_hdd0/ROMS/{folder}"
            d["items"] = [{"path": p, "label": f"[ps3net] game{n}", "core_path": "DETECT", "core_name": "DETECT",
                           "crc32": "00000000|crc", "db_name": f"{name}.lpl"} for n, p in enumerate(share)]
            d["items"][1]["label"] = "My \"own\" name"
            made.write_text(json.dumps(d, indent=2, ensure_ascii=False))
            return made.read_bytes()

        before = share_only()
        calls, connects = start("/tmp/netstart")
        check("a list with only the share's games, no drive with the system's games: as it was, the share not asked",
              made.read_bytes() == before and calls == 0 and connects == 0)
        games("/dev_usb000", folder, ["local.md"])
        calls, connects = start("/tmp/netstart")
        d = json.loads(made.read_text())
        check("the same once a drive has the system's games: the list is the drive's now, so Refresh Playlist finds them",
              d["scan_content_dir"] == f"/dev_usb000/ROMS/{folder}" and calls == 0 and connects == 0)
        check("and the share's games are still in it, with their names",
              [i["path"] for i in d["items"]] == share
              and [i["label"] for i in d["items"]] == ["[ps3net] game0", 'My "own" name', "[ps3net] game2"]
              and not (LISTS / f"{name}.lpl.new").exists())
        again = made.read_bytes()
        start("/tmp/netstart")
        check("the next start changes nothing", made.read_bytes() == again)
        # An empty list whose folder is gone is still removed
        reset()
        subprocess.run(generate + ["genesis_plus_gx"], check=True)
        playlist(made, [], f"/dev_usb000/ROMS/{folder}")
        start("/tmp/netstart")
        check("a list with no games and no folder is still removed", not made.exists())
    # The same start with the list code of the pinned RetroArch, when another was asked for: before the rule it
    # looked into the folder of an empty list, which shows that the count above can tell.
    pinned = BUILT + "/retrorsx/playlists.c"
    if LISTS_C != pinned and "ps3_path_on_network" not in Path(pinned).read_text():
        start_binary(pinned, "/tmp/netstart-pinned")
        network_lists()
        calls, connects = start("/tmp/netstart-pinned")
        check(f"the pinned list code, without the rule, does reach the share ({calls} calls, {connects} tries to connect)",
              calls > 0 and connects > 0)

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
