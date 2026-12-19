#!/usr/bin/env bash
# Checks Resume (auto save on Close Content, auto load at start) per core on a real PS3.
#   scripts/ps3-test/resume-test.sh [LABEL...]      labels from matrix.tsv; default: the resume cores
# RetroRSX must be running with network commands on (see docs/internal/ps3-testing.md). Each game is
# loaded, played for its warm-up time, closed (the log must show the auto save), and, when the first
# load found no state, loaded once more to see the auto load. A core that stops answering after a
# load is reported as HANG and closed with webMAN's exit; the run then stops, since RetroRSX is gone.
# Prints one TSV line per core: label, first load, FPS, auto save, auto load.
set -u
here="$(cd "$(dirname "$0")" && pwd)"
S="$here/ps3.py"
ROMS="${ROMS:-/dev_usb001/ROMS}"
labels=("$@")
[ ${#labels[@]} -eq 0 ] && labels=(nes-nestopia nes-fceumm snes-snes9x snes-snes9x2010 gb-gearboy
  gb-gambatte gba-gpsp md-gpgx md-picodrive pce-mednafen sgx-supergrafx ngp-mednafen wswan-mednafen
  a2600-stella2014 vectrex-vecx)

# load CORE PATH WARMUP -> 0 when playing, 1 on a hang
load() {
  "$S" load "$1" "$2" >/dev/null
  "$S" wait-playing 120 >/dev/null || return 1
  sleep "$3"
  "$S" cmd GET_STATUS | grep -q PLAYING
}

printf 'label\tfirst load\tfps\tauto save\tauto load\n'
for label in "${labels[@]}"; do
  row="$(awk -F'\t' -v l="$label" '$1 == l' "$here/matrix.tsv")"
  [ -z "$row" ] && { printf '%s\tnot in matrix.tsv\n' "$label"; continue; }
  core="$(cut -f2 <<<"$row")"; content="$ROMS/$(cut -f3 <<<"$row")"; warm="$(cut -f4 <<<"$row")"
  if ! load "$core" "$content" "$warm"; then
    printf '%s\tHANG\n' "$label"; "$S" quit >/dev/null; exit 1
  fi
  first="none"
  "$S" log 400 | grep -q 'Auto-loading save state.*succeeded' && first="loaded"
  "$S" log 400 | grep -qi 'Auto-loading save state.*failed' && first="FAILED"
  fps="$("$S" fps 5 | awk '{print $1}')"
  "$S" cmd CLOSE_CONTENT >/dev/null; sleep 8
  save="FAILED"; "$S" log 400 | grep -q 'Auto save state to .* succeeded' && save="saved"
  again="-"
  if [ "$first" = none ]; then
    if ! load "$core" "$content" "$warm"; then
      printf '%s\t%s\t%s\t%s\tHANG\n' "$label" "$first" "$fps" "$save"; "$S" quit >/dev/null; exit 1
    fi
    again="FAILED"; "$S" log 400 | grep -q 'Auto-loading save state.*succeeded' && again="loaded"
    "$S" cmd CLOSE_CONTENT >/dev/null; sleep 8
  fi
  printf '%s\t%s\t%s\t%s\t%s\n' "$label" "$first" "$fps" "$save" "$again"
done
