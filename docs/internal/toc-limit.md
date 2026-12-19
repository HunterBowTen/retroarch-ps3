# The 64 KiB TOC limit

Linked from [the handover notes](handover-2026-12-17.md).

Research of 18 December 2026. Built and measured in a scratch copy of
`build/src/RetroArch-dummy` (pin `677d663` with patches 0001 to 0015), with build.sh's
flags, PSL1GHT `b457f95` and ps3toolchain nightly-2026-10-11 (GCC 13.2.0, binutils 2.42).
Nothing was run on the PS3. Sizes are `ppu-objdump -h` sizes of `griffin.o`'s `.toc`.

## Short answer

**Applied on 18 December 2026** (build.sh flags and patch 0018): griffin.o's TOC is 15,920 bytes (24.3%) in the full build; RPCS3 runs Snes9x, Genesis Plus GX, DOSBox-SVN and MAME 2003-Plus. Hardware test pending: see the handover notes.

- **Something is off, and it is the toolchain's defaults, not RetroArch.** ps3toolchain's GCC
  always adds `-ffunction-sections -fdata-sections` (its `cpp_os_lv2` spec). With
  `-fdata-sections` every variable sits in a section of its own, so GCC cannot reach several
  variables through one TOC entry (a "section anchor"): each one costs 8 bytes of TOC. And
  `-fno-merge-constants`, which would let the strings share anchors too, is silently undone by
  a `#pragma GCC optimize` in `sinc_resampler.c`, which griffin includes.
- **The fix is three build changes:** add `-fno-data-sections -fno-merge-constants` to
  `MACHDEP`, build `sinc_resampler.c` as an object of its own (as patch 0011 does for the TLS
  code), and link with `-Wl,--no-toc-sort`.
- **Measured:** `griffin.o`'s TOC goes from 63,080 bytes (96.3% of 64 KiB) to about 15,900
  bytes (24%). The whole dummy RetroArch then needs one TOC group of 21,384 bytes instead of two
  (68,264 bytes). It links and makes a SELF. Code grows 1.1% (one extra add per string or
  variable address).
- **`-Wl,--no-toc-sort` fixes the full FBNeo link** that fails today: binutils' TOC sort leaves
  one object 8 bytes past its TOC group's 64 KiB window. With the flag it links with 17 TOC
  groups. ScummVM failed the same way; not retested (no built library is left).
- **`-mcmodel=medium` (the real fix on Linux) does not exist for this target:** GCC rejects
  the option. `-mminimal-toc` fails on griffin (the assembler reports out-of-range offsets).
- **Splitting griffin into two objects also works** (46,192 + 19,184 bytes, links with two TOC
  groups). Keep it as the next step if RetroArch ever grows past the flags' headroom.
- **Upstream RetroArch's newest code** (1,615 commits past the pin) has 66,936 bytes of TOC
  (102%) and cannot link. With `-fno-data-sections` alone: 52,536 bytes (80%). The pragma fix
  brings it to 16,400 bytes (25%) (see [Upstream](#upstream-retroarch-newer-than-the-pin)).
- **PKG Manager never meets the limit** because it builds about 285 small objects with
  `-mminimal-toc`, links with `--no-multi-toc`, and uses PS3DK, whose pointers are 32-bit. Its
  whole program uses 4,900 bytes of TOC.

## Results

`griffin.o` of the dummy build (no core), `-O3 -g -mcpu=cell -mno-sum-in-toc` unless the row
says otherwise. "Links" means the dummy SELF was linked from it.

| Variant | `.toc` bytes | Of 64 KiB | Links | Notes |
| --- | --- | --- | --- | --- |
| Today's build (base) | 63,080 | 96.3% | yes | Whole program: 2 TOC groups, 78 TOC-switching stubs |
| GCC default (`-msum-in-toc`) | 69,056 | 105.4% | no | Why build.sh adds `-mno-sum-in-toc` |
| `-mcmodel=medium` or `large` | - | - | no | "unrecognized command-line option" |
| `-mminimal-toc` | - | - | no | Assembler: "operand out of range (0x8098 ...)" |
| `-mno-fp-in-toc` | 63,080 | 96.3% | - | No change: GCC 13 keeps FP constants in `.rodata.cst*` |
| No `-g` | 63,080 | 96.3% | - | No change |
| `-O2` | 59,336 | 90.5% | - | -3,744 |
| `-Os` | - | - | - | GCC crash: `rs6000_savres_routine_name` in `archive_file_zlib.c` |
| `-fno-tree-vectorize` | 61,440 | 93.8% | - | -1,640: vector constants of auto-vectorized loops |
| `-fno-ipa-cp-clone` | 62,960 | 96.1% | - | -120 |
| `-fno-section-anchors` | 63,560 | 97.0% | - | +480: anchors barely work today |
| `-fno-merge-constants` | 63,080 | 96.3% | - | No change: undone by the pragma |
| **`-fno-data-sections`** | 49,888 | 76.1% | - | -13,192 |
| `-fno-data-sections -fno-tree-vectorize` | 48,264 | 73.6% | - | |
| `-fno-data-sections -fno-merge-constants` | 49,888 | 76.1% | - | Same as without: the pragma |
| Same, `sinc_resampler.c`'s pragma switched off | 49,800 | 76.0% | - | `-fno-merge-constants` left out |
| **`-fno-data-sections -fno-merge-constants`, pragma switched off** | 15,904 | 24.3% | yes | Whole program: 1 TOC group, 21,088 bytes |
| Same, `sinc_resampler.c` moved out of griffin (the proposed fix) | 15,896 | 24.3% | yes | Whole program: 1 TOC group, 21,384 bytes; SELF built | `sinc_resampler.o` on its own: 304 bytes |
| griffin split in two (`griffin_a.c`, `griffin_b.c`) | 46,192 + 19,184 | 70.5% + 29.3% | yes | 2 TOC groups, 959 stubs; code 3% smaller (less inlining) |
| `-UHAVE_CHEEVOS` | 56,224 | 85.8% | - | -6,856 |
| `-UHAVE_COMMAND -UHAVE_NETWORK_CMD` | 60,040 | 91.6% | - | -3,040 |
| `-UHAVE_OVERLAY` | 61,848 | 94.4% | - | -1,232 |
| `-UHAVE_OZONE` | 62,176 | 94.9% | - | -904 |
| `-UHAVE_RGUI` | 62,296 | 95.1% | - | -784 |
| `-UHAVE_7ZIP -UHAVE_CHD -UHAVE_RCHD` | 62,400 | 95.2% | - | -680 |
| Upstream HEAD `cc675ec`, base flags | 66,936 | 102.1% | - | Over the limit |
| Upstream HEAD, `-fno-data-sections` | 52,536 | 80.2% | - | |
| Upstream HEAD, both flags, pragma off | 16,400 | 25.0% | - | |

Linking the full FBNeo core (`fbneo_libretro_psl1ght.a` from `build/`) with the core build's
`griffin.o` (63,080 bytes):

| Link flags | Result |
| --- | --- |
| Today's (none) | Fails: one `R_PPC64_TOC16_DS` in `d_mouser.o` |
| `-Wl,--no-toc-optimize` | Fails the same way |
| `-Wl,--no-multi-toc` | Fails: 10 relocations |
| **`-Wl,--no-toc-sort`** | Links: 17 TOC groups, 1,021,936 bytes of TOC |
| `-Wl,--no-toc-sort,--no-toc-optimize` | Links |

## 1. What is limited

**The TOC.** PS3 programs use the 64-bit PowerPC ELFv1 ABI. Register `r2` points into the
Table of Contents, a table of 8-byte addresses. Code finds a global variable, a string, a
constant or a function's address by loading it from the TOC: `ld r9, off(r2)`. `off` is a
signed 16-bit field (the relocation is `R_PPC64_TOC16_DS`; DS means the low 2 bits must be 0).
`r2` points 32 KiB into the table, so one table can hold 64 KiB, 8,192 entries.

**Code models.** GCC's `-mcmodel=small` is the only one here. On ppc64 Linux the default is
`-mcmodel=medium`: each access is `addis` + `ld` (`R_PPC64_TOC16_HA` and `_LO_DS`), a 32-bit
offset, so the TOC can be 2 GiB and local data needs no TOC entry at all. GCC defines the
`-mcmodel=` option only in the Linux and AIX option files (`rs6000/linux64.opt`,
`aix64.opt`). The `powerpc64-ps3-elf` target does not include them: `ppu-gcc -mcmodel=medium`
fails with "unrecognized command-line option" and `ppu-gcc -Q --help=target` does not list it.
So ps3toolchain does not override a default: the option is not built in. Enabling it would mean
patching the toolchain (the code generation exists in the rs6000 backend and binutils 2.42
handles the relocations, but nobody has tested it for lv2). Out of scope here.

**`-mminimal-toc`.** Each object gets a private table in `.toc1` and puts only one pointer to
it in the real TOC. Every access costs one more load. The private table is still addressed
with 16-bit offsets from its own base, so one object's table is limited the same way. For
`griffin.o` the assembler fails: "operand out of range (0x8098 is not between
0xffffffffffff8000 and 0x7ffc)". It helps programs made of many small objects (PKG Manager), not
one huge object.

**`-mno-sum-in-toc`.** By default GCC makes a TOC entry for each "symbol + offset" it uses
(`&array[3]`). This flag makes it load the symbol's entry and add the offset in code. It saves
5,976 bytes on griffin (69,056 to 63,080). build.sh already uses it.

**Multi-TOC and TOC groups.** The linker (`ld`) can give a program more than one TOC. It walks
the objects' `.toc` sections in link order and starts a new group when the next one would not
fit in the current 64 KiB window. Each group has its own `r2` value. Calls from one group into
another go through a stub that saves `r2`, adds the difference and branches; the caller
restores `r2` afterwards. Calls through function pointers load `r2` from the function
descriptor (`.opd`), so they need nothing. The linker cannot split one object's `.toc` across
groups. So **one object's TOC must fit in 64 KiB**, and that object is `griffin.o`.

Multi-TOC already works on the PS3:

- Today's dummy RetroArch already has two TOC groups (`r2` = `0x755900` and `0x765800` in its
  `.opd`, 68,264 bytes of TOC), because patch 0011 moved the TLS code out of griffin. The
  linker made 78 stubs that switch `r2` (`std r2,40(r1); addis r2,r2,1; addi r2,r2,-256; b`).
- The DOSBox-SVN core of 16 December (`scratchpad/dosbox.elf`) has two groups (110,320 bytes of
  TOC) and runs at 59.9 FPS on the PS3 ([cores.md](../cores.md)).

The `.toc1`, `.opd`, `.got` and `.toc` layout comes from PSL1GHT's `lv2.ld`
(`.got : { *(.got .toc) }`).

## 2. Why griffin.o is so close

`griffin/griffin.c` includes all of RetroArch's C files (2,309 lines of `#include`s) into one
translation unit, so all of RetroArch's TOC entries land in one object. Today's 63,080 bytes
are 7,882 entries:

| What the entry points to | Entries | Bytes | Share |
| --- | --- | --- | --- |
| String literals (`.rodata.<function>.str1.8`) | 3,540 | 28,320 | 45% |
| Function addresses (`.opd`: callbacks, tables of function pointers) | 1,403 | 11,224 | 18% |
| `.bss` variables, one entry each | 889 | 7,112 | 11% |
| Constant pool (`.rodata.cst4/8/16`: float and vector constants) | 708 | 5,664 | 9% |
| `.rodata` tables, one entry each | 648 | 5,184 | 8% |
| Places in `.text` (jump tables and similar) | 558 | 4,464 | 7% |
| `.data` variables | 130 | 1,040 | 2% |
| Symbols defined in other objects | 6 | 48 | 0% |

Strings, `.bss`, `.data` and `.rodata` (about 5,200 entries, 66%) are there only because of
`-fdata-sections` and string merging (section 4).

By the source file that first uses each entry (`ppu-addr2line` on the code that loads it;
inlined helpers count in the header they come from):

| Source | Entries | Bytes |
| --- | --- | --- |
| `menu/` (all: `menu_setting.c` 514, `cbs/` 632, `drivers/` 284) | 1,782 | 14,256 |
| `deps/rcheevos` and `cheevos/` | 768 | 6,144 |
| `gfx/` | 584 | 4,672 |
| `tasks/` | 510 | 4,080 |
| `libretro-common/formats` | 471 | 3,768 |
| `command.c` | 380 | 3,040 |
| `configuration.c` | 370 | 2,960 |
| `runloop.c` | 362 | 2,896 |
| `input/` | 277 | 2,216 |
| `network/netplay` | 261 | 2,088 |
| `audio/` | 211 | 1,688 |

**Our patches' share is small.** The unpatched pin measured 62,944 bytes with the same flags
([feature-research.md](feature-research.md#7-https)), today's tree 63,080: +136 bytes for
patches 0001 to 0015 and the Online Updater flags, with the TLS code moved out by patch 0011.
The size is RetroArch's own.

## 3. Options tried

### a. `-mcmodel=medium` or `large`

Not available: see section 1. `ppu-gcc -mcmodel=small|medium|large` all fail with
"unrecognized command-line option".

### b. `-mminimal-toc`

Fails to assemble griffin (section 1). The earlier GCC 13 notes found the same
(`pkg-manager-ps3/internal_docs/plans/retroarch/00-handover-2026-12-15.md`, 5.1).

### c. RetroArch without griffin

Not built: `Makefile.psl1ght` knows only griffin, and porting `Makefile.common`'s object lists
to PSL1GHT is a large job. Two objects (option d) show the mechanism works. Separate objects
would each have a small TOC; the linker would make several groups and many stubs, and
cross-file inlining would be lost. Not needed once the flags are fixed.

**What failed for ScummVM and full FBNeo.** Reproduced with FBNeo: linking
`fbneo_libretro_psl1ght.a` (945,488 bytes of TOC in 1,174 objects) fails with one
`relocation truncated to fit: R_PPC64_TOC16_DS against '.toc'+188` in `d_mouser.o`. A forced
link (`--noinhibit-exec`) shows why: `d_mouser.o`'s functions use `r2` = `0x385d100`, the group
whose window ends at `0x3865100`. But `d_mouser.o`'s `.toc` runs from `0x3864f78` to
`0x3865108`: its last entry (offset `0x188`) is exactly `0x8000` from `r2`, one past the
range. The linker put the object in a group it does not fit by 8 bytes. Replaying the
grouping rule on the final layout would have started a new group at `d_mouser.o`.

The cause is binutils' TOC sort (on by default; `--no-toc-sort` turns it off). It reorders the
`.got` and `.toc` input sections, and the groups chosen do not match the final layout. With
`-Wl,--no-toc-sort` the same link succeeds with 17 groups. The sort only matters for programs
that mix small and medium code model objects (it puts the small ones first); every object here
is small model, so turning it off costs nothing. `--no-toc-optimize` alone does not help. The
ScummVM log of 16 December shows the same symptom (`scalpel_people.o`, near the end of the first
group); a ScummVM library is no longer in `build/`, so it was not retested.

### d. Splitting griffin

`griffin_a.c` = lines 1 to 1967 of `griffin.c` (everything before the MENU section);
`griffin_b.c` = the preamble (lines 1 to 89) and lines 1968 to the end (menu, dependencies,
SSL, VFS). Both compile without new warnings and link without duplicate symbols: 46,192 and
19,184 bytes. The dummy SELF has two TOC groups and 959 stubs; the code is 280 KB smaller
(less inlining across the halves).

Risks: a `static` variable defined in a header becomes two copies (RetroArch's non-griffin
builds already live with that); calls between the halves cost a stub (the menu and the
runloop, not the per-frame core path). Not needed now; the next step if RetroArch outgrows the
flags.

### e. Trimming features

Measured savings, one at a time: achievements -6,856 bytes, network commands -3,040, overlays
-1,232, Ozone -904, RGUI -784, 7-Zip and CHD -680. Each costs a feature, and together they
free less than `-fno-data-sections` alone. Not recommended for the TOC's sake.

### f. Other flags

- `-O2` saves 3,744 bytes, mostly by not vectorizing loops (`-fno-tree-vectorize` alone
  saves 1,640): each vector constant is a TOC entry. It changes speed; not needed.
- `-Os` crashes GCC 13 (`internal compiler error: in rs6000_savres_routine_name`).
- `-fno-section-anchors` adds 480 bytes: anchors already work a little.
- `-fdata-sections` is already on (the toolchain's spec), so adding it changes nothing.
- `-fno-common` is GCC 13's default already. `-mpointers-to-nested-functions` is on by
  default and is about calls through pointers, not the TOC.

## 4. What is off

1. **ps3toolchain's GCC forces `-ffunction-sections -fdata-sections`.** `ppu-gcc -dumpspecs`:
   `*cpp_os_lv2: -D__lv2ppu__ -ffunction-sections -fdata-sections`, passed to every
   compile before the user's flags (so `-fno-data-sections` on the command line wins). The
   point is dead-code removal with `--gc-sections`, but RetroArch's link does not use
   `--gc-sections`, so it gets only the cost. With each variable and each function's strings in
   sections of their own, section anchors cannot share TOC entries. In a 4-line test file,
   9 TOC entries become 2 with `-fno-data-sections -fno-merge-constants`.
2. **A pragma undoes `-fno-merge-constants`.** `sinc_resampler.c` (included by griffin)
   starts with `#pragma GCC push_options` / `#pragma GCC optimize ("fast-math")`. GCC
   recomputes options at the pragma and turns `-fmerge-constants` back on for the whole
   translation unit; `pop_options` does not restore it (reproduced in a test file). Mergeable
   strings cannot use anchors, so all 3,540 strings keep their own entries. With the pragma
   switched off, the strings go to plain `.rodata` and share anchors: 49,888 to 15,904 bytes.
3. **`-O3` adds 3,744 bytes** over `-O2` (vector constants, clones). Not a mistake, just cost.
4. **Not off:** `-g` changes nothing; nothing is compiled twice (the duplicate `#include`s in
   griffin are in exclusive `#if` branches, and the TLS objects are excluded from griffin by
   `RARCH_TLS_OBJECTS`; the link has no duplicate symbols). GCC 7 had 59,344 bytes at an older
   RetroArch; the growth is mostly RetroArch's.
5. **Why older PS3 builds never hit it:** the Sony SDK and PS3DK use 32-bit pointers, so a TOC
   entry is 4 bytes and the same code needs half the room. PSL1GHT uses 64-bit pointers.

## 5. How PKG Manager avoids it

From `pkg-manager-ps3/Makefile.ps3` (unchanged since its first commit `380c7e0`, 4 December
2026; its git log has no TOC commits and its docs mention no TOC trouble):

- `TOCFLAGS := -mminimal-toc` on every C and C++ object.
- `LDFLAGS := ... -Wl,--gc-sections -Wl,--no-multi-toc`.
- `-O2`, PSL1GHT's `MACHDEP` (`-ffunction-sections -fdata-sections`, useful there because it
  links with `--gc-sections`).
- About 285 objects, one per source file, and PS3DK (GCC 16.1, 32-bit pointers).

Its ELF: `.toc1` (the private tables) 28,976 bytes, `.got` (the real TOC) 4,900 bytes. Every
object needs only one 8-byte entry in the real TOC, so one TOC is enough forever. That suits
many small objects. RetroArch's one big object cannot use it (option b).

## Upstream RetroArch newer than the pin

The reference clone's HEAD (`cc675ec`, 17 December 2026, 1,615 commits after the pin), unpatched,
compiled with our flags minus the TLS and updater defines:

- Base: 66,936 bytes (102.1%), so it cannot link, as reported.
- `-fno-data-sections`: 52,536 bytes (80.2%).
- Both flags with the pragma off: 16,400 bytes (25.0%).

## Recommendation

Make three changes; together they leave griffin at about a quarter of the limit, fix the
multi-group links of large cores, and need no toolchain change:

1. **build.sh line 241:**
   `MACHDEP="MACHDEP=-D__PSL1GHT__ -D__PS3__ -mcpu=cell -mno-sum-in-toc -fno-data-sections -fno-merge-constants"`.
   `-mno-sum-in-toc` stays. `-fno-data-sections` alone already gives 13 KB of room.
2. **A RetroArch patch** (0016), like 0011's TLS split: in `griffin/griffin.c` put
   `#ifndef RARCH_SINC_OBJECT` around
   `#include "../libretro-common/audio/resampler/drivers/sinc_resampler.c"`, and in
   `Makefile.psl1ght` add `-DRARCH_SINC_OBJECT` and
   `libretro-common/audio/resampler/drivers/sinc_resampler.o` to `OBJ`. The sinc resampler
   (the PS3's default) keeps `-ffast-math`, and the pragma no longer reaches griffin. Measured:
   15,896 bytes in `griffin.o`, plus 304 bytes in `sinc_resampler.o`.
3. **Link with `-Wl,--no-toc-sort`**: in `Makefile.psl1ght`'s `LDFLAGS` (it is
   `$(MACHDEP)` today), so it applies to every core SELF. This is what lets full FBNeo link,
   and likely ScummVM.

The headroom (about 49 KB, 6,000 entries) covers HTTPS in griffin, CRT shaders, the updater,
and upstream RetroArch's growth. Splitting griffin (option d) is the next step if it is ever
needed.

**Risks.** `-fno-data-sections` changes where variables sit in memory (an out-of-bounds bug
could hit a different neighbour); `-fno-merge-constants` stops the linker from merging
identical strings across objects (griffin is one object, so little is lost; `.rodata` grew
4,781 bytes). Accessing a string or variable through an anchor costs one `addi` more: code
grew 92 KB (1.1%). None of this has run on hardware.

**How to check it on the PS3:**

1. Build with the three changes. Check the numbers:
   `ppu-objdump -h build/src/RetroArch/griffin/griffin.o | rg '\.toc'` (about `0x3e00`), and
   count the TOC groups of a SELF's ELF by reading the second word of each `.opd` entry (a
   short Python script; one value for the dummy and small cores).
2. On the PS3, with the new package: boot to the XMB menu; open Settings, Main Menu
   submenus, and the Online Updater (strings, callbacks); load a game with the default sinc
   resampler and listen for clean audio for a minute (`sinc_resampler.o`); play a game on a
   large core with several TOC groups (DOSBox-SVN, MAME 2003-Plus) for a few minutes (the stubs
   between groups); save and load a state; quit to the XMB.
3. Then enable full FBNeo (`cores.txt`) and run one game; then retry ScummVM.
4. Compare the FPS numbers in [cores.md](../cores.md) for two or three cores: they should not
   move (the core code is unchanged; only RetroArch's own code differs).

## Evidence

Scratch files (not kept in the repository) are in
`/private/tmp/claude-501/s/120173834849/scratchpad/toc-lab/`: `v.sh` (compiles a griffin
variant and prints its TOC), `an.py` (classifies TOC entries and attributes them to source
files), `groups.py` (replays the linker's grouping on a map), `opdtoc.py` (lists the `r2`
values in an ELF's `.opd`), the objects in `out/`, the link logs, and the maps.
