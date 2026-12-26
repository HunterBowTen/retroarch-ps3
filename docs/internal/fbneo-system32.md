# Sega System 32 in FinalBurn Neo

State on 24 December 2026: a System 32 build of FinalBurn Neo starts on the PS3 and in RPCS3 and goes back
to the menu. No game has run in it yet, so its speed is unknown and its line in `cores.txt` is commented out.

## Why not the full core

The full core (`fbneo`) links since RetroArch's makefile has `--no-toc-sort` (see [the TOC limit](toc-limit.md)),
but it is too big. `ppu-size` of RetroArch with each core, before a game is loaded:

| Core | Text | Data | Zero-filled | Total |
| --- | --- | --- | --- | --- |
| `fbneo` (full) | 74.2 MB | 15.3 MB | 102.6 MB | 192.1 MB |
| `fbneo_segas32` | 18.5 MB | 0.6 MB | 1.8 MB | 20.8 MB |

A program gets 209 MB. 64 MB of the full core is one table (`MapStore` in `tms34_intf.cpp`) for a processor
System 32 does not have. The full core was not run either: that it fails for memory is an estimate.

## The subset

- `patches/cores/FBNeo/0003-sega-system-32-subset.patch` adds `Makefile.segas32`: the System 32 and Multi 32
  driver (`d_segas32.cpp`) with its V60, V25 and Z80 processors and sound chips. The YM2203, YM2608 and YM2610
  files are there only because `fm.c` calls them.
- `patches/core-info/0002-fbneo-segas32.patch` adds its info file.
- The core has 60 sets, among them Golden Axe: The Revenge of Death Adder (`ga2`), Arabian Fight
  (`arabfgt`), Spider-Man (`spidman`), SegaSonic The Hedgehog (`sonic`), OutRunners (`orunners`) and Rad Mobile
  (`radm`). One, `as1`, is marked not working by FinalBurn Neo.
- ROM sets must match FinalBurn Neo's own names, which can differ from MAME 2003-Plus's: Spider-Man is
  `spidman` here and `spidey` there.

To build it, uncomment `arcade-segas32` in `cores.txt` and run `scripts/build.sh arcade-segas32`.

## Left to do

The test cases are in [System 32 tests on the PS3](fbneo-system32-tests.md); the order of work, with what Nintendo 64
taught, in [next steps](fbneo-system32-next.md).

1. Run `ga2` on a PS3 and measure its FPS (`ps3.py load fbneo_segas32 ...`, `ps3.py fps`), then a racing game
   (`radm`) and a Multi 32 game (`orunners`), which draws two screens.
2. If it is fast enough, uncomment the line, add a row to `docs/cores.md` and `docs/bios.md`, and decide on a
   games folder and system list in `scripts/playlists.py`. If not, record the FPS here and in
   `removed-cores.md`.
