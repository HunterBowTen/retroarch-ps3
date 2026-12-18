#!/usr/bin/env bash
# ffspeed.sh CORE CONTENT|- TARGET - max emulation speed with fast-forward on
P=${PS3_IP:?Set PS3_IP to your console address}; q(){ printf '%s' "$1" | nc -u -w 3 "$P" 55355; }
SELF=/dev_hdd0/game/RRSX00001/USRDIR/cores/$1_libretro_psl1ght.SELF
q CLOSE_CONTENT >/dev/null; sleep 4
if [ "$2" = - ]; then q "LOAD_CORE $SELF" >/dev/null; sleep 10; for i in $(seq 1 60); do [[ $(q GET_STATUS) == *CONTENTLESS* ]] && break; sleep 1; done; sleep 2; q START_CORE >/dev/null
else q "LOAD_CONTENT $SELF|$2" >/dev/null; fi
for i in $(seq 1 90); do [[ $(q GET_STATUS) == *PLAYING* ]] && break; sleep 1; done
[[ $(q GET_STATUS) == *PLAYING* ]] || { echo "Load failed. Restart RetroRSX." >&2; exit 1; }
sleep 15; q "SET_OPTION fast_forward on" >/dev/null; sleep 2
f0=$(q "GET_OPTION frame_count" | rg -o '[0-9]+$'); t0=$(python3 -c 'import time;print(time.time())'); sleep 10
f1=$(q "GET_OPTION frame_count" | rg -o '[0-9]+$'); t1=$(python3 -c 'import time;print(time.time())')
q "SET_OPTION fast_forward off" >/dev/null
fps=$(python3 -c "print(round(($f1-$f0)/($t1-$t0),1))")
echo -e "$1\tmax ${fps} fps\ttarget $3\t$(python3 -c "print(round(100*$fps/$3))")% of full speed"
