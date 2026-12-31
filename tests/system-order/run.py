#!/usr/bin/env python3
"""Runs inside the container of scripts/system-order-test.sh: writes to /lists."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

RA = "/ra"
COMMON = RA + "/libretro-common"
if not os.path.exists("/.dockerenv"):
    sys.exit("run scripts/system-order-test.sh")
sources = [f"{COMMON}/{f}.c" for f in """compat/fopen_utf8 compat/compat_strl compat/compat_strcasestr
    compat/compat_posix_string encodings/encoding_utf file/file_path file/file_path_io lists/string_list
    file/retro_dirent string/stdstring string/rstrtod streams/file_stream vfs/vfs_implementation time/rtime""".split()]
subprocess.run(["gcc", "-O1", "-g", "-std=gnu89", "-w", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                f"-I{RA}", f"-I{COMMON}/include", "/src/tests/system-order/test.c", f"{RA}/retrorsx/system_order.c",
                *sources, "-o", "/tmp/order"], check=True)

LISTS = Path("/lists")
ORDER = LISTS / "menu-order.txt"
N64, PSX, DOS, SNES, GBA, MD, NES = ("Nintendo - Nintendo 64", "Sony - PlayStation", "DOS",
                                     "Nintendo - Super Nintendo Entertainment System", "Nintendo - Game Boy Advance",
                                     "Sega - Mega Drive - Genesis", "Nintendo - Nintendo Entertainment System")
failed = 0


def run(*args):
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0")  # the order is kept until RetroArch ends
    return subprocess.run(["/tmp/order", *args], check=True, env=env, capture_output=True, text=True).stdout.splitlines()


def menu(names):
    """The menu's order of these lists; RetroArch hands them over sorted by name."""
    return [f[:-4] for f in run("sort", str(LISTS), *sorted(n + ".lpl" for n in names))]


def move(shown, name, to):
    """The user moves a list to the place of the one at index `to` of the lists shown; the menu afterwards."""
    out = run("move", str(LISTS), str(shown.index(name)), str(to), *(n + ".lpl" for n in shown))
    return out[0] == "saved", menu(shown)


def reset():
    shutil.rmtree(LISTS, ignore_errors=True)
    LISTS.mkdir()


def check(name, ok):
    global failed
    failed += not ok
    print(("ok    " if ok else "FAIL  ") + name)


reset()
mine = [NES, MD, GBA, SNES, DOS, PSX, N64, "My hacks", "Arcade favourites"]
start = [N64, PSX, DOS, SNES, GBA, MD, NES, "Arcade favourites", "My hacks"]
check("no saved order: popular systems first, the user's own lists by name after them", menu(mine) == start)
check("no saved order: no file is written", not ORDER.exists())
GC = "Nintendo - GameCube"
if f'{{\n   "{GC}",' in Path(RA + "/retrorsx/system_order.c").read_text():
    check("no saved order: GameCube is first", menu(mine + [GC]) == [GC] + start)
    ORDER.write_text("\n".join([PSX, N64]) + "\n")
    check("an older saved order: GameCube still goes first", menu([N64, PSX, GC]) == [GC, PSX, N64])
    reset()
else:
    print("skip  GameCube first: not in this RetroArch")

saved, now = move(start, GBA, 3)
check("a system moved up one place", saved and now == [N64, PSX, DOS, GBA, SNES, MD, NES, "Arcade favourites", "My hacks"])
saved, now = move(now, GBA, 4)
check("and back down", saved and now == start)
saved, now = move(now, PSX, 0)
check("first place", saved and now[:3] == [PSX, N64, DOS])
saved, now = move(now, "My hacks", 7)
check("the user's own list moves too", saved and now[6:] == [NES, "My hacks", "Arcade favourites"])
saved, now = move(now, "My hacks", 6)
check("above a system", saved and now[5:] == [MD, "My hacks", NES, "Arcade favourites"])
kept = now

# Systems that are not shown now (their drive is unplugged) keep their places beside their neighbours
# and the user's own lists stay under the list they were under when the order was first saved
check("a system that comes back takes its place", menu(kept + ["Nintendo - Game Boy Color", "DOOM"]) ==
      kept + ["Nintendo - Game Boy Color", "DOOM"])
check("fewer lists: the same order", menu([NES, "My hacks", PSX]) == [PSX, "My hacks", NES])
check("a new list of the user's goes last", menu(kept + ["Zebra"])[-2:] == ["Arcade favourites", "Zebra"])

saved, _ = move(kept, PSX, 0)
check("a move to its own place saves nothing", not saved)
before = ORDER.read_text()
check("a file that is no list cannot move", run("move", str(LISTS), "0", "1", "notes.txt", "DOS.lpl") == ["not saved"]
      and ORDER.read_text() == before)

# A saved order from an older release: a system it does not know goes after its neighbour of the default order
reset()
ORDER.write_text(f"{SNES}\r\n{N64}\n\n{SNES}\n{PSX}")
check("an older saved order: a new system goes after the one before it",
      menu([N64, PSX, DOS, SNES, GBA, MD]) == [SNES, GBA, MD, N64, PSX, DOS])

reset()
ORDER.write_text("")
check("an empty saved order: the default", menu(mine) == start)

for name, shown in (("PlayStation", "PlayStation 1"), ("Sony - PlayStation", "Sony - PlayStation 1"),
                    ("PlayStation (Network)", "PlayStation 1 (Network)"), ("PlayStation 2", "PlayStation 2"),
                    ("PlayStation Portable", "PlayStation Portable"), ("Nintendo 64", "Nintendo 64"),
                    ("PlayStation" + "x" * 19, "PlayStation" + "x" * 19), ("PlayStation (" + "x" * 16 + ")",) * 2):
    check(f"shown name of {name}", run("label", name) == [shown])

sys.exit(1 if failed else 0)
