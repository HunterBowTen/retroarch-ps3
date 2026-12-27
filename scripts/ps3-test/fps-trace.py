#!/usr/bin/env python3
"""fps-trace.py [SECONDS] [WINDOW]: frames per second of the running game in windows of WINDOW seconds
(default 2) for SECONDS (default 300), from RetroArch's GET_OPTION frame_count on the PS3 (PS3_IP, PS3_HOST or
~/.config/ps3-run/hosts) or, with HOST=127.0.0.1 inside the RPCS3 container, there. Prints every window's
value on one line, then the average, the lowest window and how many windows fell below 95 % of the average:
a game that stands still for a moment (a slow read) shows as a low window."""
import os, re, socket, sys, time

secs = float(sys.argv[1]) if len(sys.argv) > 1 else 300
win = float(sys.argv[2]) if len(sys.argv) > 2 else 2
host = os.environ.get("HOST") or os.environ.get("PS3_IP") or os.environ.get("PS3_HOST")
if not host:
    m = re.search(r"^PS3_HOST=(\S+)", open(os.path.expanduser("~/.config/ps3-run/hosts")).read(), re.M)
    host = m.group(1)
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.settimeout(1.5)


def frames():
    for _ in range(4):
        s.sendto(b"GET_OPTION frame_count", (host, 55355))
        try:
            return time.time(), int(s.recv(4096).split()[-1])
        except (OSError, ValueError):
            pass
    return time.time(), None


out, lost = [], 0
t0, f0 = frames()
end = t0 + secs
while t0 < end:
    time.sleep(max(0, win - 0.02))
    t1, f1 = frames()
    if f0 is None or f1 is None or f1 < f0:
        lost += 1
    else:
        out.append((f1 - f0) / (t1 - t0))
    t0, f0 = t1, f1
if not out:
    sys.exit("no answer")
avg = sum(out) / len(out)
print(" ".join(f"{v:.0f}" for v in out))
print(f"windows {len(out)} of {win:g} s, average {avg:.1f} FPS, lowest {min(out):.1f}, "
      f"below 95 %: {sum(v < avg * 0.95 for v in out)}, unanswered: {lost}")
