#!/usr/bin/env python3
"""Opens every Settings page two levels deep through RetroArch's MENU network command.

usage: menu-tour.py [HOST] [DEPTH]    (HOST default: the PS3 from ~/.config/ps3-run/hosts; DEPTH 2)

RetroRSX must be in the menu with network commands on, XMB or Ozone, on the Main Menu. The tour
moves to the Settings tab (MENU right until it is there), then for each entry presses OK, records the page it opened
(title and item count), goes one level further for DEPTH 2, and backs out with MENU b. It prints one
line per page and a summary; a page that opens empty, an answer that never comes, or a page that
does not back out to where it started is flagged. Only pages are opened: no value is changed, as OK
is pressed only on submenu rows (value "..."), never on a setting's row, where it would change the
value. Submenu rows that run something (Restart, Quit, Load, Update...) are skipped by name.
In RPCS3: docker cp it into the container and run it there with HOST 127.0.0.1.
"""
import os
import socket
import sys
import time

SKIP = ("save", "restart", "quit", "reset", "delete", "remove", "clear", "close", "load", "start",
        "run", "update", "download", "scan", "import", "sync", "shutdown", "reboot", "lock")


def host():
    if len(sys.argv) > 1:
        return sys.argv[1]
    for k in ("PS3_IP", "PS3_HOST"):
        if os.environ.get(k):
            return os.environ[k]
    for line in open(os.path.expanduser("~/.config/ps3-run/hosts")):
        if line.startswith("PS3_HOST="):
            return line.split("=", 1)[1].strip()
    sys.exit("no address")


HOST = host()
DEPTH = int(sys.argv[2]) if len(sys.argv) > 2 else 2
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.settimeout(4)


def menu(arg):
    """MENU arg -> (title, [(index, label)], raw) or (None, [], error)."""
    sock.sendto(f"MENU {arg}".encode(), (HOST, 55355))
    try:
        raw = sock.recv(65535).decode(errors="replace")
    except OSError:
        return None, [], "no answer"
    lines = raw.strip().split("\n")
    if not lines[0].startswith("MENU ") or lines[0].startswith("MENU ERROR"):
        return None, [], lines[0]
    items = []
    for line in lines[1:]:
        f = line.split("\t")
        # a submenu's value column is "...": only those are opened, never a setting's row,
        # where OK would change it
        if len(f) >= 3 and f[0].isdigit() and f[2].strip() == "...":
            items.append((int(f[0]), f[1]))
        elif len(f) >= 2 and f[0].isdigit():
            items.append((int(f[0]), None))
    return lines[0][5:], items, raw


problems = []
pages = 0


def visit(path, idx, label, level):
    global pages
    title, items, raw = menu(f"a {idx}")
    time.sleep(0.3)
    if title is None:
        problems.append(f"{path} > {label}: {raw}")
        print(f"FAIL  {path} > {label}: {raw}")
        return
    if title == path:
        # an action row that opened no page (a preview, a toggle screen): nothing to back out of
        print(f"{'  ' * level}{label}: no page (an action)")
        return
    pages += 1
    flag = "" if items else "  (empty)"
    if not items:
        problems.append(f"{path} > {label}: empty page")
    print(f"{'  ' * level}{label} -> {title}: {len(items)} items, {sum(1 for _, x in items if x)} submenus{flag}")
    if level + 1 < DEPTH:
        for i, sub in items:
            if sub is None or any(w in sub.lower() for w in SKIP):
                continue
            visit(title, i, sub, level + 1)
    back, _, raw = menu("b")
    time.sleep(0.3)
    if back != path:
        problems.append(f"{path} > {label}: back went to {back!r}")
        print(f"WARN  back from {title} went to {back!r}, not {path!r}")


start, items, raw = menu("show")
if start is None:
    sys.exit(f"RetroArch does not answer: {raw}")
# Settings is the tab after Main Menu; from anywhere else, step right until it comes round
for _ in range(60):
    title, items, raw = menu("right")
    if title is None:
        sys.exit(f"MENU right: {raw}")
    if title == "Settings":
        break
else:
    sys.exit("no Settings tab found")
print(f"tab: {title} ({len(items)} items)")
for i, label in items:
    if label is None or any(w in label.lower() for w in SKIP):
        continue
    visit(title, i, label, 0)
menu("left")
print(f"\n{pages} pages opened, {len(problems)} problems")
for p in problems:
    print("  " + p)
sys.exit(1 if problems else 0)
