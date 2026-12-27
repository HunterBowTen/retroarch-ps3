#!/usr/bin/env bash
# ps3-start-time.sh [RUNS]: seconds from asking webMAN to start RetroRSX on the PS3 to its first answer on
# the command port (network_cmd_enable must be on), RUNS times (default 3). The console must be on the XMB.
# webMAN's own delay before the title starts is part of the number: compare runs, not the absolute value.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
HOST="${PS3_IP:-${PS3_HOST:-$(sed -n 's/^PS3_HOST=//p' ~/.config/ps3-run/hosts 2>/dev/null)}}"
for _ in $(seq "${1:-3}"); do
  python3 - "$HOST" "$HERE/ps3.py" <<'PY'
import socket, subprocess, sys, time
host, ps3 = sys.argv[1:3]
t = time.time()
subprocess.run([sys.executable, ps3, "launch"], stdout=subprocess.DEVNULL)
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(0.25)
while time.time() - t < 120:
    s.sendto(b"GET_STATUS", (host, 55355))
    try:
        s.recv(4096); print(f"{time.time() - t:.1f} s"); break
    except OSError: pass
else: print("no answer in 120 s")
PY
  "$HERE/ps3.py" quit > /dev/null
  sleep 15
done
