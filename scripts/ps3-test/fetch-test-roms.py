#!/usr/bin/env python3
"""Copy the test games of matrix.tsv from the PS3's SSD to the Mac, for tests in RPCS3.

usage: fetch-test-roms.py [DEST]     (default: ~/.cache/retrorsx-test-roms, laid out like ROMS/)

For each row of matrix.tsv with content (asides included), downloads the folder that holds the
content when it sits in a folder of its own (a game with its data files, a port, a DOS game), else
the file alone, from /dev_usb001/ROMS over webMAN's FTP. Read-only on the console; files already
here with the same size are skipped. The games stay outside the repository.
"""
import ftplib
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = "/dev_usb001/ROMS"
dest = Path(sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser("~/.cache/retrorsx-test-roms"))


def host():
    for k in ("PS3_IP", "PS3_HOST"):
        if os.environ.get(k):
            return os.environ[k]
    for line in open(os.path.expanduser("~/.config/ps3-run/hosts")):
        if line.startswith("PS3_HOST="):
            return line.split("=", 1)[1].strip()
    sys.exit("no PS3 address")


def entries(ftp, path):
    """(name, is_dir, size) of a folder, from LIST (webMAN has no MLSD)."""
    lines = []
    ftp.retrlines(f"LIST {path}", lines.append)
    out = []
    for line in lines:
        parts = line.split(None, 8)
        if len(parts) < 9 or parts[8] in (".", ".."):
            continue
        out.append((parts[8], line.startswith("d"), int(parts[4])))
    return out


def get_file(ftp, remote, local, size):
    if local.exists() and local.stat().st_size == size:
        return 0
    local.parent.mkdir(parents=True, exist_ok=True)
    with open(local, "wb") as f:
        ftp.retrbinary(f"RETR {remote}", f.write)
    return size


def get_tree(ftp, remote, local):
    n = 0
    for name, is_dir, size in entries(ftp, remote):
        if is_dir:
            n += get_tree(ftp, f"{remote}/{name}", local / name)
        else:
            n += get_file(ftp, f"{remote}/{name}", local / name, size)
    return n


wanted = set()
for line in open(HERE / "matrix.tsv"):
    f = line.rstrip("\n").split("\t")
    if line.startswith("# ") or len(f) < 3 or not f[2]:
        continue
    rel = f[2].split("/")
    # a game in a folder of its own: the whole folder (ports/<game>/<folder> or <system>/<folder>)
    depth = 3 if rel[0] == "ports" and len(rel) > 3 else 2
    wanted.add("/".join(rel[:depth]) if len(rel) > depth else f[2])

ftp = ftplib.FTP(host(), timeout=60)
ftp.login()
total = 0
for rel in sorted(wanted):
    parent, name = rel.rsplit("/", 1)
    match = [e for e in entries(ftp, f"{SRC}/{parent}") if e[0] == name]
    if not match:
        print(f"missing on the console: {rel}")
        continue
    _, is_dir, size = match[0]
    got = get_tree(ftp, f"{SRC}/{rel}", dest / rel) if is_dir else get_file(ftp, f"{SRC}/{rel}", dest / rel, size)
    total += got
    print(f"{'new' if got else 'ok '}  {rel}")
ftp.quit()
print(f"{len(wanted)} games in {dest}, {total // 1024} KB downloaded")
