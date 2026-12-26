#!/usr/bin/env python3
"""ps3.py: drive RetroRSX on a real PS3 through webMAN MOD (HTTP, FTP) and RetroArch's UDP commands.

The console address comes from PS3_IP, then PS3_HOST, then ~/.config/ps3-run/hosts (PS3_HOST=...).
Outputs go to OUT (default ~/.playwright-mcp/output/retrorsx-ps3-<date>), never into the repository.

  status                      webMAN answers, RetroArch answers (GET_STATUS), CPU/RSX temperatures
  launch | quit               start RetroRSX from the XMB (/play.ps3) | back to the XMB (/xmb.ps3$exit)
  cmd TEXT...                 send one RetroArch network command per argument, print the replies
  menu [ACTION]               MENU show, or MENU a N | b | up | down | left | right | type TEXT | select N
  fps [SECS]                  frames per second from GET_OPTION frame_count (default 10 s)
  wait-playing [SECS]         until GET_STATUS says PLAYING (default 120 s)
  load CORE CONTENT           LOAD_CONTENT with a core name (snes9x) or SELF path, and a PS3 content path
  press BUTTON[*N]...         webMAN virtual pad: cross circle square triangle up down left right start select l1 r1 ...
  popup TEXT                  a webMAN notification on the TV
  xmb-shot NAME               webMAN screenshot (works only on the XMB, not while RetroRSX runs)
  shot NAME                   RetroArch SCREENSHOT (the core's frame only: no menu, no CRT filter, see ps3-testing.md)
  get PS3PATH [LOCAL] | put LOCAL PS3PATH | ls PS3DIR | rm PS3PATH
  log [LINES]                 tail of the RetroArch log in the user folder (needs Log to File)
  cfg-get KEY... | cfg-set KEY=VALUE...   read or change retroarch.cfg (quit RetroRSX first: it saves on exit)

Never send FTP writes to a path containing /res/. Never poll webMAN's /home.ps3mapi while a title starts:
that froze the console four times.
"""
import datetime
import ftplib
import io
import os
import re
import socket
import sys
import time
import urllib.parse
import urllib.request
import zlib

TITLE = "RRSX00001"
CORES = f"/dev_hdd0/game/{TITLE}/USRDIR/cores"
USER = f"/dev_hdd0/home/{os.environ.get('PS3_USER', '00000001')}/retrorsx"
UDP_PORT = 55355


def host():
    for k in ("PS3_IP", "PS3_HOST"):
        if os.environ.get(k):
            return os.environ[k]
    try:
        for line in open(os.path.expanduser("~/.config/ps3-run/hosts")):
            if line.startswith("PS3_HOST="):
                return line.split("=", 1)[1].strip()
    except OSError:
        pass
    sys.exit("set PS3_IP to the console address")


def out_dir():
    d = os.environ.get("OUT") or os.path.expanduser(
        f"~/.playwright-mcp/output/retrorsx-ps3-{datetime.date.today()}")
    os.makedirs(d, exist_ok=True)
    return d


def http(path, timeout=20):
    with urllib.request.urlopen(f"http://{host()}{path}", timeout=timeout) as r:
        return r.read().decode(errors="replace")


def udp(cmd, wait=3.0):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(wait)
    s.sendto(cmd.encode(), (host(), UDP_PORT))
    out = []
    try:
        while True:
            out.append(s.recv(65535).decode(errors="replace"))
            s.settimeout(0.7)
    except OSError:
        pass
    return "".join(out).rstrip()


def ftp():
    f = ftplib.FTP()
    f.connect(host(), 21, timeout=30)
    f.login()
    return f


def ftp_get(path, tries=3):
    for i in range(tries):
        try:
            buf = io.BytesIO()
            with ftp() as f:
                f.retrbinary(f"RETR {path}", buf.write)
            return buf.getvalue()
        except ftplib.all_errors:
            if i == tries - 1:
                raise
            time.sleep(2)


def ftp_put(data, path):
    if "/res/" in path:
        sys.exit("refusing an FTP write to a /res/ path")
    with ftp() as f:
        f.storbinary(f"STOR {path}", io.BytesIO(data))


def frame_count():
    t = time.monotonic()
    r = udp("GET_OPTION frame_count")
    m = re.findall(r"\d+", r)
    if not m:
        raise RuntimeError(f"no answer to GET_OPTION frame_count ({r or 'silence'}); is network_cmd_enable on?")
    return int(m[-1]), (t + time.monotonic()) / 2


def cmd_status(_):
    try:
        print("webMAN:", "yes" if "webMAN" in http("/cpursx.ps3", 8) else "answers")
        temps = re.findall(r"(CPU|RSX)[^0-9]{0,40}(\d+)\s*°?C", http("/cpursx.ps3", 8))
        if temps:
            print("temperatures:", ", ".join(f"{a} {b} C" for a, b in temps[:2]))
    except OSError as e:
        print("webMAN: no answer", e)
        return
    print("RetroArch:", udp("GET_STATUS", 2) or "no answer (not running, or network_cmd_enable is off)")


def cmd_launch(_):
    http(f"/play.ps3?{TITLE}", 30)
    print("launch sent")


def cmd_quit(_):
    http("/xmb.ps3$exit", 20)
    print("exit sent")


def cmd_cmd(a):
    for c in a:
        print(f"{c} -> {udp(c) or '(no answer)'}")


def cmd_menu(a):
    print(udp("MENU " + " ".join(a) if a else "MENU show") or "(no answer)")


def cmd_fps(a):
    secs = float(a[0]) if a else 10.0
    n1, t1 = frame_count()
    time.sleep(secs)
    n2, t2 = frame_count()
    print(f"{(n2 - n1) / (t2 - t1):.1f} FPS")


def cmd_wait_playing(a):
    deadline = time.monotonic() + (float(a[0]) if a else 120)
    while time.monotonic() < deadline:
        s = udp("GET_STATUS", 2)
        if "PLAYING" in s:
            print(s)
            return
        time.sleep(3)
    sys.exit("not PLAYING in time")


def cmd_load(a):
    core, content = a[0], a[1]
    if not core.startswith("/"):
        core = f"{CORES}/{core}_libretro_psl1ght.SELF"
    udp(f"LOAD_CONTENT {core}|{content}", 1)
    print("load sent")


def cmd_press(a):
    for b in a:
        name, _, n = b.partition("*")
        for _ in range(int(n or 1)):
            http(f"/pad.ps3?{urllib.parse.quote(name)}")
            time.sleep(float(os.environ.get("PRESS_MS", "250")) / 1000)
    print("pressed:", " ".join(a))


def cmd_popup(a):
    http("/popup.ps3?" + urllib.parse.quote(" ".join(a)))


def save_bmp_as_png(data, name):
    d = out_dir()
    bmp = os.path.join(d, name + ".bmp")
    open(bmp, "wb").write(data)
    png = os.path.join(d, name + ".png")
    if os.system(f"sips -s format png '{bmp}' --out '{png}' >/dev/null 2>&1") == 0:
        os.remove(bmp)
        return png
    return bmp


def cmd_xmb_shot(a):
    r = http("/xmb.ps3$screenshot", 30)
    m = re.search(r"/dev_hdd0/screenshot_[0-9_]+\.bmp", r)
    if not m:
        sys.exit("webMAN took no screenshot: " + re.sub(r"<[^>]+>", " ", r)[:200].strip())
    data = ftp_get(m.group(0))
    with ftp() as f:
        f.delete(m.group(0))
    print(save_bmp_as_png(data, a[0]))


def png_is_black(data):
    """True when every pixel of a PNG is zero (a filtered row of zeros stays zeros)."""
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        return False
    pos, idat, width, bpp = 8, b"", 0, 3
    while pos < len(data):
        n = int.from_bytes(data[pos:pos + 4], "big")
        kind, body = data[pos + 4:pos + 8], data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            width = int.from_bytes(body[:4], "big")
            bpp = {2: 3, 6: 4, 0: 1, 4: 2}.get(body[9], 3) * max(body[8] // 8, 1)
        elif kind == b"IDAT":
            idat += body
        pos += 12 + n
    raw, row = zlib.decompress(idat), width * bpp + 1
    return not any(b for i, b in enumerate(raw) if i % row)


def cmd_shot(a):
    """RetroArch SCREENSHOT, retaken (up to 4 tries) while the image is all black: a capture
    right after RetroRSX starts, or between menu frames, can read an empty buffer."""
    d = f"{USER}/screenshots"
    path = os.path.join(out_dir(), a[0] + ".png")
    for attempt in range(4):
        with ftp() as f:
            before = set(f.nlst(d))
        udp("SCREENSHOT", 1)
        data = b""
        for _ in range(10):  # a slow core takes many seconds to write it: wait for the PNG's last chunk
            time.sleep(3)
            with ftp() as f:
                new = sorted(set(f.nlst(d)) - before)
            if new:
                data = ftp_get(new[-1] if new[-1].startswith("/") else f"{d}/{new[-1]}")
                if b"IEND" in data[-12:]:
                    break
        else:
            sys.exit("the screenshot was never finished" if data else "no new screenshot (is RetroRSX running?)")
        if not png_is_black(data):
            break
        time.sleep(2)
    else:
        sys.exit("every screenshot came out black")
    open(path, "wb").write(data)
    print(path)


def cmd_get(a):
    data = ftp_get(a[0])
    dest = a[1] if len(a) > 1 else os.path.join(out_dir(), os.path.basename(a[0]))
    open(dest, "wb").write(data)
    print(dest)


def cmd_put(a):
    ftp_put(open(a[0], "rb").read(), a[1])
    print("uploaded", a[1])


def cmd_ls(a):
    with ftp() as f:
        print("\n".join(f.nlst(a[0])))


def cmd_rm(a):
    if "/res/" in a[0]:
        sys.exit("refusing to delete under /res/")
    with ftp() as f:
        f.delete(a[0])
    print("deleted", a[0])


def cmd_log(a):
    lines = ftp_get(f"{USER}/retroarch-log.txt").decode(errors="replace").splitlines()
    print("\n".join(lines[-int(a[0] if a else 40):]))


def cmd_cfg_get(a):
    text = ftp_get(f"{USER}/retroarch.cfg").decode(errors="replace")
    for k in a:
        m = re.search(rf'^{re.escape(k)} = "(.*)"$', text, re.M)
        print(f"{k} = {m.group(1) if m else '(not set)'}")


def cmd_cfg_set(a):
    path = f"{USER}/retroarch.cfg"
    text = ftp_get(path).decode(errors="replace")
    for kv in a:
        k, v = kv.split("=", 1)
        line = f'{k} = "{v}"'
        text, n = re.subn(rf"^{re.escape(k)} = .*$", line, text, flags=re.M)
        if not n:
            text += line + "\n"
    ftp_put(text.encode(), path)
    print("set", " ".join(a))


COMMANDS = {
    "status": cmd_status, "launch": cmd_launch, "quit": cmd_quit, "cmd": cmd_cmd, "menu": cmd_menu,
    "fps": cmd_fps, "wait-playing": cmd_wait_playing, "load": cmd_load, "press": cmd_press,
    "popup": cmd_popup, "xmb-shot": cmd_xmb_shot, "shot": cmd_shot, "get": cmd_get, "put": cmd_put,
    "ls": cmd_ls, "rm": cmd_rm, "log": cmd_log, "cfg-get": cmd_cfg_get, "cfg-set": cmd_cfg_set,
}

if __name__ == "__main__":
    if len(sys.argv) < 2 or sys.argv[1] not in COMMANDS:
        sys.exit(__doc__)
    try:
        COMMANDS[sys.argv[1]](sys.argv[2:])
    except (OSError, ftplib.Error, RuntimeError) as e:
        sys.exit(f"{sys.argv[1]}: {e} (is the PS3 on, with webMAN MOD, at {host()}?)")
