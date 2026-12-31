# GameCube inside RetroRSX: next steps

**Full package, 0.3.0 development build.** The GameCube playlist now starts a separate GPLv2-only
HarissaCube program. `scripts/gamecube-player.sh` builds it with the two libretro API headers and PSL1GHT.
It does not link RetroArch. The program receives a disc path and returns via EBOOT.BIN. The package includes
the corresponding player source and build script in `USRDIR/gamecube/source.zip`. The old in-process
experiment below remains private.

Since 30 December the player links the NTFS and exFAT library of `src/usb-drives` ([how it works](usb-drives.md#how-it-works)):
for a disc path outside `/dev_...` it scans the drives before the engine opens the disc, and unmounts them before the return to
RetroRSX. Its list is a list like a core's (no `internal_content_dir`) with `"keep_when_empty": true`: RetroArch's
`retrorsx/playlists.c` keeps such a list in the menu with no games, and `retrorsx/system_order.c` puts GameCube first.
`source.zip` carries the library's sources too. **Not run on a PS3 yet.** **Open: the licence of `src/usb-drives`.** The
repository is GPLv3 and the player GPLv2 only, so our own files there need a licence the player can take (for example
GPL-2.0-or-later) before a release; libntfs_ext (GPLv2 or later) and FatFs (BSD-style) already fit.

In RPCS3, place an empty `interpreter` file in `USRDIR/gamecube` and pass a disc path after `--`.
The generated test ISO showed the turning triangle and responded to Cross. L3 + R3 flushed a 251-block
card, which opened on the next run. The interpreter managed about two fields per second. This does not
measure PS3 performance. The new player still needs real-disc tests, especially sound and frame pacing.
The audio queue adjusts its sample spacing to the hardware read cursor. This can change pitch slightly
and cannot hide sustained slow emulation. PlayCube's diagnostics inspired this approach. No PlayCube
binary, pseudocode or assets are in the package.

## Earlier experiments

A handoff, written on 24 December 2026. Goal: GameCube games start from their list in RetroRSX. There are two ways, and both start
with the same measurement.

**Read first:** [gamecube-core-memory.md](gamecube-core-memory.md) (what was measured), [external-emulators.md](external-emulators.md),
[dreamcast-core-next.md](dreamcast-core-next.md) (rules, and the work on RetroRSX's memory that this plan needs).

**Not in release 0.2.56:** on 25 December 2026 the owner played a game on the PS3 (sound problems, frame drops, texture errors) and left GameCube for
later. The PlayCube list went too: `LATER` in `scripts/playlists.py`, `src/external-emulators/later/`.

**Stopped on 24 December 2026.** The owner decided not to work on the speed any further. The spring cutscene of Twilight Princess runs at about 30 of 60 fields a second; the game's
own code alone needs about 19 ms a field there, more than the 16.7 of full speed. Fastmem and a faster drawing thread together might reach 40. Lighter games were not tried.

## Where it stands

- **PlayCube 1.0** is a finished PS3 application. Its own source isn't available. The list in RetroRSX exists and opens PlayCube with the chosen
  game selected; tested in RPCS3, not on a PS3.
- **HarissaCube** ([source](https://github.com/kernel64/HarissaCube), GPLv2 only) is the engine PlayCube is built on, for the
  Xbox 360. A copy is in `build/gamecube-inputs/harissacube` on the development Mac. 64 of its 70 engine files compile for the PS3 unchanged.
- **As a core it fits,** with 19.9 MB left on the PS3 ([measured](gamecube-core-memory.md#measured-with-a-real-core)). The estimate of 17 MB too much was wrong.

## Built so far

On 24 December 2026 way B got its first core, for private use: `src/gamecube-core/`, built by `scripts/gamecube-core.sh`, tested with
`scripts/ps3-test/gamecube.py` and our own disc (`scripts/gamecube-core-testdisc.py`: a turning triangle drawn by the graphics chip, no game data).

- **It runs in RPCS3 and on the PS3,** with the interpreter and the engine's picture in software: 2 fields a second in RPCS3, **0.5 on the PS3**. Nearly all
  of that is the software picture and the interpreter. It is a proof, not something to play with.
- **Unaligned float loads stop the PS3 without a word.** GCC joined "load four bytes" and "use as a float" into one `lfs` at an odd address. The
  PS3 hung at the first vertex; RPCS3 let it pass. The build script changes the helpers in `cx_endian.h`. Expect the same in any engine that
  reads packed data.
- **A real game starts on the PS3** (24 December 2026, later): Twilight Princess (`GZ2E01`, built November 2004) from the NTFS drive, interpreter. Its system starts and
  sees 24 MB, and the first 206 triangles come within 60 fields. 0.3 fields a second, 67.0 MB left. No picture seen: the screenshot didn't come in time.
- **The recompiler runs on the PS3** (24 December 2026), from the program's own text segment, without a freeze. Twilight Princess: emulation takes 126 ms per field over the
  first five (737 with the interpreter) and 1,103 over the first 60 (2,828), so 0.9 fields a second instead of 0.3. Still black after about 80 fields, with 206 triangles
  drawn by field 60. Memory left: 19.9 MB. What the 1,103 ms are spent on isn't measured; the software picture is the first suspect. Our test disc: 0.4 fields a second.
- Close Content and a second start work. Not tested: sound, the controller, memory cards.
- Compressed discs (gcz, rvz, wia) are left out: they need zlib and zstd.

### Drawing on the RSX

Added on 24 December 2026 and tested on the PS3 with Twilight Princess (Hero of Time Edition), recompiler on. Option *Drawing*: RSX (the default), Software, Off.
Fields a second; the game needs 60:

| Scene | Software | RSX, vertices on the main processor | RSX, vertex programs | and display lists in video memory |
| --- | --- | --- | --- | --- |
| Warning screen | 0.8 | 59.9 | not measured alone | not measured alone |
| Title, Link on the horse | not measured | about 3 | 23 to 29 | **39 to 45** |
| First cutscene, the spring | not measured | not measured | not measured | **19 to 22** (with time measuring on, which costs some) |

The picture looked right in the warning, title, file menu, name entry, TV settings and first cutscene. It was not compared with a real GameCube, and nothing was played
past the first cutscene. Memory left: 13 to 14 MB, 7 MB during a screenshot.

- `rsx_gx.cpp` is the renderer in RetroArch's RSX context. The EFB and all copies of it stay in video memory; the engine's main memory never gets them.
- `rsx_shader.cpp` writes fragment programs for the colour stages, fog and depth from a texture. `rsx_vertex.cpp` writes vertex programs for transform, light and texture coordinates.
- **Depth from textures matters.** Without it Twilight Princess painted the land over in white: the game puts a saved depth back that way.
- **The engine has its display-list cache only when a second thread draws.** The build script opens it for one thread, makes its table smaller (1 MB) and removes a `getenv`
  at every draw. Together with the cache this cut drawing work in the title scene from 18 ms a field to 6 to 10.
- Missing: "z freeze", reading the EFB back, the filter and gamma of copies.
- `scripts/gamecube-core-test.sh build/gamecube-inputs/harissacube` checks both kinds of programs on the Mac. Last run: vertices 0 of 60,000 draws differ (967 not
  compared, their program is too long for the RSX); colours 5 of 49,983 plain and 3,041 of 49,976 hard set-ups differ by more than the limit (not investigated); depth 0.

### A second thread for the drawing

Added and tested on 24 December 2026 (`draw_thread.cpp`, option *A second thread for drawing on the RSX*, on by default). The engine can split its work: the thread with the
game's code only finds the ends of the graphics chip's commands and copies them into a ring; the other thread carries them out. At the end of each field the first one
waits for the second, because RetroArch then needs the RSX's command queue. Same build, same scenes, fields a second:

| Scene | Thread off | Thread on | Work per field, off / on |
| --- | --- | --- | --- |
| Title, Link on the horse | 44 to 47 | **48 to 50** | 18.4 / 17.1 ms |
| First cutscene, the spring | 25 to 26 | **26 to 31** | 35.5 / 28 to 32 ms |

- **It gains little,** about a tenth. The drawing takes 22 ms on its own thread instead of 17, finding and copying the commands costs the game's thread 5 ms, and the game's own
  code gets slower too: both threads share one core.
- **Not showing a picture twice** helped the first table's numbers more. The game makes a new picture every second field; when the core is late it now runs the second field without
  showing the old picture again, which would wait for the TV once more. The TV still holds a picture for whole refreshes, so gains arrive in steps.
- The ring is 1.5 MB. With 512 KB it was full thousands of times and the game's thread stood still; with 2 MB only 1.6 MB of memory was left during a screenshot.
- Memory left: 11 to 12 MB, 5 to 6 MB during a screenshot. Close Content and a second start work.

### Checked memory accesses and reset (24 December)

- Tried and taken out again: HarissaCube's `ppc_andis_` for the RAM checks in `fast_translate` and `hp_base`. A single instruction masks bits and sets CR0.
  The branch to the slow path stays.
  On the host, all 32 source registers and 65,536 upper address words matched the previous mask. 
  **It is slower on the PS3, so the build script no longer has it.** Paired test on 24 December: the same source with and without this change, Twilight Princess, second thread on.

  | Scene | Old check (`rlwinm`, `cmplwi`) | New check (`andis.`) |
  | --- | --- | --- |
  | Title, Link on the horse | 49 fields/s, code 15.6 to 16.5 ms (2 samples) | 45 fields/s, code 17.0 to 19.1 ms (11 samples) |
  | First cutscene, the spring | 29.7 fields/s, code 26.2 to 27.6 ms (6 samples) | 27.4 fields/s, code 28.0 to 29.7 ms (46 samples) |

  Probable reason, not looked up: the Cell's main processor runs `andis.` as microcode, which stalls it; a compare with a register does not.
- Boot clears the CPU and GPU structures. Reset now restores fast floating point and the GPU clock, clears staged audio and timing state,
  and recreates the RSX resources before restarting the drawing thread. On PS3, Twilight Princess returned to the warning screen with two threads.
- The private build uses the checkout's two replacement IPL fonts if the corresponding files in `system/gc` are missing.
  They match PlayCube's fonts byte for byte. Both loaded on PS3. Keep `font-licenses.txt` with the build.
- The log measures time inside `cx_zelda_mail`, including dispatch. Twilight Princess took about 0.36 ms per field at the warning and
  1.0 to 1.2 ms in several title sequence samples. The cost overlaps the existing emulation totals. These measurements do not establish
  how much an SPU would save in the spring cutscene. Logs are in `~/.playwright-mcp/output/gamecube-checks-2026-12-24/`.

- On the final build, the PS3 reached the memory card prompt, reset with drawing on the second thread, and closed content.
  The game still logged archive allocation errors during the title sequence. Gameplay, saving and audible sound remain unverified.
- Use **Interpreter** for RPCS3. The generated test disc rendered the coloured triangle with RSX and the second thread.
  Recompiler mode stopped on a write at 0x670020 inside the read-only code buffer in this build. Use the CFW console for JIT tests.

- Second PS3 test, the 17:01 build: title, memory card question, a new game up to the spring, reset out of the cutscene (send `RESET` twice within a second:
  `confirm_reset` is on), Close Content and a second start all work. The sound program costs 0.6 to 0.7 ms per field in the cutscene and 0.9 to 1.2 in the title, so an SPU mixer
  can gain about 1 ms at most. Memory left: 4 MB at the lowest, during screenshots.

### What handing the commands over costs (24 December)

Measured on the PS3 with a separate build, Twilight Princess, second thread on. Milliseconds per field on the game's thread:

| Part | Title | First cutscene |
| --- | --- | --- |
| Command stream: finding the commands | 0.4 | 1.2 |
| Command stream: copying it into the ring (175 KB, 432 KB) | 0.6 | 1.4 |
| Display lists: copying them into the ring (341 lists, 287 KB; 406 lists, 257 KB) | 1.1 | 1.1 |
| Display lists: looking for register changes | 0.5 | 0.5 |
| The rest, mostly the stream's first copy into `pending` | 0.6 | 1.2 |
| **All** | **3.2** | **5.4** |

- **92 to 95% of the lists' bytes are the same as at the last call.** 84 to 86% are the same and change no register, so scanning them again finds nothing.
- **No list was overwritten before its field ended** (18 samples of 5 seconds, camera cuts included). Because the game's thread waits for the drawing thread at the end of each field,
  the ring could hold a list's address instead of its bytes. A game that reuses a list's memory within a field would draw wrongly: keep the copy as an option.
- **Most that can be gained:** 1.1 ms (no list copies) + 0.4 ms (no second scan of known lists), so 1.5 ms of about 28 in the cutscene. Skipping the scan needs a sure sign that a list
  hasn't changed. The stream is copied twice; writing it into the ring at once would save up to about 1 ms more.
- The measuring patch and logs are in `~/.playwright-mcp/output/gamecube-lists-2026-12-24/`.

### Display lists handed over by address (24 December)

Only the call goes into the ring now, and the drawing thread reads the list in the game's memory (`g_cxDlByAddress`, set in `scripts/gamecube-core.sh`; option *Display lists for the
second thread*: In place, the default, or Copied, for a game that writes over a list before the field ends). A measuring build changed the way every 5 seconds in the same scene:

| First cutscene, 7 samples each | Copied | In place |
| --- | --- | --- |
| Handing the commands over | 5.3 ms | **4.4 ms** |
| All code on the game's thread | 26.6 ms | **25.6 ms** |
| Whole field, with waiting for the drawing thread | 29.2 ms | 28.8 ms |
| Fields a second | 30.3 (26 to 34) | 31.4 (30 to 34) |

- The title gains the same (3.1 to 2.2 ms). It ran at 56 to 59 fields a second in both ways, with one or two samples each.
- In the cutscene half of the gain goes into waiting: the drawing thread needs 21 ms, and at the end of a field the game's thread waits for it.
- The normal build was checked too: title, cutscene with camera cuts, reset, Close Content, second start, and the option's other value.
- **Test with `core.cfg`** (three picture buffers; `gamecube.py core` copies it). Without it the same build waits for the TV and the title falls to about 38 fields a second.
  The command cost measurement above ran without it: its milliseconds hold, its fields a second don't.

### Fastmem: can the PS3 do it? (24 December)

**Yes.** `tests/gamecube-core/fault-ps3.cpp`, built by `scripts/gamecube-core-fault.sh`, ran to its end on the PS3:

- **Addresses:** 1 GB in one piece is free, also inside RetroRSX with a game running (at 0x70000000). Fastmem needs 512 MB, or 1 GB for the plain layout.
- **Catching the access:** system call 327 sends page faults of such a region to an event queue. It refuses (80010002) unless the region was reserved for the main processor only:
  `SYS_MEMORY_ACCESS_RIGHT_PPU_THR | SYS_MEMORY_ACCESS_RIGHT_HANDLER`. So the SPUs can't read the game's memory directly. RPCS3 takes any rights.
- **Going on:** a second thread asks where the program stopped (call 58), writes a branch to the slow way over that instruction and lets the program go on (call 57). The PS3 can't move the
  program elsewhere: it repeats the same instruction. So `cx_jit_fault()` must change that instruction too, not only the start of the sequence as it does now.
- 2,000 of 2,000 faults were right, 15.3 microseconds each. Registers were kept. RPCS3 can only run the first half: it doesn't let a program change its own code.

**What it can gain:** a measuring build repeated each check three more times, on and off every 10 seconds, in the spring cutscene. The game's thread needed 31.6 ms a field instead of 25.2
(5 and 6 samples), so one set of checks costs **about 2.1 ms a field**. Fastmem also allows shorter code for stores and the stack, which this doesn't show.
The frame rate hardly changed, 29.6 against 29.8, although the code took 6 ms more: there the game makes a picture every second field, and it stays on screen for whole refreshes of the TV.
The next step, 40 fields a second, needs about 25 ms a field for everything; now it is about 29, with 21 ms on the drawing thread.

**Next for B:** fastmem (memory window, handler thread, `fastMem` in the recompiler; Twilight Princess starts with it off in HarissaCube's profiles, find out why first), then the stream's double copy.
Neither reaches full speed in heavy scenes: the game's own code takes about 20 ms a field in the cutscene, more than
the whole budget of 16.7 ms, so after that only a faster recompiler (fastmem) helps.

### Fastmem in the player (31 December)

Built, **not run on a PS3 yet**. On the PS3 the player ran the lighter of the owner's games at 55 fields a second in play and 35 to 40 in
heavy moments, with 17 to 24 ms a field in the game's own code; drawing was not what held it back (13.7 ms on its own thread, no waits).

- `src/gamecube-core/ps3_window.cpp` gives the engine its three window calls: 1 GB of addresses, 33 MB of memory at its start and 1 MB for the
  locked cache, and the handler thread of the test above. It refuses a window under 1 GB: the PS3 tells us only of faults inside the region,
  and the recompiler's code reaches every place in the gigabyte.
- `scripts/gamecube-core.sh` changes three places of the engine's copy: the empty window calls step aside; `cx_jit_fault()` makes the
  instruction that stopped a branch to the slow way too, since the PS3 repeats it; a disc read into the window goes through a buffer of the
  program's own, so the system's file and drive calls never write into that region.
- `libretro.cpp` asks for the window when the recompiler runs, sets `fastMem`, and keeps the hardware sites the recompiler learns in
  `saves/fastmem_<game>.bin`, as HarissaCube's own program does. A game whose profile says "no fastmem" runs without it until that file
  exists: its first start learns the sites the slow way.
- It also takes `polyIC` from the game's profile now, which the Xbox 360 program does and ours didn't.
- Switches of the player, empty files in `USRDIR/gamecube`: `nofastmem` turns it off. A fault that isn't the recompiler's sends the player
  back to RetroRSX and leaves the disc's path in `fastmem-failed.txt`; the next start of that disc runs without fastmem.
- The log has two new lines: how many accesses went to the slow way, and the time of the "AX" sound mixer a field (the "Zelda" one was there).

What it can gain is the estimate above: about 2 ms a field from the tests alone, more from the shorter code for stores and the stack.
To do on the PS3: the same scene with and without `nofastmem`, and a game with the "no fastmem" profile on its second start.

What PlayCube 1.0's own messages show about the same two problems (messages only, no code taken; whether each part is in use wasn't checked):

- It mixes sound on an SPU, for both of Nintendo's common sound programs ("AX" and "Zelda"; Twilight Princess loads a Zelda one), and falls back to the main processor when the SPU doesn't answer.
- Its recompiler has "fastmem": the game's memory accesses go straight to memory, without a check each time. HarissaCube's published recompiler has the same switch
  (`fastMem` in `cx_jit.h`), and our core doesn't turn it on. It needs the game's memory in a window of addresses and a handler for the accesses that fall outside. HarissaCube's
  profile for Twilight Princess (`GZ2`) starts with it off, until the places that need the handler are known.

## Two ways

| | A. PlayCube, started from RetroRSX | B. A core of our own |
| --- | --- | --- |
| Engine | PlayCube as it is | HarissaCube's `core/` |
| Memory | all 209 MB for the game | fits, 19.9 MB left |
| New work | small: the last step into the game | large: RSX renderer, SPU sound, code memory |
| RetroRSX's menu over the game | no | yes |
| Release | yes: the player installs PlayCube | no: GPLv2 only and RetroArch's GPLv3 don't mix. For private use it is fine |

**Do A first.** It gives playable games soonest, and it measures how fast this engine is on a PS3, which B needs to know.

## The limits, and how to get past each

Written before the measurement: these cuts are now only a reserve.

| Cut | Saves (MB) | Cost | Certainty |
| --- | --- | --- | --- |
| Main memory of 24 MB, not 32 | 8 | none expected: HarissaCube's own source already checks against 24 | good |
| **Sound memory out of main memory** (below) | about 12 of 16 | a wait when a game moves sound data | idea, not tried |
| RetroRSX's fonts, Move, and the heap left empty after its start | about 18 | the menu may open more slowly | measured in RPCS3, not built: [step 2 of the Dreamcast plan](dreamcast-core-next.md#2-how-much-memory-can-retrorsx-give-up-rpcs3-then-the-ps3) |
| Code cache of 16 MB, not 32 | 16 | code is translated again: stutter | likely |
| Recompiler's tables by half | 19.5 | same | likely |

- Main memory and RetroRSX together save 26 MB: 200.4 of 209, about 8 MB of room **without touching the recompiler**. With the sound memory
  it would be about 20. The last two stay in reserve. All of this is on paper.
- On custom firmware the code cache may have to be PS3MAPI memory anyway, where 16 MB is what the N64 core gets. It isn't extra memory:
  it comes out of the same 209.
- "At least" means that PlayCube was measured only up to its first write into the code cache. Step 1 gives the real number.

**Sound memory.** The GameCube's processor can't read these 16 MB directly: games copy blocks in and out (`aram_dma` in
`cx_dsp.cpp`), and only the sound mixers read it (`cx_dsp_ax.cpp`, `cx_zelda_render.cpp`). So it can live elsewhere, with a cache of
about 4 MB in main memory:

- *Video memory:* 256 MB, most of it free. The PS3's processor writes there fast but reads very slowly, so reading back must be done by the
  RSX's copy engine. Measure one 32 KB copy first.
- *The hard drive:* the page cache for big N64 games (`rompg.c`) works this way. A page took 27 to 32 ms there: too slow for sound that is
  playing, fine for data the game loads in advance.

**The other limits of B:**

| Limit | Way past it |
| --- | --- |
| **Speed.** HarissaCube spreads its work over several threads of the Xbox 360's three cores. The PS3 has one such core with two threads, and SPUs that can't run the same code | PlayCube has solved this somehow; its speed in step 1 shows how well. Sound and vertex work would go to the SPUs |
| **No PS3 renderer** (done, see [above](#drawing-on-the-rsx)). The Xbox 360 one (`xb_gx.cpp`, 3,600 lines) shows what it has to do | Write one for the RSX in RetroArch's context, starting from what the N64 and Dreamcast cores have by then |
| **Recompiler for another processor.** It writes PowerPC code for the Xbox 360's chip | Mostly the same instructions. List the ones the Cell lacks, above all the extra vector ones |
| **Shaders are made while a game runs**, as text for Microsoft's compiler (`cx_gx_shader.cpp`), which the PS3 doesn't have | It can be done: PlayCube's messages show that it builds RSX fragment programs from the GameCube's colour stages (TEV) during the game, and that some don't fit (`TEV de %u etapas no cabe`). Write the RSX instructions directly, and keep each finished program for the next time |

## Rules

The same as in [the Dreamcast plan](dreamcast-core-next.md#rules). Also: PlayCube's package and anything taken from it stay out of the
repository. For B, take code from HarissaCube, which is published, not from PlayCube's program.

## Steps

### 1. PlayCube on the PS3 (needs the PS3)

1. Find a free test program: the 240p Test Suite has a GameCube version. PlayCube needs a disc image, so it may have to be packed into
   one. Ask before downloading.
2. The owner installs PlayCube and puts a game of theirs in `/dev_hdd0/GCISO`.
3. Speed in the menu of the game and in play, for one light and one heavy game. Look for a log and for the memory it reports.
4. **Does the recompiler run on this firmware,** and from which memory?

If PlayCube itself is too slow, stop here: B can't be faster.

### 2. Way A: start games from RetroRSX (needs the PS3)

1. Run the open PS3 test of the launcher: RetroRSX → PlayCube opens on the chosen game → play → back.
2. PlayCube ignores its arguments, so the game is only selected, and the player presses a button. Look for a setting or a file that
   starts it at once.
3. If there is none, look in the program for the place where the list reacts to that button. A small patch, made on the owner's Mac from
   their own copy, could take the choice from `ultimo.cfg`. Ask the owner before building it; it needs re-signing.
4. What happens on exit: XMB or RetroRSX? Coming back to RetroRSX is what makes it feel like one program.

**Then decide with the owner** whether B is worth it. What B adds is RetroRSX's menu and settings over the game, not speed.

### 3. Way B: prove that it fits, before writing a renderer

1. Memory table with the real number from step 1 and the result of the Dreamcast plan's step 2.
2. Build `core/` with a 24 MB main memory and the interpreter, no picture. Boot the test program in RPCS3 and compare the processor's
   state with the same program on the Mac.
3. The sound memory cache, tested on its own: write, read back, compare.
4. Link with RetroRSX: TOC under 64 KB, memory left on the PS3 written down.

**Go on if** at least 10 MB are left with a game running.

### 4. Way B: make it run

Recompiler, then the RSX renderer, then sound on the SPUs, then memory cards and controls. Write that plan when step 3 is done: by then
the Dreamcast core has answered the same questions.

### 5. The private menu integration

Use an existing RetroRSX CFW installation and the matching RetroArch build objects. From the repository root run

```sh
PS3DEV="$HOME/.ps3toolchain/nightly-2026-10-11/ps3dev" bash scripts/gamecube-core.sh build/gamecube-inputs/harissacube
python3 -I scripts/ps3-test/gamecube.py update
```

The first command links the core in `build/gamecube-core` and prepares `menu/USRDIR` there. The second requires
the PS3 at the XMB. It copies the previous files to a dated folder under the test output directory, installs the
core, its info, defaults and playlist template, then marks the core info cache for refresh. It leaves existing
user lists and settings alone. The test-only `install` command instead selects Interpreter and enables diagnostics.

Use **Load Core → Nintendo - GameCube (HarissaCube)** or open **Nintendo - GameCube** in the playlists.
Put ISO, GCM or CISO files under `ROMS/gamecube` on FAT32, NTFS or exFAT, or in `/dev_hdd0/ROMS/gamecube`.
For more games use **Settings → Playlists → Manage Playlists → Nintendo - GameCube → Refresh Playlist**.
If a previous PlayCube list points at a different folder, back up that list and move it out of the user's
playlists directory before restarting RetroRSX. The template only seeds a missing list.

New users on CFW get Recompiler, RSX, a second drawing thread and in-place lists. Use Interpreter in RPCS3.
The private files stay outside the release stage and updater. The full build now ships a separate HarissaCube executable through
`scripts/gamecube-player.sh`. It opens the selected disc directly. See [GameCube](../playing-games.md#gamecube).
