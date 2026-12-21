#!/usr/bin/env python3
"""Install a build's stage onto the test PS3 over webMAN's FTP, without a package.

usage: deploy.py STAGE_USRDIR [--only PATTERN ...] [--no-backup] [--dry-run]

Copies EBOOT.BIN, cores/*.SELF, defaults/**, info/*.info and bios-sources.txt from STAGE_USRDIR to
/dev_hdd0/game/<TITLE>/USRDIR. Before replacing a file it downloads the console's copy into
$OUT/backup/ (default: ~/.playwright-mcp/output/retrorsx-deploy-<date>/), and after each upload it
checks the size on the console (FTP writes over an existing file can fail silently). RetroRSX must not
be running: it is checked over UDP. Never writes to a path containing /res/.
--no-backup writes every file without downloading the old one first: about twice as fast, for a build
that can be made again. Run one deploy at a time: webMAN refuses more than a few transfers (421).
"""
import datetime
import fnmatch
import ftplib
import io
import os
import socket
import sys
import time

TITLE = os.environ.get("PS3_TITLE", "RRSX00001")
DEST = f"/dev_hdd0/game/{TITLE}/USRDIR"
PARTS = ("EBOOT.BIN", "cores/", "defaults/", "info/", "bios-sources.txt")


def host():
    for k in ("PS3_IP", "PS3_HOST"):
        if os.environ.get(k):
            return os.environ[k]
    for line in open(os.path.expanduser("~/.config/ps3-run/hosts")):
        if line.startswith("PS3_HOST="):
            return line.split("=", 1)[1].strip()
    sys.exit("set PS3_IP to the console address")


def connect():
    for i in range(6):
        try:
            f = ftplib.FTP()
            f.connect(host(), 21, timeout=60)
            f.login()
            f.voidcmd("TYPE I")
            return f
        except (OSError, ftplib.all_errors) as e:
            print(f"  ftp: {e}; retrying", file=sys.stderr)
            time.sleep(5)
    sys.exit("no FTP connection")


class Console:
    def __init__(self):
        self.f = connect()

    def call(self, fn):
        for i in range(4):
            try:
                return fn(self.f)
            except (OSError, EOFError, ftplib.error_temp, ftplib.error_reply) as e:
                print(f"  ftp: {e}; reconnecting", file=sys.stderr)
                try:
                    self.f.close()
                except Exception:
                    pass
                time.sleep(3)
                self.f = connect()
        raise RuntimeError("FTP keeps failing")

    def size(self, path):
        def go(f):
            try:
                return f.size(path)
            except ftplib.error_perm:
                return None
        return self.call(go)

    def get(self, path):
        def go(f):
            buf = io.BytesIO()
            f.retrbinary(f"RETR {path}", buf.write)
            return buf.getvalue()
        return self.call(go)

    def put(self, data, path):
        if "/res/" in path:
            sys.exit(f"refusing an FTP write to a /res/ path: {path}")
        self.call(lambda f: f.storbinary(f"STOR {path}", io.BytesIO(data)))

    def mkdirs(self, path):
        parts = path.strip("/").split("/")
        for i in range(3, len(parts) + 1):
            d = "/" + "/".join(parts[:i])
            def go(f, d=d):
                try:
                    f.mkd(d)
                except ftplib.error_perm:
                    pass
            self.call(go)


def retroarch_running():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(2)
    s.sendto(b"GET_STATUS", (host(), 55355))
    try:
        return bool(s.recv(4096))
    except OSError:
        return False


def main():
    args = sys.argv[1:]
    if not args or args[0].startswith("-"):
        sys.exit(__doc__)
    stage, only, dry = args[0], [], "--dry-run" in args
    if "--only" in args:
        only = [a for a in args[args.index("--only") + 1:] if not a.startswith("--")]
    files = []
    for root, _, names in os.walk(stage):
        for n in names:
            rel = os.path.relpath(os.path.join(root, n), stage)
            if not rel.startswith(PARTS) and rel not in PARTS:
                continue
            if only and not any(fnmatch.fnmatch(rel, p) for p in only):
                continue
            files.append(rel)
    files.sort(key=lambda r: (r != "EBOOT.BIN", r))
    if retroarch_running():
        sys.exit("RetroRSX answers on UDP: quit it first (ps3.py quit)")
    out = os.environ.get("OUT") or os.path.expanduser(
        f"~/.playwright-mcp/output/retrorsx-deploy-{datetime.date.today()}")
    backup = os.path.join(out, "backup")
    c = Console()
    made, changed, same = set(), 0, 0
    for rel in files:
        data = open(os.path.join(stage, rel), "rb").read()
        dst = f"{DEST}/{rel}"
        old = c.size(dst)
        if "--no-backup" in args:
            old = None
        if old == len(data) and c.get(dst) == data:
            same += 1
            continue
        print(f"{'would put' if dry else 'put'} {rel} ({len(data)} bytes, console {old})")
        if dry:
            continue
        if old is not None:
            b = os.path.join(backup, rel)
            if not os.path.exists(b):
                os.makedirs(os.path.dirname(b), exist_ok=True)
                open(b, "wb").write(c.get(dst))
        d = os.path.dirname(dst)
        if d not in made:
            c.mkdirs(d)
            made.add(d)
        for attempt in range(3):
            c.put(data, dst)
            if c.size(dst) == len(data):
                break
            print(f"  size mismatch on {rel}, retrying", file=sys.stderr)
        else:
            sys.exit(f"could not write {dst}")
        changed += 1
    print(f"done: {changed} written, {same} already identical; backups in {backup}")


if __name__ == "__main__":
    main()
