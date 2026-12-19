#!/usr/bin/env bash
# rpcs3-statetest.sh CORE CONTENT: in RPCS3, boot the launcher, start CORE with CONTENT (PS3 paths),
# then SAVE_STATE and LOAD_STATE over the network and report whether RetroArch still answers and the
# frame count still moves. RPCS3 is stopped first and killed if it passes 6 GB.
cd "$(dirname "$0")"
core=$1; content=$2
mem() { docker exec retroarch-ps3-rpcs3 sh -c "ps -C AppRun.wrapped -o rss= | head -1" | tr -d ' '; }
fc() { ./rpcs3.sh cmd "GET_OPTION frame_count" | grep -o '[0-9]*$'; }
./rpcs3.sh stop; ./rpcs3.sh boot >/dev/null
for i in $(seq 1 60); do sleep 5; ./rpcs3.sh cmd GET_STATUS | grep -q "no answer" || break; done
./rpcs3.sh cmd "LOAD_CONTENT /dev_hdd0/game/RRSX00001/USRDIR/cores/${core}_libretro_psl1ght.SELF|$content" >/dev/null
for i in $(seq 1 90); do sleep 2
  m=$(mem); [ -z "$m" ] && { echo "RPCS3 exited"; exit 1; }
  [ "$m" -gt 6000000 ] && { ./rpcs3.sh stop; echo "stopped >6GB"; exit 1; }
  ./rpcs3.sh cmd GET_STATUS | grep -q PLAYING && break
done
./rpcs3.sh cmd GET_STATUS
sleep 8; a=$(fc); sleep 3; b=$(fc); echo "before: frames $a -> $b"
./rpcs3.sh cmd SAVE_STATE >/dev/null; sleep 5
./rpcs3.sh cmd LOAD_STATE >/dev/null; sleep 8
a=$(fc); sleep 3; b=$(fc); echo "after load: frames ${a:-none} -> ${b:-none}"
./rpcs3.sh ralog 12 | grep -aE "State|Savestate|Illegal|ERR|WARN" | tail -6
