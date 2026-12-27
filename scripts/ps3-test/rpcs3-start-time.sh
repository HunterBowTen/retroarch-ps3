#!/usr/bin/env bash
# rpcs3-start-time.sh [RUNS]: seconds from starting RetroRSX in the RPCS3 container to its first answer on
# the command port (network_cmd_enable must be on), RUNS times (default 3). Run it once before
# measuring: RPCS3 compiles a new program at its first start.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
C=${RPCS3_CONTAINER:-retroarch-ps3-rpcs3}
for _ in $(seq "${1:-3}"); do
  "$HERE/rpcs3.sh" boot > /dev/null
  docker exec "$C" python3 -c '
import socket, time
t = time.time(); s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(0.2)
while time.time() - t < 180:
    s.sendto(b"GET_STATUS", ("127.0.0.1", 55355))
    try:
        s.recv(4096); print(f"{time.time() - t:.1f} s"); break
    except OSError: pass
else: print("no answer in 180 s")'
  "$HERE/rpcs3.sh" stop
done
