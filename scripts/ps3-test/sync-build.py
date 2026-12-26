#!/usr/bin/env python3
"""sync-build.py: installs a staged build (build/stage) on the PS3 over FTP, without a package.

  sync-build.py [STAGE] [--prune] [--dry]

Copies every program (SELF, BIN) and every other file whose size differs. Lists what the console has in
cores/, info/, defaults/config and defaults/playlists that the build doesn't; --prune deletes those.
RetroRSX must be closed. The user folder (settings, saves, lists) is not touched.
"""
import ftplib, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ps3

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TITLE = f"/dev_hdd0/game/{os.environ.get('PS3_TITLE', 'RRSX00001')}"
PRUNED = ("USRDIR/cores", "USRDIR/info", "USRDIR/defaults/config", "USRDIR/defaults/playlists")


def listing(f, path):
    lines = []
    f.retrlines(f"LIST {path}", lines.append)
    out = {}
    for p in (line.split(None, 8) for line in lines):
        if len(p) == 9 and p[8] not in (".", ".."):
            out[p[8]] = None if p[0].startswith("d") else int(p[4])
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    prune, dry = "--prune" in sys.argv, "--dry" in sys.argv
    stage = os.path.abspath(args[0] if args else f"{ROOT}/build/stage")
    if not os.path.exists(f"{stage}/USRDIR/EBOOT.BIN"):
        sys.exit(f"no staged build in {stage}")
    if ps3.udp("GET_STATUS", 2):
        sys.exit("RetroRSX is running: close it first (ps3.py quit, then wait 10 s)")
    sent = size_sent = 0
    extra = []
    f = ps3.ftp()
    for here, folders, names in sorted(os.walk(stage)):
        rel = os.path.relpath(here, stage)
        there = TITLE if rel == "." else f"{TITLE}/{rel}"
        if "/res/" in there + "/":
            sys.exit(f"never written over FTP: {there}")
        if rel != "." and not dry:
            try:
                f.mkd(there)
            except ftplib.error_perm:
                pass
        try:
            have = listing(f, there)
        except ftplib.error_perm:
            have = {}
        if any(rel == p or rel.startswith(p + "/") for p in PRUNED):
            extra += [f"{there}/{n}" for n, size in sorted(have.items()) if n not in names and n not in folders
                      and size is not None]
        for name in sorted(names):
            size = os.path.getsize(f"{here}/{name}")
            program = name.endswith((".SELF", ".BIN"))
            if not program and have.get(name) == size:
                continue
            sent += 1
            size_sent += size
            if dry:
                continue
            for attempt in range(3):
                try:
                    with open(f"{here}/{name}", "rb") as data:
                        f.storbinary(f"STOR {there}/{name}", data, 1 << 18)
                    if f.size(f"{there}/{name}") == size:
                        break
                except ftplib.all_errors as e:
                    print(f"again: {there}/{name} ({e})", flush=True)
                    try:
                        f.close()
                    except ftplib.all_errors:
                        pass
                    f = ps3.ftp()
            else:
                sys.exit(f"{there}/{name} did not arrive whole")
            if program:
                print(f"{there}/{name}", flush=True)
    for path in extra:
        print(("deleted " if prune and not dry else "not in the build: ") + path)
        if prune and not dry:
            f.delete(path)
    if not dry:
        try:
            f.delete(f"{TITLE}/USRDIR/info/core_info.cache")  # RetroRSX makes it again
        except ftplib.error_perm:
            pass
    f.close()
    print(f"{sent} files, {size_sent >> 20} MB {'to copy' if dry else 'copied'}; {len(extra)} not in the build")


if __name__ == "__main__":
    main()
