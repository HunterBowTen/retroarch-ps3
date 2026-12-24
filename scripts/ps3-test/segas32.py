#!/usr/bin/env python3
"""segas32.py: runs the Sega System 32 core's first tests on a PS3. The cases: docs/internal/fbneo-system32-tests.md.

  prepare [GAMES]    on the Mac: unpacks the core from dist/, writes the ga2.zip without ROMs, and copies the sets in the
                     folder GAMES that pass segas32-roms.py, all into build/segas32-test. Needs no PS3
  install            takes the console's lock, backs up retroarch.cfg, copies those files, turns the log and the network
                     commands on. RetroRSX must be closed. Then: ps3.py launch
  no-game            S32-01 and S32-02: the core with no ROMs, back to the menu, then Mr.Boom (it needs no file)
  start SET          S32-03 and S32-04: starts a game, waits a minute, measures its attract mode
  play SET auto|me   S32-05, after start: measures in play, three times. auto: inserts a coin, starts and presses
                     buttons itself. me: you play, it only measures. Look at both screenshots: was it really in play?
  set NAME=VALUE...  settings of this core only, for the next start of a game: swapchain=3, fm=disabled,
                     samplerate=44100, clock=90%, frameskip=Auto. "set" alone puts the defaults back
  clean              deletes what install copied, puts retroarch.cfg back, frees the lock. RetroRSX must be closed

Results go to segas32-results.tsv in the output folder. Address and output folder as in ps3.py.
"""
import datetime
import ftplib
import os
import re
import shutil
import subprocess
import sys
import time
import zipfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ps3  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
FILES = ROOT / "build/segas32-test"
ROMS_TOOL = Path(__file__).with_name("segas32-roms.py")
SELF = "fbneo_segas32_libretro_psl1ght.SELF"
INFO = "fbneo_segas32_libretro.info"
NAME = "FinalBurn Neo (segas32 subset)"  # the core's own name: these settings touch no other core
GAMES = f"{ps3.USER}/segas32test"        # not the owner's ROMS folder
CONFIG = f"{ps3.USER}/config/{NAME}"
INFO_DIR = f"{os.path.dirname(ps3.CORES)}/info"
LOCK = Path("~/.config/ps3-run/ps3.lock").expanduser()
BACKUP = Path("~/.config/ps3-run/segas32-test-retroarch.cfg").expanduser()
SETTINGS = ["network_cmd_enable=true", "log_to_file=true", "log_verbosity=true", "video_gpu_screenshot=true"]
OPTIONS = {"fm": "fbneo-fm-interpolation", "samplerate": "fbneo-samplerate", "clock": "fbneo-cpu-speed-adjust",
           "frameskip": "fbneo-frameskip-type"}


def prepare(games=None):
    zips = sorted((ROOT / "dist").glob("retrorsx-*-fbneo_segas32-core.zip"), key=lambda p: p.stat().st_mtime)
    if not zips:
        sys.exit("no dist/retrorsx-*-fbneo_segas32-core.zip")
    (FILES / "no-game").mkdir(parents=True, exist_ok=True)
    (FILES / "games").mkdir(exist_ok=True)
    with zipfile.ZipFile(zips[-1]) as z:
        for member, name in ((f"cores/{SELF}", SELF), (f"info/{INFO}", INFO)):
            (FILES / name).write_bytes(z.read(member))
    print("core from", zips[-1].name)
    if not (FILES / "no-game/ga2.zip").exists():
        subprocess.run([sys.executable, ROMS_TOOL, "no-game", FILES / "no-game"], check=True)
    if games:
        for path in sorted(Path(games).expanduser().glob("*.zip")):
            if subprocess.run([sys.executable, ROMS_TOOL, "check", path]).returncode == 0:
                shutil.copy(path, FILES / "games")
    print("games ready:", *sorted(p.stem for p in (FILES / "games").glob("*.zip")) or ["none"])


def closed():
    if ps3.udp("GET_STATUS", 2):
        sys.exit("RetroRSX is running: close it first (ps3.py quit, then wait 10 s)")


def folder(f, path):
    try:
        f.mkd(path)
    except ftplib.error_perm:
        pass  # it is there


def ours():
    """The files install copies: (on the Mac, on the PS3)."""
    yield FILES / SELF, f"{ps3.CORES}/{SELF}"
    yield FILES / INFO, f"{INFO_DIR}/{INFO}"
    yield FILES / "no-game/ga2.zip", f"{GAMES}/no-game/ga2.zip"
    for path in sorted((FILES / "games").glob("*.zip")):
        yield path, f"{GAMES}/{path.name}"


def install():
    if not (FILES / SELF).exists():
        sys.exit("no files: segas32.py prepare")
    if BACKUP.exists():
        sys.exit(f"{BACKUP} is left from an earlier test: run clean first")
    closed()
    try:
        LOCK.mkdir()
    except FileExistsError:
        owner = LOCK / "owner"
        sys.exit(f"the console is taken: {owner.read_text().strip() if owner.exists() else LOCK}")
    (LOCK / "owner").write_text(f"System 32 core test (segas32.py), {datetime.datetime.now():%Y-%m-%d %H:%M}\n")
    try:
        BACKUP.write_bytes(ps3.ftp_get(f"{ps3.USER}/retroarch.cfg"))
    except BaseException:
        BACKUP.unlink(missing_ok=True)
        shutil.rmtree(LOCK)  # nothing was changed on the console
        raise
    with ps3.ftp() as f:  # one connection: webMAN takes about two
        for path in (GAMES, f"{GAMES}/no-game", CONFIG):
            folder(f, path)
        for here, there in ours():
            print(there, flush=True)
            with open(here, "rb") as data:
                f.storbinary(f"STOR {there}", data, 1 << 16)
            if f.size(there) != here.stat().st_size:
                sys.exit(f"{there} arrived incomplete: run clean, then install again")
    ps3.cmd_cfg_set(SETTINGS)
    print("ready: ps3.py launch, then segas32.py no-game")


def wait_status(pattern, secs, what):
    end = time.monotonic() + secs
    while time.monotonic() < end:
        answer = ps3.udp("GET_STATUS", 2)
        if re.search(pattern, answer):
            return answer
        time.sleep(2)
    sys.exit(f"{what}: not after {secs} s. Fetch the log before RetroRSX starts again: ps3.py get "
             f"{ps3.USER}/retroarch-log.txt")


def log():
    return ps3.ftp_get(f"{ps3.USER}/retroarch-log.txt").decode(errors="replace")


def record(case, game, result, notes=""):
    row = [f"{datetime.datetime.now():%Y-%m-%d %H:%M}", case, game, result, settings(), notes]
    path = Path(ps3.out_dir()) / "segas32-results.tsv"
    with open(path, "a") as f:
        f.write("\t".join(row) + "\n")
    print(*row, sep=" | ")


def settings():
    path = FILES / "settings"
    return path.read_text().strip() if path.exists() else "defaults"


def screenshot(name):
    try:
        ps3.cmd_shot([f"{name}-{datetime.datetime.now():%H%M%S}"])
    except SystemExit as e:
        print("screenshot:", e)


def load(path):
    if not ps3.udp("GET_STATUS", 3):
        sys.exit("RetroRSX does not answer: ps3.py launch")
    ps3.cmd_cmd(["CLOSE_CONTENT"])  # so that PLAYING below is this game's
    wait_status("CONTENTLESS", 60, "the menu")
    ps3.cmd_load([f"{ps3.CORES}/{SELF}", path])


def no_game():
    load(f"{GAMES}/no-game/ga2.zip")
    wait_status(r"PLAYING.*ga2", 150, "S32-01, the core")
    time.sleep(8)
    screenshot("s32-01")
    missing = len(re.findall("ROM at index", log()))
    record("S32-01", "no game", "starts" if missing else "CHECK", f"{missing} missing ROMs in the log")
    ps3.cmd_cmd(["CLOSE_CONTENT"])
    wait_status("CONTENTLESS", 60, "S32-02, the menu")
    ps3.udp(f"LOAD_CORE {ps3.CORES}/mrboom_libretro_psl1ght.SELF", 1)
    time.sleep(10)
    wait_status("CONTENTLESS", 90, "S32-02, Mr.Boom's core")
    time.sleep(2)
    ps3.udp("START_CORE", 1)
    wait_status("PLAYING", 60, "S32-02, Mr.Boom")
    record("S32-02", "mrboom", "plays")
    ps3.cmd_cmd(["CLOSE_CONTENT"])


def target():
    rates = re.findall(r"Geometry: .*?FPS: ([\d.]+)", log())
    if not rates:
        sys.exit("no Geometry line in the log")
    return float(rates[-1])


def fps(secs=10.0):
    n1, t1 = ps3.frame_count()
    time.sleep(secs)
    n2, t2 = ps3.frame_count()
    return (n2 - n1) / (t2 - t1)


def measure(case, game, busy=None):
    full, readings = target(), []
    for _ in range(3):
        if busy:
            busy()
        readings.append(fps())
        time.sleep(5)
    average = sum(readings) / 3
    percent = 100 * average / full
    word = "full speed" if percent >= 97 else "try the settings" if percent >= 80 else "too slow"
    record(case, game, f"{average:.1f} of {full:.2f} FPS, {percent:.0f}%: {word}",
           "readings " + " ".join(f"{r:.1f}" for r in readings))


def start(game):
    load(f"{GAMES}/{game}.zip")
    wait_status(rf"PLAYING.*{game}", 150, f"{game}")
    text = log()
    if "ROM at index" in text:
        sys.exit(f"{game}: ROMs are missing, see the log")
    time.sleep(60)
    screenshot(f"s32-03-{game}")
    measure("S32-04", game)


def press(control, secs=0.15):
    ps3.udp(f"SET_INPUT 1 {control} 1", 0.3)
    time.sleep(secs)
    ps3.udp(f"SET_INPUT 1 {control} 0", 0.3)
    time.sleep(0.3)


def play(game, who):
    if who not in ("auto", "me"):
        sys.exit("auto or me")
    if game not in ps3.udp("GET_STATUS", 3):
        sys.exit(f"{game} is not running: segas32.py start {game}")
    try:
        if who == "auto":
            answer = ps3.udp("SET_INPUT 1 select 0")
            if "ERROR" in answer.upper():
                sys.exit(answer)
            for control in ["select"] * 3 + ["start"]:
                press(control)
            for _ in range(20):  # through the character or car choice
                press("b")
                time.sleep(1)
            ps3.udp("SET_INPUT 1 right 1", 0.3)
        else:
            input("Start a game and get to a busy place, then press Enter here and go on playing: ")
        screenshot(f"s32-05-{game}-before")
        measure("S32-05", game, (lambda: [press(c) for c in ("select", "start", "b", "b", "b")]) if who == "auto" else None)
        screenshot(f"s32-05-{game}-after")
    finally:
        if who == "auto":
            ps3.udp("RELEASE_INPUT", 1)


def change(pairs):
    opt, cfg = "", ""
    for pair in pairs:
        key, _, value = pair.partition("=")
        if key == "swapchain" and value in ("2", "3"):
            cfg = f'video_max_swapchain_images = "{value}"\n'
        elif key in OPTIONS and value:
            opt += f'{OPTIONS[key]} = "{value}"\n'
        else:
            sys.exit(f"unknown setting {pair}")
    ps3.ftp_put(opt.encode(), f"{CONFIG}/{NAME}.opt")
    ps3.ftp_put(cfg.encode(), f"{CONFIG}/{NAME}.cfg")
    (FILES / "settings").write_text(" ".join(pairs) or "defaults")
    print("from the next start of a game:", settings())


def clean():
    if not BACKUP.exists():
        sys.exit("nothing to clean: no backup of retroarch.cfg")
    closed()
    with ps3.ftp() as f:
        for path in [there for _, there in ours()] + [f"{CONFIG}/{NAME}.opt", f"{CONFIG}/{NAME}.cfg"]:
            try:
                f.delete(path)
                print("deleted", path)
            except ftplib.error_perm:
                pass  # never made
        for path in (f"{GAMES}/no-game", GAMES, CONFIG):
            try:
                f.rmd(path)
            except ftplib.error_perm:
                print("left", path)
    ps3.ftp_put(BACKUP.read_bytes(), f"{ps3.USER}/retroarch.cfg")
    shutil.move(BACKUP, Path(ps3.out_dir()) / "retroarch.cfg.before")
    (FILES / "settings").unlink(missing_ok=True)
    shutil.rmtree(LOCK, ignore_errors=True)
    print(f"retroarch.cfg is back, the console is free. The core's saves stay: {ps3.USER}/savefiles/{NAME}")


if __name__ == "__main__":
    a = sys.argv[1:]
    try:
        if a[:1] == ["prepare"] and len(a) <= 2:
            prepare(*a[1:])
        elif a == ["install"]:
            install()
        elif a == ["no-game"]:
            no_game()
        elif a[:1] == ["start"] and len(a) == 2:
            start(a[1])
        elif a[:1] == ["play"] and len(a) == 3:
            play(a[1], a[2])
        elif a[:1] == ["set"]:
            change(a[1:])
        elif a == ["clean"]:
            clean()
        else:
            sys.exit(__doc__)
    except (OSError, ftplib.Error, RuntimeError) as e:
        sys.exit(f"{a[0]}: {e}")
