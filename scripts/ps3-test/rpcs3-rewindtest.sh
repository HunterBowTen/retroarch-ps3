#!/usr/bin/env bash
# rpcs3-rewindtest.sh CORE CONTENT [NAME]: in RPCS3, turn Rewind on, start CORE with CONTENT (PS3
# paths) from the launcher, play 20 s, then hold REWIND over the network for 4 s. Screenshots before,
# during and after go to $OUT; rewind_enable is set back to false at the end.
cd "$(dirname "$0")"
core=$1; content=$2; name=${3:-rewind-$core}
OUT=${OUT:-$HOME/.playwright-mcp/output/retrorsx-rpcs3-$(date +%Y-%m-%d)}
./rpcs3.sh stop; ./rpcs3.sh cfg rewind_enable=true >/dev/null; ./rpcs3.sh boot >/dev/null
for i in $(seq 1 60); do sleep 5; ./rpcs3.sh cmd GET_STATUS | grep -q "no answer" || break; done
./rpcs3.sh cmd "LOAD_CONTENT /dev_hdd0/game/RRSX00001/USRDIR/cores/${core}_libretro_psl1ght.SELF|$content" >/dev/null
for i in $(seq 1 90); do sleep 2; ./rpcs3.sh cmd GET_STATUS | grep -q PLAYING && break; done
./rpcs3.sh cmd GET_STATUS
sleep 20; ./rpcs3.sh shot "$OUT/$name-1-before.png"
docker exec -d "${RPCS3_CONTAINER:-retroarch-ps3-rpcs3}" python3 -c '
import socket, time
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); end = time.time() + 4
while time.time() < end: s.sendto(b"REWIND", ("127.0.0.1", 55355)); time.sleep(0.008)'
sleep 2; ./rpcs3.sh shot "$OUT/$name-2-during.png"
sleep 4; ./rpcs3.sh shot "$OUT/$name-3-after.png"
./rpcs3.sh cmd GET_STATUS; ./rpcs3.sh ralog 30 | grep -aiE "rewind|ERR" | tail -6
./rpcs3.sh stop; ./rpcs3.sh cfg rewind_enable=false >/dev/null
