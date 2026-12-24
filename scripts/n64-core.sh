#!/usr/bin/env bash
# EXPERIMENT, not part of a release: builds Salsa64's Nintendo 64 engine as a libretro core and links
# it into RetroRSX. See docs/internal/n64-core-memory.md.
#
#   PS3DEV=... scripts/n64-core.sh SALSA64_SOURCE [SHADERS]
#
# SALSA64_SOURCE is a checkout of https://github.com/ricowp81/Salsa64 (tested with v0.2.16). Needs a tree that
# scripts/build.sh has built RetroArch in (build/src/RetroArch). Result:
# build/n64-core/salsa64_libretro_psl1ght.SELF. With SHADERS, the folder scripts/n64-core-shaders.py
# writes, 3D is drawn by the RSX; without it, in software. REC=0 leaves the recompiler out, with the
# 32 MB of code cache that the program then doesn't take.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
{ [ $# = 1 ] || [ $# = 2 ]; } && [ -f "$1/src/core/n64.h" ] || { sed -n '2,14p' "$0" | cut -c3-; exit 2; }
E="$(cd "$1" && pwd)"
: "${PS3DEV:?set PS3DEV to the PSL1GHT toolchain}"
export PS3DEV PSL1GHT="${PSL1GHT:-$PS3DEV}" PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
RA="$ROOT/build/src/RetroArch" OUT="$ROOT/build/n64-core"
JOBS="${JOBS:-$(( ($(sysctl -n hw.ncpu 2>/dev/null || nproc) + 1) / 2 ))}"
ls "$RA"/griffin/*.o > /dev/null 2>&1 || { echo "run scripts/build.sh first" >&2; exit 1; }
mkdir -p "$OUT/obj"

SHADERS="${2:+$(cd "$2" && pwd)}"

# The processor and the software rasteriser: no SPU code.
# Data stays in few sections, so the core's TOC stays small (docs/internal/toc-limit.md).
export E OUT RA
export FLAGS="-std=gnu11 -O2 -mcpu=cell -mhard-float -mno-relative-jumptables -ffunction-sections -fno-data-sections \
-fno-merge-constants -mno-sum-in-toc -ffp-contract=off -fno-math-errno -D__PSL1GHT__ -D__PS3__ -w \
-I$PSL1GHT/ppu/include -I$PSL1GHT/ppu/include/simdmath -I$E/src -I$E/lib/spukit/include -I$RA/libretro-common/include"
if [ -n "$SHADERS" ]; then
  # The graphics library, with its label 255 moved to 244: RetroArch's RSX driver uses 255.
  mkdir -p "$OUT/rsxkit"
  cp "$E"/lib/rsxkit/src/*.[ch] "$OUT/rsxkit/"
  sed 's/^#define RSXKIT_LABEL_FINISH 255/#define RSXKIT_LABEL_FINISH 244/' "$E/lib/rsxkit/src/internal.h" > "$OUT/rsxkit/internal.h"
  grep -q 'RSXKIT_LABEL_FINISH 244' "$OUT/rsxkit/internal.h"
  # The drawing code with 30 MB shared with the RSX, not 34, to fit RetroArch's buffer: without the room for
  # pictures between two of the game's (never on here), 2 MB for loose textures, not 2.25, and nothing rounded up.
  sed -E -e 's/^(#define CMD_INTERP +).*/\10u/' -e 's/^(#define TEX_BYTES +).*/\1(2u << 20)/' \
    -e 's/^(_Static_assert\(SET_BYTES == \()6656u/\15632u/' -e 's/^(#define SETS_BYTES +).*/\1(SETS * SET_BYTES)/' \
    -e 's/^(#define FB_BYTES +).*/\1(ZUP_OFF + ZUP_BYTES)/' "$E/src/rdp/rdp.c" > "$OUT/rsxkit/rdp_small.c"
  [ "$(diff "$E/src/rdp/rdp.c" "$OUT/rsxkit/rdp_small.c" | grep -c '^>')" = 5 ]
  FLAGS="$FLAGS -DN64_RSX -I$OUT/rsxkit -I$E/lib/rsxkit/include -I$ROOT/src/n64-core"
  OUT_OBJ="$OUT/obj-rsx"
else
  OUT_OBJ="$OUT/obj"
fi
[ "${REC:-1}" = 0 ] || FLAGS="$FLAGS -DN64_REC"
mkdir -p "$OUT_OBJ"
export OUT_OBJ
compile() {
  local o; o="$OUT_OBJ/$(echo "${1#"$E"/src/}" | tr '/' '_').o"
  { [ "$o" -nt "$1" ] && [[ "$1" != *n64-core/* ]]; } || ppu-gcc $FLAGS -c "$1" -o "$o"
  echo "$o" >> "$OUT/objects"
}
export -f compile
: > "$OUT/objects"
{ ls "$E"/src/core/*.c "$E"/src/cpu/*.c "$E"/src/rsp/{gfx,audio,jpeg,lle}/*.c
  printf '%s\n' "$E"/src/rdp/{targets,mask32,vmatch}.c "$E/src/host/raster.c" "$ROOT/src/n64-core/libretro.c"
  [ "${REC:-1}" = 0 ] || printf '%s\n' "$E/src/platform/ps3/rec_cache.c" "$ROOT/src/n64-core/code_cache.c"
  if [ -n "$SHADERS" ]; then
    printf '%s\n' "$E"/src/rdp/{layer8,gfxdump,blackbox}.c "$ROOT"/src/n64-core/{rsxkit,rdp}_core.c
    # Not video.c (in rsxkit_core.c), nor the menu's text and the system font
    printf '%s\n' "$OUT"/rsxkit/{diag,draw3d,dsta,fb,fifo,fpcache,fpgen,fprog,post,sifm,target,wait}.c
  fi
} | xargs -P"$JOBS" -n1 bash -c 'set -e; compile "$0"'
if [ -n "$SHADERS" ]; then
  for f in "$SHADERS"/rsxkit_*.[vf]po; do
    o="$OUT_OBJ/$(basename "$f").o"
    bin2s -a 64 "$f" | ppu-as -o "$o"
    echo "$o" >> "$OUT/objects"
  done
fi
rm -f "$OUT/salsa64.a"
ppu-ar rcs "$OUT/salsa64.a" $(cat "$OUT/objects")

echo "linking RetroArch"
# RetroArch's objects are kept as they are (make's -o), so only the link runs again. The names and IDs
# of a release go into the objects, not into the link.
cp "$OUT/salsa64.a" "$RA/libretro_psl1ght.a"
cd "$RA"
MAKE=make; if command -v gmake > /dev/null; then MAKE=gmake; fi
export PS3_USB_DRIVES="$ROOT/build/out/usb-drives"
info="$($MAKE -s -f Makefile.psl1ght info MACHDEP="-D__PSL1GHT__ -D__PS3__ -mcpu=cell")"
objs="$(echo "$info" | sed -n 's/^OBJ: //p')"
# The code cache for HEN: the end of the text segment, the one place where it lets a program write code.
ld="$(echo "$info" | sed -n 's/^LDFLAGS: //p') -mno-sum-in-toc"
[ "${REC:-1}" = 0 ] || ld="$ld -T $E/mk/rec-cache.ld -T lv2.ld"
parts="$(ls griffin/griffin_part*.o 2>/dev/null | tr '\n' ' ')"
[ -z "$parts" ] || objs="${objs/griffin\/griffin.o/$parts}"
rm -f "$RA/retroarch_psl1ght.elf" "$RA/retroarch_psl1ght.self"
keep=(); for o in $objs; do keep+=(-o "$o"); done
$MAKE -f Makefile.psl1ght "${keep[@]}" MACHDEP="-D__PSL1GHT__ -D__PS3__ -mcpu=cell -mno-sum-in-toc -fno-data-sections -fno-merge-constants" "OBJ=$objs" "LDFLAGS=$ld" > "$OUT/link.log" 2>&1 ||
  { grep -vE '^(CC|CXX|deflated|processing)' "$OUT/link.log" | tail -n 30; exit 1; }
cp "$RA/retroarch_psl1ght.self" "$OUT/salsa64_libretro_psl1ght.SELF"
ls -l "$OUT/salsa64_libretro_psl1ght.SELF"
