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

RetroRSX-only RetroArch patch, not for upstream: the missing-firmware prompt is off
by default, because in RPCS3 its OK button doesn’t resume the load. Cores without
their firmware show their own message instead.

Core patches:
- DOSBox-SVN: libco fix.
- PCSX-ReARMed: PSL1GHT `MAXPATHLEN` fix, and interpreter fallback when the dynarec
  can’t start.
- ECWolf: big-endian build flag.
- vitaQuake 2: shrink each memory hunk to what it uses, so the game doesn’t run out
  of memory.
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
