# Dreamcast inside RetroRSX: next steps

A handoff, written on 24 December 2026 after the Nintendo 64 core went through the same steps. Goal: Dreamcast games start from
their list and run inside RetroRSX, with its menu over them, at the speed of the separate NotDC application or better.

**Read first:** [ps3-testing.md](ps3-testing.md), [dreamcast-core-memory.md](dreamcast-core-memory.md) (what was measured),
[n64-core-memory.md](n64-core-memory.md) and `src/n64-core/` (the core to copy from),
[external-emulators.md](external-emulators.md) (the list as it is now: it starts the separate application).

## USA discs ran in PAL (30 December 2026)

Found in the owner's play test on the PS3, with a flash file whose TV system is PAL: two USA games ran the whole time at 50 fields a
second (`VPS:50.06(PAL480i50.00)`), 17% slow, and two more showed PAL until they set NTSC themselves. The log said `broadcast=0` (NTSC)
all the same. Logs: `~/.playwright-mcp/output/dreamcast-ps3-2026-12-30/r1-*.log` on the development Mac.

**Cause, two faults in NotDC's source, both read in the code:**

1. **The choice was undone before the BIOS read it.** NotDC writes its choice for the disc (region, language, TV system) into the loaded
   flash, and before each save of `dc_flash_wb.bin` it writes the file's own bytes back (`dc_flash_restore_region`, `dc/flash_fix.cpp`), so
   that the choice never reaches the file. It never put the choice back after the save. In NotDC's own application that save comes when the
   player leaves. In our core the processor's `Run` returns after every field, so the save after `Run` in `EMU_CPU_START` (`dc/dc.cpp`) comes
   after the first field: in the logs `SaveSh4FlashromToFile: saved flash` stands before `Dreamcast emulator started`, with the BIOS at
   `pc=A0000016`. From there the BIOS read the file's PAL.
2. **Every GD-ROM "listed" all three areas.** The image readers write `JUE` over the area symbols of IP.BIN (`PatchRegion_0`,
   `plugs/ImgReader/common.cpp`), so that the BIOS starts any disc, and `apply_disc_meta` read the symbols through the same reader. So
   `[flash] region 1 fits disc area 'JUE     '` was in the log of all five games, and it said nothing about the disc: the USA discs on the Mac
   have ` U      ` in their track 3. With fault 1 fixed alone, a disc of Europe alone would have got NTSC.

**Fix:** [0003](../../patches/cores/NotDC-PS3/0003-flash-save-keeps-the-running-values.patch) puts the choice back after each save
(`dc_flash_reapply_region`); the file still gets its own bytes. [0004](../../patches/cores/NotDC-PS3/0004-flash-follows-the-discs-own-area.patch)
keeps the disc's own symbols before `PatchRegion_0` changes them and gives those to `dc_flash_set_region`. The rule itself is NotDC's and is
unchanged (Broadcast DISC, the default): NTSC for a disc that lists Japan or the USA, PAL for one that lists Europe alone; `Broadcast=1` (NTSC)
or `2` (PAL) in `system/dc/NotDC.cfg` still wins. The choice is made when the flash is loaded, at the reset, before the processor starts.

**In the log of the next PS3 run** (`grep -E '\[disc\] area|Broadcast DISC|the console keeps|VPS:'`):

```
[disc] area symbols ' U      ' on the disc; the BIOS and the game read 'JUE     '
[flash] Broadcast DISC: NTSC for disc area ' U      ' (flash file: 1), set before the BIOS starts
[flash] save done with the flash file's own values; the console keeps region=1 language=1 broadcast=0
```

and then no `VPS:` line with `PAL` for a USA disc: the first one or two may say `VGA480p` (the picture chip before the BIOS has set it up),
the rest `NTSC480i`.

**Tested:** `scripts/dreamcast-flash-test.sh` runs NotDC's `dc/flash_fix.cpp` on the Mac, on a flash built in memory: 22 checks of the
choice for each kind of disc and flash file, of the rows that override it, and of what the file and the console hold after one save and after
two. The core builds.

**Not verified until the PS3 run:**

- That the BIOS, with the composite cable (`Dreamcast.Cable=3`) and the TV system byte at NTSC, sets up NTSC, and that the two games which
  stayed in PAL follow it. No BIOS runs on the Mac. It is what NotDC's own application does, by its author's notes.
- Patch 0004's part in the image reader: read, compiled, not run (the test covers the choice, not the reader).
- **The European game of the test lists all three areas** (`JUE` is on its disc: its number ends in `50`, the European form, and the log's
  line was true for it by accident). By the rule it now gets NTSC from the flash, as a Japanese or USA console would give it. It ran in PAL
  on 24 and 30 December only because of fault 1. If it should stay in PAL, the rule needs one more case (a European product number), or
  `Broadcast=2` for that game.
- A disc of Europe alone on a flash file of another region now also gets Europe as its region, as NotDC meant it; before, the region never
  changed. Not seen on a console.

## Back in the build (28 December 2026)

On 25 December the owner played a Sonic game with it on the PS3: sound problems, frame drops and texture errors, too many to ship.
The speeds below came from the log and screenshots; nobody had listened or played before. The owner took Dreamcast out of 0.2.56. The
log of that session was not saved.

On 28 December the core went back into the build, on the branch `release-0.3.x`, with NotDC moved 10 commits on: from `5d81924`
(13 December) to `f72726e` (16 December), the head of NotDC's `main`. **It has not run on a PS3 since.** What is left is
[the owner's play test](#the-play-test-on-the-ps3). In `docs/cores.md` its row says Untested until then.

What changed with it:

- `cores.txt`: the row without `#later`, with the new commit. `scripts/playlists.py`: its list is back (42 lists). The settings are back in
  `defaults/config/NotDC/NotDC.cfg`. The docs and the counts in `scripts/check-docs.py`: 47 cores, 49 pairs, 10 untested.
- `patches/cores/NotDC-PS3/0001-libretro-core.patch`: made again for the new commit. Only its part of `dc/mem/_vmem.cpp` is different: NotDC now asks for its
  [page-fault window](#the-10-commits) there, and our part (the Dreamcast's memory is kept from one game to the next) had to go around it.
- `patches/cores/NotDC-PS3/0002-core-knows-its-commit.patch`, new: the build passes NotDC's commit to the core as `NOTDC_COMMIT`.
- **NotDC's old settings file hid NotDC's new settings.** NotDC keeps its own settings (the rows of its menu, which RetroRSX does not show) in
  `system/dc/NotDC.cfg`, and writes all of them with the values of that day. The old core left `JitFastmem=1`, `SpeAicaDefer=1` and `MmuPref=1` there
  (seen in RPCS3); the new values are 2, 2 and 2, and the old file would have won. So `src/dreamcast-core/libretro.cpp` now writes the commit into that file
  (`[retrorsx] NotDC.Commit`), and a file with another commit or none is renamed to `NotDC.cfg.old` before NotDC reads it. Log line:
  `NotDC.cfg was written by another NotDC: set aside, this one's defaults apply`. This happens again at every later change of the commit.
- A new core option, **Memory access by page fault** (On; applies when a game starts). Off gives NotDC's setting of before (checked fast memory access).
  For the case that the new way freezes a game on a PS3.
- The log names the commit: `[Dreamcast] NotDC f72726e; processor: ...; SPUs: ...; drawing thread: ...; memory by page fault: ...`.

### The 10 commits

Read through GitHub, 28 December 2026. "Recompiler only" means: RPCS3 can't show it.

| Commit | What it changes | Bears on |
| --- | --- | --- |
| `815552f` | Memory access by page fault, on by default (`JitFastmem=2`): the recompiler reads and writes the Dreamcast's memory without a check, in a 512 MB window; a fault handler rewrites the access that misses | Speed. Recompiler only. **Probably not active inside RetroRSX**, see below |
| `6495b3b` | Missing sounds: `SpeAicaDefer=2` (ORDER). Every write into the sound memory waits behind the held ones on the sound SPU, so a sound driver's start flag can't arrive before its data. Also a row to skip timer polling loops (off here) | **Sound**, with SPUs on |
| `7b802a9` | The vertex loop of Sega's NAOMI model library runs as native code (on) | Speed, in games that use that library. Recompiler only |
| `20601dc` | Videos start at full speed (JIT FMV X30); the idle thread of the CRI sound and video library skips its empty turns (on). Two more rows, off | **Frame drops**, and sound where the library plays it. Recompiler only |
| `7fefca4` | The same vertex loop for version 0.8 of the library (on) | Speed. Recompiler only |
| `7ac07e8` | The wait rule with the MMU on, and the Direct3D vertex loops of Windows CE games as native code (on) | Speed in Windows CE games. Recompiler only |
| `7f1191e` | MMU prefetch DIRECT (`MmuPref=2`); a page cache row (off) | Speed in Windows CE games. Recompiler only |
| `deb708c` | The NAOMI library's strip loop as native code (on); timer polling loops skipped (now on) | Speed. Recompiler only |
| `a32e2e1` | The CRI idle skip also for the timed form of that thread (`JitCriIdle=2`); its text lists many games that use it | **Frame drops**. Recompiler only |
| `f72726e` | The mark NotDC writes into a finished framebuffer moves from its first word to the last word the picture chip writes (`FbMarkSof2=2`). The mark in the first word showed up as wrong (green) texels in games that use the framebuffer as a texture. Also a dump of texture filters for the log | **Textures** |

All the new defaults are in `ps3/ps3_presets.cpp`, which is linked into our core: they reach it, once the old settings file is out of the way.

**The page-fault window.** NotDC asks the kernel for a 512 MB range of addresses below 2 GB and for page-fault notifications (lv2 system calls). In RPCS3,
inside RetroRSX, the kernel gave it `0x80000000` and `0x70000000`, both too high: RetroRSX's own start already holds `0x40000000` to `0x60000000` (its
libraries, the heap and the RSX context). NotDC then logs `[pfmem] OFF, JIT Fastmem ON instead` and goes on as the old pin did, with the checked access.
The separate NotDC application opens the window first of all in `main()`. A PS3 gives out the same ranges, so expect the same there; **the play test's log will
say** (`[pfmem]` lines). To make it work, the window would have to be opened before RetroArch sets up the RSX: a change in the RetroArch fork, not made.

### Tested in RPCS3 (28 December 2026)

**RPCS3 runs NotDC's interpreter only.** It can't run the code NotDC's recompiler writes, and its speed is the Mac's. Nothing below says anything about the
speed, the sound or the textures of a game on a PS3. There is no `dc_boot.bin` on the Mac, so no game and no BIOS has run: only our test program `pvrtest.elf`.
Screenshots, logs and recordings: `~/.playwright-mcp/output/dreamcast-2026-12-28/` on the development Mac.

| | Old pin `5d81924` | New pin `f72726e` |
| --- | --- | --- |
| Test program, SPUs off | picture, 60.0 fields a second | the same picture, 60.0 |
| Its sound (RPCS3's output, 3 s) | peak 10800, rms 7634 | the same numbers |
| Test program, SPUs on (RPCS3's SPU decoder set to the dynamic interpreter) | 60.0; sound peak 11906, rms 8416; 300 of 300 draw jobs, none late | 60.0; the same sound numbers; 300 of 300 |
| Memory left, first start, SPUs off | 52,996 KB | 52,356 KB (640 KB less) |
| Memory left, SPUs on | 41,220 KB | 40,580 KB |
| NotDC's self-test | | 19,515 checks, 0 failed |

With the new pin only:

- From its list (Playlists, Sega - Dreamcast, the test program, Run): picture and sound.
- Controller: the test square changes its colour with each button held.
- Quick Menu over the game and back: the picture and the sound go on. Reset from the Quick Menu: NotDC resets and loads the program again; picture and sound.
- Close Content: the menu, no crash. Five starts in one run: memory left 52,356, 51,332, 49,284, 50,308, 50,308 KB; the Dreamcast's memory is asked for once.
- A disc image with no `dc_boot.bin`: `Dreamcast: the BIOS is missing. Copy dc_boot.bin to system/dc`, then the menu.
- The old settings file was set aside at the first start, and the new one has `JitFastmem=2`, `SpeAicaDefer=2`, `MmuPref=2`, `JitCriIdle=2`, `FbMarkSof2=2`.
- [Live sound and video](live-av.md) works with this core in RPCS3 (an `AVTAP=1` build, recorded inside the container). 30 s of the test program: no
  dropout, no click, no block lost; 60.0 flips a second; 0 late frames without pictures, 4 of 1,729 with them. It tells that the core's sound reaches the
  mixer without gaps and that each picture is shown once. It can't tell a missing sound from silence the game wants, or a wrong texture from a right one:
  for those, listen to `sound.wav` and look at `video.mp4`. And in RPCS3 its numbers are the Mac's.

The split of a field's time between `emulation` and `frontend` in the log differs from run to run in RPCS3 with the same total (5.6 + 11.0 ms, 12.0 + 4.6 ms):
RPCS3's frame limiter, not the core.

### The play test on the PS3

Not done. Nothing was sent to the console on 28 December.

1. **Install.** `scripts/build.sh --all`, then `scripts/ps3-test/sync-build.py` with RetroRSX closed; or install the package. For numbers,
   `AVTAP=1 scripts/build.sh --retroarch ../RetroArch --all` and the build in `build/avtap/` (never give that one to anyone). `dc_boot.bin` (and `dc_flash.bin`)
   in `system/dc`. Turn the log on (`scripts/ps3-test/dreamcast.py install` does it, and sets Recompiler, SPUs On).
2. **Start the game of 25 December** from the Sega - Dreamcast list: the same one, so the three faults can be compared. Play to where they were:
   the title, the first level with its sound effects and voices, a video.
3. **Listen** for sound effects or voices that are missing or cut short, crackle, and music that stops. **Look** for wrong colours (green) on surfaces that show
   a copy of the screen or of an earlier picture, textures that flicker or are missing, and for dips: in the level, at the start of a video, when a new scene loads.
4. **Record** while it happens, on the Mac: `scripts/ps3-test/avtap.py record OUT --secs 60 --size 0x0` (sound and frame times only, lightest), then once more
   without `--size` for the pictures; `avtap.py report OUT`. Dropouts, clicks and late frames are in the report, with their times; `sound.wav` and `video.mp4` beside it.
5. **Read the log** (`scripts/ps3-test/dreamcast.py report`):
   - `[Dreamcast] NotDC f72726e; processor: recompiler; SPUs: on; ... memory by page fault: on`: the right core and settings.
   - `NotDC.cfg was written by another NotDC: set aside`: once, at the first start after the update.
   - `[pfmem] window ...` and either `[pfmem] ON` or `[pfmem] OFF, JIT Fastmem ON instead`: whether the page-fault window opened.
   - `[criidle] found at ...`: the game uses the CRI library and the idle skip is at work. `[fbmark]`: where the framebuffer mark went. `[tpoll]`: skipped timer loops.
   - `[Dreamcast] field N: ... fields/s ...; ms per field: emulation ..., frontend ...; memory left ... KB`, one for every 60 fields: the speed, and the memory.
     On 25 December 17 to 25 MB were left in that game; the new core holds about 0.6 MB more.
6. **If a game freezes or the screen stays black** with the new core: Quick Menu, Core Options, Memory access by page fault, Off, and start the game again.
   Then SPUs Off, then Interpreter, to find which part it is.
7. **Then:** if it plays well, change its row in `docs/cores.md` (and the counts there, in `docs/features.md` and in `scripts/check-docs.py`). If not,
   keep the recording and the log, and [take it out again](#to-take-it-out-again).

### Open

- The play test above. No game and no BIOS has run with the new pin anywhere.
- The page-fault window inside RetroRSX ([above](#the-10-commits)).
- The recompiler, the native loops and the idle skips of the 10 commits have never run in our core.
- `scripts/ps3-test/rpcs3.sh running` says yes when nothing runs (its `pgrep` finds its own shell). Use `ps -eo args | grep "[A]ppRun"` in the container.

### To take it out again

As on 25 December: `#later` after `dreamcast` in `cores.txt`; comment out its row in `scripts/playlists.py` and change the check in `tests/playlists/run.py`;
move `defaults/config/NotDC/NotDC.cfg` to `src/dreamcast-core/core.cfg` (and `CONFIG` in `scripts/ps3-test/dreamcast.py`); take its rows out of `docs/cores.md`,
`docs/features.md`, `docs/bios.md`, `docs/usb-drives.md` and its section out of `docs/playing-games.md`; the counts in `README.md`, `docs/installing.md`,
`docs/building.md`, `docs/ps3-test-checklist.md` and `scripts/check-docs.py` go down by one (46 cores, 48 pairs, 9 untested, 41 lists). Its `dc-sonic` sample
stays in [ps3-samples.tsv](ps3-samples.tsv).

## Where it stands

- **Engine:** [NotDC](https://github.com/Mayo1970/NotDC-PS3) 0.8.3, GPLv3, so a core could be released. The source is in
  `build/dreamcast-inputs/notdc-083.tgz` on the development Mac. It compiles with this project's toolchain.
- **Memory:** 36.5 MB to spare on paper, if NotDC and RetroRSX share one RSX buffer.
- **The core is in the build** (since 24 December 2026, with a break from 25 to 28 December): a row of `cores.txt`, built by `scripts/build.sh dreamcast`. NotDC's source with
  [our patches](../../patches/cores/NotDC-PS3/), the libretro side in `src/dreamcast-core/`, its info file in `patches/core-info/0003-notdc.patch`,
  its settings in `defaults/config/NotDC/NotDC.cfg`. Tested with `scripts/ps3-test/dreamcast.py` ([what was built](#built-so-far)).
- The launcher for the separate NotDC application is gone: 0.8.3 couldn't open the chosen game.
- NotDC does not start without the player's own BIOS file, `dc_boot.bin`. `dc_flash.bin` is optional.

## Built so far

24 December 2026. The core has picture, sound, controller, SPU programs, reset, Close Content and its list in the menu.

| | RPCS3 | PS3 |
| --- | --- | --- |
| Test programs, interpreter | 59.9 fields a second | **28.1 with SPUs off, 28.5 with them on** |
| Test program, recompiler, SPUs on | can't run generated code | **59.9 fields a second**, full speed; emulation 1.8 ms a field instead of 34.8 |
| Sonic Adventure (Europe, 50 Hz), recompiler, SPUs on | | **about 50 fields a second, full speed**, with dips; emulation 9 to 12 ms a field in 3D |
| Three to five starts in one session | same memory each time | no trend: 29.6 to 33.7 MB left |
| Draw jobs on SPUs | works with the dynamic interpreter; the other modes are RPCS3's own faults | 144 of 144, none late |
| NotDC's self-test | | 19,515 checks, 0 failed |
| Missing `dc_boot.bin` | a message, then the menu | the same, with a real game (`.cue` on the NTFS drive) |

- **Free memory:** 5 MB more since the menu's fonts are split (`scripts/menu-fonts.py`): the Chinese and Korean characters are in two files of their own, which
  RetroArch loads when a text needs them.
- **The recompiler runs on the PS3** (24 December 2026, evening), from the program's own text segment, at the first try and without a freeze. Reset, Close Content and
  a second start work; 23.5 MB of memory left, 25.6 after the log fix below. Step 5 is done, and no PS3MAPI memory is needed.
- NotDC wrote two lines into the log at every field with the recompiler: the filter in `libretro.cpp` missed them, because GCC turns `printf` into `puts`. Fixed.
- **The first commercial game runs** (24 December 2026, evening): Sonic Adventure (Europe), `.cue` with three tracks on the NTFS drive, with the owner's `dc_boot.bin` and
  `dc_flash.bin`. From its list through the TV setting, the title, the demos (Red Mountain is one), the menus and a new game to the fight with Chaos 0. About 25,000 fields,
  no freeze. The 3D scenes draw 30 pictures a second. Speed reports, one for every 60 fields:

  | | Reports | Median | Mean | Below 47 | Below 40 |
  | --- | --- | --- | --- | --- | --- |
  | Title and demos | 168 | 49.9 | 48.1 | 29 | 16 |
  | New game, with its scenes and the first fight | 107 | 49.9 | 48.3 | 16 | 7 |

  The slowest second was 20.4. Not looked into: some dips came while a screenshot was being saved, others may be new scenes being compiled. 17 to 25 MB of memory left.
- **Memory cards work:** the game writes its save into `savefiles/NotDC/vmu_save_A1.bin`, and after RetroRSX was closed and started again it found the file and went straight
  to *Select a file*. The file was new, with no progress in it: going on from a later point in the game is not tested.
- **Reset is a full power-on reset** (`Reset_DC(false)`). With NotDC's "manual" reset a real BIOS hung on a black screen, its processor at `a000011c`: it asks the hardware for a
  reset of the whole console (`SB_SFRES = 0x7611`) and waits for it in an endless loop, and NotDC resets only the peripherals then. Our test programs don't show this. Fixed and
  tested with Sonic Adventure on 24 December 2026, with the core from the 0.2.56 packages: Reset, Close Content and a second start from the list.
- NotDC prefers `dc_flash_wb.bin`, its own copy of the flash, to `dc_flash.bin`. After adding a real `dc_flash.bin`, delete the copy.
- `[CDI] ERROR: bad version` in the log is harmless with a `.cue`: NotDC tries the CDI format first.
- **Not tested:** other games, 60 Hz games, sound by ear, a save with progress, rumble, HEN.

**Next:** more games, a 60 Hz one first: it has 16.7 ms a field instead of 20. Then the dips.

## The limits, and how to get past each

| Limit | Known | Way past it | Settled in step |
| --- | --- | --- | --- |
| **Code memory.** The recompiler writes into the program's text segment | NotDC's author says it works on custom firmware. Salsa64 stopped there on Evilnat 4.91, and our Nintendo 64 core uses PS3MAPI memory instead | Test it with NotDC itself. If it fails: 16 MB from PS3MAPI, as in `src/n64-core/code_cache.c` | 1, 5 |
| **Branch distance**, only with PS3MAPI memory | It lies at `0x60000000`. A direct PowerPC branch reaches 32 MB, and NotDC counts on that between its code cache, the program and its trampolines | Trampolines inside the new memory; calls into the program through the count register. This costs some speed | 5 |
| **Symbol table (TOC)**, 64 KB for one group | **Settled.** Both fit into one group: 54 KB (step 3) | `-fno-data-sections -fno-merge-constants`, RetroRSX's own flags: NotDC's part goes from 52.7 to 20.5 KB. Several groups are no wall either, for code that isn't generated: MAME 2003-Plus runs with them on the PS3 | 3 |
| **RAM** | 36.5 MB left, not counting save states | Share the RSX buffer (8 MB). If code memory comes from PS3MAPI, drop the 24 MB array: 8 MB more. NotDC already has cache sizes of 6 and 12 MB | 2, 5 |
| **Drawing** | NotDC starts the RSX itself, but only in `ps3/ps3_video.c` (663 lines). The renderer and `ps3gl` sit on top of it | Write a second `ps3_video.c` that uses RetroArch's context, as `rsxkit_core.c` does | 6 |
| **Main loop** | The recompiler runs until it is told to stop; a core must return after each picture | Run the emulator on a thread of its own; `retro_run` wakes it and waits for one vertical blank | 4 |
| **SPUs** | NotDC has six SPU programs and wants all six SPUs. RetroArch starts SPURS on five for PlayStation Move | Leave Move out of this core | 7 |

## Rules

- The owner commits. No git command that changes the repository, no worktrees. List the files you touched.
- One session on the PS3 at a time: check `ps3.py status` and the lock. If the lock is held, ask the owner.
- Don't touch the owner's games, saves or settings, and never send `SAVE_STATE` in their games.
- BIOS and commercial games come from the owner and never go into the repository. Ask before any download, with file, source and size.

## Steps

Each step ends with an answer. If it is no, stop and tell the owner before going on.

### 1. Does NotDC itself run well on this PS3? (needs the PS3)

A core can't be faster than the engine it is made from, so measure that first.

1. Find free test programs: the 240p Test Suite has a Dreamcast version, and there is a homebrew scene. Check licence and
   format (GDI, CDI, CHD), and ask before downloading.
2. The owner installs NotDC's package and puts their `dc_boot.bin` where NotDC's README says.
3. Start it and read its log. **Does the recompiler run?** `ps3/ps3_execmem.cpp` has a probe that tries five kinds of memory and
   writes `/dev_hdd0/data/NotDC/execprobe.log`; find out how to turn it on.
4. Note the speed of a homebrew program and of one of the owner's games.
5. On the way, run the open PS3 test of the launcher in [external-emulators.md](external-emulators.md): the same emulator, already built.

**Go on if** games run at a playable speed.

### 2. How much memory can RetroRSX give up? (RPCS3, then the PS3)

This step also decides about [GameCube](gamecube-core-next.md).

RetroRSX takes 38.4 MB: program 9.7, heap in a game 23.1, a short peak of 5 at the start, direct allocations 0.6.

**Measured on 24 December 2026** in RPCS3: every allocation counted with its caller (`--wrap` for `malloc` and its relatives), a Game Boy game,
XMB menu, 720p. Of the 23.1 MB only 11.8 are in use while a game runs, without the RSX buffer:

| Part | MB | Can go? |
| --- | --- | --- |
| Three font files, whole: Ozone's two and XMB's | 7.0 | Yes. Free them when a game starts, read them again for the menu or a message. XMB's isn't needed under Ozone |
| `memalign`, six blocks | 1.6 | not looked at |
| PlayStation Move and keyboard state (`ps3_input_init`) | 1.2 | Yes, in a core without Move |
| All else | 2.0 | No |
| **In use** | **11.8** | |
| Left empty in the heap by the peak at the start | 11.3 | Yes: avoid the peak. The largest single block is a bezel picture being decoded (1920×1080, 7.9 MB) |

The heap never gives memory back to the system, so its size is that of its highest moment: 27.9 MB here. The empty part isn't lost for code
that uses `malloc` afterwards, but it is for large blocks taken from the system (code cache, RSX buffer).

**So about 18 of the 23 MB can be freed:** fonts, Move, and no bezel or other large picture decoded with this core. This is not built yet. Still to
measure: Ozone at 1080p, how long reading the fonts again takes on the PS3 (over one second is too slow), and the result on the PS3 by the `memory left`
line of the N64 core.

**PS3MAPI memory is not extra memory.** On the PS3 the N64 core had 98 MB left with the interpreter and 69 MB with the recompiler:
the 16 MB, the tables and the rest all come from the program's own share.

### 3. Do both fit into one program? (Mac only)

**Done on 24 December 2026: yes.** NotDC 0.8.3 was linked into RetroRSX with a stand-in core that only refers to it. Not run.

| | Result |
| --- | --- |
| Symbol table | 54,920 of 65,536 bytes, one group |
| Program | 77.1 MB, 3 MB less than the two added up. 24 of it are the code cache, 39.9 zero-filled data |
| Names used by both | only `__sys_process_param` and `main` |
| Missing | zlib's `inflate`, for CHD images: RetroRSX has no zlib. Use its own decompressor or add zlib |

NotDC's menu and settings were still in it, so a core will be smaller. Large tables to look at if memory is short: the sound processor's
recompiler (`ARM7_CACHE`, `ARM7_ENTRYPOINTS`, `s_arm_code`: 9 MB, needed only when that runs on the PPU), and `s_ctx` (9.4).

### 4. First picture, slowly (RPCS3)

The interpreter, no SPUs, no recompiler. RPCS3 can't run generated code, so this is the version that can be tested there.

- The emulator on its own thread, one vertical blank per `retro_run`.
- `need_fullpath`: the game stays on the drive.
- Reset, Close Content, a second game. NotDC was written to start once and exit, so look for state that is never cleared.

### 5. The recompiler (needs the PS3)

Text segment or PS3MAPI, by the answer of step 1. **The first start can freeze the console:** ask the owner to be there. Log every step
before taking it, and keep a core option for the interpreter.

### 6. Drawing with the RSX

Replace `ps3_video.c`. Draw into the core's own surface in video memory and hand it to RetroArch. Things that went wrong on the
N64: both sides used label 255, RetroArch's buffer is free only from `io_used` to `io_size`, and state set by the core has to be put
back for the menu. The shaders are in NotDC's source, already compiled.

If a game runs just below full speed, try `video_max_swapchain_images = "3"` for this core before anything else: it took the N64
game Styx from 40 to 59.9.

### 7. Sound, SPUs, saves, controls

NotDC's SPU programs one at a time, each with its PPU version as the way back. Sound through RetroArch. Memory cards (VMU) as files in
RetroRSX's saves folder. Analog triggers. 50 Hz games.

### 8. The menu

**Done:** `cores.txt` and `PLAYLISTS` in `scripts/playlists.py`. The first plan was:

- Build, `stage` and `update` as in [step 5 of the System 32 plan](fbneo-system32-next.md#5-build-and-install). `n64.py stage` removes
  the Dreamcast list, so change that.
- `scripts/ps3-test/menu-play.py "Sega - Dreamcast" GAME`.

## Order and effort

Steps 1 and 2 first: they decide whether the rest is worth it, and step 2 helps every big core. Step 3 is done. Steps 5 and 6 are most of the work.
