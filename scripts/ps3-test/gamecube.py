#!/usr/bin/env python3
"""gamecube.py: the test of the experimental GameCube core on a PS3 (docs/internal/gamecube-core-next.md).

  install | core | run NAME|PS3PATH [SECS] | report [NAME] [LINES] | clean    as in dreamcast.py; the program is "test"
  opt cpu=Interpreter|Recompiler|"Memory test" drawing=RSX|Software|Off thread=On|Off lists="In place"|Copied     the core's options for the next start of a game

For private use only, as the core itself: there is no "stage" for a release. Needs PS3DEV for install.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dreamcast as d  # noqa: E402
import ps3  # noqa: E402

d.SELF = "harissacube_libretro_psl1ght.SELF"
d.CORE = f"{d.ROOT}/build/gamecube-core/{d.SELF}"
d.PROGRAM = f"{d.ROOT}/build/gamecube-core/test.iso"
d.MAKE_PROGRAM = f"{d.ROOT}/scripts/gamecube-core-testdisc.py"
d.SOURCE = f"{d.ROOT}/src/gamecube-core"
d.INFO = "info/harissacube_libretro.info"
d.NAME = "HarissaCube (experiment)"
d.GAMES = f"{ps3.USER}/gctest"
d.OPTIONS = f"{ps3.USER}/config/{d.NAME}"
d.BACKUP = os.path.expanduser("~/.config/ps3-run/gamecube-test-retroarch.cfg")
d.TAG, d.ENGINE_TAG, d.PREFIX, d.EXT = "[GameCube] ", "[HarissaCube] ", "harissacube", "iso"
d.AT_FIRST = {"cpu": "Interpreter", "drawing": "RSX", "thread": "On", "lists": "In place"}

if __name__ == "__main__":
    if sys.argv[1:2] in (["stage"], ["update"]):
        sys.exit(__doc__)
    d.main(sys.argv[1:])
