# Plan for future releases: handover

Written on 26 December 2026, the day 0.2.56 was merged. Nothing here is built. It lists what the owner wants in the
future releases, where each piece starts, and what is known and not known. Read [ps3-testing.md](ps3-testing.md) before
any test, and [CONTRIBUTING.md](../../CONTRIBUTING.md) for where a change goes.

## In short

| Order | Work | Starts from | Size | State |
| --- | --- | --- | --- | --- |
| 1 | [PlayStation: the best of PSXonPS3](#1-playstation-the-best-of-psxonps3) | The PSXonPS3 fork of PCSX-ReARMed, and a second fork that continues it | S for the fixes, L for the picture | Steps 1b, 1c and 1d are core patches 0005 to 0016 since 27 December, on the branch `release-0.3.x`: built, [not yet run on a PS3](#the-patches-of-27-december-2026-what-to-check-on-a-ps3). The picture (1e to 1g) is not started |
| 2 | [Nintendo 64, much faster](#2-nintendo-64-much-faster) | A second core, Cell64 | Unknown | Not started; no source located yet |
| 3 | [Dreamcast core](#3-dreamcast-and-gamecube-cores) | [dreamcast-core-next.md](dreamcast-core-next.md) | L | Back in the build since 28 December on a newer NotDC, on the branch `release-0.3.x`: tested in RPCS3, [the owner's play test on a PS3 is open](dreamcast-core-next.md#the-play-test-on-the-ps3) |
| 4 | [GameCube core](#3-dreamcast-and-gamecube-cores) | [gamecube-core-next.md](gamecube-core-next.md) | XL | Private experiment, too slow |
| 5 | [Better cores we already ship](#4-better-cores-we-already-ship) | [docs/cores.md](../cores.md) | S each | Open list below |
| 6 | [Pull requests 8 and 9](#5-pull-requests-8-and-9) | — | — | Done: both were built again by hand, released in 0.3.0 and closed |

The owner's words for 3 and 4: "not easy but doable".

**Rules that hold for all of it:**

- A core or feature ships only when it is fast enough and sounds right **on a PS3, played by the owner**. The speed of
  Dreamcast in 0.2.56 looked fine in the log and failed when played.
- New RetroArch code goes on the fork's `retrorsx` branch, in `retrorsx/`; core changes are patches here.
- Public pages (`README.md`, `docs/*.md`, the changelog) name no games: write "a game", "a homebrew game". Don't call
  the Nintendo 64 core experimental.
- Versions are ordinary: `0.MINOR.PATCH`, a new `MINOR` for features and a new `PATCH` for fixes only, set by
  the owner for each release ([releasing](../releasing.md)). Up to 0.2.56 the last number was the count of our
  commits on `retrorsx`; it no longer is.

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
| 1b | **Recompiler fixes**: its two fixes for Lightrec on big-endian 64-bit processors, and "no microcoded instructions" in generated code | Small, in files we already build, and the bugs (a freeze and a crash while loading) are likely in our core too | Core patches `0004…` in `patches/cores/pcsx_rearmed/`; FPS on the PS3 no lower than before. **Patches 0005 to 0012, 0015 and 0016 exist since 27 December; the FPS is not measured** |
| 1c | **Engine fixes** that don't need its front end (CD speed, a black screen on a VRAM copy, a timing fix that brought one game to full speed) | Same files, low risk | One patch per fix, each tested with and without |
| 1d | **The PS3's own PS1 BIOS**, used when the player has none | Small, and removes a set-up step | A game starts with no BIOS file copied. **Patch 0014 exists since 27 December; not run on a PS3** |
| 1e | **Picture on the RSX** at 2x to 4x, with its texture and sprite filters | The large gain, and the large job | See below. **Since 28 December the renderer exists at 2x as a core option (patches 0018 to 0022). On 30 December it ran on a PS3: 59 to 60 FPS where the software renderer gave 30 to 35, and was made the default (patch 0023). The same evening the owner saw the picture jump in play in one game, and a part of it ran at 45 FPS; patch 0023 was taken out and the software renderer is the default again** |
| 1f | **PGXP (the light version) and widescreen for 3D**, as core options, off by default | They build on 1e | Options in the Quick Menu |
| 1g | **SPU programs** for video decoding and edge smoothing | Only if 1e leaves the CPU short | Measured gain on the PS3 |

**1e is a project like the Nintendo 64 core.** PSXonPS3 owns the screen; a core must draw through RetroArch's RSX
interface (`libretro_rsx.h`), share the RSX memory with the menu, and give the frame back for the CRT filter,
bezels and screenshots. `src/n64-core/` did exactly this for Salsa64's renderer: copy its approach, and read
[n64-core-memory.md](n64-core-memory.md) for the memory budget. Start with a measurement, not with the port: how
much RSX and main memory `video.c` takes at 2x and 3x next to RetroRSX's menu.

The software renderer is the default. The RSX one was the default for a few hours on 30 December 2026, after
its first run on a PS3 (below), and went back to an option when the owner saw the picture jump in play.

**Taken out on 30 December 2026.** The owner played the new core that evening and decided against it: the
picture jumped in play, a part of one game ran at 45 FPS with the RSX renderer, and the core from 0.3.0 was
steady in the same games. Patches 0005 to 0023, the compiled shaders, the shader script and the recompiler test
are no longer in the tree; the PlayStation core is the one from 0.3.0 again (patches 0001 to 0004). They are in
commit `ad43701` of the branch `release-0.3.x`. What this file says below about them is the state before that.

### Step 1e: the state on 28 December 2026

Uncommitted, on the branch `release-0.3.x`. The code is Calyps0man's (`ps3/src/hwr/` and four shader sources at
`97cc92a2` of his branch `ps3`); nothing is taken from the second source below. His files carry no licence
headers; his README says "Licensed under the GPL v2 or later; see `COPYING`", and `COPYING` is the GPL 2 text.

| What | Where | State |
| --- | --- | --- |
| A measurement: the core option *Log Frame Times* | patch 0017 | Works in RPCS3: `frame times: 42 frames, per frame: drawing 0.16 ms, picture out 0.01 ms, retro_run 24.08 ms`. Read on a PS3 on 30 December (below) |
| The renderer at 2x behind the core option *Renderer (Restart)*, *Software* by default | Patches 0018 to 0022 in [patches/cores/pcsx_rearmed](../../patches/cores/pcsx_rearmed/), in the default build | Builds. In RPCS3 it starts, passes its self-test and draws a test program's screens as the software renderer does (below). On a PS3 it started in five games and held 59 to 60 FPS (below) |
| Its 38 shader programs, compiled | `third_party/psxonps3-shaders/`, made by `scripts/ps1-rsx-shaders.sh` (Docker: Debian's `nvidia-cg-toolkit` and PSL1GHT's `cgcomp` from the pinned commit) | The script gives the same files each run. PSXonPS3's `fpcheck.py` accepts all 35 fragment programs |

To take the renderer out of a build, move patches 0018 to 0022 out of `patches/cores/pcsx_rearmed/` (and their
links out of [patches.md](../patches.md)): 0017 and the patches before it don't depend on them.

**Seen in RPCS3** (the 240p Test Suite, interpreter, screenshots compared with the software renderer's): the menu
with its sprite, colour bars, the SMPTE bars, the grid, the grey ramp, the checkerboard, the scrolling
background, the striped sprite over a 15-bit picture, at 240 lines and at 448 interlaced; RetroArch's CRT filter
and bezel over the picture; the Quick Menu over it and back; a save state and its load; Close Content (the log
ends with `hwr: RSX renderer off`). With the option on *Software* the log has no line of the renderer and
RetroArch is not asked for an RSX context. A self-test made to fail on purpose gave `RSX renderer: the self-test
failed (see the lines above). The software renderer draws.` and the software renderer's picture.

**Memory at 2x, from the renderer's own log line** (`hwr: RSX renderer on, 2x (2048x1024); memory: 19.1 MiB of the
RSX's, 18.0 MiB of the frontend's RSX buffer`):

| Memory | Bytes | What for |
| --- | --- | --- |
| RSX local | 16 MiB | The upscaled target, 2048 x 1024 x 4, and a depth and stencil buffer of the same size |
| RSX local | 3 MiB | The copy of VRAM at the PlayStation's resolution (1 MiB) and its depth and stencil buffer (2 MiB) |
| RSX local | 0.1 MiB | The code of 35 fragment programs |
| Main, inside RetroArch's 32 MiB RSX buffer | 18 MiB | Vertex ring 8, upload ring 8, VRAM read-back 2. RetroArch leaves a core 30.9 MiB there, 30 after rounding up to a megabyte. **No new main memory is taken** |

The original keeps 4096 x 2304 targets and 16 MiB of snapshots for a hybrid mode whatever the scale; both are gone.
The picture is not copied: RetroArch is handed the part of the upscaled target that holds the display area. The
target is written as `X8B8G8R8`, because the renderer's programs put the PlayStation's red in the blue channel and
RetroArch reads the image as `A8R8G8B8`. Labels 200 and 201 are used (not 204: that one belonged to the hybrid
mode).

**Two things found in RPCS3 and worked around:**

- **Bit 15 and the fast programs.** The renderer has two sets of fragment programs: fast ones, where the texture
  unit decodes VRAM and the mask bit (bit 15) arrives as alpha, and byte-decoding ones. In RPCS3 the fast set
  passes the self-test but for bit 15 (`bit 15 NOT kept`), and sprites then lose their black texels. The
  byte-decoding set keeps it and draws right. Patch 0021 therefore tries the byte-decoding set when the fast one
  does not keep bit 15 (the original took the fast one regardless). On a PS3 the first line should read
  `hwr: self-test passed, bit 15 kept, fast programs`.
- **Frameskip.** With the core's automatic frameskip (RetroRSX's default for this core) two of a dozen still
  screens came out black with the RSX renderer; the software renderer showed all of them, and so did the RSX
  renderer with frameskip off. Not understood. Patch 0022 does not use frameskip while the RSX renderer draws.

**Open questions, all for a PS3:**

- **Does it start?** The surface format `X8B8G8R8` for the target has only been seen in RPCS3. If the self-test
  fails on a PS3 with wrong colours in the upscaled target, this is the first suspect; the other way is one more
  copy of the picture each frame.
- **Which programs** the self-test takes, and whether sprites keep their black outlines.
- **Speed.** RPCS3 says nothing about it. Read `frame times:` with each renderer, and `cpu-waits` and `hwr: ms per
  frame:` in the renderer's statistics (every 600 frames). Without frameskip a game that needed it with the
  software renderer may be slower; the RSX renderer has to win that back.
- Not tested anywhere: video (24-bit pictures are sent as software frames between RSX frames), a 3D game, a
  change of video settings while a game runs, a picture that the software renderer would centre (the RSX
  picture is the display area alone), the recompiler together with the renderer (RPCS3 runs the interpreter).
- 3x needs 36 MiB for the target and its depth buffer: measure the free RSX memory beside the menu first
  ([n64-core-memory.md](n64-core-memory.md)).

#### The test on a PS3 of 30 December 2026

Five games from the owner's drive (one fighting game and four picked at random: three in 3D, one in 2D), started
over the network with `scripts/ps3-test/ps1-round.py`: a minute or two each, Start and Cross pressed now and then,
frameskip off, *Log Frame Times* on. The owner watched and listened.

| Core and renderer | FPS after the opening screens | Drawing, per frame |
| --- | --- | --- |
| The core of 0.3.0, software | 30 in the fighting game's match (59.9 in its opening screens) | not logged by that core |
| The new core (patches 0005 to 0022), software | 30 and 35 in the two games run | 10 to 18 ms |
| The new core, *RSX 2x* | 59 to 60 in all five | 0.05 to 2.1 ms |

- The software renderer's drawing alone takes most of a frame's 16.7 ms: that, not the recompiler, held these games
  at half speed. The recompiler fixes changed no FPS here.
- Below full speed the sound is stretched and breaks up (the owner: "like a stuck record"); at 60 FPS with the RSX
  renderer the owner found picture and sound good. `audio_rate_control` is off on the console: not looked into.
- With frameskip on *auto* (the default with the software renderer) the game keeps its speed but shows fewer
  frames; `GET_OPTION frame_count` then reads 60 and hides it. Measure with frameskip off.
- With *RSX 2x* the log had `hwr: RSX renderer on, 2x (2048x1024); memory: 19.1 MiB of the RSX's, 18.0 MiB of the
  frontend's RSX buffer` in every game, and no fallback to the software renderer.
- In the first 40 seconds of three games the RSX runs read 52 to 57 FPS: opening screens and video, which the
  software renderer shows.
- Not seen: any screenshot (`SCREENSHOT` wrote no file with a PlayStation game running, with GPU Screenshot on, and
  the helper waited minutes for it; it takes none unless `SHOT=1`), longer play, the console's own BIOS (the
  console has BIOS files), a game that hung before the recompiler fixes.

**The check on a PS3:** build with `scripts/build.sh psx` and install. With logging to a file on, start a
PlayStation game, set Quick Menu > Core Options > Video > *Log Frame Times* to on, play a minute, and note the
`frame times:` lines. Then set *Renderer (Restart)* to *RSX 2x*, close the game and start it again. In
`retroarch-log.txt`, `hwr: RSX renderer on, 2x (2048x1024); memory: ...` means it runs; `RSX renderer: <reason>.
The software renderer draws.` means it fell back, and the `hwr self-test:` lines above say what failed. Look at
the colours, the black outlines of sprites, semi-transparent effects, video, the Quick Menu over the game, a save
state and its load, Close Content and a second start.

### A second source, read on 27 December 2026

[another_pcsx_rearmed_for_ps3](https://github.com/fendimaharsi0-sketch/another_pcsx_rearmed_for_ps3) by
fendimaharsi0-sketch, branch `ps3`, last commit 21 December 2026 (a clone is beside this repository,
`../another_pcsx_rearmed_for_ps3`). Its code was read for this section; **nothing was built or run**, and "applies
clean" below means `git apply --check` of one commit against libretro's pin without our patches.

| Fact | Value |
| --- | --- |
| What it is | A continuation of PSXonPS3: Calyps0man's history up to 1 November 2026 (`e28b8325`), his later versions ported by hand and in part. It may hold less than his v0.4 |
| Distance from our pin | 183 commits of its own; the newest commit shared with the pin is `c8816799` (2 October 2026); it lacks 65 of the pin's |
| Who wrote it | Both authors say the code is mostly written by an AI and tested on a console by one person. Treat "tested on hardware" there as a claim |
| Licence of the engine | "GPL v2 or later" in the file headers (`frontend/libretro.c`, `plugins/dfxvideo`); Lightrec LGPL-2.1-or-later. Usable |
| Licence of its own new files | `ps3/src`, `ps3/spu`, the shaders, `pgxp_lite.c`: **no licence headers**. Ask the author for one line of confirmation before taking any |
| Don't take | `ps3/data/cheats` (a cheat database from another emulator, no licence file) and `cheatdb.c` (written "close to" that emulator's code) |
| Sony material | None found: PSL1GHT only, and the PS3's own PS1 BIOS is opened in place at `/dev_flash/ps1emu/ps1_rom.bin`, not copied |
| Use it as | **A source of patches, not a base.** Keep libretro's pin and carry fixes over one at a time, from git: its `core-patches/` folder stops at Calyps0man's set |

**Already in our pin, skip:** the big-endian GTE matrices (`b85753fc` in the pin), the CD seek fix (`48c793c7`),
the cache flush and code buffer (`34eaf75a`, better for us) and the descriptor fix (our patch 0003).

**Missing in our pin, in the order to take them** (the last column is the state on 27 December 2026, on the
branch `release-0.3.x`, uncommitted):

| # | Fix | Its commit | State before | Core patch |
| --- | --- | --- | --- | --- |
| 1 | AND marks a zero-extended 0x80000000 as sign-extended, so a branch goes wrong (`emitter.c`) | `9239e7ff` | Applies clean | **0005**, the source's change with the comment rewritten |
| 2 | An unaligned word load (LWL/LWR pair) is not sign-extended on 64 bits: a crash | `5b551ea0` | `emitter.c` applies clean | **0006**, the same |
| 3 | A jump to the uncached mirror: a hang while loading (`optimizer.c`) | `5b551ea0` | A small edit by hand | **None needed: the pin already has it.** Its `optimizer.c` compares `value >> 28` with `block->pc >> 28`, without `kunseg()`, for JR and JALR |
| 4 | Lightning for PowerPC: a signed load at offset 0, and four stores that take the offset as the base when the base is r0 (`jit_ppc-cpu.c`) | `71fb831f` | Applies clean | **0007**, five lines |
| 5 | Code buffer full: free other blocks instead of failing for good | `25938d04` | Applies clean without `misc.c` | **0008**, without the source's counter |
| 6 | An unmapped access no longer ends the emulator | `2b51d163` | Applies clean without `misc.c` | **0009**, without the source's counters |
| 7 | Stores through bad pointers overwrite the emulator's memory when there is no memory map (our case) | `51768431` | Applies clean without `misc.c` | **0010** |
| 8 | Conditional branches beyond 32 KB are cut short; costs one instruction per branch, so measure | `71fb831f`, needs `e098a14c` | Same file as 4 | **0016**, the last patch, to drop if FPS falls. It applies without 0015. Its size tables are changed by hand (one instruction more for each of the 40 integer branches); the source rewrote the tables whole |
| 9 | The interpreter could write register 0; bounds on branch targets and block length | `71fb831f` | Partly by hand. This commit mixes about ten changes: split it | **0011**. The register 0 and block length parts are the source's; the limits on the two tables of 512 are written anew for the pin's optimizer, without the source's limit of 96 opcodes on a local branch |
| 10 | No microcoded instructions (plan step 1b) | `e098a14c` | Applies clean; measure FPS | **0015**, as it is; to drop if FPS falls. Our compiler defines `__lv2ppu__`, which switches it on |
| 11 | Skip loops that poll a status register | `653b3282` | Take the **final** `plugin.c`, not the first version: its comments name two games the earlier ones broke | **0012**, from the final `plugin.c` (`0a74a0bc`), without its debug counters. It changes timing: a patch of its own, to drop if a game breaks |
| 12 | `.lsd` files and `.cue` names in any case | `dafbbeb4` | `ppf.c` clean, `cdriso.c` by hand | **0013**. The other case is found with `opendir()`: the internal disk and FAT32 drives, not a network share or an NTFS or exFAT drive |

Seen in `71fb831f` and **not** taken, as the list above does not name them: a rewrite of the "load then byte swap"
shortcut in `jit_ppc-cpu.c` (the old code can pick the address register as its temporary register, or use r0 as an
index, which reads as zero); `do_follow(1)` and a failure in place of an endless loop in `lightning.c` when the size
estimate is too small; `jit_live()` for the dispatcher's registers in `emitter.c`; a guard in `lightrec_read_opcode()`
and a limit in `lightrec_memset_()`. The first is the one most worth a second look.

#### The patches of 27 December 2026: what to check on a PS3

Checked on the Mac: every patch applies in order on the pin with no fuzz, and also without 0012, without 0014,
without 0015, without 0016 and without both 0015 and 0016; `scripts/build.sh psx` builds; and
`scripts/ps1-recompiler-test.sh` passes (Lightning built for big-endian 64-bit PowerPC in QEMU: our 18 emitter
checks and Lightning's own 67 test programs, with the "no microcode" code on). The same emitter checks on the
unpatched pin fail for the unsigned load at offset 0 and crash at the first branch over 48 KiB (the checks after
it, the backward branch and the scan for microcoded instructions, are not reached there). Lightrec itself, the plugin, the disc code and the BIOS fallback ran nowhere: **nothing here has
run on a PS3.**

On the console, with the package from this branch and then again without the patch in question:

1. **FPS, the [PS1 rows](../ps3-test-checklist.md#3-ps1-fast-mode-dynarec):** 60 seconds of the test suite and of a
   heavy 3D scene from a save state, the same as in [ps1-dynarec.md](ps1-dynarec.md). Build once with all patches,
   once without 0016, once without 0015 and 0016. Keep 0015 only if it is not slower; keep 0016 unless it costs
   more than a frame or two a second in the heavy scene.
2. **The BIOS logo (0012):** turn *Show BIOS Boot Logo* on with a BIOS file; before, it ran under full speed with
   broken sound. Then play a few minutes of two or three games with video streams. A game that freezes after its
   intro or runs slowly points to 0012: delete it and try again.
3. **No BIOS file (0014):** move the BIOS files out of the system folder and start a game. The log must say
   `No BIOS file: loaded the console's own BIOS "/dev_flash/ps1emu/ps1_rom.bin"`, and the game must start. Put a
   BIOS file back: the log says `Loaded BIOS "...scph..."`. Set the core's BIOS option to *HLE*: the log says
   `Using HLE BIOS`. Old save states must still load.
4. **A `.cue` in another case (0013):** on the internal disk, rename a `.bin` to capitals without touching its
   `.cue`; the game must start and the log say `.cue: opened ...`.
5. The games that the two forks' release notes name for fixes 1, 2, 5, 6, 7 and 9, if the owner has them.

Then, larger and still inside the core:

- **The software renderer on the PPU's second hardware thread** (`48e866a6`, with the `lwsync` barriers of
  `71fb831f`). [ps1-dynarec.md](ps1-dynarec.md) says drawing is what pushes heavy frames past 16.7 ms, so this aims
  at what we measured. It would share that thread with RetroArch's audio thread: measure.
- **The PS3's own BIOS as the fallback** (step 1d): **done as core patch 0014 on 27 December 2026, not yet run on a
  PS3.** The file is read in `psxMemReset()` (`libpcsxcore/psxmem.c`), after the BIOS files of all three regions and
  only when none was loaded; `prepare_bios()` in `frontend/libretro.c` switches it off when the player chose *HLE*.
  It wants the same first bytes as the core's `bios_probe()`; if the PS3's file starts otherwise, the log says
  `is not a PS1 BIOS` and the built-in BIOS is used. [docs/bios.md](../bios.md) does not mention it yet: add a line
  once it has run on a console.
- **A software renderer on the SPUs, at 1x, 1.5x or 2x** (`ps3/src/spu_poly.c`, `ps3/spu/poly_*`). Not foreseen
  above. It draws into the core's ordinary VRAM, so it needs no RSX context and no shared RSX memory. It needs an
  `spu-gcc` step in our build, core options in place of its settings, a guard against RetroArch's PlayStation Move
  code (which can claim five SPUs, see [n64-core-memory.md](n64-core-memory.md)) and about 4 MB of main memory at
  2x. **Try it before step 1e.**
- **Step 1e from this source:** its RSX renderer (`ps3/src/hwr/`, about 4,200 lines) goes to 5x and keeps 120 MB of
  RSX memory for its targets, always sized for the largest scale, plus 34 MB of mapped main memory. RetroRSX has
  about 31 MB free in the shared buffer: the targets must be sized for the chosen scale (about 24 MB at 2x, not
  measured) and its hybrid fallback dropped. It uses RSX labels 200, 201 and 204; RetroArch owns 198 and 199.
- Leave its threaded recompiler: its own notes call it experimental and say it can freeze games.

**Checked on 27 December 2026:** its `psl1ght-patches/0001` declares the registers that PSL1GHT's RSX
command-buffer callback changes; its notes say that without it GCC 11 and later make the RSX hang after about
1,000 frames. The PSL1GHT we build with already has that fix from upstream: `rsx_function_macros.h` of the pinned
toolchain lists the registers and `"memory"` as changed by the callback. No patch of ours is needed.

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

Add PSXonPS3 and its author, and the author of the second source for what comes from there, to [docs/credits.md](../credits.md) with the first patch that uses its code, and say in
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

- **Dreamcast:** back in the build on 28 December 2026, with NotDC moved 10 commits on (to `f72726e`, 16 December). Those
  commits bear on all three faults: the order of the sound processor's writes (missing sounds), idle loops and native
  vertex loops (speed), and the mark NotDC leaves in a framebuffer that a game uses as a texture (wrong colours). A
  console that ran the old core kept NotDC's old settings in `system/dc/NotDC.cfg`, so the core now sets such a file aside.
  **Nothing of this has run on a PS3:** RPCS3 can't run the recompiler and says nothing about speed. What remains is
  [the owner's play test](dreamcast-core-next.md#the-play-test-on-the-ps3), recorded with [live sound and video](live-av.md);
  if a fault is still there, the recording and the log say where to look. Open after that: NotDC's page-fault memory access
  can't open its window inside RetroRSX as it is built now ([why](dreamcast-core-next.md#the-10-commits)).
- **GameCube:** two blockers, both in [gamecube-core-next.md](gamecube-core-next.md). The private core's engine is
  GPL v2 only, so it can't be released; and it ran a demanding scene at about half speed with no easy gain left.
  A releasable core needs another engine, or the separate application started from RetroRSX's list as before.
  Decide which with the owner before any work.

## 4. Better cores we already ship

- **10 of the 49 system and core pairs** have never run on a PS3 ([docs/cores.md](../cores.md#ps3-test-results)).
- **Sega System 32:** the core builds; no game has run on a PS3 ([fbneo-system32-next.md](fbneo-system32-next.md)).
- **Save states** freeze in two cores (known issues of 0.2.56).
- **HEN:** a tester reported on 26 December 2026 that RetroRSX works on HEN (which version and which cores, not said).
  Still unmeasured there: the recompilers of PS1, 32X and N64, which need HEN's PS3MAPI.
- **exFAT drives** are tested on disk images only.
- The rest of the open list is in [verification-2026-12-19.md](verification-2026-12-19.md).

## 5. Pull requests 8 and 9

Both are done: each was built again by hand, released in [0.3.0](../../changelog/0.3.0.md) and then closed, with
its author credited in the release notes. Nothing waits here.

| Pull request | What | What 0.3.0 has |
| --- | --- | --- |
| [8](https://github.com/HunterBowTen/retroarch-ps3/pull/8), by Olliek5 | Games from a ps3netsrv share | `src/net-share/` and the fork's `retrorsx/` code, with **Main Menu → PS3 Net Server** ([user page](../ps3netsrv.md)). Tested over Wi-Fi only; not on HEN |
| [9](https://github.com/HunterBowTen/retroarch-ps3/pull/9), by Gabarsolon | DOSBox with a recompiler | `cores.txt` points to ps3-dosbox, the default DOS core, with the gamepad as keyboard and mouse and a one-time reset of the two old options. Not tried on HEN, nor with a game at more than 320×200 ([testing notes](ps3-testing.md#the-dos-core-in-rpcs3), [pad notes](ps3-testing.md#the-dos-cores-pad-as-a-keyboard)) |

A new pull request follows [CONTRIBUTING.md](../../CONTRIBUTING.md).
