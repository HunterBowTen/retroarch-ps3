#!/usr/bin/env bash
# EXPERIMENT, not part of a release: builds NotDC's Dreamcast engine as a libretro core and links it into
# RetroRSX. See docs/internal/dreamcast-core-next.md.
#
#   PS3DEV=... scripts/dreamcast-core.sh NOTDC_SOURCE
#
# NOTDC_SOURCE is a checkout of https://github.com/Mayo1970/NotDC-PS3 at v0.8.3; it is copied, not changed. Needs a
# tree that scripts/build.sh has built RetroArch in (build/src/RetroArch).
# Result: build/dreamcast-core/notdc_libretro_psl1ght.SELF.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ $# = 1 ] && [ -f "$1/ps3/ps3_rend.cpp" ] || { sed -n '2,10p' "$0" | cut -c3-; exit 2; }
N="$(cd "$1" && pwd)"
: "${PS3DEV:?set PS3DEV to the PSL1GHT toolchain}"
export PS3DEV PSL1GHT="${PSL1GHT:-$PS3DEV}" PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
RA="$ROOT/build/src/RetroArch" OUT="$ROOT/build/dreamcast-core" C="$ROOT/src/dreamcast-core"
JOBS="${JOBS:-$(( ($(sysctl -n hw.ncpu 2>/dev/null || nproc) + 1) / 2 ))}"
MAKE=make; if command -v gmake > /dev/null; then MAKE=gmake; fi
ls "$RA"/griffin/*.o > /dev/null 2>&1 || { echo "run scripts/build.sh first" >&2; exit 1; }
mkdir -p "$OUT/src"

# -c, and times kept: only what changed is compiled again.
rsync -rtc --exclude build --exclude .git "$N/" "$OUT/src.new/"
python3 - "$OUT/src.new" <<'PY'
import pathlib, sys
root = pathlib.Path(sys.argv[1])
def change(name, *pairs):
    path = root / name
    text = path.read_text(errors="surrogateescape")
    for old, new, count in pairs:
        if text.count(old) != count:
            sys.exit(f"{name}: expected {count} of {old!r}, found {text.count(old)}")
        text = text.replace(old, new)
    path.write_text(text, errors="surrogateescape")
# The BIOS lies in the folder itself, not in data/ below it.
# An .elf needs no BIOS. The first reset clears the memory that an .elf was just loaded into, and a later one shall start it again.
change("nullDC.cpp", ('_T("data/dc_', '_T("dc_', 2),
       ('if (!fr)\n', 'const char *dot = strrchr(selectedFilePath, \'.\');\n\tif (!fr && !(dot && !strcasecmp(dot, ".elf")))\n', 1),
       ('\tfclose(fr);\n\tprintf("[nullDC] BIOS found OK', '\tif (fr) fclose(fr);\n\tprintf("[nullDC] BIOS found OK', 1),
       ('extern "C" void dc_elf_pre_run_hook()', 'extern char selectedFilePath[512];\nextern "C" void dc_elf_pre_run_hook()', 1),
       ('elf_apply_entry(g_elf_entry);\n\t\tg_elf_pending = false;', 'if (elf_load(selectedFilePath, &g_elf_entry))\n\t\t\telf_apply_entry(g_elf_entry);', 1))
change("dc/dc.cpp", ('GetEmuPath("data/")', 'GetEmuPath("")', 1))
change("dc/mem/sh4_mem.cpp", ('GetEmuPath("data/")', 'GetEmuPath("")', 1))
# The Mac's SPU compiler crashes on __builtin_parity.
change("plugs/caiqueAICA/aica_model.cpp",
       ('static inline uint32_t lfsr_jump(', 'static inline uint32_t parity(uint32_t v) { v ^= v >> 16; v ^= v >> 8; v ^= v >> 4; return 0x6996u >> (v & 15) & 1; }\nstatic inline uint32_t lfsr_jump(', 1),
       ('(uint32_t)__builtin_parity(', 'parity(', 1))
# Memory cards in the frontend's saves folder.
change("dc/maple/maple_devs.cpp",
       ('#ifndef VMU_DIR\n', 'extern "C" const char *dc_vmu_dir(void);\n#ifndef VMU_DIR\n', 1),
       ('mkdir(VMU_DIR, 0777);', '', 1),
       ('char path[96];', 'char path[320];', 1),
       ('VMU_DIR "/%s", name', '"%s/%s", dc_vmu_dir(), name', 1))
# The frontend may use the RSX only while the drawing thread rests.
change("ps3/ps3_rend.cpp", ('double spg_NextVblankTime();', 'void dc_core_wait_drawn(void) { rth_wait_idle(); }\ndouble spg_NextVblankTime();', 1))
# A second game in the same run: the recompiler has the address of the console's memory in its code.
change("dc/mem/_vmem.cpp", ('    ps3_dc_mem = (u8*)memalign(65536, total + 4096);',
                            '    if (!ps3_dc_mem)\n        ps3_dc_mem = (u8*)memalign(65536, total + 4096);', 1))
PY
if [ -n "${DC_PATCH:-}" ]; then patch -s -p1 -d "$OUT/src.new" < "$DC_PATCH"; fi  # a change to try out
rsync -rc --delete "$OUT/src.new/" "$OUT/src/"

cat > "$OUT/core.mk" <<'MK'
# Goes round NotDC's Makefile: its rules and sources, without the files that src/dreamcast-core replaces.
include Makefile
LEFT_OUT := ps3/ps3_main ps3/ps3_menu ps3/ps3_ui ps3/ps3_ui_assets ps3/ps3_shot ps3/ps3_video ps3/ps3_audio ps3/ps3_input
CORE_OBJS := $(filter-out $(patsubst %,$(BUILD)/%.o,$(LEFT_OUT)),$(OBJS)) \
             $(patsubst %,$(BUILD)/core/%.o,libretro video_core audio_core input_core inflate)
CORE_INC := -I$(CORE) -Idc -I$(RA)/libretro-common/include
CFLAGS += -I$(CORE)
$(BUILD)/core/%.o: $(CORE)/%.cpp $(CORE)/core.h
	@mkdir -p $(dir $@)
	@echo "CXX $<"
	@$(CXX) $(CXXFLAGS) $(CORE_INC) -c $< -o $@
$(BUILD)/core/%.o: $(CORE)/%.c $(CORE)/core.h
	@mkdir -p $(dir $@)
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(CORE_INC) -c $< -o $@
$(BUILD)/core.a: $(CORE_OBJS)
	@rm -f $@
	@$(PREFIX)ar rcs $@ $^
MK
# Data in few sections, so the core's TOC stays small (docs/internal/toc-limit.md).
F="-fno-data-sections -fno-merge-constants -mno-sum-in-toc"
echo "compiling NotDC"
$MAKE -C "$OUT/src" -f "$OUT/core.mk" -k -j"$JOBS" CORE="$C" RA="$RA" BUILD="$OUT/obj" CC="ppu-gcc $F" CXX="ppu-g++ $F" \
  "$OUT/obj/core.a" > "$OUT/compile.log" 2>&1 || { grep -E "error|Error|\*\*\*" "$OUT/compile.log" | head -40; exit 1; }
# NotDC logs with printf. The frontend's own printf stays as it is.
names=(); for n in printf vprintf puts putchar; do names+=(--redefine-sym "$n=dc_$n" --redefine-sym ".$n=.dc_$n"); done
ppu-objcopy "${names[@]}" "$OUT/obj/core.a" "$OUT/notdc.a"

echo "linking RetroArch"
# As in scripts/n64-core.sh: RetroArch's objects are kept, only the link runs.
cp "$OUT/notdc.a" "$RA/libretro_psl1ght.a"
cd "$RA"
export PS3_USB_DRIVES="$ROOT/build/out/usb-drives"
info="$($MAKE -s -f Makefile.psl1ght info MACHDEP="-D__PSL1GHT__ -D__PS3__ -mcpu=cell")"
objs="$(echo "$info" | sed -n 's/^OBJ: //p')"
parts="$(ls griffin/griffin_part*.o 2>/dev/null | tr '\n' ' ')"
[ -z "$parts" ] || objs="${objs/griffin\/griffin.o/$parts}"
rm -f "$RA/retroarch_psl1ght.elf" "$RA/retroarch_psl1ght.self"
keep=(); for o in $objs; do keep+=(-o "$o"); done
$MAKE -f Makefile.psl1ght "${keep[@]}" MACHDEP="-D__PSL1GHT__ -D__PS3__ -mcpu=cell $F" "OBJ=$objs" \
  "LDFLAGS=$(echo "$info" | sed -n 's/^LDFLAGS: //p') -mno-sum-in-toc -Wl,-Map,$OUT/link.map" > "$OUT/link.log" 2>&1 ||
  { grep -vE '^(CC|CXX|deflated|processing)' "$OUT/link.log" | tail -n 40; exit 1; }
cp "$RA/retroarch_psl1ght.elf" "$OUT/notdc.elf"
cp "$RA/retroarch_psl1ght.self" "$OUT/notdc_libretro_psl1ght.SELF"
ls -l "$OUT/notdc_libretro_psl1ght.SELF"
