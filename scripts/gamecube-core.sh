#!/usr/bin/env bash
# EXPERIMENT for private use: builds HarissaCube's GameCube engine as a libretro core and links it into RetroRSX.
# HarissaCube is GPLv2 only, RetroArch GPLv3: the result must not be passed on. See docs/internal/gamecube-core-next.md.
#
#   PS3DEV=... scripts/gamecube-core.sh HARISSACUBE_SOURCE
#
# HARISSACUBE_SOURCE is a checkout of https://github.com/kernel64/HarissaCube; it is copied, not changed. Needs a tree
# that scripts/build.sh has built RetroArch in (build/src/RetroArch).
# Result: build/gamecube-core/harissacube_libretro_psl1ght.SELF and a private menu overlay in menu/USRDIR.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ $# = 1 ] && [ -f "$1/core/hw/cx_system.cpp" ] || { sed -n '2,10p' "$0" | cut -c3-; exit 2; }
H="$(cd "$1" && pwd)"
: "${PS3DEV:?set PS3DEV to the PSL1GHT toolchain}"
export PS3DEV PSL1GHT="${PSL1GHT:-$PS3DEV}" PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
RA="$ROOT/build/src/RetroArch" OUT="$ROOT/build/gamecube-core" C="$ROOT/src/gamecube-core"
JOBS="${JOBS:-$(( ($(sysctl -n hw.ncpu 2>/dev/null || nproc) + 1) / 2 ))}"
MAKE=make; if command -v gmake > /dev/null; then MAKE=gmake; fi
if [ "${GAMECUBE_STANDALONE:-0}" = 1 ]; then
  OUT="$ROOT/build/gamecube-public"
else
  ls "$RA"/griffin/*.o > /dev/null 2>&1 || { echo "run scripts/build.sh first" >&2; exit 1; }
fi
mkdir -p "$OUT/src"
rsync -rtc --delete "$H/core/" "$OUT/src/core/"
rsync -rtc --delete "$C/" "$OUT/src/libretro/"

# GCC turns "load four bytes, use them as a float" into one float load, which the PS3's processor does not do at an
# address that is not a multiple of four: the program stops there without a word. RPCS3 lets it pass. So the value
# has to go through an integer register, both ways.
python3 - "$OUT/src/core/common/cx_endian.h" <<'PY'
import sys
path = sys.argv[1]
text = open(path).read()
for bits, size in ((32, 4), (64, 8)):
    for old, new in ((f"u{bits} v; memcpy(&v, p, {size});\n", f'u{bits} v; memcpy(&v, p, {size});\n    __asm__("" : "+r"(v));\n'),
                     (f"    memcpy(p, &v, {size});\n", f'    __asm__("" : "+r"(v));\n    memcpy(p, &v, {size});\n')):
        assert text.count(old) == 1, old
        text = text.replace(old, new)
open(path, "w").write(text)
PY

# Display lists that stay in video memory, and the short ways for draws: the engine has them only when a second thread
# draws. The table of lists gets 4,096 entries (1 MB) instead of 16,384.
python3 - "$OUT/src/core/hw/cx_gpu.cpp" <<'PY'
import sys
path = sys.argv[1]
text = open(path).read()
for old, new, times in (("            else\n                parse(s, s->bus.ram + addr, size, 1);\n",
                         "            else if (!(g_cxDlCache && s->gxBackend && s->gxBackend->dlStore && !s->softGpu && !s_dlcCap && dlc_call(s, s->bus.ram + addr, addr, size)))\n                parse(s, s->bus.ram + addr, size, 1);\n", 1),
                        ("op - 0x80 < 0x40 && g->mode == CX_GPU_RENDER", "op - 0x80 < 0x40 && !FEEDS(g)", 1),
                        # With a second thread: it starts after 4 KB of commands, not 16.
                        ("% r->size >= 16384) cx_gpu_ring_publish(s);", "% r->size >= 4096) cx_gpu_ring_publish(s);", 1),
                        ("op == 0x10 && g->mode == CX_GPU_RENDER", "op == 0x10 && !FEEDS(g)", 1),
                        ("DLC_SLOTS = 1u << 14", "DLC_SLOTS = 1u << 12", 1), ("2654435761u) >> 18 : (addr >> 5) * 2654435761u >> 18", "2654435761u) >> 20 : (addr >> 5) * 2654435761u >> 20", 1)):
    assert text.count(old) == times, old
    text = text.replace(old, new)
open(path, "w").write(text)
PY

# With a second thread the engine copies every display list into the ring. With g_cxDlByAddress only the call goes there,
# marked by the lowest bit of the size (sizes are multiples of 32), and the drawing thread reads the list in the game's
# memory, as it does with textures and vertices. A game that writes over a list before the field ends needs the copy.
python3 - "$OUT/src/core/hw/cx_gpu.cpp" <<'PY'
import sys
path = sys.argv[1]
text = open(path).read()
for old, new in (("int g_cxDlSkip;\n", "int g_cxDlSkip;\nint g_cxDlByAddress;\n"),
                 ("            int was = s_dlSkipNow;\n            if (avail < 9 + size) return 0;\n",
                  """            int was = s_dlSkipNow;
            if (g->mode == CX_GPU_RENDER && (p[8] & 1))
            {
                const u8 *list = s->bus.ram + addr;
                if (!(g_cxDlCache && s->gxBackend && s->gxBackend->dlStore && !s->softGpu && !s_dlcCap && dlc_call(s, list, addr, size)))
                    parse(s, list, size, 1);
                return 9;
            }
            if (avail < 9 + size) return 0;
"""),
                 ("            if (g->mode == CX_GPU_FEED)\n            {\n                u64 t1",
                  """            if (g->mode == CX_GPU_FEED && g_cxDlByAddress)
            {
                u8 *d = ring_reserve(s, 9);
                parse(s, s->bus.ram + addr, size, 1);
                if (d)
                {
                    memcpy(d, p, 5);
                    cx_store_be32(d + 5, size | 1);
                    g->ring->wrLocal += 9;
                }
            }
            else if (g->mode == CX_GPU_FEED)
            {
                u64 t1""")):
    assert text.count(old) == 1, old
    text = text.replace(old, new)
open(path, "w").write(text)
PY

# A check for the engine's own developers that asks for an environment variable at every draw.
python3 - "$OUT/src/core/gx/cx_gx_draw.cpp" <<'PY'
import sys
path = sys.argv[1]
text = open(path).read()
old = 'else if (getenv("CX_PIPE_CHECK"))'
assert text.count(old) == 1, old
open(path, "w").write(text.replace(old, "else if (0)"))
PY

# Time the engine's two sound mixers (the "Zelda" and the "AX" programs of the DSP) in the libretro wrapper.
python3 - "$OUT/src/core/hw" <<'PY'
import sys
for name, signature, ours in (("cx_dsp_zelda.cpp", "void cx_zelda_mail(CxSystem *s, u32 mail)", "engine_zelda_mail"),
                              ("cx_dsp_ax.cpp", "void cx_ax_command_list(CxSystem *s, u32 addr, u32 size)", "engine_ax_command_list")):
    path = sys.argv[1] + "/" + name
    text = open(path).read()
    if text.count(signature) != 1:
        sys.exit("unexpected HarissaCube DSP handler in " + name)
    theirs = signature.split("(")[0].split()[-1]
    open(path, "w").write(text.replace(signature, signature.replace(theirs, ours)))
PY

# Fastmem (libretro/ps3_window.cpp): the game's memory in a window of addresses, with the PS3's page faults.
# 1. The window's three calls are ours. 2. The PS3 repeats the instruction that stopped and can't be sent back to the
# start of the sequence as the Xbox 360 is, so that instruction becomes a branch to the slow way too; what ran before
# it is the same on both. 3. A disc read into the window goes through a buffer of the program's own, so that the
# system's file and drive calls never write into that region themselves.
python3 - "$OUT/src/core" <<'PY'
import sys
from pathlib import Path
core = Path(sys.argv[1])
for name, old, new in (
    ("common/cx_mem.cpp",
     "u8 *cx_window_reserve(size_t, u32 *pageKb)\n{\n    *pageKb = 0;\n    return 0;\n}\nint cx_window_commit(u8 *, size_t) { return -1; }\nvoid cx_window_free(u8 *, size_t) {}\n",
     "#if !defined(__PS3__)\nu8 *cx_window_reserve(size_t, u32 *pageKb)\n{\n    *pageKb = 0;\n    return 0;\n}\nint cx_window_commit(u8 *, size_t) { return -1; }\nvoid cx_window_free(u8 *, size_t) {}\n#endif\n"),
    ("jit/cx_jit.cpp",
     "    *at = 0x48000000u | ((u32)((j->fmTab[4 * lo + 2] - j->fmTab[4 * lo]) * 4) & 0x03FFFFFCu);\n",
     "    *at = 0x48000000u | ((u32)((j->fmTab[4 * lo + 2] - j->fmTab[4 * lo]) * 4) & 0x03FFFFFCu);\n"
     "    if (off != j->fmTab[4 * lo])\n    {\n        u32 *here = (u32 *)j->mem + off;\n"
     "        *here = 0x48000000u | ((u32)((j->fmTab[4 * lo + 2] - off) * 4) & 0x03FFFFFCu);\n"
     "        if (j->flushIcache) j->flushIcache(here, 4);\n    }\n"),
    ("disc/cx_disc.cpp",
     "    if (offset > d->size || len > d->size - offset) return -1;\n    if (s_discDepth++)",
     "    if (offset > d->size || len > d->size - offset) return -1;\n"
     "    {\n        extern u8 *g_cxWindow;\n        extern u32 g_cxWindowSize;\n"
     "        if (g_cxWindow && (u8 *)out >= g_cxWindow && (u8 *)out < g_cxWindow + g_cxWindowSize)\n        {\n"
     "            static u8 bounce[256 << 10];\n            while (len)\n            {\n"
     "                u32 n = len < sizeof(bounce) ? len : (u32)sizeof(bounce);\n"
     "                r = cx_disc_read(d, offset, bounce, n);\n                if (r) return r;\n"
     "                memcpy(out, bounce, n);\n                out = (u8 *)out + n;\n                offset += n;\n                len -= n;\n"
     "            }\n            return 0;\n        }\n    }\n    if (s_discDepth++)"),
):
    path = core / name
    text = path.read_text()
    assert text.count(old) == 1, name
    path.write_text(text.replace(old, new))
PY

if [ "${GAMECUBE_STANDALONE:-0}" != 1 ]; then
# Use the checkout's replacement IPL fonts if system/gc lacks either file.
# Keep the original font notice with the private build.
cp "$H/data/sys/font-licenses.txt" "$OUT/"
python3 - "$H/data/sys" "$OUT/src/core/hw/cx_system.cpp" <<'PY'
from pathlib import Path
import sys
fonts, path = map(Path, sys.argv[1:])
text = path.read_text()
old = '''        f = fopen(path, "rb");
        if (!f) continue;'''
if text.count(old) != 1 or 'fonts[2] = { { "font_japanese.bin"' not in text:
    sys.exit("unexpected HarissaCube IPL font loader")
with path.with_name("gc_fonts.inc").open("w") as out:
    for name in ("japanese", "western"):
        data = (fonts / f"font_{name}.bin").read_bytes()
        if not data:
            sys.exit(f"empty {name} font")
        print(f"static const u8 {name}[] = {{", file=out)
        for start in range(0, len(data), 32):
            print(",".join(map(str, data[start:start+32])) + ",", file=out)
        print("};", file=out)
path.write_text(text.replace(old, '''        f = fopen(path, "rb");
        if (!f)
        {
#include "gc_fonts.inc"
            const bool jp = !strcmp(fonts[i].name, "font_japanese.bin");
            const size_t bytes = jp ? sizeof japanese : sizeof western;
            if (bytes > fonts[i].max) continue;
            memcpy(s->exi.rom + fonts[i].offset, jp ? japanese : western, bytes);
            CX_INFO("[boot] using built-in %s", fonts[i].name);
            loaded++;
            continue;
        }'''))
PY

fi

cat > "$OUT/core.mk" <<'MK'
# Left out: what needs zlib or zstd (zip, png, and the disc formats gcz, rvz and wia).
LEFT_OUT := core/file/cx_zip.cpp core/common/cx_png.cpp core/disc/cx_gcz.cpp core/disc/cx_rvz.cpp core/disc/cx_wia_codecs.cpp
SRC := $(filter-out $(LEFT_OUT),$(wildcard core/*/*.cpp)) $(wildcard libretro/*.cpp)
OBJS := $(patsubst %.cpp,$(BUILD)/%.o,$(SRC))
$(BUILD)/core.a: $(OBJS)
	@rm -f $@
	@ppu-ar rcs $@ $^
$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo "CXX $<"
	@$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@
-include $(OBJS:.o=.d)
MK
# Data in few sections, so the core's TOC stays small (docs/internal/toc-limit.md).
F="-fno-data-sections -fno-merge-constants -mno-sum-in-toc"
echo "compiling HarissaCube"
$MAKE -C "$OUT/src" -f "$OUT/core.mk" -k -j"$JOBS" BUILD="$OUT/obj" \
  CXX="ppu-g++ $F" CXXFLAGS="-O2 -mcpu=cell -fno-strict-aliasing -fno-exceptions -fno-rtti -fwrapv -ffp-contract=off -w -D__PSL1GHT__ -D__PS3__ -Ilibretro/ps3 -include libretro/ps3/fenv.h -Icore -I$RA/libretro-common/include -I$PSL1GHT/ppu/include" \
  "$OUT/obj/core.a" > "$OUT/compile.log" 2>&1 || { grep -E "error|Error|\*\*\*" "$OUT/compile.log" | head -40; exit 1; }

if [ "${GAMECUBE_STANDALONE:-0}" = 1 ]; then
  echo "linking standalone HarissaCube"
  # The NTFS and exFAT library of src/usb-drives (libntfs_ext is GPLv2 or later, FatFs BSD-style), which
  # scripts/build.sh makes: USB_DRIVES names another copy.
  drives="${USB_DRIVES:-$ROOT/build/out/usb-drives}"
  [ -f "$drives/libps3usbdrives.a" ] || { echo "no $drives/libps3usbdrives.a: run scripts/build.sh first"; exit 1; }
  ppu-g++ -I"$PSL1GHT/ppu/include" -L"$PSL1GHT/ppu/lib" -O2 -Wall -mcpu=cell $F -Wl,--no-toc-sort -I"$RA/libretro-common/include" \
    -I"$drives/include" "$ROOT/src/gamecube-player/main.cpp" "$OUT/obj/core.a" "$drives/libps3usbdrives.a" -o "$OUT/player.elf" \
    -lnp -lrt -laudio -lrsx -lgcm_sys -lio -lsysutil -lsysmodule -lm -llv2 -lsysfs
  ppu-strip "$OUT/player.elf" -o "$OUT/stripped.elf"
  sprxlinker "$OUT/stripped.elf"
  make_self "$OUT/stripped.elf" "$OUT/external_harissacube_libretro_psl1ght.SELF"
  exit 0
fi

echo "linking RetroArch"
# As in scripts/n64-core.sh: RetroArch's objects are kept, only the link runs.
cd "$RA"
export PS3_USB_DRIVES="$ROOT/build/out/usb-drives"
info="$($MAKE -s -f Makefile.psl1ght info MACHDEP="-D__PSL1GHT__ -D__PS3__ -mcpu=cell")"
objs="$(echo "$info" | sed -n 's/^OBJ: //p')"
parts="$(ls griffin/griffin_part*.o 2>/dev/null | tr '\n' ' ')"
[ -z "$parts" ] || objs="${objs/griffin\/griffin.o/$parts}"
libs="$(echo "$info" | sed -n 's/^LIBS: //p')"
[[ "$libs" = *-lretro_psl1ght* ]] || { echo "RetroArch core library missing"; exit 1; }
keep=(); for o in $objs; do keep+=(-o "$o"); done
$MAKE -f Makefile.psl1ght "${keep[@]}" -W "$OUT/obj/core.a" MACHDEP="-D__PSL1GHT__ -D__PS3__ -mcpu=cell $F" \
  "OBJ=$objs $OUT/obj/core.a" "LIBS=${libs/-lretro_psl1ght/}" "BUILDDIR=$OUT/stripped" \
  "ELF_TARGET=$OUT/harissacube.elf" "SELF_TARGET=$OUT/harissacube.self" \
  "LDFLAGS=$(echo "$info" | sed -n 's/^LDFLAGS: //p') -mno-sum-in-toc -Wl,-Map,$OUT/link.map" > "$OUT/link.log" 2>&1 ||
  { grep -vE '^(CC|CXX|deflated|processing)' "$OUT/link.log" | tail -n 40; exit 1; }
cp "$OUT/harissacube.self" "$OUT/harissacube_libretro_psl1ght.SELF"
python3 -I "$ROOT/scripts/ps3-test/gamecube.py" stage
ls -l "$OUT/harissacube_libretro_psl1ght.SELF"
