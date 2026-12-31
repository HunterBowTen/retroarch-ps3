#!/bin/sh
# Runs in the container of scripts/ps1-rsx-shaders.sh. /shaders: the Cg sources and fpcheck.py (read-only);
# /out: the compiled programs. The variants and their names are those of PSXonPS3's ps3/build.sh, without
# the texture filters and the picture filters, which RetroRSX does not use.
set -eu
S=/shaders; G=/tmp/gen; O=/out
mkdir -p "$G"
fpc() {  # source, name: a fragment program
  cgc -quiet -profile fp40 -o "$G/$2.fp40" "$1"
  python3 "$S/fpcheck.py" "$G/$2.fp40" || { echo "fragment program $2: fpcheck.py refuses it" >&2; exit 1; }
  cgcomp -f "$1" "$O/$2.fpo" > /dev/null
  [ -s "$O/$2.fpo" ] || { echo "$2: not compiled" >&2; exit 1; }
}
vpc() {  # source, name: a vertex program
  cgcomp -v "$1" "$O/$2.vpo" > /dev/null
  [ -s "$O/$2.vpo" ] || { echo "$2: not compiled" >&2; exit 1; }
}
vpc "$S/quad.vcg" quad
cpp -P -DDITHER=0 -DFXAA_FLOAT=0 -DSHARP=0 -DCMAT=0 "$S/blit.fcg" > "$G/blit.fcg"
fpc "$G/blit.fcg" blit
for v in "0 hwr" "1 hwr_fast"; do
  set -- $v
  cpp -P -DFAST=$1 "$S/hwr.vcg" > "$G/$2.vcg"
  vpc "$G/$2.vcg" "$2"
done
# MODE, TWIN (texture window), MCHK (mask check), name; FAST 0: the programs decode VRAM bytes,
# FAST 1: the texture unit does
for F in 0 1; do
  for v in "0 0 0 f0" "1 0 0 f1" "2 0 0 f2" "3 0 0 f3" "4 0 0 f4" "1 1 0 f1w" "2 1 0 f2w" "3 1 0 f3w" \
           "0 0 1 mf0" "1 0 1 mf1" "2 0 1 mf2" "3 0 1 mf3" "4 0 1 mf4" "1 1 1 mf1w" "2 1 1 mf2w" "3 1 1 mf3w" "5 0 0 f5"; do
    set -- $v
    n=$4; [ $F = 1 ] && n=f$4
    cpp -P -DMODE=$1 -DTWIN=$2 -DMCHK=$3 -DFAST=$F "$S/hwr.fcg" > "$G/hwr_$n.fcg"
    fpc "$G/hwr_$n.fcg" "hwr_$n"
  done
done
