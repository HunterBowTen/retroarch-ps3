# Nintendo 64 as a core: does it fit in memory?

Checked on 24 December 2026, first on paper, then with a [prototype](#prototype). Question: can the engine of [Salsa64](https://github.com/ricowp81/Salsa64)
0.2.16 (GPLv2 or later) run inside RetroRSX as a core, not as a [separate application](external-emulators.md)?

**Result: yes on paper, with about 24 MB of main memory to spare.** A prototype runs in RPCS3
and takes less than the estimate. Its recompiler is built in but has not run yet: RPCS3 can't run it, and nothing has
been tried on a PS3.

## Main memory

A program gets 209 MB (214,016 KB: Salsa64's log in RPCS3, and its author's measurement on a PS3).

| Part | MB | Source |
| --- | --- | --- |
| RetroRSX: program | 9.7 | segments of the menu-only SELF |
| RetroRSX: heap in a Game Boy game, without the RSX buffer | 23.1 | RPCS3's log: 56.1 MB with the 33 MB buffer |
| RetroRSX: short peak while starting a game | 5 | RPCS3's log: 61.1 MB |
| RetroRSX: direct allocations | 0.6 | RPCS3's log |
| Memory shared with the RSX | 36 | Salsa64's pool is 34 MB; RetroRSX's buffer (32 MB, 31 unused) would grow to hold it |
| Salsa64: program, with the 32 MB code cache | 62.9 | segments of its EBOOT.BIN; its menu is still counted |
| Console memory of the N64, with Expansion Pak | 8 | its source |
| Copies of the picture between threads | 4.2 | its source; may not be needed in a core |
| Reserve: thread stacks, system | 3 | estimate |
| **Total without the game** | **152.5** | |
| **Left** | **56.5** | |
| Game: whole up to 32 MB, else its 32 MB page cache | 32 | its source |
| **Left with a game** | **24.5** | |

- 64 MB games don't fit whole. Salsa64 reads a game in pages from the drive only above 64 MB, the core does it
  [above 32 MB](#games-above-32-mb). The effect on speed is not known.
- A save state needs about 9 MB while it is made. Rewind and run-ahead have no room.
- RetroArch must not load the game itself (`need_fullpath`), or it would be in memory twice.

## Video memory (256 MB)

RetroRSX's screens take 40 MB at 1080p. Salsa64 limits its own surfaces to 112 MB, its worst case at five times the
N64's resolution. That leaves about 100 MB for textures, less what the system takes. Not measured.

## Risks that memory doesn't settle

- **Code cache.** Salsa64 writes PowerPC code into the end of the program's text segment, by its author the only place
  that is writable and executable on HEN. A core needs that in RetroRSX's own link, and another way on custom firmware
  (see [Recompiler](#recompiler)).
- **RSX.** Its `rsxkit` starts the RSX itself (`rsxInit`). A core has to draw through RetroArch's context
  (`libretro_rsx.h`) and hand over its picture.
- **SPUs.** It uses several SPU threads, and RetroArch's PS3 input driver has code that starts SPURS on
  five SPUs for PlayStation Move (`ps3_init_spurs` in `ps3_input.c`). The two can't both have them: an N64 core
  would leave Move out.
- **RPCS3** crashes in the test of the code cache, so there the core runs only with the slow interpreter.

## How it was measured

RetroRSX: `RPCS3.log` in the menu (48.1 MB of heap) and in Tobu Tobu Girl with Gambatte, adding up
`sys_mmapper_allocate_shared_memory` less what `sys_mmapper_free_shared_memory` gives back. Other cores take more or
less. Check of the method: Salsa64's program and its reported heap come to 139 MB, its log says 140 MB are taken.

## Prototype

An experiment, not part of any release: `src/n64-core/`, built by `scripts/n64-core.sh` from Salsa64 0.2.16's unchanged
source. It runs the N64's processor in the recompiler or, where that can't start, in the interpreter, and does display lists and sound on the PPU, all on RetroArch's thread. 3D is
drawn by the RSX at twice the N64's resolution, or in software when built without the shaders.

Tested in RPCS3 through RetroRSX's normal game start, with four of Salsa64's own free test ROMs:

| Test | Result |
| --- | --- |
| Picture drawn by the N64's processor (`vitest`) | right, in both versions |
| 3D scene (`gfxtest`, `gfxtest-f3dex`) | right, on the RSX; in software (`gfxtest` only) too |
| Sound (`audiotest`) | plays |
| RetroRSX's menu over the running game and back, Reset, Close Content | work |
| Size of the core's SELF | 4.7 MB |

**Speed, 3D scene in RPCS3 on a Mac** (this says nothing about a PS3): 19 to 28 frames a second on the RSX, 12 in
software. In the 28 frames a second run a frame took 24.5 ms of emulation, of that 0.6 ms for the display list and 0.2 ms
to draw it. The rest is mostly the interpreter. Read the speed from the core's log: the FPS on screen shows 59.94 for
the first seconds, whatever the speed.

**Memory, 3D scene:** heap 91.1 MB (peak 95.1), direct 0.6, program 16.8: 108.5 MB. With the 32 MB code cache, a
32 MB game and 3 MB of reserve, about 33 MB would be left. In RPCS3, with the code cache linked in and this small test,
the system still had 67.6 MB (69,188 KB) to give, and 98 MB (100,356 KB) since the core shares RetroRSX's buffer (below).
Not counted: the recompiler's memory (below), save states, SPU code, bigger scenes. The heap figures and the 33 MB
are from before the sharing.

### Shared RSX buffer

The core used to bring a second buffer of 34 MB for the RSX. It now draws from the unused part of RetroRSX's own
(32 MB, 1.06 used), which `libretro_rsx.h` offers as `io_address`, `io_size` and `io_used`. The driver didn't change.

- `scripts/n64-core.sh` makes `rdp_small.c` from Salsa64's `rdp.c`, with 30 MB: no room for pictures between two of the
  game's (off in the core), 2 MB for loose textures, not 2.25, in each of three sets, and nothing rounded up.
- The log says `in the frontend's buffer`. If the room is ever too small: `in a buffer of its own`, as before.

### Saves

EEPROM (4 and 16 Kbit), SRAM (256 Kbit), FlashRAM, and a Controller Pak for each controller, in RetroArch's usual
`.srm` file (290 KB for every game, the parts in the order of Mupen64Plus-Next; swapping files with it is not tested).
The type comes from Salsa64's table of games; the log names it.

- Tested with Salsa64's `savetest` ROMs. On the Mac all four types: second and third start, and Reset. In RPCS3 SRAM and
  FlashRAM: Close Content and a second start; SRAM also Reset and a restart of RetroRSX. The Controller Pak was only
  attached: no test ROM writes to it.
- RetroArch writes the file when the game closes. Its autosave (*SaveRAM Autosave Interval*) is off by default on the
  PS3, so a crash or a power cut loses what was saved since the start.
- Not supported by Salsa64: SRAM of 768 Kbit and 1 Mbit. The log warns. No Transfer Pak: the engine has one, the core doesn't use it.
- New data goes to the end of the file's layout (`saved` in `libretro.c`). RetroArch copies a shorter file over the
  start of the core's memory, and the first part of a longer one, so old files load in a new core and new files in an
  old one. The clock's 8 bytes were added this way in January 2027: 296,960 bytes before, 296,968 since.

### Controllers and accessories

Since January 2027 the core has four controllers and a core option for what is plugged into each.

- **Ports.** RetroArch tells a core which ports have a controller only if the core gives it a list of ports
  (`SET_CONTROLLER_INFO`). A port is connected unless its *Device Type* is None or *Max Users* leaves it out. A core can't
  ask whether a pad is really there, so a game sees four controllers, as in Mupen64Plus-Next.
- **Defaults.** Port 1 has a Controller Pak, as before. Ports 2 to 4 are empty: a second pak makes some games ask where
  to save.
- **A change applies in the game, not on Restart,** as a hand would do it: games tell the player to swap the paks, and a
  restart would lose what isn't saved. The core waits until no Controller Pak has changed for 60 fields, then leaves the
  port empty for 30, so the game sees that the accessory is another one. A game that pauses longer than that
  while it writes can still be interrupted, as on an N64.
- **Rumble Pak.** The engine keeps the motor's state (`pif.rumble`); the core gives it to both motors of the pad after each
  field. It stops them on a swap, on Restart, when the port loses its controller and when the game closes.

### The cartridge's clock

Salsa64 has none (at 69b4d844, its newest). Patch 0002 adds it: `rtc.c`, the Joybus commands 0x06 to 0x08 on the
EEPROM's channel, from n64brew.dev's description. It gives the PS3's local time. A time set by the game is a
difference to that, in the save file's last 8 bytes. The chip's 8 bytes of free memory (block 1) are left out.

In RPCS3 on 2 January 2027, with the program of `n64-core-testrom.py --pads`: the four ports, each choice of the option, a port set to None, a save file
of 0.4.0, the Controller Pak's data after a change to the Rumble Pak and back, the clock and a time set by the game.
**Not tried:** the motors of a real pad, two or more real pads, and a real game.

`scripts/n64-pads-test.sh` runs the core and `n64-core-testrom.py --pads` on a Mac and checks all of this: what a program
sees in the ports, the motors, swaps, an old save file and the clock.

### Recompiler

`code_cache.c` asks for memory to run code from, in the two ways the [PlayStation core](ps1-dynarec.md) uses:

| Console | Memory | Tried |
| --- | --- | --- |
| HEN | 32 MB at the end of the text segment, after Salsa64's own test of it. If the test fails: PS3MAPI, as on custom firmware (HEN's payload has the same call) | no |
| Custom firmware with Cobra | 16 MB from PS3MAPI (syscall 8, opcode 0x33), else 8 or 4 | yes, on the test PS3: 16 MB, kept on Reset |
| RPCS3 | none (`80010003`): interpreter | yes, also after Reset |

- **Why not the text segment on custom firmware:** on Evilnat 4.91 Salsa64 stopped at that point, and since then falls
  back to its interpreter there. PS3MAPI works on the test PS3 (4.93, Cobra 8.5): 16 MB, and the
  recompiler runs ([results](n64-core-ps3-test.md#results)).
- **16 MB:** Salsa64's author measured 17 MB of code in GoldenEye. When the memory is full, the oldest part is dropped.
- **Memory on custom firmware:** the 16 MB come on top of the 32 MB in the program, which then sit unused, and the
  recompiler's tables take about 7 MB more. `REC=0` builds a core without any of it.
- **Core option** *Processor*: Recompiler or Interpreter, applied on Reset. If a start ends in the test on HEN, its file
  `n64-recompiler-test.txt` in the saves folder makes the next start skip the text segment and ask PS3MAPI; delete it
  to test again.
- All functions of the program share one TOC, which the recompiler checks for before it starts.

**Test on a PS3:** not done yet. The cases are in [n64-core-ps3-test.md](n64-core-ps3-test.md).

### Games above 32 MB

The game stays on the drive. Salsa64's `rompg.c` keeps the last used 32 MB of it in memory (16, 8 or 4 if there is no
more), in pages of 256 KB, and a second thread reads up to 8 pages ahead.

- The three file formats (`z64`, `v64`, `n64`) work.
- `scripts/n64-core-testrom.py` makes a test program of any size that checks every word of the cartridge: green is
  right, red is wrong. On the Mac right at 40, 48 and 64 MB, in all three formats, and after Reset (40 MB); one changed
  bit gives red. In RPCS3 right at 48 MB (`z64` and `v64`), after Reset and after changing games, with nothing left behind
  in memory: 71 MB free with 32 MB of pages, 102 without.
- **Not known:** how long a page takes on a PS3's drive or a USB drive, where a wait is a stutter. The log's
  `game pages` line has the waits and the slowest read. On the Mac's SSD a read took under 4 ms.

### 50 Hz games

The core tells RetroArch 50 pictures a second and the PAL region when the game's header names a European country.
In RPCS3 the sound test, marked as European, ran at 49.6 to 50.2 fields a second, and the 3D scene looks right.

### What it settled

- **RSX.** `rsxkit` can draw in RetroArch's context: `rsxkit_core.c` replaces its start and end. Both used label 255, so
  the script moves `rsxkit`'s to 244.
- **Code cache.** The 32 MB section links at the end of RetroRSX's executable segment and takes no space in the file.
  Whether HEN lets code run there in RetroRSX is not tested.
- **TOC.** `.got` is 32 KB of its 64 KB ([the limit](toc-limit.md)).

### Open

- **Does the recompiler run, and how fast?** Only a PS3 can tell. There, Salsa64's author measured 15 to 17 frames a
  second in Zelda with the interpreter and 41 to 60 with the recompiler, with the SPUs helping, which this core doesn't use.
- Display lists and sound on the SPUs, save states, the Expansion Pak setting.
- No commercial game was tried.
- RPCS3 logs "Fault in uninterruptible code!" once or twice at the start of a game with the RSX version, not with the
  software one. The picture is right; the cause is not known.
- The 12 shaders of `rsxkit` need Nvidia's Cg to compile. The prototype takes them from Salsa64's released program
  (`scripts/n64-core-shaders.py`); a release would have to build them.
- **Licence.** Three of Salsa64's files are GPLv2 only (from GLideN64): `f3dex2acclaim.c`, `f5rogue.c` and `f5indy.c` in
  `src/rsp/gfx`. RetroArch is GPLv3, so a released core has to leave them out. That costs Rogue Squadron, Battle for Naboo,
  Indiana Jones and the Acclaim games. The prototype still links them.
