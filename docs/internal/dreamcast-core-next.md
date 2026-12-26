# Dreamcast inside RetroRSX: next steps

A handoff, written on 24 December 2026 after the Nintendo 64 core went through the same steps. Goal: Dreamcast games start from
their list and run inside RetroRSX, with its menu over them, at the speed of the separate NotDC application or better.

**Read first:** [ps3-testing.md](ps3-testing.md), [dreamcast-core-memory.md](dreamcast-core-memory.md) (what was measured),
[n64-core-memory.md](n64-core-memory.md) and `src/n64-core/` (the core to copy from),
[external-emulators.md](external-emulators.md) (the list as it is now: it starts the separate application).

## Left for a later release (25 December 2026)

The owner played a Sonic game with it on the PS3: sound problems, frame drops and texture errors, too many to ship. The speeds
below came from the log and screenshots; nobody had listened or played before. The owner took Dreamcast out of 0.2.56. The log of that
session was not saved.

**To put it back:** delete `#later` in `cores.txt`, uncomment its row in `scripts/playlists.py`, copy `src/dreamcast-core/core.cfg` to
`defaults/config/NotDC/NotDC.cfg`, and put back the docs and the counts in `scripts/check-docs.py` (its `dc-sonic` sample is still in
[ps3-samples.tsv](ps3-samples.tsv)).

## Where it stands

- **Engine:** [NotDC](https://github.com/Mayo1970/NotDC-PS3) 0.8.3, GPLv3, so a core could be released. The source is in
  `build/dreamcast-inputs/notdc-083.tgz` on the development Mac. It compiles with this project's toolchain.
- **Memory:** 36.5 MB to spare on paper, if NotDC and RetroRSX share one RSX buffer.
- **The core was in the build** on 24 December 2026, for release 0.2.56: a row of `cores.txt`, built by `scripts/build.sh dreamcast`. NotDC's source with
  [our patch](../../patches/cores/NotDC-PS3/0001-libretro-core.patch), the libretro side in `src/dreamcast-core/`, its info file in `patches/core-info/0003-notdc.patch`,
  its settings in `src/dreamcast-core/core.cfg`. Tested with `scripts/ps3-test/dreamcast.py` ([what was built](#built-so-far)).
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
