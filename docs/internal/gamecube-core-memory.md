# GameCube as a core: does it fit in memory?

Checked on 24 December 2026, on paper and with PlayCube 1.0 in RPCS3. Question: can a GameCube engine run inside RetroRSX
as a core, as the [Nintendo 64 prototype](n64-core-memory.md) does, and not as a [separate application](external-emulators.md)?

**Result: yes** ([measured with a real core](#measured-with-a-real-core)). The first estimate, on paper, was that it is 17 MB over what a
program gets.
A later idea for cuts that cost less, and the order of work: [next steps](gamecube-core-next.md).

## Measured with a real core

**Later on 24 December 2026: it fits, with 19.9 MB to spare on the PS3.** The estimate below was too high. HarissaCube's engine was linked into RetroRSX
([next steps](gamecube-core-next.md#built-so-far)) and run on our own test disc:

| Memory left (KB) | PS3 | RPCS3 |
| --- | --- | --- |
| Before the engine | 171,600 | 176,480 |
| With the engine: 32 MB main, 16 MB sound memory, 2 MB ROM, picture | 116,304 | 121,184 |
| With the recompiler's tables, not cut | 65,104 | 69,984 |
| Game started | 63,056 | 67,936 |
| **Playing, with RetroArch's picture buffers** | **19,892** | 25,796 (after 60 fields) |

- The program holds a 16 MB code cache as well, so that is already counted. A second start gave the same number.
- Not in it: a real game's own use (texture copies), an RSX renderer, and the engine's vertex cache, 48 MB (`VC_BYTES`), which only a hardware
  renderer uses and which has to be made much smaller.
- The recompiler itself did not run: "Memory test" allocates its tables and then plays with the interpreter.

What follows is the estimate from before.

## Main memory

A program gets 209 MB. A GameCube game isn't loaded into memory, so its size doesn't count.

| Part | MB | Source |
| --- | --- | --- |
| PlayCube: program, with its 32 MB code cache | 48.2 | segments of its EBOOT.BIN |
| PlayCube: heap when a game starts, at least | 136.2 | RPCS3's log |
| PlayCube: direct allocations | 0.6 | RPCS3's log |
| **PlayCube alone, at least** | **185.0** | |
| RetroRSX: program | 9.7 | [Nintendo 64 check](n64-core-memory.md#main-memory) |
| RetroRSX: heap in a game, without its RSX buffer | 23.1 | same |
| RetroRSX: direct allocations, short peak at start | 5.6 | same |
| Reserve: thread stacks, system | 3 | estimate |
| **Together, at least** | **226.4** | 17 MB too much |

- **At least:** RPCS3 stopped PlayCube while it was loading, at the first write to its code cache ("Access violation
  writing location 0x200030"), as with Salsa64. What it allocates after that is not counted. On a PS3 it would be more.
- It counts PlayCube's own menu, and one RSX buffer (PlayCube's, 17 MB). RetroRSX's 33 MB would have to go.
- Save states and rewind are not counted.

The engine's own needs, from HarissaCube's source, compiled with PSL1GHT:

| Part | MB |
| --- | --- |
| GameCube main memory (24 MB, reserved as 32) | 32 |
| Sound memory | 16 |
| Font ROM | 2 |
| Recompiler's tables | 50.5 |
| Picture and texture memory in software | 3.6 |
| Code cache | 32 |

## Where it could be cut

| Cut | Saves (MB) | Cost |
| --- | --- | --- |
| Reserve 24 MB for main memory, not 32 | 8 | the engine's address checks count on 32 |
| Code cache of 16 MB | 16 | code is translated again more often: stutter |
| Recompiler's block, link and jump tables by half | 19.5 | same |
| **Together** | **43.5** | about 26 MB left, less what wasn't counted |

These are estimates. How much slower games get can only be measured on a PS3, with a working core.

## Other obstacles

- HarissaCube has no PS3 graphics, SPU or code cache parts. PlayCube has them, but their source isn't public.
- Its licence is GPLv2 only, RetroArch's is GPLv3: such a core could be used privately, not released.

For players GameCube stays a separate application: the licences allow nothing else.

## How it was measured

PlayCube ran in RPCS3 with a 4 MB disc image made for this test (64 bytes of own code, no game data). The heap is
`sys_mmapper_allocate_shared_memory` less what is freed, as in the Nintendo 64 check: 25.1 MB in its list, 136.2 MB at
the crash.
