#!/usr/bin/env python3
"""Starts a game on the PS3 the way a person does: Playlists, a system's list, the game, Run.

    menu-play.py "Nintendo - Nintendo 64" Styx

Closes a running game first (which saves its auto state, when that is on). Prints GET_STATUS and the log's
errors. RetroRSX must run with network commands on. Names match by their beginning.
"""
import re
import sys
import time

sys.dont_write_bytecode = True
import ps3


def menu(command):
    return ps3.udp("MENU " + command, 3) or ""


def choose(want):
    """Selects an entry. After closing a game the first press can be swallowed: tried three times."""
    for _ in range(3):
        page = menu("show")
        found = re.search(r"^(\d+)\t" + re.escape(want), page, re.M)
        if not found:
            time.sleep(2)
            continue
        menu("a " + found[1])
        time.sleep(2)
        if want == "Run" or menu("show") != page:
            return
    sys.exit(f"cannot open {want!r}; the menu shows:\n{menu('show')}")


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    if "PLAYING" in ps3.udp("GET_STATUS", 2):
        ps3.udp("CLOSE_CONTENT", 1)
        time.sleep(7)
    menu("open")
    time.sleep(1)
    for _ in range(6):
        page = menu("show")
        if re.search(r"^\d+\tPlaylists", page, re.M):
            break
        menu("b")
        time.sleep(1)
    for entry in ("Playlists", sys.argv[1], sys.argv[2], "Run"):
        choose(entry)
    end = time.monotonic() + 45
    status = ""
    while "PLAYING" not in status and time.monotonic() < end:
        time.sleep(2)
        status = ps3.udp("GET_STATUS", 2)
    print(status or "not playing after 45 seconds")
    log = ps3.ftp_get(f"{ps3.USER}/retroarch-log.txt").decode(errors="replace")
    print(*[line for line in log.splitlines() if "[ERROR]" in line][:5], sep="\n")
    sys.exit("PLAYING" not in status)


main()
