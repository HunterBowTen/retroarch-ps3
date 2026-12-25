#!/usr/bin/env bash
# Build the local SD application as a sibling SELF, outside RetroArch's GCM context.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
src="$1/app/source"
out="$root/build/crt-toolset"
mkdir -p "$out"
sed -e '/^#include <cell\/cell_video_out.h>/c\
#include "psl1ght.h"
' -e '/^#include <cell\//d; /sys\/sys_time.h/d' -e "s/PS240P001/$2/g" \
    -e 's/Exit to XMB/Return to RetroRSX/g' \
    -e '/^ sysProcessExit(outcome)/i\
 if(!exiting && !outcome && !flow.pending) return_to_retrorsx();
' "$src/main.c" > "$out/main.c"
# Fail if a different local source layout skipped either handoff.
grep -Fq "/dev_hdd0/game/$2/USRDIR/vsh_240p.sprx" "$out/main.c"
grep -Fq 'return_to_retrorsx();' "$out/main.c"
grep -Fq '"Return to RetroRSX"' "$out/main.c"
ppu-gcc -std=gnu11 -mcpu=cell -O2 -Wall -Wextra -Wno-misleading-indentation \
    -I"$PS3DEV/ppu/include" -I"$src" -I"$root/src/crt-toolset" \
    -DRETRORSX_ID="\"$2\"" -DPS3_ENABLE_TIMING_SWITCH=1 "$out/main.c" \
    "$src"/{lv1_patch,sysmgr,switch_flow,ui_layout,sd_default,plugin_lifecycle,gamma,gamma_ipc}.c \
    -L"$PS3DEV/ppu/lib" -lrsx -lgcm_sys -lio -lnp -lsysutil -lnet -lsysmodule -lrt -llv2 -lm -o "$out/crt.elf"
ppu-strip "$out/crt.elf"
sprxlinker "$out/crt.elf"
make_self "$out/crt.elf" "$out/crt.SELF"
