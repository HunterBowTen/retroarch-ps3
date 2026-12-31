# Removed cores

Internal notes on cores taken out of RetroRSX because they ran too slowly on a real PS3.
Their rows stay in [cores.txt](../../cores.txt), commented out, so the pins are kept.

**Rule:** a core is removed once tuning can't bring it near full speed on real hardware.
Before trying a core listed here again, check whether something below has changed, such as
a new core or a faster renderer.

## How speed was measured

- **Console:** PS3 on firmware 4.93 PEX with Cobra 8.5, RetroRSX 1.22.2-rsx.1.
- **Method:** each core ran its test content for 15–25 seconds. Then RetroArch's
  `frame_count` was read twice over the network, 10 seconds apart, giving frames shown per
  second.
- **Target:** the system's own refresh rate. 50 FPS is full speed for a PAL machine.

## Removed on 2026-12-17

| Core | System | Tested with | Measured | Full speed | What was tried |
|---|---|---|---|---|---|
| Virtual Jaguar (`virtualjaguar`) | Atari Jaguar | Boot logo, no game | 12.3 FPS (9.8 with threaded video) | 60 | It's the only Jaguar core, and the logo alone runs at a fifth of full speed. Threaded video didn't help. |
| Uzem (`uzem`) | Uzebox | Babylon Tower | 20.9 FPS (34.0 with threaded video) | 59.94 | Cycle-exact AVR emulation at 720×448, no faster mode. It ran at 29.7 FPS while drawing into RetroArch's video memory; RetroArch patch 0007 stopped that, since it can freeze other cores. Threaded video, which rescued Beetle VB, still left it at about half speed. |
| VICE x64sc (`vice_x64sc`) | Commodore 64 (alternate) | BASIC screen | 27.3 FPS | 50 | The cycle-exact C64 model. The C64 keeps VICE x64, which runs at 51.6 FPS in round 2. |
| VICE x128 (`vice_x128`) | Commodore 128 | BASIC screen | 29.8 FPS | 50 | The only C128 core, and VICE has no faster C128 model. |

## Ruled out by estimate: Nintendo DS (21 December 2026)

DeSmuME 2015 (`desmume2015`, pin 422b688) has never run on a real PS3, so these are
**estimates, not measurements**. It was ported in a throwaway build and run in RPCS3 with
fast-forward on and no frame limit. RPCS3 does not model the PS3's speed, so its FPS were
divided by how much faster RPCS3 ran two cores already measured on the console:

| Calibration core | RPCS3 | PS3 | Ratio |
|---|---|---|---|
| PCSX-ReARMed, interpreter (240p Test Suite) | 106–116 FPS | 20.0 FPS | about 5.5 |
| PUAE (AROS screen) | 195–209 FPS | 41–45 FPS | 4.5–4.9 |

| DS test (own small ROMs, no games) | RPCS3 | Estimate for a PS3 | Full speed |
|---|---|---|---|
| Both CPUs busy | 77 FPS | 14–17 FPS | 60 |
| 768 shaded triangles a frame and some CPU work | 120 FPS | 22–27 FPS | 60 |
| Idle | 673 FPS | full speed | 60 |

- **Why it is slow:** the core has recompilers for x86 and ARM only, so the PS3 runs the
  interpreter for both DS CPUs, and 3D is drawn in software on the same processor.
- **Build:** the pinned core still fails to build here. The port needed PSL1GHT's headers in
  `wifi.cpp`, no second `struct _reent` in `libfat_pc.h`, `-DMSB_FIRST`, and
  `libretro-common` left out (RetroArch links its own).
- **Correctness:** the CPU self-checks (byte order, unaligned loads, long multiply, hardware
  divider) passed. The colours and the lower screen were wrong, probably big-endian bugs in
  the graphics code; not fixed.
- **Limits:** other work ran on the Mac during the test, and real games add textures and sound.
- **Try again only with** a PowerPC recompiler for the ARM9 and ARM7, and probably 3D on the
  SPUs or RSX.

Its row in `cores.txt` is commented out since 22 December 2026 (below).

## Left for later, then put back: Dreamcast (25 to 28 December 2026)

NotDC (`notdc`) was marked `#later` in `cores.txt` on 25 December. Sonic Adventure measured 49.9 of 50 FPS, but when the owner played
on the PS3 there were sound problems, frame drops and texture errors. On 28 December it went back into the build on a newer commit of
its engine, for the owner's play test on the PS3: see [its next steps](dreamcast-core-next.md). If that test fails, take it out again
the same way ([To take it out again](dreamcast-core-next.md#to-take-it-out-again)).

## Never compiled: marked `#nobuild` (22 December 2026)

These rows were tried first in every build, failed, and the build went on to the next core.
Nothing shipped depended on them; they only cost time and put errors in the log.

| Core | System | Why it fails | What ships instead |
| --- | --- | --- | --- |
| Stella (`stella`, pin 39a6ac6) | Atari 2600 | Uses `std::mutex`, which the toolchain's C++ library lacks (built without threads), and `std::lround` | Stella 2014, near full speed on a PS3 |
| MAME 2010 (`mame2010`, pin 16a9093) | Arcade | `path_default_slash` isn't declared for this platform in `retromain.c`; nothing after that was looked at | MAME 2003-Plus |
| DeSmuME 2015 (`desmume2015`, pin 422b688) | Nintendo DS | `wifi.cpp` needs `arpa/inet.h`; too slow even when ported (above) | Nothing |

To try one again, delete its marker in `cores.txt`.

## Rescued by tuning

These are tuning runs. The [sample log](ps3-samples.tsv) distinguishes
VICE x64 in `round2` (51.6) from `final` (50.1), and Quake II in `round3`
(59.4) from `final` (59.3). Use the [public table](../cores.md) for the release
comparison. The threaded video overrides live in [defaults/config](../../defaults/config).
Other defaults come from [core patches](../patches.md).

| Core | Before | After | Fix |
|---|---|---|---|
| vitaQuake 2 | 17.5 FPS of 60 | 59.4 | 320×240 instead of 960×544 (core patch 0002), plus threaded video |
| Beetle VB | 30 FPS of 50.27 | 50.3 | Threaded video |
| DOSBox-SVN | 31.6 FPS of 60 (Keen) | 59.9 | 5,000 fixed cycles instead of 10,000 (core patch 0005). Replaced on 26 December 2026 by ps3-dosbox, which has a recompiler and sets the cycles itself: 60.0 FPS at about 137,000 cycles a millisecond (Keen), with the override of three swapchain images (56 FPS with two) |
| PUAE (Amiga) | 30 FPS of 50 | 41–45 | Threaded video. Still short of full speed. Lighter settings (lores, no collisions, no sound interpolation) added about 1 FPS and cost compatibility, so they aren't shipped. |

Threaded video isn't on for every core: it made mGBA (60 → 57.2), VICE x64 (51.6 → 48.7) and
NXEngine (60 → 58.5) slower.

## Set aside: rarely used systems (17 December 2026)

Not removed for speed: these were cut to keep the full package and the **Load Core**
list small, and can come back in any release. Their rows stay in `cores.txt` behind an
`#aside` marker, their test rows in `scripts/ps3-test/matrix.tsv` behind the same marker,
and their PS3 measurements in `docs/internal/ps3-samples.tsv`. Their patches stay in
`patches/cores/`. To add one back: delete the marker in both files, put its rows back in
`docs/cores.md` and `docs/usb-drives.md`, update the counts that `scripts/check-docs.py`
checks, and rebuild.

| System | Core | Result on the PS3 |
| --- | --- | --- |
| LowRes NX | lowresnx | Air Racer, 59.9 of 60 FPS |
| Rick Dangerous | xrick | Game, 25.0 of 25 FPS |
| Commodore VIC-20 | vice_xvic | BASIC screen, 50.0 of 50 FPS |
| Commodore Plus/4 | vice_xplus4 | BASIC screen, 49.9 of 49.9 FPS |
| Commodore PET | vice_xpet | BASIC screen, 49.9 of 49.9 FPS |
| Commodore CBM-II | vice_xcbm2 | BASIC screen, 49.6 of 49.9 FPS |
| Thomson TO8 / MO5 | theodore | BASIC screen, 50.0 of 50 FPS |
| NEC PC-88 | quasi88 | BASIC screen, 55.7 of 55.4 FPS |
| Elektronika BK | bk | Asked for `bk/MONIT10.ROM` |
| TI-83 | numero | Asked for a TI-83 ROM |
| Odyssey² | o2em | Untested (needs BIOS) |
| Fairchild Channel F | freechaf | Untested (needs BIOS) |
| ZX81 | 81 | Untested on a PS3 |
| NEC PC-98 | np2kai (nekop2 didn't build) | Untested (needs BIOS) |
| Sharp X1 | x1 | Untested (needs BIOS) |
| Palm OS | mu | Untested (needs BIOS) |

The full package went from 66 cores and 331 MB to 48 cores and 252 MB.

Pokémon Mini (`pokemini`) and Game & Watch (`gw`) were in this table too. They came back on 24 December 2026,
with a list of their own in the menu.

### Alternates set aside the same day

Second cores for systems whose default already works well. Also behind `#aside`:
PicoDrive for Master System and MAME 2000, the next candidates, which the build would
otherwise have picked as replacement alternates.

| System | Default kept | Alternate set aside | Result on the PS3 |
| --- | --- | --- | --- |
| Arcade (MAME 0.78) | MAME 2003-Plus | mame2003 | Untested (Alien Arena needs 2003-Plus) |
| Master System | Genesis Plus GX | gearsystem | Controller test, 61.5 of 59.9 FPS |
| Atari Lynx | Handy | mednafen_lynx | Untested (needs BIOS) |
| MSX | blueMSX | fmsx | Untested |
| Amstrad CPC | Caprice32 | crocods | Untested |

With them out: 43 cores, 224 MB. The 7 alternates kept are FCEUmm, Snes9x 2010,
Gambatte, gpSP, PicoDrive (Mega Drive; it is also the 32X core), FB Alpha 2012 Neo Geo
and FB Alpha 2012 CPS-2: faster fallbacks and older arcade romsets.


## PUAE 2021 as a second Amiga core: compiled, not measured (30 December 2026)

A player reported on 28 December 2026 that PUAE runs A500 demos well below full speed in 0.3.0, and asked
for PUAE 2021 (branch `2.6.1` of libretro-uae, `7a985e9`). The 50 FPS in `docs/cores.md` is the AROS start
screen only.

- The five patches in `patches/cores/libretro-uae` apply to the branch as they are.
- It then needs two more fixes to compile for PSL1GHT: [puae2021-psl1ght.patch](puae2021-psl1ght.patch).
  With them `make platform=psl1ght` gives `puae2021_libretro_psl1ght.a` (GCC 13.2).
- Not done: linking it with RetroArch, any run in RPCS3 or on a PS3, and so any speed. Whether it is faster
  than PUAE is unknown.
- To build it: `scripts/build.sh` takes patches by repository, so it needs a way to give one core of a
  repository extra patches, and a line in `cores.txt`:
  `amiga 2 puae2021 https://github.com/libretro/libretro-uae.git 2.6.1 7a985e9314a97a27b300c87f5b609ccca14a8785 Makefile . -`.
  A new core also changes the core totals that `scripts/check-docs.py` checks.
- To judge it: Kickstart 1.3 (`kick34005.A500`) and A500 demo disks, the same ones in both cores.
