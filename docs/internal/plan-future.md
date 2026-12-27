# Plan for future releases: handover

Written on 26 December 2026, the day 0.2.56 was merged. Nothing here is built. It lists what the owner wants in the
future releases, where each piece starts, and what is known and not known. Read [ps3-testing.md](ps3-testing.md) before
any test, and [CONTRIBUTING.md](../../CONTRIBUTING.md) for where a change goes.

## In short

| Order | Work | Starts from | Size | State |
| --- | --- | --- | --- | --- |
| 1 | [PlayStation: the best of PSXonPS3](#1-playstation-the-best-of-psxonps3) | The PSXonPS3 fork of PCSX-ReARMed | S for the fixes, L for the picture | Not started; source read by its file list only |
| 2 | [Nintendo 64, much faster](#2-nintendo-64-much-faster) | A second core, Cell64 | Unknown | Not started; no source located yet |
| 3 | [Dreamcast core](#3-dreamcast-and-gamecube-cores) | [dreamcast-core-next.md](dreamcast-core-next.md) | L | Built, left out of 0.2.56 |
| 4 | [GameCube core](#3-dreamcast-and-gamecube-cores) | [gamecube-core-next.md](gamecube-core-next.md) | XL | Private experiment, too slow |
| 5 | [Better cores we already ship](#4-better-cores-we-already-ship) | [docs/cores.md](../cores.md) | S each | Open list below |
| 6 | [Open pull requests](#5-open-pull-requests) | Pull requests 8 and 9 | M | Waiting |

The owner's words for 3 and 4: "not easy but doable".

**Rules that hold for all of it:**

- A core or feature ships only when it is fast enough and sounds right **on a PS3, played by the owner**. The speed of
  Dreamcast in 0.2.56 looked fine in the log and failed when played.
- New RetroArch code goes on the fork's `retrorsx` branch, in `retrorsx/`; core changes are patches here.
- Public pages (`README.md`, `docs/*.md`, the changelog) name no games: write "a game", "a homebrew game". Don't call
  the Nintendo 64 core experimental.
- The version's last number is the count of our commits on `retrorsx` ([releasing](../releasing.md)).

## 1. PlayStation: the best of PSXonPS3

**For the user:** PS1 games drawn by the graphics chip at two to four times the resolution, steadier 3D, and fewer
games that hang.

### The source

[PSXonPS3](https://github.com/Calyps0man/pcsx_rearmed_for_ps3) by Calyps0man, version 0.4 of 11 November 2026: a fork of
libretro's PCSX-ReARMed, the engine of our own PS1 core, with a PS3 front end of its own instead of RetroArch.

| Fact | Value | Checked how |
| --- | --- | --- |
| Branch | `ps3` (the default), last pushed 22 November 2026 | GitHub, 26 December |
| Licence | GitHub shows GPL-2.0; its page says "GPL v2 or later" | Not read in the files. **Check `COPYING` and the headers of `ps3/` before taking code**: "v2 only" could not ship, as with the GameCube engine |
| Distance from our pin (`e18c574`) | 76 commits of its own, 65 behind us; the two meet at a commit of 1 October 2026 | GitHub's compare |
| Its PS3 code | `ps3/src/` (`video.c` 47 KB, `main.c`, `menu.c`, `disc.c`, `spu_mdec.c`, `audio.c`, `input.c`, folders `hwr/` and `shaders/`), `ps3/spu/` (video decoding and edge smoothing as SPU programs) | File list only: **nobody has read the code yet** |
| It also changed | Files of the engine itself (152 files differ from our pin), among them Lightrec | GitHub's compare |

**The clone beside this repository (`../pcsx_rearmed`) is libretro's own, at our pin, without this code.** To work from
it, add the fork as a second remote there and fetch its `ps3` branch. That clone is only read by our build
(`cores.txt` pins libretro's repository), so this changes no build.

What we have today: the same engine with Lightrec, made to work by
[our patch 0003](../../patches/cores/pcsx_rearmed/0003-lightrec-elfv1-function-descriptors.patch), and the software
renderer at the PS1's own resolution ([ps1-dynarec.md](ps1-dynarec.md)).

### What to take, in this order

| Step | What | Why this order | Done when |
| --- | --- | --- | --- |
| 1a | Read the licence, then list the fork's 76 commits by kind: recompiler, engine, picture, SPU, front end | Everything below depends on it | A table in this file |
| 1b | **Recompiler fixes**: its two fixes for Lightrec on big-endian 64-bit processors, and "no microcoded instructions" in generated code | Small, in files we already build, and the bugs (a freeze and a crash while loading) are likely in our core too | Core patches `0004…` in `patches/cores/pcsx_rearmed/`; FPS on the PS3 no lower than before |
| 1c | **Engine fixes** that don't need its front end (CD speed, a black screen on a VRAM copy, a timing fix that brought one game to full speed) | Same files, low risk | One patch per fix, each tested with and without |
| 1d | **The PS3's own PS1 BIOS**, used when the player has none | Small, and removes a set-up step | A game starts with no BIOS file copied |
| 1e | **Picture on the RSX** at 2x to 4x, with its texture and sprite filters | The large gain, and the large job | See below |
| 1f | **PGXP (the light version) and widescreen for 3D**, as core options, off by default | They build on 1e | Options in the Quick Menu |
| 1g | **SPU programs** for video decoding and edge smoothing | Only if 1e leaves the CPU short | Measured gain on the PS3 |

**1e is a project like the Nintendo 64 core.** PSXonPS3 owns the screen; a core must draw through RetroArch's RSX
interface (`libretro_rsx.h`), share the RSX memory with the menu, and give the frame back for the CRT filter,
bezels and screenshots. `src/n64-core/` did exactly this for Salsa64's renderer: copy its approach, and read
[n64-core-memory.md](n64-core-memory.md) for the memory budget. Start with a measurement, not with the port: how
much RSX and main memory `video.c` takes at 2x and 3x next to RetroRSX's menu.

Keep the software renderer as the default until the RSX one has been played, and as the fallback after that.

### What not to take

- Its menus, game list, covers, settings files and save-state slots: RetroArch has its own.
- **Playing from the disc drive and copying discs.** It unlocks raw disc reading with temporary kernel patches. That is
  outside what RetroRSX does to a console; the owner would have to ask for it.
- Its title ID and package: RetroRSX stays one application.

### Tests

- Before and after each step: the PS1 rows of the [PS3 test checklist](../ps3-test-checklist.md#3-ps1-fast-mode-dynarec),
  FPS over 60 seconds, and a few minutes of play with sound by the owner.
- The fork's release notes name the games that showed each bug it fixed: use those to reproduce a bug before a
  patch and to confirm it after.
- RPCS3 can't run the recompiler (no PS3MAPI), so 1b and 1c are tested on the console only.

### Credit

Add PSXonPS3 and its author to [docs/credits.md](../credits.md) with the first patch that uses its code, and say in
[docs/patches.md](../patches.md) which patches come from it.

## 2. Nintendo 64, much faster

The owner's goal: add a core named **Cell64**, for up to four times the speed of today's Salsa64 core.

**Not known on 26 December 2026:** where Cell64's source is, its licence, and what the "four times" was measured
against. Nothing about it is in this repository. **Ask the owner for the source first.** Then follow the path the
Salsa64 core took: memory on paper ([n64-core-memory.md](n64-core-memory.md)), a core in `src/`, the
[PS3 test](n64-core-ps3-test.md). Keep Salsa64 as the default until Cell64 has been played; the menu can offer both,
as it does for other systems with two cores.

## 3. Dreamcast and GameCube cores

Both were taken out of 0.2.56 on 25 December 2026 after the owner played them: sound problems, frame drops and
picture errors.

- **Dreamcast:** the core exists and reached full speed in a measurement. What is missing is the cause of each
  fault in play. Start by recording one: [live sound and video](live-av.md) measures dropouts and frame times.
  How to put it back in a build: [dreamcast-core-next.md](dreamcast-core-next.md#left-for-a-later-release-25-december-2026).
- **GameCube:** two blockers, both in [gamecube-core-next.md](gamecube-core-next.md). The private core's engine is
  GPL v2 only, so it can't be released; and it ran a demanding scene at about half speed with no easy gain left.
  A releasable core needs another engine, or the separate application started from RetroRSX's list as before.
  Decide which with the owner before any work.

## 4. Better cores we already ship

- **9 of the 48 system and core pairs** have never run on a PS3 ([docs/cores.md](../cores.md#ps3-test-results)).
- **Sega System 32:** the core builds; no game has run on a PS3 ([fbneo-system32-next.md](fbneo-system32-next.md)).
- **Save states** freeze in two cores (known issues of 0.2.56).
- **HEN:** a tester reported on 26 December 2026 that RetroRSX works on HEN (which version and which cores, not said).
  Still unmeasured there: the recompilers of PS1, 32X and N64, which need HEN's PS3MAPI.
- **exFAT drives** are tested on disk images only.
- The rest of the open list is in [verification-2026-12-19.md](verification-2026-12-19.md).

## 5. Open pull requests

Both were opened against the old `patches/retroarch/` layout, before 0.2.56.

| Pull request | What | Next step |
| --- | --- | --- |
| [8](https://github.com/HunterBowTen/retroarch-ps3/pull/8), by Olliek5 | Games from a ps3netsrv share | The owner decided on 25 December to rebuild it after 0.2.x, not to merge it as it is. Its RetroArch part has to become commits on `retrorsx` |
| [9](https://github.com/HunterBowTen/retroarch-ps3/pull/9), by Gabarsolon | DOSBox with a recompiler | Done again by hand in the working tree on 26 December (not merged, not committed): `cores.txt` points to ps3-dosbox at `1da962e`, the five core patches are gone, `defaults/config/DOSBox-SVN` is new. It builds (`scripts/build.sh dos`). On the test PS3 (Cobra) the log says `recompiler: available`; Keen 60.0 FPS at about 137,000 cycles a millisecond (5,000 before), Tyrian 2000's demo at 99.7% speed with 50,000 to 58,000. Open: HEN, a game at 640×480, the three shooters the pull request names (none on the console), play with a pad, sound by ear. In RPCS3 the core's test of the recompiler stops the emulator ([testing notes](ps3-testing.md#the-dos-core-in-rpcs3)). The owner took it on 26 December as the default DOS core, with a one-time reset of the two old options (`retrorsx/dos_options.c`) and, after trying Quake's shareware with a pad, default controls: the gamepad as a keyboard (`defaults/remaps/DOSBox-SVN`, copied once by `retrorsx/default_remap.c`) and the right stick as the mouse (`patches/cores/ps3-dosbox`, and the same reset). Quake's own benchmark gave 45.6 FPS at 320×200 with the emulation at 99.5 to 99.9% speed ([pad notes](ps3-testing.md#the-dos-cores-pad-as-a-keyboard)) |

Point both authors to [CONTRIBUTING.md](../../CONTRIBUTING.md#move-an-older-pull-request).
