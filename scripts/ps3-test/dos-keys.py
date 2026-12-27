#!/usr/bin/env python3
"""dos-keys.py: types keys in a DOS game running in RetroRSX on the PS3, through the DOS core's on-screen
keyboard (Select shows it, the D-pad picks a key, A presses it) and RetroArch's SET_INPUT command.

  dos-keys.py --fresh KEY...   after the game has started: the keyboard's cursor is on Q
  dos-keys.py KEY...           later calls: the cursor is where the last call left it (kept in a file)

KEY is a key's label: esc f1..f12 ins del ` 1..0 - = bksp tab a..z [ ] \\ caps ; ' enter shift , . / up pgu pgd
ctrl alt space home end left down right pau. "enter*3" presses it three times, "wait:2" waits two seconds,
"hold:1.5:space" holds a key that long. Shift, Ctrl and Alt stay down until the next key.
The keyboard is hidden again at the end. Address as in ps3.py.
"""
import os
import socket
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ps3  # noqa: E402

# The rows of libretro_vkbd.cpp: (label, width in quarters of a key).
ROWS = [
    [(k, 4) for k in "esc f1 f2 f3 f4 f5 f6 f7 f8 f9 f10 f11 f12 ins del".split()],
    [(k, 4) for k in "` 1 2 3 4 5 6 7 8 9 0 - =".split()] + [("bksp", 8)],
    [("tab", 6)] + [(k, 4) for k in "q w e r t y u i o p [ ]".split()] + [("\\", 6)],
    [("caps", 7)] + [(k, 4) for k in "a s d f g h j k l ; '".split()] + [("enter", 9)],
    [("shift", 5)] + [(k, 4) for k in "z x c v b n m , . /".split()] + [("sh", 3), ("up", 4), ("pgu", 4), ("pgd", 4)],
    [("ctrl", 6), ("alt", 6), ("space", 24), ("home", 4), ("end", 4), ("left", 4), ("down", 4), ("right", 4), ("pau", 4)],
]
STATE = os.path.expanduser("~/.cache/retrorsx-dos-keys.pos")


def find(label):
    for r, row in enumerate(ROWS):
        for c, (name, _) in enumerate(row):
            if name == label:
                return r, c
    sys.exit(f"no key {label!r}")


def col_under(row, col, to_row):
    """The column the core picks in to_row under the middle of (row, col)."""
    middle2 = sum(w for _, w in ROWS[row][:col]) * 2 + ROWS[row][col][1]
    q = 0
    for i, (_, w) in enumerate(ROWS[to_row]):
        q += w
        if middle2 < q * 2:
            return i
    return len(ROWS[to_row]) - 1


def send(text):
    """One command, without waiting for its answer: ps3.udp waits 0.7 s for more of an answer, and a pad
    button held that long repeats (the keyboard moves again every 4 frames after 15)."""
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.sendto(text.encode(), (ps3.host(), ps3.UDP_PORT))


def press(control, secs=0.1):
    send(f"SET_INPUT 1 {control} 1")
    time.sleep(secs)
    send(f"SET_INPUT 1 {control} 0")
    time.sleep(0.12)


def go(pos, label):
    row, col = pos
    to_row, to_col = find(label)
    while row != to_row:
        step = "down" if to_row > row else "up"
        nxt = row + (1 if to_row > row else -1)
        col = col_under(row, col, nxt)
        row = nxt
        press(step)
    n = len(ROWS[row])
    right = (to_col - col) % n
    for _ in range(min(right, n - right)):
        press("right" if right <= n - right else "left")
    return to_row, to_col


def main(args):
    if not args or args[0] in ("-h", "--help"):
        sys.exit(__doc__)
    if "PLAYING dos," not in ps3.udp("GET_STATUS", 3):
        sys.exit("no DOS game is running")
    pos = (2, 1)
    if args[0] == "--fresh":
        args = args[1:]
    else:
        try:
            pos = tuple(int(x) for x in open(STATE).read().split())
        except (OSError, ValueError):
            sys.exit("no saved cursor position: use --fresh right after the game starts")
    press("select", 0.3)  # show the keyboard; a short press is lost while the game loads
    time.sleep(0.3)
    try:
        for arg in args:
            if arg.startswith("wait:"):
                time.sleep(float(arg[5:]))
                continue
            hold = 0.1
            if arg.startswith("hold:"):
                _, secs, arg = arg.split(":", 2)
                hold = float(secs)
            key, _, times = arg.partition("*")
            pos = go(pos, key.lower())
            for _ in range(int(times or 1)):
                press("a", hold)
    finally:
        os.makedirs(os.path.dirname(STATE), exist_ok=True)
        with open(STATE, "w") as f:
            f.write(f"{pos[0]} {pos[1]}")
        time.sleep(0.5)
        press("select", 0.3)  # hide it
        ps3.udp("RELEASE_INPUT", 1)


if __name__ == "__main__":
    main(sys.argv[1:])
