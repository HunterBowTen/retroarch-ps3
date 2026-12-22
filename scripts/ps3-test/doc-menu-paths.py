#!/usr/bin/env python3
"""Checks that the menu paths the docs give (**Settings → Video → Scaling → CRT Filter**) exist.

usage: doc-menu-paths.py [--quick] [HOST]   (HOST default: the PS3 from ~/.config/ps3-run/hosts)

Reads every bold or italic "A → B → C" in README.md and docs/*.md, and walks those that start at
RetroArch's own menus through the MENU network command: Settings and Main Menu paths (Online Updater,
Load Core... are Main Menu entries), and with --quick the Quick Menu paths, which need a game running
with the menu open. Each step must be an entry of the page before it; every step but the last must
be a submenu ("..."). Nothing is changed: OK is pressed only on submenus. Prints one line per path
and the paths that fail. RetroRSX must be in the menu with network commands on.
In RPCS3: docker cp this script and the docs into the container, or pass the repository as DOCS.
"""
import glob
import os
import re
import socket
import sys
import time

args = [a for a in sys.argv[1:] if not a.startswith("--")]
QUICK = "--quick" in sys.argv
ROOT = os.environ.get("DOCS", os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))


def host():
    if args:
        return args[0]
    for line in open(os.path.expanduser("~/.config/ps3-run/hosts")):
        if line.startswith("PS3_HOST="):
            return line.split("=", 1)[1].strip()
    sys.exit("no address")


HOST = host()
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.settimeout(4)


def menu(arg):
    sock.sendto(f"MENU {arg}".encode(), (HOST, 55355))
    try:
        raw = sock.recv(65535).decode(errors="replace")
    except OSError:
        return None, []
    lines = raw.strip().split("\n")
    if lines[0].startswith("MENU ERROR") or not lines[0].startswith("MENU "):
        return None, []
    items = []
    for line in lines[1:]:
        f = line.split("\t")
        if len(f) >= 2 and f[0].isdigit():
            items.append((int(f[0]), f[1].strip(), f[2].strip() if len(f) > 2 else ""))
    time.sleep(0.25)
    return lines[0][5:], items


def norm(s):
    return re.sub(r"\s+", " ", s).strip().lower()


def to_top(want):
    """Back out to a tab's top page, then step along the tabs to the one titled @want."""
    for _ in range(12):
        title, _ = menu("b")
        if title is None:
            break
    for _ in range(60):
        title, items = menu("show")
        if title == want:
            return items
        menu("right")
    return None


paths = {}
for f in sorted(glob.glob(os.path.join(ROOT, "docs", "*.md"))) + [os.path.join(ROOT, "README.md")]:
    text = open(f, encoding="utf-8").read().replace("\n", " ")
    for m in re.finditer(r"(\*\*|\*)([^*]{3,200}?→[^*]{1,200}?)\1", text):
        steps = [s.strip() for s in re.sub(r"\s+", " ", m.group(2)).split("→")]
        if all(steps):
            paths.setdefault(tuple(steps), set()).add(os.path.basename(f))

if QUICK:
    todo = [p for p in paths if p[0] == "Quick Menu"]
else:
    mains = ("Main Menu", "Online Updater", "Load Core", "Load Content", "Playlists", "Information",
             "Configuration File", "Import Content")
    todo = [p for p in paths if p[0] in ("Settings",) + mains]

fails = []
for path in sorted(todo):
    if path[0] == "Quick Menu":
        # the Quick Menu is the Main Menu's first entry while a game runs; its page has the game's name
        items = to_top("Main Menu")
        steps = list(path)
    elif path[0] == "Settings":
        items = to_top("Settings")
        steps = list(path[1:])
    else:
        items = to_top("Main Menu")
        steps = list(path[1:]) if path[0] == "Main Menu" else list(path)
    where = path[0]
    ok = items is not None
    depth = 0
    for i, step in enumerate(steps):
        if not ok:
            break
        hit = [it for it in items if norm(it[1]) == norm(step)]
        if not hit:
            fails.append((path, f"no '{step}' in {where} ({', '.join(it[1] for it in items[:12])}...)"))
            ok = False
            break
        last = i == len(steps) - 1
        if not last:
            # a row with no value runs something (Load Core's cores load and come back): the docs'
            # next step is then on the page it returns to, which is not followed here
            if hit[0][2] == "":
                break
            if hit[0][2] != "...":
                fails.append((path, f"'{step}' in {where} is a setting ({hit[0][2]}), not a page"))
                ok = False
                break
            where, items = menu(f"a {hit[0][0]}")
            depth += 1
            if where is None:
                fails.append((path, f"'{step}' did not open"))
                ok = False
                break
    print(("ok    " if ok else "FAIL  ") + " → ".join(path) + "   [" + ", ".join(sorted(paths[path])) + "]")
    for _ in range(depth):
        menu("b")

print(f"\n{len(todo)} paths checked, {len(fails)} wrong")
for path, why in fails:
    print("  " + " → ".join(path) + ": " + why)
sys.exit(1 if fails else 0)
