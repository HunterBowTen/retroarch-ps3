#!/usr/bin/env bash
# ps3test.sh [LABEL...] - run rows of matrix.tsv on the PS3 through RetroArch's network commands.
P=${PS3_IP:-192.168.8.154}
S="$(cd "$(dirname "$0")" && pwd)"
O=${O:-$HOME/retrorsx-ps3-results}
CORES=/dev_hdd0/game/RRSX00001/USRDIR/cores
ROMS=/dev_usb001/ROMS
U=ftp://$P/dev_hdd0/home/00000001/retrorsx
mkdir -p "$O/cores"
q(){ printf '%s' "$1" | nc -u -w "${2:-3}" "$P" 55355; }
status(){ q GET_STATUS 2 | tr -d '\n'; }
wait_for(){ # pattern seconds
  local i; for ((i=0;i<$2;i+=3)); do s=$(status); [[ $s =~ $1 ]] && return 0; sleep 3; done; return 1; }
wait_restart(){ # the old process answers until it exits; give up after 30s
  local i; for ((i=0;i<30;i+=2)); do [ -z "$(status)" ] && return 0; sleep 2; done; return 1; }
log_tail(){ curl -s -m 15 "$U/retroarch-log.txt" | rg -i 'error|fail|crash|exception|warn' | tail -n 4 | tr '\n' ' '; }

while IFS='|' read -r label core content run; do
  [[ -z $label || $label == \#* ]] && continue
  if [ $# -gt 0 ]; then printf '%s\n' "$@" | rg -qx "$label" || continue; fi
  self="$CORES/${core}_libretro_psl1ght.SELF"
  start=$(date +%s)
  if [ -n "$content" ]; then
    q "LOAD_CONTENT $self|$ROMS/$content" 5 >/dev/null
    name=$(basename "$content"); name=${name%.*}
  else
    q "LOAD_CORE $self" 5 >/dev/null
    sleep 8; wait_for 'CONTENTLESS' 90 && sleep 2
    name=""
    q START_CORE 5 >/dev/null
  fi
  if ! wait_for "PLAYING.*${name//[()]/.}" 150; then
    echo -e "$label\tNO-START\t$(status)\t-\t$(log_tail)" | tee -a "$O/ps3-results.tsv"
    continue
  fi
  boot=$(( $(date +%s) - start ))
  sleep "$run"
  st=$(status)
  f0=$(q "GET_OPTION frame_count" 3 | rg -o '[0-9]+$'); t0=$(python3 -c 'import time;print(time.time())')
  sleep 10
  f1=$(q "GET_OPTION frame_count" 3 | rg -o '[0-9]+$'); t1=$(python3 -c 'import time;print(time.time())')
  fps=$(python3 -c "print(round(($f1-$f0)/($t1-$t0),1))" 2>/dev/null || echo "?")
  q SCREENSHOT 2 >/dev/null; sleep 4
  shot=$(curl -s -m 15 -l "$U/screenshots/" | rg '\.png$' | sort -t- -k2 | tail -n 1)
  png=""
  if [ -n "$shot" ]; then curl -s -m 30 "$U/screenshots/$(python3 -c 'import sys,urllib.parse;print(urllib.parse.quote(sys.argv[1]))' "$shot")" -o "$O/cores/$label.png" && png=ok
    curl -s -m 15 -Q "DELE /dev_hdd0/home/00000001/retrorsx/screenshots/$shot" "ftp://$P/" >/dev/null 2>&1; fi
  geo=$(curl -s -m 15 "$U/retroarch-log.txt" | rg -o 'Geometry: [0-9]+x[0-9]+, Aspect: [0-9.]+, FPS: [0-9.]+' | tail -n 1 | sed -E 's/Geometry: //; s/, Aspect: [0-9.]+, FPS: / @ /')
  echo -e "$label\tPLAYING\tboot ${boot}s\t${fps} fps\tshot:${png:-none}\t${geo:-?}\t$st" | tee -a "$O/ps3-results.tsv"
  q CLOSE_CONTENT 5 >/dev/null; sleep 3
done < <(tr '\t' '|' < "${MATRIX:-$S/matrix.tsv}")
