#!/usr/bin/env bash
# rpcs3-matrix.sh [LABEL...]: runs rows of matrix.tsv in the RPCS3 container, as ps3test.sh does on the
# PS3: the launcher boots once, each game starts by LOAD_CONTENT (Start Core when it has no content),
# then FPS over 10 s, a screenshot, the sound's level (rpcs3.sh audio), the log's errors, and CLOSE_CONTENT. RPCS3 is restarted when it
# exits or passes 6.5 GB. FPS in RPCS3 says only that a core runs, not how fast it runs on a PS3.
# Games are under /dev_usb000/ROMS (rpcs3-up.sh). Results: $OUT/rpcs3-results.tsv and $OUT/<label>.png.
cd "$(dirname "$0")" || exit 1
C=${RPCS3_CONTAINER:-retroarch-ps3-rpcs3}
OUT=${OUT:-$HOME/.playwright-mcp/output/retrorsx-rpcs3-$(date +%Y-%m-%d)}
export OUT
CORES=/dev_hdd0/game/RRSX00001/USRDIR/cores
ROMS=/dev_usb000/ROMS
mkdir -p "$OUT"
res="$OUT/rpcs3-results.tsv"

q() { ./rpcs3.sh cmd "$@" 2>/dev/null | sed 's/^.* -> //'; }
mem() { docker exec "$C" sh -c "ps -C AppRun.wrapped -o rss= | head -1" | tr -d ' '; }
alive() { [ -n "$(mem)" ]; }
fc() { q "GET_OPTION frame_count" | grep -o '[0-9]*$'; }

boot() {
  ./rpcs3.sh boot > /dev/null
  for _ in $(seq 1 60); do
    sleep 3
    q GET_STATUS | grep -qE 'CONTENTLESS|PLAYING' && return 0
  done
  return 1
}

# until GET_STATUS matches $1, for $2 seconds; RPCS3 killed past 6.5 GB
wait_for() {
  local i m
  for ((i = 0; i < $2; i += 3)); do
    m=$(mem); [ -z "$m" ] && return 2
    [ "$m" -gt 6800000 ] && { ./rpcs3.sh stop; return 3; }
    q GET_STATUS | grep -qE "$1" && return 0
    sleep 3
  done
  return 1
}

alive || boot || { echo "RetroRSX does not answer in RPCS3" >&2; exit 1; }
# '|' for the tab: bash would merge the empty content field of a Start Core row with the next
while IFS='|' read -r label core content warm; do
  [[ -z $label || $label == \#* ]] && continue
  if [ $# -gt 0 ]; then printf '%s\n' "$@" | grep -qx -- "$label" || continue; fi
  alive || boot || { echo -e "$label\tNO-BOOT" | tee -a "$res"; continue; }
  self="$CORES/${core}_libretro_psl1ght.SELF"
  t0=$(date +%s)
  if [ -n "$content" ]; then
    q "LOAD_CONTENT $self|$ROMS/$content" > /dev/null
  else
    q "LOAD_CORE $self" > /dev/null
    wait_for CONTENTLESS 120 > /dev/null; sleep 3
    q START_CORE > /dev/null
  fi
  wait_for PLAYING 240; rc=$?
  if [ $rc -ne 0 ]; then
    why=$([ $rc = 2 ] && echo "RPCS3 exited" || { [ $rc = 3 ] && echo "over 6.5 GB"; } || echo "not playing after 240 s")
    err=$(./rpcs3.sh ralog 200 2>/dev/null | grep -aiE 'error|fail|crash' | tail -2 | tr '\n' ' ' | cut -c1-200)
    echo -e "$label\tNO-START\t$why\t$err" | tee -a "$res"
    ./rpcs3.sh stop; continue
  fi
  boot_s=$(( $(date +%s) - t0 ))
  sleep "${warm:-10}"
  a=$(fc); ta=$(python3 -c 'import time;print(time.time())')
  sleep 10
  b=$(fc); tb=$(python3 -c 'import time;print(time.time())')
  fps=$(python3 -c "print(round(($b-$a)/($tb-$ta),1))" 2>/dev/null || echo "?")
  ./rpcs3.sh shot "$OUT/$label.png" > /dev/null
  aud=$(./rpcs3.sh audio 3 | sed 's/^audio: [0-9.]* s, //')
  err=$(./rpcs3.sh ralog 400 2>/dev/null | grep -aiE '\[error\]|failed|crash' | tail -2 | tr '\n' ' ' | cut -c1-200)
  echo -e "$label\tPLAYING\tboot ${boot_s}s\t$fps fps\t$aud\t$(q GET_STATUS)\t$err" | tee -a "$res"
  q CLOSE_CONTENT > /dev/null
  wait_for CONTENTLESS 60 > /dev/null || ./rpcs3.sh stop
done < <(tr '\t' '|' < "${MATRIX:-matrix.tsv}")
