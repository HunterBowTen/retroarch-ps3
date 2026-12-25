#!/usr/bin/env python3
"""gamecube.py: the test of the experimental GameCube core on a PS3 (docs/internal/gamecube-core-next.md).

  install | core | run NAME|PS3PATH [SECS] | report [NAME] [LINES] | clean    as in dreamcast.py; the program is "test"
  opt cpu=Interpreter|Recompiler|"Memory test" drawing=RSX|Software|Off thread=On|Off lists="In place"|Copied     the core's options for the next start of a game

  stage  prepare the private menu files in build/gamecube-core/menu/USRDIR without touching release packages
  update  back up and install those files on an idle CFW PS3. Leaves user lists, options and saves alone.

For private use only. Needs PS3DEV for install.
"""
import datetime
import ftplib
import io
import os
from pathlib import Path
import shutil
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dreamcast as d  # noqa: E402
import ps3  # noqa: E402

d.SELF = "harissacube_libretro_psl1ght.SELF"
d.CORE = f"{d.ROOT}/build/gamecube-core/{d.SELF}"
d.PROGRAM = f"{d.ROOT}/build/gamecube-core/test.iso"
d.MAKE_PROGRAM = f"{d.ROOT}/scripts/gamecube-core-testdisc.py"
d.CONFIG = f"{d.ROOT}/src/gamecube-core/core.cfg"
d.INFO = "info/harissacube_libretro.info"
d.NAME = "HarissaCube (experiment)"
d.GAMES = f"{ps3.USER}/gctest"
d.OPTIONS = f"{ps3.USER}/config/{d.NAME}"
d.BACKUP = os.path.expanduser("~/.config/ps3-run/gamecube-test-retroarch.cfg")
d.TAG, d.ENGINE_TAG, d.PREFIX, d.EXT = "[GameCube] ", "[HarissaCube] ", "harissacube", "iso"
d.AT_FIRST = {"cpu": "Interpreter", "drawing": "RSX", "thread": "On", "lists": "In place"}
MENU = Path(d.CORE).parent / "menu/USRDIR"


def stage():
    sys.path.insert(0, str(Path(d.ROOT) / "scripts"))
    import playlists

    out = Path(d.CORE).parent
    menu = MENU
    config = menu / "defaults/config" / d.NAME
    lists = menu / "defaults/playlists"
    for folder in (config, lists, menu / "cores", menu / "info"):
        folder.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(d.CORE, menu / "cores" / d.SELF)
    shutil.copyfile(playlists.BUILTIN["playcube"][1], menu / d.INFO)
    shutil.copyfile(out / "font-licenses.txt", menu / "info/harissacube-font-licenses.txt")
    for ext in ("cfg", "opt"):
        shutil.copyfile(Path(d.CONFIG).with_suffix("." + ext), config / f"{d.NAME}.{ext}")
    playlists.write(lists, *playlists.builtin_playlist("playcube", ps3.TITLE))
    (menu / "info/core_info.refresh").write_text("1\n")
    print("Private GameCube menu files:", menu)


def update():
    stage()
    lock = Path(d.n64.LOCK)
    try:
        lock.mkdir()
    except FileExistsError:
        sys.exit(f"another session has the console: {lock}/owner")
    try:
        (lock / "owner").write_text(f"HarissaCube menu update {datetime.datetime.now()}\n")
        d.n64.closed()
        if "(XMB)" not in ps3.http("/cpursx.ps3"):
            sys.exit("PS3 is busy")
        backup = Path(ps3.out_dir()) / datetime.datetime.now().strftime("before-gamecube-%Y%m%d-%H%M%S")
        backup.mkdir()
        print("Backup:", backup, flush=True)
        files = [f"cores/{d.SELF}", d.INFO, "info/harissacube-font-licenses.txt",
                 f"defaults/config/{d.NAME}/{d.NAME}.cfg", f"defaults/config/{d.NAME}/{d.NAME}.opt",
                 "defaults/playlists/Nintendo - GameCube.lpl", "info/core_info.refresh"]
        root = d.n64.USRDIR
        with ps3.ftp() as f:
            def read(path):
                buf = io.BytesIO()
                f.retrbinary("RETR " + path, buf.write)
                return buf.getvalue()

            # Missing files return 550. Directory listings can omit existing files on webMAN.
            for name in files + ["info/core_info.cache"]:
                path = f"{root}/{name}"
                try:
                    data = read(path)
                except ftplib.error_perm as exc:
                    if not str(exc).startswith("550"):
                        raise
                    continue
                local = backup / name
                local.parent.mkdir(parents=True, exist_ok=True)
                local.write_bytes(data)
            (backup / "installed.txt").write_text("\n".join(files) + "\n")
            d.n64.folder(f, f"{root}/defaults/config/{d.NAME}")
            for name in files:
                path = f"{root}/{name}"
                data = (MENU / name).read_bytes()
                if (backup / name).is_file() and (backup / name).read_bytes() == data:
                    continue
                temp = path + f".upload-{os.getpid()}"
                d.put(f, MENU / name, temp)
                if read(temp) != data:
                    sys.exit(f"upload verification failed for {name}")
                old = path + f".previous-{os.getpid()}"
                replaced = (backup / name).exists()
                if replaced:
                    f.rename(path, old)
                try:
                    f.rename(temp, path)
                    if read(path) != data:
                        raise OSError(f"verification failed for {name}")
                except Exception:
                    if replaced:
                        d.put(f, backup / name, path)
                    raise
                if replaced:
                    f.delete(old)
                print("Verified", name, flush=True)
    finally:
        (lock / "owner").unlink(missing_ok=True)
        lock.rmdir()


if __name__ == "__main__":
    if sys.argv[1:] == ["stage"]:
        stage()
    elif sys.argv[1:] == ["update"]:
        update()
    elif sys.argv[1:2] in (["stage"], ["update"]):
        sys.exit(__doc__)
    else:
        d.main(sys.argv[1:])
