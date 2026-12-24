#!/usr/bin/env python3
"""dreamcast.py: the test of the experimental Dreamcast core on a PS3 (docs/internal/dreamcast-core-next.md).

  install                takes the console's lock, backs up retroarch.cfg, copies the core, its settings
                         (src/dreamcast-core/core.cfg) and our test program, turns the log and the network commands on.
                         RetroRSX must be closed
  core                   only copies the core and the test program again
  opt KEY=VALUE...       the core's options for the next start of a game: cpu=Interpreter|Recompiler spu=On|Off
                         render_thread=On|Off resolution=640x480|960x720. What is not named is as at first:
                         Interpreter, Off, Off, 640x480
  run NAME|PS3PATH [SECS]      starts the test program (pvrtest) or a game, waits (default 15 s), then prints what the
                         core logged and takes a screenshot
  report [NAME] [LINES]  the same without starting anything
  stage                  on the Mac: adds the core and its Dreamcast list to the package that build.sh --all left in
                         build/stage (after n64.py stage, if that core shall be in it too)
  update                 copies the core, its menu entry and the menu's fonts from that package into the installed
                         RetroRSX, which must be the build that n64.py update put there. RetroRSX must be closed
  clean                  deletes what install copied, puts retroarch.cfg back, frees the lock. RetroRSX must be closed.
                         After update, the core and its settings stay

Address and output folder as in ps3.py. The core makes system/dc and memory cards (vmu_save_*.bin): they stay.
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
import n64  # noqa: E402
import ps3  # noqa: E402

ROOT = n64.ROOT
SELF = "notdc_libretro_psl1ght.SELF"
CORE = f"{ROOT}/build/dreamcast-core/{SELF}"
PROGRAM = f"{ROOT}/build/dreamcast-core/pvrtest.elf"
SOURCE = f"{ROOT}/src/dreamcast-core"
INFO = "info/notdc_libretro.info"
NAME = "NotDC (experiment)"
GAMES = f"{ps3.USER}/dctest"
OPTIONS = f"{ps3.USER}/config/{NAME}"
BACKUP = os.path.expanduser("~/.config/ps3-run/dreamcast-test-retroarch.cfg")
MAKE_PROGRAM = f"{ROOT}/scripts/dreamcast-core-testrom.py"
TAG, ENGINE_TAG, PREFIX, EXT = "[Dreamcast] ", "[NotDC] ", "notdc", "elf"
AT_FIRST = {"cpu": "Interpreter", "spu": "Off", "render_thread": "Off", "resolution": "640x480"}


def put(f, local, there):
    print(there, flush=True)
    with open(local, "rb") as data:
        f.storbinary(f"STOR {there}", data, 1 << 16)
    if f.size(there) != os.path.getsize(local):
        sys.exit(f"{there} arrived incomplete")


def install():
    n64.closed()
    if os.path.exists(BACKUP):
        sys.exit(f"{BACKUP} is left from an earlier test: run clean first")
    subprocess.run([sys.executable, MAKE_PROGRAM, PROGRAM], check=True)
    try:
        os.mkdir(n64.LOCK)
    except FileExistsError:
        sys.exit(f"another session has the console: {n64.LOCK}/owner")
    with open(f"{n64.LOCK}/owner", "w") as f:
        f.write(f"{PREFIX} core test, {datetime.datetime.now():%Y-%m-%d %H:%M}\n")
    with open(BACKUP, "wb") as f:
        f.write(ps3.ftp_get(f"{ps3.USER}/retroarch.cfg"))
    core()
    ps3.cmd_cfg_set(n64.SETTINGS)
    opt([])


def core():
    n64.closed()
    with ps3.ftp() as f:
        n64.folder(f, GAMES)
        n64.folder(f, OPTIONS)
        put(f, CORE, f"{ps3.CORES}/{SELF}")
        put(f, PROGRAM, f"{GAMES}/{os.path.basename(PROGRAM)}")
        put(f, f"{SOURCE}/core.cfg", f"{OPTIONS}/{NAME}.cfg")


def opt(pairs):
    values = dict(AT_FIRST)
    for key, value in (p.split("=", 1) for p in pairs):
        if key not in values:
            sys.exit(f"no option {key}")
        values[key] = value
    ps3.ftp_put("".join(f'{PREFIX}_{k} = "{v}"\n' for k, v in values.items()).encode(), f"{OPTIONS}/{NAME}.opt")
    print("options:", *(f"{k}={v}" for k, v in values.items()))


def report(name, lines=40):
    text = ps3.ftp_get(f"{ps3.USER}/retroarch-log.txt").decode(errors="replace").splitlines()
    ours = [t.split(TAG, 1)[1] for t in text if TAG in t]
    print(*[t.split("] ", 1)[1] for t in text if ENGINE_TAG in t][-lines:], sep="\n")
    print(*[t for t in ours if not t.startswith("field")], *[t for t in ours if t.startswith("field")][-3:], sep="\n")
    print("fields/s:", *re.findall(r"field \d+: ([\d.]+) fields/s", "\n".join(ours))[1:][-20:])
    if ps3.udp("GET_STATUS", 3):
        ps3.cmd_shot([f"{PREFIX}-{name}-{datetime.datetime.now():%H%M%S}"])
    else:
        print("RetroRSX does not answer")


def run(what, secs):
    path = what if what.startswith("/") else f"{GAMES}/{what}.{EXT}"
    name = os.path.splitext(os.path.basename(path))[0]
    ps3.cmd_load([f"{ps3.CORES}/{SELF}", path])
    end = time.monotonic() + 45
    while f",{name}" not in ps3.udp("GET_STATUS", 2):
        if time.monotonic() > end:
            print("not playing after 45 s")
            break
        time.sleep(1)
    else:
        time.sleep(secs)
    report(re.sub(r"\W+", "-", name))


def stage():
    lists = f"{n64.STAGE}/defaults/playlists"
    shutil.copy(CORE, f"{n64.STAGE}/cores/{SELF}")
    shutil.copy(f"{SOURCE}/notdc_libretro.info", f"{n64.STAGE}/{INFO}")
    os.makedirs(f"{n64.STAGE}/defaults/config/{NAME}", exist_ok=True)
    shutil.copy(f"{SOURCE}/core.cfg", f"{n64.STAGE}/defaults/config/{NAME}/{NAME}.cfg")
    cores = [n.split("_libretro_")[0] for n in sorted(os.listdir(f"{n64.STAGE}/cores")) if n.endswith(".SELF")]
    subprocess.run([sys.executable, "-I", f"{ROOT}/scripts/playlists.py", f"{ROOT}/build/src/libretro-core-info",
                    f"{ROOT}/cores.txt", n64.USRDIR.split("/")[3], lists, *cores], check=True)


def update():
    n64.closed()
    if not os.path.exists(f"{n64.STAGE}/{INFO}"):
        sys.exit("run stage first")
    files = [f"cores/{SELF}", INFO, "defaults/playlists/Sega - Dreamcast.lpl", f"defaults/config/{NAME}/{NAME}.cfg",
             "assets/ozone/regular.ttf", "assets/ozone/bold.ttf", "assets/xmb/monochrome/font.ttf",
             "assets/pkg/chinese-fallback-font.ttf", "assets/pkg/korean-fallback-font.ttf"]
    with ps3.ftp() as f:
        for name in ("assets/pkg", f"defaults/config/{NAME}"):
            n64.folder(f, f"{n64.USRDIR}/{name}")
        n64.folder(f, "/dev_hdd0/ROMS/dreamcast")
        for name in files:
            put(f, f"{n64.STAGE}/{name}", f"{n64.USRDIR}/{name}")
        try:
            f.delete(f"{n64.USRDIR}/info/core_info.cache")  # RetroRSX makes it again, with the new core
        except ftplib.error_perm:
            pass


def clean():
    n64.closed()
    if not os.path.exists(BACKUP):
        sys.exit("nothing to clean: no backup of retroarch.cfg")
    lines = []
    with ps3.ftp() as f:
        f.retrlines(f"LIST {n64.USRDIR}/info", lines.append)
        in_menu = any(line.endswith(os.path.basename(INFO)) for line in lines)
        mine = [] if in_menu else [f"{ps3.CORES}/{SELF}", f"{OPTIONS}/{NAME}.opt", f"{OPTIONS}/{NAME}.cfg"]
        for path in mine + [f"{GAMES}/{os.path.basename(PROGRAM)}"]:
            try:
                f.delete(path)
                print("deleted", path)
            except ftplib.error_perm:
                pass  # it was never there
        try:
            f.rmd(GAMES)
        except ftplib.error_perm:
            print("left", GAMES, "(not empty)")
    with open(BACKUP, "rb") as f:
        ps3.ftp_put(f.read(), f"{ps3.USER}/retroarch.cfg")
    os.replace(BACKUP, os.path.join(ps3.out_dir(), f"retroarch.cfg.before-{PREFIX}"))
    shutil.rmtree(n64.LOCK, ignore_errors=True)
    print("retroarch.cfg is back, the console is free")


def main(a):
    try:
        if a in (["install"], ["core"], ["stage"], ["update"], ["clean"]):
            {"install": install, "core": core, "stage": stage, "update": update, "clean": clean}[a[0]]()
        elif a[:1] == ["opt"]:
            opt(a[1:])
        elif a[:1] == ["run"] and len(a) in (2, 3):
            run(a[1], float(a[2]) if len(a) == 3 else 15)
        elif a[:1] == ["report"]:
            report(a[1] if len(a) > 1 else "report", int(a[2]) if len(a) > 2 else 40)
        else:
            sys.exit(sys.modules["__main__"].__doc__)
    except (OSError, ftplib.Error) as e:
        sys.exit(f"{a[0]}: {e}")


if __name__ == "__main__":
    main(sys.argv[1:])
