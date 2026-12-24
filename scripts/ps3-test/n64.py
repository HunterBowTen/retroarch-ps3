#!/usr/bin/env python3
"""n64.py: the test of the experimental Nintendo 64 core on a PS3. The cases: docs/internal/n64-core-ps3-test.md.

  files SALSA64_SOURCE   on the Mac: puts the core and the test programs into build/n64-core/ps3-test
  install                takes the console's lock, backs up retroarch.cfg, copies those files and the core's settings
                         (src/n64-core/core.cfg), turns the log and the network commands on. RetroRSX must be closed
  cpu Interpreter|Recompiler   sets the core's Processor option for the next start of a game
  run NAME|PS3PATH [SECS]      starts a test program or a game, waits (default 25 s), then prints what the core logged
                         and takes a screenshot
  report [NAME]          the same without starting anything
  stage                  on the Mac: adds the core and its Nintendo 64 list to the package that build.sh --all left
                         in build/stage. Build the core after that build (scripts/n64-core.sh)
  update                 copies that package over the installed RetroRSX, so the menu has the Nintendo 64 list: every
                         program, and the other files that are new or have another size. RetroRSX must be closed.
                         The way back: install the release's PKG
  clean                  deletes what install copied and the test programs' saves, puts retroarch.cfg back, frees the
                         lock. RetroRSX must be closed. Your own games' saves stay. After update, the core and its
                         settings stay too: the menu's list needs them

Address and output folder as in ps3.py.
"""
import datetime
import ftplib
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ps3  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FILES = f"{ROOT}/build/n64-core/ps3-test"
SELF = "salsa64_libretro_psl1ght.SELF"
NAME = "Salsa64 (experiment)"
GAMES = f"{ps3.USER}/n64test"
OPTIONS = f"{ps3.USER}/config/{NAME}"
SAVES = f"{ps3.USER}/savefiles/{NAME}"
LOCK = os.path.expanduser("~/.config/ps3-run/ps3.lock")
BACKUP = os.path.expanduser("~/.config/ps3-run/n64-test-retroarch.cfg")
FREE = ["vitest", "gfxtest", "gfxtest-f3dex", "audiotest", "savetest-eeprom4k", "savetest-eeprom16k", "savetest-sram",
        "savetest-flashram"]
STAGE = f"{ROOT}/build/stage/USRDIR"
USRDIR = os.path.dirname(ps3.CORES)
CORE_INFO = "info/salsa64_libretro.info"
SETTINGS = ["network_cmd_enable=true", "log_to_file=true", "log_verbosity=true", "video_gpu_screenshot=true",
            "confirm_reset=false"]


def files(source):
    os.makedirs(FILES, exist_ok=True)
    shutil.copy(f"{ROOT}/build/n64-core/{SELF}", FILES)
    for name in FREE:
        shutil.copy(f"{source}/tests/roms/homebrew/salsa64-{name}.z64", f"{FILES}/{name}.z64")
    for name in ("gfxtest", "audiotest"):  # the same programs, marked as European
        rom = bytearray(open(f"{FILES}/{name}.z64", "rb").read())
        rom[0x3E] = ord("P")
        open(f"{FILES}/{name}-pal.z64", "wb").write(rom)
    subprocess.run([sys.executable, f"{ROOT}/scripts/n64-core-testrom.py", f"{FILES}/big48.z64", "--mb", "48"], check=True)
    print(FILES, *sorted(os.listdir(FILES)), sep="\n  ")


def closed():
    if ps3.udp("GET_STATUS", 2):
        sys.exit("RetroRSX is running: close it first (ps3.py quit, then wait 10 s)")


def folder(f, path):
    try:
        f.mkd(path)
    except ftplib.error_perm:
        pass  # it is there


def install():
    closed()
    if not os.path.exists(f"{FILES}/big48.z64"):
        sys.exit("no files: n64.py files SALSA64_SOURCE")
    if os.path.exists(BACKUP):
        sys.exit(f"{BACKUP} is left from an earlier test: run clean first")
    try:
        os.mkdir(LOCK)
    except FileExistsError:
        sys.exit(f"another session has the console: {LOCK}/owner")
    open(f"{LOCK}/owner", "w").write(f"N64 core test (n64.py), {datetime.datetime.now():%Y-%m-%d %H:%M}\n")
    open(BACKUP, "wb").write(ps3.ftp_get(f"{ps3.USER}/retroarch.cfg"))
    with ps3.ftp() as f:  # one connection: webMAN takes about two
        folder(f, GAMES)
        folder(f, OPTIONS)
        for name in sorted(os.listdir(FILES)):
            to = f"{ps3.CORES if name == SELF else GAMES}/{name}"
            print(to, flush=True)
            with open(f"{FILES}/{name}", "rb") as data:
                f.storbinary(f"STOR {to}", data, 1 << 16)
    ps3.ftp_put(open(f"{ROOT}/src/n64-core/core.cfg", "rb").read(), f"{OPTIONS}/{NAME}.cfg")
    ps3.cmd_cfg_set(SETTINGS)
    cpu("Interpreter")
    print("ready: ps3.py launch, then n64.py run vitest")


def cpu(which):
    if which not in ("Interpreter", "Recompiler"):
        sys.exit("Interpreter or Recompiler")
    ps3.ftp_put(f'salsa64_cpu = "{which}"\n'.encode(), f"{OPTIONS}/{NAME}.opt")
    print("Processor:", which, "(from the next start of a game)")


def report(name):
    text = ps3.ftp_get(f"{ps3.USER}/retroarch-log.txt").decode(errors="replace")
    lines = [line.split("[N64] ", 1)[1] for line in text.splitlines() if "[N64] " in line and "] rdp: " not in line]
    if not lines:
        sys.exit("the core logged nothing: did the game start? See ps3.py log 60")
    repeated = r"field \d|3D: |last display|recompiler: |game pages: |memory left"
    print(*(line for line in lines if not re.match(repeated, line)), sep="\n")
    for start in ("memory left", "recompiler: ", "game pages: ", "3D: "):
        print(*[line for line in lines if line.startswith(start)][-1:], sep="\n", end="")
        if any(line.startswith(start) for line in lines):
            print()
    print("fields/s:", *re.findall(r"field \d+: ([\d.]+) fields/s", "\n".join(lines))[1:][-20:])
    print(*[line for line in lines if re.match(r"field \d", line)][-1:], sep="\n")
    ps3.cmd_shot([f"n64-{name}-{datetime.datetime.now():%H%M%S}"])


def run(what, secs):
    path = what if what.startswith("/") else f"{GAMES}/{what}.z64"
    name = os.path.splitext(os.path.basename(path))[0]
    ps3.cmd_load([f"{ps3.CORES}/{SELF}", path])
    end = time.monotonic() + 90
    while f",{name}" not in ps3.udp("GET_STATUS", 2):
        if time.monotonic() > end:
            sys.exit("not playing after 90 s. If the picture is frozen: 'When it freezes' in the test cases")
        time.sleep(2)
    time.sleep(secs)
    if not ps3.udp("GET_STATUS", 3):
        sys.exit("it played, then stopped answering: 'When it freezes' in the test cases")
    report(re.sub(r"\W+", "-", name))


def stage():
    core = f"{ROOT}/build/n64-core/{SELF}"
    if os.path.getmtime(core) < os.path.getmtime(f"{ROOT}/build/out/snes9x_libretro_psl1ght.SELF"):
        sys.exit("the N64 core is older than the build: run scripts/n64-core.sh again")
    lists = f"{STAGE}/defaults/playlists"
    # The external emulators have not run on a PS3 yet: not part of this test
    for where in (f"{STAGE}/cores", f"{STAGE}/info"):
        for name in os.listdir(where):
            if name.startswith("external_"):
                os.remove(f"{where}/{name}")
    for name in ("Nintendo - GameCube", "Sega - Dreamcast"):
        if os.path.exists(f"{lists}/{name}.lpl"):
            os.remove(f"{lists}/{name}.lpl")
    shutil.copy(core, f"{STAGE}/cores/{SELF}")
    shutil.copy(f"{ROOT}/src/n64-core/salsa64_libretro.info", f"{STAGE}/{CORE_INFO}")
    os.makedirs(f"{STAGE}/defaults/config/{NAME}", exist_ok=True)
    shutil.copy(f"{ROOT}/src/n64-core/core.cfg", f"{STAGE}/defaults/config/{NAME}/{NAME}.cfg")
    cores = [n.split("_libretro_")[0] for n in sorted(os.listdir(f"{STAGE}/cores")) if n.endswith(".SELF")]
    subprocess.run([sys.executable, "-I", f"{ROOT}/scripts/playlists.py", f"{ROOT}/build/src/libretro-core-info",
                    f"{ROOT}/cores.txt", USRDIR.split("/")[3], lists, *cores], check=True)
    print(len(cores), "cores in", STAGE)


def update():
    closed()
    if not os.path.exists(f"{STAGE}/{CORE_INFO}"):
        sys.exit("run stage first")
    sent = 0
    with ps3.ftp() as f:
        for here, _, names in sorted(os.walk(STAGE)):
            rel = os.path.relpath(here, STAGE)
            there = USRDIR if rel == "." else f"{USRDIR}/{rel}"
            lines = []
            if rel != ".":
                folder(f, there)
            f.retrlines(f"LIST {there}", lines.append)
            sizes = {p[8]: int(p[4]) for p in (line.split(None, 8) for line in lines) if len(p) == 9}
            for name in sorted(names):
                size = os.path.getsize(f"{here}/{name}")
                program = name.endswith((".SELF", ".BIN"))
                if not program and sizes.get(name) == size:
                    continue
                if "/res/" in f"{there}/{name}":
                    sys.exit(f"never written over FTP: {there}/{name}")
                with open(f"{here}/{name}", "rb") as data:
                    f.storbinary(f"STOR {there}/{name}", data, 1 << 18)
                if program and f.size(f"{there}/{name}") != size:
                    sys.exit(f"{there}/{name} arrived incomplete")
                sent += 1
                print(f"{there}/{name}", flush=True)
        try:
            f.delete(f"{USRDIR}/info/core_info.cache")  # RetroRSX makes it again, with the new core
        except ftplib.error_perm:
            pass
    print(sent, "files copied")


def clean():
    closed()
    if not os.path.exists(BACKUP):
        sys.exit("nothing to clean: no backup of retroarch.cfg")
    mine = sorted(os.listdir(FILES))
    with ps3.ftp() as f:
        lines = []
        f.retrlines(f"LIST {USRDIR}/info", lines.append)
    in_menu = any(line.endswith(os.path.basename(CORE_INFO)) for line in lines)
    gone = [] if in_menu else [f"{ps3.CORES}/{SELF}", f"{OPTIONS}/{NAME}.opt", f"{OPTIONS}/{NAME}.cfg"]
    gone += [f"{GAMES}/{n}" for n in mine if n != SELF] + [f"{SAVES}/{n[:-4]}.srm" for n in mine if n != SELF]
    with ps3.ftp() as f:
        for path in gone:
            try:
                f.delete(path)
                print("deleted", path)
            except ftplib.error_perm:
                pass  # this one was never made
        try:
            f.rmd(GAMES)
        except ftplib.error_perm:
            print("left", GAMES, "(not empty)")
    ps3.ftp_put(open(BACKUP, "rb").read(), f"{ps3.USER}/retroarch.cfg")
    os.replace(BACKUP, os.path.join(ps3.out_dir(), "retroarch.cfg.before"))
    shutil.rmtree(LOCK, ignore_errors=True)
    print("retroarch.cfg is back, the console is free")


if __name__ == "__main__":
    a = sys.argv[1:]
    try:
        if a[:1] == ["files"] and len(a) == 2:
            files(a[1])
        elif a == ["install"]:
            install()
        elif a[:1] == ["cpu"] and len(a) == 2:
            cpu(a[1])
        elif a[:1] == ["run"] and len(a) in (2, 3):
            run(a[1], float(a[2]) if len(a) == 3 else 25)
        elif a[:1] == ["report"]:
            report(a[1] if len(a) > 1 else "report")
        elif a == ["stage"]:
            stage()
        elif a == ["update"]:
            update()
        elif a == ["clean"]:
            clean()
        else:
            sys.exit(__doc__)
    except (OSError, ftplib.Error) as e:
        sys.exit(f"{a[0]}: {e}")
