# Patches and upstream work

We plan to submit reusable fixes upstream. Once a pinned revision includes
a fix, drop the corresponding patch and rerun its hardware test. Package
defaults can stay local.

## Local patches

| Patch | Purpose | Status |
| --- | --- | --- |
| [0001](../patches/retroarch/0001-libco-ps3-keep-toc.patch) | Preserve libco TOC | Upstream candidate |
| [0002](../patches/retroarch/0002-ps3-psl1ght-content-argv.patch) | Pass launch arguments | Upstream candidate |
| [0003](../patches/retroarch/0003-salamander-skip-missing-core.patch) | Recover from a missing core | Upstream candidate |
| [0004](../patches/retroarch/0004-ps3-overridable-title-dirs.patch) | Configure install and user paths | Upstream candidate |
| [0005](../patches/retroarch/0005-ps3-firmware-prompt-off.patch) | Disable the firmware prompt | Local default |
| [0006](../patches/retroarch/0006-static-load-content-command.patch) | Switch cores on network load | Upstream candidate |
| [0007](../patches/retroarch/0007-rsx-no-software-framebuffer-lend.patch) | Avoid lending RSX memory | Local workaround |
| [0008](../patches/retroarch/0008-ps3-seed-default-core-overrides.patch) | Seed missing core overrides | Shipped behavior |
| [0009](../patches/retroarch/0009-ps3-menu-ok-on-enter-button.patch) | Follow PS3 button layout | Upstream candidate |

The firmware prompt is off by default because OK didn’t resume loading in RPCS3.
Cores may still show their own missing-file messages.

### Fixes from hardware testing

- **No lent video memory:** the RSX driver no longer lends cores its frame
  texture. It is in uncached graphics memory, where the PPU’s `dcbz` instruction
  (used by `memset` and `memcpy`) faults, so PrBoom froze the console at a level
  start. RPCS3 doesn’t emulate that fault. A proper upstream fix would lend cached
  memory instead.
- **Gamepad layout:** the PS3 menu now follows the console’s confirm button by default.
  Existing configurations can override this with `menu_swap_ok_cancel_buttons`. The pad driver
  already puts the console’s confirm button (Cross, or Circle on Japanese consoles) on
  OK, and RetroArch’s default swap turned it back, so Cross went back and Circle
  confirmed. Upstream candidate.
- **Shipped per-core defaults:** on start, RetroArch copies any file in
  `USRDIR/defaults/config` the user doesn’t have to their config folder. RetroRSX
  uses it to turn threaded video on for Beetle VB, PUAE and vitaQuake 2. The files
  are in [defaults/config](../defaults/config).

### Core fixes

- DOSBox-SVN: libco fix, and 5,000 fixed CPU cycles by default on the PS3 (the
  default 10,000 ran at half speed).
- PCSX-ReARMed: PSL1GHT `MAXPATHLEN` fix, interpreter fallback when the dynarec
  can’t start, and two dynarec (lightrec) fixes for the PS3’s 64-bit PowerPC
  calling convention. The 240p Test Suite reached 59.9 FPS on Cobra, up from
  about 20 FPS with the interpreter. See the [lightrec diagnosis](internal/ps1-dynarec.md).
- ECWolf: big-endian build flag.
- vitaQuake 2: shrink each memory hunk to what it uses, so the game doesn’t run out
  of memory, and render at 320×240 by default on the PS3 (17 FPS at 960×544).
- blueMSX: fall back to the free C-BIOS when the MSX system ROM is missing. Its info
  file marks that ROM optional.
- Build fixes in [each core’s patch folder](../patches/cores/).

[system-files.txt](../system-files.txt) lists the free system files the package
includes for each core, such as blueMSX’s database and C-BIOS machines.

## Known issues

After a failed network load, restart RetroRSX before sending another
`LOAD_CONTENT` or `LOAD_CORE`. Menu loads still work. Keyboard input also
needs testing because of the loop errors below.

## Planned work

1. **Keyboard input:** fix the two inner loops in `input/drivers/ps3_input.c`,
   which increment `i` instead of `k` and count ports instead of key codes.
2. **Random numbers:** use the PS3 hardware generator (`sysGetRandomNumber`) in
   `libretro-common/crypto/kdf.c`.
3. **HTTPS:** enable RetroArch’s built-in TLS client for the PS3 build.
4. **Core downloader:** enable it for the PS3 build.
5. **GCC 13 build flag:** add `-mno-sum-in-toc` to `Makefile.psl1ght` to avoid
   `griffin.o` TOC overflow. The build script currently passes it to Make.
6. **Download URL:** set the PS3 build’s default core download address.
7. **Network commands** — Recover after failed loads without restarting.

## Core patch index

- **FBNeo** — [0001-psl1ght-keep-zlib-byte](../patches/cores/FBNeo/0001-psl1ght-keep-zlib-byte.patch), [0002-ps3-code-cache-malloc](../patches/cores/FBNeo/0002-ps3-code-cache-malloc.patch)
- **Gearboy** — [0001-ps3-unhide-snprintf](../patches/cores/Gearboy/0001-ps3-unhide-snprintf.patch)
- **Gearsystem** — [0001-ps3-unhide-snprintf-miniz-stdio](../patches/cores/Gearsystem/0001-ps3-unhide-snprintf-miniz-stdio.patch)
- **Mu** — [0001-psl1ght-no-fs-external](../patches/cores/Mu/0001-psl1ght-no-fs-external.patch)
- **blueMSX-libretro** — [0001-cbios-when-system-rom-missing](../patches/cores/blueMSX-libretro/0001-cbios-when-system-rom-missing.patch)
- **cannonball** — [0001-ps3-std-log-cxx-only](../patches/cores/cannonball/0001-ps3-std-log-cxx-only.patch)
- **dosbox-svn** — [0001-psl1ght-target](../patches/cores/dosbox-svn/0001-psl1ght-target.patch), [0002-include-string-h](../patches/cores/dosbox-svn/0002-include-string-h.patch), [0003-psl1ght-missing-libc](../patches/cores/dosbox-svn/0003-psl1ght-missing-libc.patch), [0004-libco-keep-entry-toc](../patches/cores/dosbox-svn/0004-libco-keep-entry-toc.patch), [0005-psl1ght-5000-cycles](../patches/cores/dosbox-svn/0005-psl1ght-5000-cycles.patch)
- **ecwolf** — [0001-psl1ght-big-endian](../patches/cores/ecwolf/0001-psl1ght-big-endian.patch)
- **fbalpha2012_neogeo** — [0001-burner-include-stdio](../patches/cores/fbalpha2012_neogeo/0001-burner-include-stdio.patch)
- **fuse-libretro** — [0001-psl1ght-include-path](../patches/cores/fuse-libretro/0001-psl1ght-include-path.patch)
- **libretro-crocods** — [0001-psl1ght-include-path](../patches/cores/libretro-crocods/0001-psl1ght-include-path.patch)
- **libretro-uae** — [0001-ps3-semaphores](../patches/cores/libretro-uae/0001-ps3-semaphores.patch), [0002-psl1ght-no-dlopen](../patches/cores/libretro-uae/0002-psl1ght-no-dlopen.patch), [0003-psl1ght-skip-sony-time-headers](../patches/cores/libretro-uae/0003-psl1ght-skip-sony-time-headers.patch), [0004-psl1ght-pthreads](../patches/cores/libretro-uae/0004-psl1ght-pthreads.patch), [0005-psl1ght-include-path](../patches/cores/libretro-uae/0005-psl1ght-include-path.patch)
- **mame2003-libretro** — [0001-declare-strcasecmp](../patches/cores/mame2003-libretro/0001-declare-strcasecmp.patch)
- **mame2003-plus-libretro** — [0001-declare-strcasecmp](../patches/cores/mame2003-plus-libretro/0001-declare-strcasecmp.patch)
- **mrboom-libretro** — [0001-psl1ght-build-ibxm](../patches/cores/mrboom-libretro/0001-psl1ght-build-ibxm.patch)
- **neocd_libretro** — [0001-psl1ght-own-stol](../patches/cores/neocd_libretro/0001-psl1ght-own-stol.patch), [0002-psl1ght-unhide-vsnprintf](../patches/cores/neocd_libretro/0002-psl1ght-unhide-vsnprintf.patch)
- **nestopia** — [0001-ps3-stdint-limits](../patches/cores/nestopia/0001-ps3-stdint-limits.patch)
- **pcsx_rearmed** — [0001-dynarec-init-fallback](../patches/cores/pcsx_rearmed/0001-dynarec-init-fallback.patch), [0002-psl1ght-maxpathlen](../patches/cores/pcsx_rearmed/0002-psl1ght-maxpathlen.patch), [0003-lightrec-elfv1-function-descriptors](../patches/cores/pcsx_rearmed/0003-lightrec-elfv1-function-descriptors.patch)
- **picodrive** — [0001-ps3-optional-ps3mapi](../patches/cores/picodrive/0001-ps3-optional-ps3mapi.patch)
- **scummvm** — [0001-ps3-fix-build](../patches/cores/scummvm/0001-ps3-fix-build.patch)
- **stella** — [0001-psl1ght-set-cc](../patches/cores/stella/0001-psl1ght-set-cc.patch)
- **theodore** — [0001-static-build-m3u-file](../patches/cores/theodore/0001-static-build-m3u-file.patch)
- **vice-libretro** — [0001-ps3-need-strcasestr](../patches/cores/vice-libretro/0001-ps3-need-strcasestr.patch), [0002-ps3-headers-before-macros](../patches/cores/vice-libretro/0002-ps3-headers-before-macros.patch), [0003-ps3-include-math-from-c](../patches/cores/vice-libretro/0003-ps3-include-math-from-c.patch), [0004-ps3-pthread-types-sony-only](../patches/cores/vice-libretro/0004-ps3-pthread-types-sony-only.patch), [0005-psl1ght-archive-like-ps3](../patches/cores/vice-libretro/0005-psl1ght-archive-like-ps3.patch), [0006-psl1ght-skip-sony-time-headers](../patches/cores/vice-libretro/0006-psl1ght-skip-sony-time-headers.patch), [0007-psl1ght-include-path](../patches/cores/vice-libretro/0007-psl1ght-include-path.patch)
- **vitaquake2** — [0001-psl1ght-shrink-hunks](../patches/cores/vitaquake2/0001-psl1ght-shrink-hunks.patch), [0002-psl1ght-320x240-default](../patches/cores/vitaquake2/0002-psl1ght-320x240-default.patch)
- [Core metadata · 0001-bluemsx-msx-rom-optional](../patches/core-info/0001-bluemsx-msx-rom-optional.patch)
