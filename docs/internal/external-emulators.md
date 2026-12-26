# External emulators

Built on 24 December 2026.

**Salsa64's launcher was taken out on 26 December 2026:** Nintendo 64 is a core now ([for players](../nintendo-64.md)). No launcher ships;
what is said about Salsa64 below is kept for the record.

**NotDC's launcher was taken out the same day:** RetroRSX has [its engine as a core](dreamcast-core-next.md), and NotDC 0.8.3 couldn't open the chosen game.
What is said about NotDC below is kept for the record.

**GameCube (PlayCube) was left for a later release on 25 December 2026.** To put it back, move its info file from
`src/external-emulators/later/` to `info/`, and its row in `scripts/playlists.py` from `LATER` to `EXTERNAL`. What is said about it below is kept.

## How it works

Each emulator has a small launcher program, `USRDIR/cores/external_<id>_libretro_psl1ght.SELF`, with an info file.
RetroArch treats it as a core: lists, history, *Load Core* and scanning need no code of their own. RetroRSX starts
it with the game as its argument. The launcher tells the emulator which game was chosen, starts it, or shows a
system message and goes back to RetroRSX.

| Where | What |
| --- | --- |
| `src/external-emulators/emulators.c` | the emulators, and how each is told which game to open |
| `src/external-emulators/main.c` | the launcher |
| `src/external-emulators/info/` | the info files |
| `EXTERNAL` in `scripts/playlists.py` | the game lists |
| `scripts/external-emulators-test.sh` | tests on the computer what the launchers write |
| Fork: `retrorsx/external.h` | RetroRSX must never start *with* a launcher: not as salamander's first core, nor as the core it remembers |
| Fork: `retrorsx/playlists.c` | a list with `internal_content_dir` uses only the system's USB drives and that folder |

A build from a RetroArch without `retrorsx/external.h` leaves the launchers and lists out.

## Starting a program on a real PS3

`sysProcessExitSpawn2` starts ordinary SELFs only. A package's `EBOOT.BIN` is an NPDRM program: NotDC's author writes
that the spawn does not start it (`ps3_main.cpp`), and webMAN MOD's author got an error with Salsa64's
([issue 25](https://github.com/ricowp81/Salsa64/issues/25)). **RPCS3 starts both, so it can't show this problem.**

The launcher therefore starts the emulator's `RELOAD.SELF`, a plain copy, where the package has one (NotDC). For an
`EBOOT.BIN` (PlayCube, Salsa64, and the way back to RetroRSX) it uses `sysNpDrmProcessExitSpawn`, then the plain
call. This has not run on a PS3 yet: check it first there.

## What each emulator does with a game

| | PlayCube 1.0 | NotDC 0.8.3 | Salsa64 0.2.16 |
| --- | --- | --- | --- |
| Title ID | `SCZG00001` | `NOTDC0000` | `SLSA00064` |
| Arguments | ignored (`main` overwrites `argc` and `argv`) | only `argv[0]`, taken as its own path | `argv[1]`: the game; not used here |
| Told through | `USRDIR/data/ultimo.cfg`: the last game's path, one line, under 256 bytes | nothing yet; later `roms.txt` beside `PARAM.SFO` ([issue 260](https://github.com/Mayo1970/NotDC-PS3/issues/260)) | `rom.txt` beside `PARAM.SFO`, up to 250 characters, deleted once read |
| Effect | its list opens on that game | its disc browser opens | the game starts |
| Finds games in | `GCISO`, `gamecube`, `roms/gamecube` on `/dev_hdd0` and USB, `games` on USB, one level deep | `/dev_hdd0/data/NotDC/discs`, and any folder on USB | `/dev_hdd0/salsa64`, `salsa64` on USB; a game it is told of may be anywhere |
| Source | its own changes not public; built on [HarissaCube](https://github.com/kernel64/HarissaCube) (GPLv2 only), see below | GPLv3; [as a core](dreamcast-core-memory.md) | GPLv2 or later |

- PlayCube compares the whole path, so `ROMS` on USB is written as its own `roms`. `/dev_hdd0` tells the cases
  apart, which is why the internal drive has the emulator's folder and not `/dev_hdd0/ROMS`.
- `roms.txt` is written only for versions after 0.8.3: an older one would leave it for a later version to open.
  When that version is out, check that it reads the file as we write it.
- Salsa64 ignores `rom.txt` when it also gets an argument, and would then leave the file behind, so it gets only
  the file. That is what webMAN MOD uses and what its author tested on a PS3. The rest of its column is from its docs.
- RPCS3 (0.0.44) refuses both of NotDC 0.8.3's programs with "Invalid or unsupported file format", even when it
  boots them directly: test NotDC on a PS3.
- PlayCube's file is internal to it: check it again with each new version.
- PlayCube 1.0 contains HarissaCube's code: 562 of the 836 longer texts in HarissaCube's `core/` are in its program word
  for word, and the fonts in `data/sys` are the same files. For a GameCube core, start from that source, not from PlayCube's
  program: 64 of its 70 `core/` files compile with PSL1GHT unchanged. It lacks the PS3's RSX, SPU and code cache parts.
  RetroArch is GPLv3, so a core linked with GPLv2-only code can't be released without its author's permission.

## Tested in RPCS3, 24 December 2026

| Test | Result |
| --- | --- |
| The three lists appear and fill with *Refresh All Playlists* | yes |
| GameCube: choose the second of three games | PlayCube 1.0 opens with it selected |
| Nintendo 64: choose a game | a stand-in for Salsa64 starts; `rom.txt` names the game |
| The real Salsa64 0.2.16 | the launcher starts it, then its CPU test crashes RPCS3; on a second start, by hand, it skips the test, reads such a `rom.txt`, deletes it and opens that game (an empty file, so no picture) |
| Dreamcast: start a game | the launcher picks `RELOAD.SELF`; RPCS3 can't run it |
| Emulator not installed | the message shows; OK goes back to RetroRSX's menu |
| First start of the portable package, no core remembered | RetroRSX's menu, not a launcher |
| `retroarch-salamander.cfg` after starting a launcher | still RetroRSX's own core |

Open: everything on a PS3, real games.

## Add an emulator

1. Find out how it takes a game: an argument, a file, or nothing.
2. Add a row and its function to `emulators.c`, `info/external_<id>_libretro.info`, and a list to `EXTERNAL`.
3. Add the system to `ps3_playlists_by_popularity` in the fork's `menu/menu_displaylist.c`, or its list comes last.
4. Extend `tests/external-emulators/test.c`, then run `scripts/external-emulators-test.sh` and
   `scripts/thumbnail-names.py` (box art names).

