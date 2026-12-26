# Dreamcast as a core: does it fit in memory?

Checked on 24 December 2026 with [NotDC](https://github.com/Mayo1970/NotDC-PS3) 0.8.3 (GPLv3), built from its public source, in
RPCS3. Question: can it run inside RetroRSX as a core, as the [Nintendo 64 prototype](n64-core-memory.md) does, and not as
a [separate application](external-emulators.md)?

**Result: yes, with about 36 MB of main memory to spare,** if RetroRSX and NotDC share one RSX buffer. With both
buffers only about 3 MB are left. Memory isn't the hard part: the code memory and the drawing are. No core was built.
The order of work is in [next steps](dreamcast-core-next.md).

## Main memory

A program gets 209 MB. A game runs from its disc image, so its size doesn't count.

| Part | MB | Source |
| --- | --- | --- |
| NotDC: program, with its 24 MB code cache | 70.4 | segments of the released 0.8.3 |
| NotDC: heap while running | 60.1 | RPCS3's log |
| NotDC: direct allocations | 0.6 | RPCS3's log |
| **NotDC alone** | **131.1** | |
| RetroRSX: program, heap in a game, short peak at start, direct | 38.4 | [Nintendo 64 check](n64-core-memory.md#main-memory) |
| Reserve: thread stacks, system | 3 | estimate |
| **Together** | **172.5** | |
| **Left** | **36.5** | |

- The heap holds the Dreamcast's own memory (26 MB: 16 main, 8 video, 2 sound), NotDC's RSX buffer (8) and picture
  read-back (4), and 8 MB of display list buffers.
- RetroRSX's RSX buffer (33 MB) is not counted: it would have to go, or hold NotDC's. The Nintendo 64 prototype still has
  both, so that sharing isn't proven yet.
- Not counted: what NotDC takes only in a real game (it allocates little later, by its source), save states and rewind.

For comparison: [GameCube](gamecube-core-memory.md) needs at least 226.4 MB in the same count.

## Other obstacles

- **Symbol table (TOC).** One program has 64 KB for it ([the limit](toc-limit.md)). NotDC uses 56 KB in this build and by its
  notes 65,480 of 65,536 bytes in a release; RetroRSX with the Nintendo 64 core uses 32 KB. **Later the same
  day: they do fit,** built with RetroRSX's flags ([step 3](dreamcast-core-next.md#3-do-both-fit-into-one-program-mac-only)).
- **Drawing.** NotDC starts the RSX and shows its pictures itself, and its SPUs write into video memory. A core has to use
  RetroArch's context, as `rsxkit_core.c` does for the Nintendo 64. Here that is more code.
- **SPUs.** It runs six SPU programs, so it wants all six SPUs. PlayStation Move would be left out.
- **Code cache.** It writes to the program's text segment. Only its author's word says that this works on custom firmware;
  [Salsa64 stopped there](n64-core-memory.md#recompiler). PS3MAPI memory would be the other way.
- **Licence.** GPLv3, as RetroArch: a core could be released.
- **BIOS.** It needs the player's own Dreamcast BIOS file. NotDC's saves and settings are its own.

## How it was measured

RPCS3 refuses the released package, so NotDC was built from the 0.8.3 source with this project's toolchain. Its data area is
40.7 MB, against 40.8 in the release. Changes in that build: no menu text and no screenshots (FreeType and libpng were
missing), and placeholders for two SPU sound programs, whose source crashes the SPU compiler here. Both recompilers were
off, since RPCS3 can't run generated code; their memory is part of the program and so counted. It ran a 16 byte test program
with an empty BIOS file: this starts all of NotDC, but shows no picture and is no test of a game.
