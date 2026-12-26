# Nintendo 64 core: test cases for the PS3

For the experimental core of [n64-core-memory.md](n64-core-memory.md). Parts A to F ran on the PS3 on 24 December 2026, except
E2 and E3, and part H too; part G only G1, outside the castle (see [Results](#results)). Read [ps3-testing.md](ps3-testing.md) first.

About 45 minutes without the real games. **The four answers that matter most:** does the recompiler run (B1), how much
faster is it (B2), how long does the drive take (E1), are real games playable (G).

**Who:** *agent* means it can be done over the network; *owner* means someone has to look at the TV, listen or hold a pad.

## Before

On the Mac, once (the files go to `build/n64-core/ps3-test`; the core must have been built by `scripts/n64-core.sh`):

```sh
scripts/ps3-test/n64.py files SALSA64_SOURCE
```

Rebuild the core after every RetroRSX build that goes on the console: it links RetroArch's objects from
`build/src/RetroArch`, so a core older than the installed RetroRSX has an older menu and game-list code. On
2026-12-25 a core one day older than the install started one game, then answered "Failed to load from playlist"
for every next one.

With the PS3 on the XMB and nobody playing:

```sh
scripts/ps3-test/ps3.py status
scripts/ps3-test/n64.py install
scripts/ps3-test/ps3.py launch
```

`install` copies about 53 MB, backs up `retroarch.cfg` and sets *Processor* to Interpreter, the safe one. RetroRSX must
be installed already.

Each `n64.py run NAME` prints the core's log and saves a screenshot. "Speed" below is its `fields/s` line, not the FPS on
the TV.

### When it freezes

1. Wait 30 seconds, then `ps3.py status`.
2. webMAN answers: `ps3.py get /dev_hdd0/home/00000001/retrorsx/retroarch-log.txt` **first** (the next start
   overwrites it), then `ps3.py quit`. If the XMB doesn't come back, `/restart.ps3`.
3. Nothing answers: the owner holds the power button. Then fetch the log before starting RetroRSX.
4. `n64.py cpu Interpreter` before the next start. Note the case and the log's last `[N64]` line, and look for
   `ps3core-*.log` in `/dev_hdd0/packages`.

## A. Without the recompiler

If A1 fails, stop: nothing after it can work.

| # | Do | Right when | Who |
| --- | --- | --- | --- |
| A1 | `n64.py run vitest` | A test picture. Log: `processor: interpreter (core option)` and `drawing with the RSX, scale 2, in the frontend's buffer` | agent |
| A2 | `n64.py run gfxtest` | The scene as in RPCS3: triangle, checkerboard, turning cube, no flicker or stray triangles. **Write down the speed** | agent, owner for flicker |
| A3 | `ps3.py cmd MENU_TOGGLE`, look, again | Menu over the game, then the game goes on | agent |

## B. The recompiler

First `n64.py cpu Recompiler`. **B1 is the riskiest case: it can freeze the console.** Save nothing important before it.

| # | Do | Right when | Who |
| --- | --- | --- | --- |
| B1 | `n64.py run vitest` | Same picture as A1. Log: `code cache: 16 MB at … from PS3MAPI` (8 or 4 MB also count: write it down), then `processor: recompiler`. The grey strip is smooth or in steps: the program changes between two colour depths. On HEN: `32 MB in the text segment`, or `HEN, the test of the text segment failed (…); 16 MB at … from PS3MAPI` | agent |
| B2 | `n64.py run gfxtest` | Same picture as A2, faster. **Write down the speed**, `recompiler: … KB of code` and `memory left` | agent |
| B3 | `n64.py run gfxtest-f3dex` | Same scene | agent |
| B4 | `n64.py run audiotest` | The same notes over and over, clean, without crackling: A, C on the left only, E on the right only, G, high C, silence. The screen changes colour with each. 60 fields a second | owner listens |
| B5 | In B2: Quick Menu → Core Options → *Processor* → Interpreter, Reset; then back to Recompiler, Reset | The log's `processor:` line changes each time, and the speed with it | owner, or agent with `ps3.py menu` |

`processor: interpreter` in B1 is a result, not a mistake: copy the `code cache:` line, it says why. C to F can still be
done then.

## C. Staying alive

| # | Do | Right when | Who |
| --- | --- | --- | --- |
| C1 | `n64.py run gfxtest`, then five times `ps3.py cmd RESET` with 10 s between, then `n64.py report reset` | It starts again each time. `code cache: … kept` after the first. `memory left` the same each time (all of them: `ps3.py log 400`) | agent |
| C2 | `ps3.py cmd CLOSE_CONTENT`, then `n64.py run vitest`, `run gfxtest`, `run vitest` | Each starts with the recompiler and as much code cache as in B1 | agent |
| C3 | `n64.py run gfxtest 600` | After ten minutes no freeze, and the speed hasn't dropped | agent |
| C4 | With `gfxtest` running, `ps3.py quit`; start RetroRSX again and play a game of another system | Back on the XMB; the other game is normal | agent |

## D. Saves

Each program writes the whole save at every start and first checks what the last start left. **Blue** is a first start,
**green** means that the save was kept, **red** is an error. The white squares count the starts.

| # | Do | Right when | Who |
| --- | --- | --- | --- |
| D1 | `n64.py run savetest-sram`, `ps3.py cmd CLOSE_CONTENT`, wait 5 s, run it again | Blue with 1 square, then green with 2 | agent |
| D2 | The same with `savetest-flashram`, `savetest-eeprom4k`, `savetest-eeprom16k` | The same | agent |
| D3 | `ps3.py quit`, 10 s, `ps3.py launch`, `n64.py run savetest-sram` | Green with one square more. Blue, or no new square: quitting to the XMB loses saves. **Write it down**, it decides whether autosave has to be on | agent |

## E. Games above 32 MB

`big48` checks every word of a 48 MB cartridge: blue in order, then green in jumps, **red** if a word is wrong. It asks for
data much harder than a game does, so its speed doesn't matter.

| # | Do | Right when | Who |
| --- | --- | --- | --- |
| E1 | `n64.py run big48 60` | Green, never red. Log: `game of 48 MB: in pages from the drive, 32 MB of them in memory`. **Write down** `slowest read` and the waits of `game pages`: a read above about 16 ms can be seen as a stutter | agent |
| E2 | `ps3.py put build/n64-core/ps3-test/big48.z64 /dev_usb001/ROMS/big48.z64`, `n64.py run /dev_usb001/ROMS/big48.z64 60`, then `ps3.py rm` it | The same from the USB drive | agent |
| E3 | The same file, copied on a computer to an NTFS drive: `n64.py run /ntfs0a:/big48.z64 60` | The same. Optional | owner |

## F. European games (50 Hz)

| # | Do | Right when | Who |
| --- | --- | --- | --- |
| F1 | `n64.py run audiotest-pal` | `started: …, 50 Hz`, 50 fields a second, the notes of B4 at the same pitch, clean | owner listens |
| F2 | `n64.py run gfxtest-pal` | Same scene as A2 | agent |

## G. Real games

The owner's own copies: `n64.py run "/dev_usb001/ROMS/n64/Game.z64" 60`, then play for five minutes. Buttons: Cross is
A, Square is B, L2 is Z, L1 and R1 are L and R, the right stick is the C buttons.

| # | Game | Size, save | What it tests |
| --- | --- | --- | --- |
| G1 | Super Mario 64 | 8 MB, EEPROM | The easiest one. Start here |
| G2 | Mario Kart 64 | 12 MB, EEPROM | Speed; a ghost saved in Time Trials is the only test of the Controller Pak |
| G3 | Zelda: Ocarina of Time | 32 MB, SRAM | Salsa64 itself: 15 to 17 a second with the interpreter, 41 to 60 with the recompiler and the SPUs |
| G4 | GoldenEye 007 | 12 MB, EEPROM | The most code: whether 16 MB are enough. Look at `emptied` in the `recompiler:` line |
| G5 | Paper Mario | 40 MB, FlashRAM | Pages from the drive in a real game, and the FlashRAM |
| G6 | Conker's Bad Fur Day or Resident Evil 2 | 64 MB | The least memory: `memory left` |
| G7 | Any European game | | 50 Hz, the picture's height |

One or two of them are enough to begin with; G1 and G3 say the most. For each one write down: does it start, speed in the
menu and in the game (`n64.py report NAME` while playing), picture errors, sound, `memory left`. Then save in the game, Close
Content, start it again: is the save there?

## H. In the menu

The package keeps Nintendo 64 for the separate Salsa64 app ([external emulators](external-emulators.md)); for this test
`playlists.py` gives the list to the core when it is among the package's cores. On the Mac, with our RetroArch clone
because every core holds the menu:

```sh
scripts/build.sh --all --retroarch ../RetroArch
scripts/n64-core.sh SALSA64_SOURCE SHADERS
scripts/ps3-test/n64.py stage
```

Then `ps3.py quit`, ten seconds, and `n64.py update` (250 MB, five minutes). To go back: install the release's PKG.
`stage` leaves the launchers of the external emulators out.

| # | Do | Right when | Who |
| --- | --- | --- | --- |
| H1 | Games into `ROMS/n64`, start RetroRSX | Nintendo 64 is the 4th system, with its icon | agent |
| H2 | **Settings → Playlists → Manage Playlists → Nintendo - Nintendo 64 → Refresh Playlist** | The games are listed | agent |
| H3 | Start a game from the list | It plays; log: `processor: recompiler` and the override with three buffers | agent |
| H4 | From N64 start an NES game from its list, then an N64 game again | Both play; `GET_STATUS` names the right system | agent |

## After

```sh
scripts/ps3-test/ps3.py quit
sleep 10
scripts/ps3-test/n64.py clean
```

`clean` deletes the test programs and their saves, puts `retroarch.cfg` back and frees the console for other sessions. It
also deletes the core, unless `update` has put it in the menu. Saves of real games stay.

## Results

24 December 2026, 4.93 PEX with Cobra 8.5, local build of the core in the RetroRSX that was installed:

| Case | Result | Speed | Memory left | Notes |
| --- | --- | --- | --- | --- |
| A1 | Right | 29.5 | 100,596 KB | One reading of 15.1 between two of 29.5 |
| A2 | Right in screenshots; flicker on the TV not checked | 10.0 | 100,596 KB | 86 to 88 ms per field of emulation, of it display lists 2.1 and 3D 1.3: the interpreter is nearly all of it. RPCS3 gave 28.8, so its speeds say nothing about the console |
| A3 | Right | 10.1 after the menu | | |
| B1 | Right, after a fix | 59.9 | 70,900 KB | `16 MB at 60000000 from PS3MAPI`; emulation 1.7 ms per field, 27.5 with the interpreter. The first try stayed with the interpreter (`neither HEN nor PS3MAPI: ffffffff`): `code_cache.c` asked for the process ID inside the system call macro, which overwrote the request |
| B2 | Right in a screenshot | 15.0 | 69,876 KB | 279 KB of code, 46 ms per field. Not a measure of games: gfxtest waits in a loop that counts, which the core can't skip as it does a game's idle loop |
| B3 | Right in a screenshot | 15.0 | 70,900 KB | As B2 |
| B4 | Runs; the sound itself not yet heard | 59.9 | 67,828 KB | 0.5 ms per field, one reading of 59.0 in 20 |
| B5 | Right | 15.0, 10.0, 15.0 | 67,828 KB | Interpreter and back, over the menu. `kept` on the way back |
| C1 | Right | 15.0 each time | 69,876 KB all six times | `kept` after the first |
| C2 | Right | 59.9, not read, 59.9 | 67,828 KB all three times | 16 MB of code each time |
| C3 | Right | 15.0 from start to end | | 9,120 fields, 46.2 to 47.1 ms each, no errors in the log |
| C4 | Right | | | Back on the XMB; then the 240p Test Suite in Nestopia, from the NTFS drive, at 60.0 FPS |
| D1 | Right | | | Blue with 1 square, green with 2 |
| D2 | Right, all three | | | As D1 |
| D3 | Right: the save is kept | | | `ps3.py quit` with the game running: 3 squares before, 4 after, autosave off. A power cut was not tried |
| E1 | Right, never red | 8.9 | 30,900 KB | About 200 waits per 60 fields, 27 to 32 ms each on average, slowest read 74 ms (170 ms while files went over FTP). In jumps the read-ahead was never in time (0 of 198) |
| E2 | Not run | | | The USB drive is NTFS now, there is no FAT32 one |
| E3 | Not run | | | Needs `big48.z64` copied to the NTFS drive on a computer. The drive is `/ntfs1a:/` |
| F1 | 50 fields a second; the sound itself not yet heard | 49.8 to 50.2 | 69,876 KB |  |
| F2 | Right in a screenshot | 15.0 | 69,876 KB |  |
| G1 | | | | |
| H1 | Right | | | |
| H2 | Right | | | Five homebrew games found |
| H3 | Right | 59.9 | | Styx and Wizard of the Board |
| H4 | Right, after a fix | N64 59.9, NES 60.1 | | N64, NES, SNES (240p Test Suite), N64. Before the fix each game carried the previous system's name, and with it that core's info: RetroArch read the core's path from `retroarch-salamander.cfg`, which a start from a list doesn't update. Fixed in the fork's `retroarch.c` |

### Real games

24 December 2026, recompiler, from the NTFS drive. Buttons sent over the network; nobody has listened or played with a pad yet.

| Case | Result | Fields/s | ms | Memory left |
| --- | --- | --- | --- | --- |
| G1, G7: Super Mario 64 (Europe) | Title, menus, intro and Mario running and jumping outside the castle, right in screenshots. Sound not heard, saving not tested | 49.9 of 50 on average over about 20 s of play; short dips to 34 elsewhere, while screenshots were taken or scenes loaded (not separated) | 4.7 to 6.7 in play | 63,732 and 66,804 KB (two starts) |

### Free homebrew games

24 December 2026, recompiler, from the internal drive, the games' own releases on GitHub. Pictures checked in screenshots;
buttons sent with `SET_INPUT`. Nobody has listened or played with a pad yet. ms are of emulation per field, of 16.7 there are.

| Game | Result | Fields/s | ms |
| --- | --- | --- | --- |
| [Kumi-Daiko Beatoff 64](https://github.com/ptimonen/n64-riistahillo) | Menu and the start of a round | 59.9 | 5.4 to 6.0 |
| [Mission: Lost Control](https://github.com/lambertjamesd/n64brew20201) | Demo and level choice; the sky is grey with dark blobs, in the Mac's software drawing too | 59.9 | 6.1 to 7.4 |
| [Tecto](https://github.com/TheShaders/Tecto) | Scene right; it uses no sound | 59.9 | 3.7 |
| [Wizard of the Board](https://github.com/danbolt/WizardOfTheBoard) | Intro and first scene | 59.9, once 46.1 | 4.1 to 5.5 |
| [Styx](https://github.com/lambertjamesd/n64brew2022) | Title and first level's dialogue | 59.9; 40.0 in the level before the setting below | 5.1, 7.7 |
| [Lunar Assault 64](https://github.com/danbolt/LunarAssault64) | Not tried here: black on the Mac, an unknown graphics microcode | | |
| [Junkrunner 64](https://github.com/lambertjamesd/n64brew2025) 3.2.1 | Not tried here: Salsa64 can't read libdragon's compressed programs | | |
| [Platform64](https://github.com/buu342/N64-Platform64) 009 | Not tried here: only a red square on the Mac, an early demo | | |

25 December 2026, measured with the [live tap](live-av.md): Super Mario 64 (Europe), 84 s of intro and play outside the
castle. Sound without gaps; 49.92 pictures a second, emulation 5 to 11 ms a field. On the 59.94 Hz screen each fifth
picture stays two refreshes. The N64's A button is RetroPad `b` for `SET_INPUT`, B is `y`.

Why Styx was slow: it draws every second field, so in the level one field took 6.5 ms and the next 12 ms, plus the RSX's work.
With RetroArch's two buffers (`video_max_swapchain_images = 2`) the core waits for each picture to be shown; the long field
missed the vblank and cost a whole one, 50 ms for every two fields. With three, the core works on while the picture waits:
59.9. That is [defaults/config/Salsa64/Salsa64.cfg](../../defaults/config/Salsa64/Salsa64.cfg), which the package installs as the core's override, like
the one PCSX-ReARMed has. The cost: the picture can be up to one field later after a button. Retested with it: the five games
above at 59.9 (single seconds of 57 to 59 just after buttons or loading) and the European sound test at 50. Tests A to F ran
without it. A field must still stay under 16.7 ms on average.

### Donkey Kong 64: the shaking picture

26 December 2026, Donkey Kong 64 (Europe), found with the [live tap](live-av.md) in bursts of 32 pictures.

**What was seen:** whenever anything moved, the whole picture shook: in the pictures the character stood, crouched and stood
again, in the order new, old, new, old. The intro, the title and the menus were clean.

**Cause, in our code:** the game has two picture buffers and shows a new picture every two fields. It starts drawing its
next picture into the buffer the VI still shows, about 58,000 cycles into that buffer's second field, and moves the VI to the
other buffer later. Our core showed the VI's buffer at the end of every field, so the half-new picture was on screen for one
field, then the old one came back. A log line per field showed it (VI's buffer > buffer drawn to, age in fields; in brackets a
drawing task, the VI's buffer, when in the field in thousands of cycles):

```
01c180>01bf00 a3
[g o01c180 c58 i2]01c180>01bf00 a0
041980>041700 a3
[g o041980 c59 i2]041980>041700 a0
```

Salsa64's own app shows the picture on a second thread, after the next field's drawing, which hides this. Majora's Mask has
three buffers and never draws into the one on screen (ages 3, 4, 5).

**Fix:** `show_rsx` in `src/n64-core/libretro.c`: a buffer that is drawn to again while the VI stays on it keeps its last
picture on screen until the VI moves. A game with one buffer never moves it, so after 8 fields (`HOLD_FIELDS`) the buffer is
shown as drawn.

**Checked on the PS3:** the owner played Donkey Kong 64 with the fix (a debug build): no shaking. Majora's Mask on the same
build: 59.9 fields a second, the hold never starts. **Not checked yet:** a recorded burst of Donkey Kong 64 with the fix, Super
Mario 64 with the fix, and the release build of the core (name `Salsa64`, three files left out, the core options).

## What the results decide

| Result | Next |
| --- | --- |
| B1 freezes or stays with the interpreter | Find another way to memory for code before anything else: the interpreter is too slow for games |
| Real games at full speed | Release work: the three GPLv2-only files, own shaders |
| Real games too slow, `display lists`, `3D` or sound large in the `field` line | Move them to the SPUs |
| Too slow, but the rest of `emulation` is the large part | The recompiler itself is the limit: SPUs won't help much |
| `slowest read` above 16 ms in E1, stutter in G5 | Read further ahead, or load games whole where the memory allows |
| `memory left` under 10 MB in G6 | Smaller page cache for 64 MB games |
| D3 loses the save | Turn RetroArch's autosave on for this core (not needed: it keeps it) |
