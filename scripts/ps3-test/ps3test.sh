#!/usr/bin/env bash
# ps3test.sh [LABEL...] - run rows of matrix.tsv on the PS3 through RetroArch's network commands.
P=${PS3_IP:?Set PS3_IP to your console address}
S="$(cd "$(dirname "$0")" && pwd)"
O=${O:-$HOME/retrorsx-ps3-results}
CORES=/dev_hdd0/game/RRSX00001/USRDIR/cores
ROMS=${ROMS:-/dev_usb001/ROMS}
U=ftp://$P/dev_hdd0/home/${PS3_USER:-00000001}/retrorsx
mkdir -p "$O/cores" || exit 1
export LC_ALL=C
q(){ printf '%s' "$1" | nc -u -w "${2:-3}" "$P" 55355; }
status(){ q GET_STATUS 2 | tr -d '\n'; }
wait_for(){ # pattern seconds
  local i; for ((i=0;i<$2;i+=3)); do s=$(status); [[ $s =~ $1 ]] && return 0; sleep 3; done; return 1; }
# Compare directory listings so a failed screenshot never reuses an old file.
shots() {
  curl -fsS -m 15 -l "$U/screenshots/" | tr -d '\r' | grep '\.png$' | sort -u
  return "${PIPESTATUS[0]}"
}

capture() {
  local before after shot file tmp
  before=$(shots) || return 1
  q SCREENSHOT 2 >/dev/null
  sleep 4
  after=$(shots) || return 1
  shot=$(comm -13 <(printf '%s\n' "$before") <(printf '%s\n' "$after"))
  [[ -n "$shot" && "$shot" != *$'\n'* && "$shot" != */* ]] || return 1
  file=$(python3 -c 'import sys,urllib.parse;print(urllib.parse.quote(sys.argv[1]))' "$shot") || return 1
  tmp=$(mktemp "$O/cores/.capture.XXXXXX") || return 1
  if curl -fsS -m 30 "$U/screenshots/$file" -o "$tmp" &&
     python3 -c 'import sys;sys.exit(open(sys.argv[1],"rb").read(8)!=bytes.fromhex("89504e470d0a1a0a"))' "$tmp"; then
    mv "$tmp" "$O/cores/$1.png"
  else
    rm -f "$tmp"
    return 1
  fi
}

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
    sleep 8; wait_for 'CONTENTLESS' 90 || { echo "Core load failed. Restart RetroRSX." >&2; exit 1; }
    sleep 2
    name=""
    q START_CORE 5 >/dev/null
  fi
  if ! wait_for "PLAYING.*${name//[()]/.}" 150; then
    echo -e "$label\tNO-START\t$(status)\t-\t$(log_tail)" | tee -a "$O/ps3-results.tsv"
    echo "Restart RetroRSX before continuing after a failed load." >&2
    exit 1
  fi
  boot=$(( $(date +%s) - start ))
  sleep "$run"
  st=$(status)
  f0=$(q "GET_OPTION frame_count" 3 | rg -o '[0-9]+$'); t0=$(python3 -c 'import time;print(time.time())')
  sleep 10
  f1=$(q "GET_OPTION frame_count" 3 | rg -o '[0-9]+$'); t1=$(python3 -c 'import time;print(time.time())')
  fps=$(python3 -c "print(round(($f1-$f0)/($t1-$t0),1))" 2>/dev/null || echo "?")
  png=none
  capture "$label" && png=ok
  geo=$(curl -s -m 15 "$U/retroarch-log.txt" | rg -o 'Geometry: [0-9]+x[0-9]+, Aspect: [0-9.]+, FPS: [0-9.]+' | tail -n 1 | sed -E 's/Geometry: //; s/, Aspect: [0-9.]+, FPS: / @ /')
  echo -e "$label\tPLAYING\tboot ${boot}s\t${fps} fps\tshot:${png:-none}\t${geo:-?}\t$st" | tee -a "$O/ps3-results.tsv"
  q CLOSE_CONTENT 5 >/dev/null; sleep 3
done < <(tr '\t' '|' < "${MATRIX:-$S/matrix.tsv}")
