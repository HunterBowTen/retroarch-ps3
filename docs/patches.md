# Patches and upstream work

The goal is to submit each RetroArch and core change upstream, then remove its
local patch once the pinned commit includes the fix.

## Local patches

RetroArch patches awaiting submission:

- Preserve each libco thread’s TOC (Table of Contents register) for programs that
  use multiple TOCs.
- Load command-line content in PSL1GHT builds.
- Fall back to another core when the saved core is missing.
- Allow PS3 install and user folder names to be set at build time.
- Make the `LOAD_CONTENT` network command start another core in static builds, as
  the menu does. Without it the content loads into the wrong core.

RetroRSX-only RetroArch patch, not for upstream: the missing-firmware prompt is off
by default, because in RPCS3 its OK button doesn’t resume the load. Cores without
their firmware show their own message instead.

RetroRSX RetroArch patches found on a real PS3:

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

Core patches:
- DOSBox-SVN: libco fix, and 5,000 fixed CPU cycles by default on the PS3 (the
  default 10,000 ran at half speed).
- PCSX-ReARMed: PSL1GHT `MAXPATHLEN` fix, interpreter fallback when the dynarec
  can’t start, and two dynarec (lightrec) fixes for the PS3’s 64-bit PowerPC
  calling convention. The 240p Test Suite reached 59.9 FPS on Cobra, up from
  about 20 FPS with the interpreter. See the [lightrec diagnosis](internal/removed-cores.md#fixed-the-ps1-dynarec).
- ECWolf: big-endian build flag.
- vitaQuake 2: shrink each memory hunk to what it uses, so the game doesn’t run out
  of memory, and render at 320×240 by default on the PS3 (17 FPS at 960×544).
- blueMSX: fall back to the free C-BIOS when the MSX system ROM is missing. Its info
  file marks that ROM optional.
- Build fixes in [each core’s patch folder](../patches/cores/).

[system-files.txt](../system-files.txt) lists the free system files the package
includes for each core, such as blueMSX’s database and C-BIOS machines.

## Planned fixes, in priority order

1. **Keyboard input:** fix the two inner loops in `input/drivers/ps3_input.c`,
   which increment `i` instead of `k` and count ports instead of key codes.
2. **Random numbers:** use the PS3 hardware generator (`sysGetRandomNumber`) in
   `libretro-common/crypto/kdf.c`.
3. **HTTPS:** enable RetroArch’s built-in TLS client for the PS3 build.
4. **Core downloader:** enable it for the PS3 build.
5. **GCC 13 build flag:** add `-mno-sum-in-toc` to `Makefile.psl1ght` to avoid
   `griffin.o` TOC overflow. The build script currently passes it to Make.
6. **Download URL:** set the PS3 build’s default core download address.
7. **Network load after a failure:** once a load fails (for example a core whose BIOS
   is missing), RetroRSX ignores later `LOAD_CONTENT` and `LOAD_CORE` network commands
   until it restarts. Loading from the menu isn’t affected.
