# Supported systems and cores

Use **Load Core** to find the emulator or game engine in the second column.
The menu may add a manufacturer or system name. The [USB guide](usb-drives.md#folder-layout)
shows which game file to open and where to put firmware.

[Consoles and handhelds](#consoles-and-handhelds) · [Arcade](#arcade) ·
[Computers](#computers) · [Game engines](#game-engines) · [Excluded systems](#not-included)

## PS3 test results

We ran 38 of the 48 system and core combinations on a PS3 with firmware 4.93 and Cobra 8.5.

| Result | What the test showed |
| --- | --- |
| 31 content tests | Games, demos and test programs ran near full speed in short samples. |
| 1 slower game | Quake II ran at 53–60 FPS, depending on the scene. |
| 6 startup screens | The computers' own start screens ran near full speed; no game was tried. |
| 1 stopped for missing files | Cannonball asked for OutRun ROMs. |
| 9 untested | Waiting for a suitable test game or firmware. |

## How to read the results

**Coverage** describes what started. **Speed** describes the 10-second frame
sample. A title screen, demo or test program counts as content. Startup means
only the computer’s own screen was tested. Neither establishes sustained gameplay.

Systems are listed by popularity, in [the menu's order](online.md#order-of-the-systems) where
they have a list there.

The tables count **48 combinations** across 46 cores. Count each core in a
shared row separately. Genesis Plus GX appears for Mega Drive and for Master System / Game Gear.
PicoDrive appears for Mega Drive and for 32X. The [build list](../cores.txt)
lists Genesis Plus GX under Mega Drive and Master System, which covers Game Gear.

These cores also run systems with a list of their own, not counted above because **no real game was tested**:
Sega CD and SG-1000 (Genesis Plus GX) and ColecoVision (blueMSX). On 25 December 2026, small test programs for SG-1000 and
ColecoVision and the Sega CD BIOS's CD player screen ran at about 60 FPS on the PS3.

[Choose a core](playing-games.md#choosing-a-core) · [Find BIOS files](bios.md) ·
[Measurement details](#measurement-details)

## Consoles and handhelds

| System | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Coverage | Speed |
| --- | --- | --- | --- | --- | --- | --- | --- |
| PlayStation | PCSX-ReARMed | 240p Test Suite | 59.9 / 60 | 256×240 | Dynamic Recompiler enabled (lightrec). The same test reached 20 FPS with the interpreter and up to 119 FPS with fast-forward | Content | Near target |
| SNES / Super Famicom | Snes9x | 240p Test Suite | 61.4 / 60.1 | 256×224 | — | Content | Near target |
| SNES / Super Famicom | Snes9x 2010 | 240p Test Suite | 60.0 / 60.1 | 256×224 | — | Content | Near target |
| Mega Drive / Genesis | Genesis Plus GX | 240p Test Suite | 59.9 / 59.9 | 256×192 | — | Content | Near target |
| Mega Drive / Genesis | PicoDrive | 240p Test Suite | 59.9 / 60 | 320×240 | — | Content | Near target |
| NES / Famicom | Nestopia | 240p Test Suite | 59.9 / 60.1 | 256×224 | RetroRSX turns the core’s composite NTSC filter off for a sharp picture | Content | Near target |
| NES / Famicom | FCEUmm | Spacegulls | 60.1 / 60.1 | 256×224 | — | Content | Near target |
| Game Boy Advance | mGBA | Celeste Classic | 59.9 / 59.7 | 240×160 | — | Content | Near target |
| Game Boy Advance | gpSP | Celeste Classic | 60.0 / 59.7 | 240×160 | — | Content | Near target |
| Game Boy / Color | Gearboy | Tobu Tobu Girl | 59.8 / 59.7 | 160×144 | — | Content | Near target |
| Game Boy / Color | Gambatte | Tobu Tobu Girl | 59.9 / 59.7 | 160×144 | — | Content | Near target |
| Dreamcast | NotDC | Sonic Adventure (Europe) | 49.9 / 50 | 640×480 | Demos, menus and the start of a new game; 49.9 is the median, with dips to 20–40 for a second now and then. Needs `dc_boot.bin`. Experimental | Content | Near target |
| Master System / Game Gear | Genesis Plus GX | Button test (Game Gear) | 58.7 / 59.9 | 160×144 | — | Content | Near target |
| PC Engine / TurboGrafx-16 | Beetle PCE Fast | Pad test | 59.9 / 59.8 | 256×243 | — | Content | Near target |
| Atari 2600 | Stella 2014 | Sheep It Up | 60.0 / 59.9 | 320×210 | — | Content | Near target |
| 32X | PicoDrive | Knuckles' Chaotix | 60.0 / 60 | 320×240 | First level, running and jumping. Recompiler enabled, up to 131 FPS with fast-forward. Without it (HEN, or no Cobra): 30 FPS | Content | Near target |
| Neo Geo Pocket / Color | Beetle NeoPop | Gears of Fate | 59.7 / 60.3 | 160×152 | — | Content | Near target |
| Neo Geo CD | NeoCD | — | — | — | needs BIOS | Untested | Unknown |
| WonderSwan / Color | Beetle WonderSwan | Swan Driving | 59.9 / 60.4 | 224×144 | — | Content | Near target |
| Virtual Boy | Beetle VB | VB Racing | 50.3 / 50.3 | 384×224 | Threaded video: 30 FPS without it | Content | Near target |
| Atari Lynx | Handy | — | — | — | needs BIOS | Untested | Unknown |
| Atari 7800 | ProSystem | — | — | — | RPCS3: menu | Untested | Unknown |
| SuperGrafx | Beetle SuperGrafx | Pad test | 59.6 / 59.8 | 352×240 | — | Content | Near target |
| Intellivision | FreeIntv | 4-Tris | 60.0 / 60 | 352×224 | Needs the `exec.bin` and `grom.bin` BIOS; without them it stops at a message | Content | Near target |
| Vectrex | vecx | Bedlam | 50.1 / 50 | 330×410 | — | Content | Near target |
| Pokémon Mini | PokeMini | Bad Apple demo | 59.9 / 60 | 384×256 | — | Content | Near target |
| Game & Watch | GW | Egg | 59.6 / 60 | 128×128 | — | Content | Near target |

## Arcade

| System | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Coverage | Speed |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Arcade (MAME 0.78 era) | MAME 2003-Plus | Alien Arena | 59.9 / 60 | 304×256 | — | Content | Near target |
| Neo Geo | FinalBurn Neo (neogeo subset), FB Alpha 2012 Neo Geo | — | — | — | needs BIOS | Untested | Unknown |
| Capcom CPS-1 / CPS-2 | FinalBurn Neo (cps12 subset), FB Alpha 2012 CPS-2 | — | — | — | RPCS3: menu | Untested | Unknown |
| Arcade (FB Alpha) | FB Alpha 2012 | — | — | — | RPCS3: menu | Untested | Unknown |
| Midway arcade | MAME 2003 Midway (0.78) | — | — | — | RPCS3: menu | Untested | Unknown |
| OutRun | Cannonball | — | — | — | Requires [OutRun Revision B files](usb-drives.md#bios-and-game-data) | Missing files | Unknown |

## Computers

| System | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Coverage | Speed |
| --- | --- | --- | --- | --- | --- | --- | --- |
| DOS | DOSBox-SVN | Commander Keen 1 | 59.9 / 60 | 320×200 | 5,000 fixed CPU cycles: the default 10,000 ran at 31 FPS | Content | Near target |
| Commodore 64 | VICE x64 | BASIC screen | 50.1 / 50.1 | 384×272 | The fast C64 model. The exact one, x64sc, was removed: 27 FPS | Startup | Near target |
| Amiga | PUAE | AROS start screen | 50.1 / 50 | 360×287 | Threaded video. Earlier builds reached 41–45, or 30 without it | Startup | Near target |
| ZX Spectrum | Fuse | BASIC screen | 50.1 / 50 | 320×240 | — | Startup | Near target |
| MSX / MSX2 | blueMSX | Free C-BIOS screen | 61.4 / 59.9 | 272×240 | — | Startup | Near target |
| Amstrad CPC | Caprice32 | BASIC screen | 50.1 / 50.1 | 768×272 | — | Startup | Near target |
| Atari 8-bit | Atari800 | AltirraOS screen | 60.0 / 59.9 | 336×240 | — | Startup | Near target |

## Game engines

| Game | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Coverage | Speed |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Doom | PrBoom | Shareware demo | 59.9 / 60 | 320×200 | — | Content | Near target |
| Quake | TyrQuake | Shareware demo | 59.9 / 60 | 320×200 | — | Content | Near target |
| Quake II | vitaQuake 2 | Demo version | 56.1 / 60 | 320×240 | 53–60 depending on the scene; 56.1 is the average over 60 seconds. Software renderer at 320×240 (17 FPS at 960×544), threaded video | Content | Below target |
| Wolfenstein 3D | ECWolf | Shareware | 35.1 / 35 | 320×200 | The game’s own 35 FPS | Content | Near target |
| Cave Story | NXEngine | Cave Story | 59.9 / 60 | 320×240 | — | Content | Near target |
| Mr.Boom | Mr.Boom | Built-in game | 59.9 / 60 | 320×200 | — | Content | Near target |

## Not included

- **Removed as too slow on a PS3:** Atari Jaguar (Virtual Jaguar, 12 FPS of 60),
  Uzebox (uzem, 34 of 60), Commodore 128 (VICE x128, 30 of 50) and the exact C64
  model (VICE x64sc, 27 of 50). Threaded video and other settings didn’t bring
  any of them near full speed.
- **Set aside as rarely used** (17 December 2026): Odyssey², Fairchild Channel F, LowRes NX, Commodore VIC-20, Plus/4, PET and CBM-II, ZX81, Thomson, NEC PC-88 and PC-98, Sharp X1, Elektronika BK, Palm OS, TI-83 and Rick Dangerous. Most of them built and ran on a PS3. They can return in a later release.
- **Alternates set aside** (17 December 2026): MAME 2003, Gearsystem, Beetle Lynx, fMSX and CrocoDS. Each duplicates a good default: MAME 2003-Plus, Genesis Plus GX, Handy, blueMSX and Caprice32.
- **Nintendo DS:** too slow. In an RPCS3 experiment, DeSmuME 2015 came out at an estimated
  14–27 FPS of 60 on a PS3 under load, with picture errors. It has no fast mode (recompiler)
  for the PS3’s processor. Not measured on a PS3.
- **PSP, PS2 and later systems:** too heavy for RetroArch on the PS3.
- **Nintendo 64 and GameCube:** no cores, but RetroRSX can start
  [separate emulators](external-emulators.md) for them.

## Measurement details

On **17 December 2026**, 48 combinations ran on a PS3 with firmware 4.93,
Cobra 8.5 and RetroRSX 0.1.0 (then numbered 1.22.2-rsx.1). Games were on a FAT32 USB drive.
After startup, the test measured the change in RetroArch’s frame counter over
10 seconds. A dash in the FPS column means there’s no measurement.

On **21 December 2026** the 34 combinations that run ran again with a newer build.
The Nestopia, FreeIntv, Amiga and Quake II rows show that run, because their results changed.

- **FPS on PS3** shows measured speed / target speed. For example, 50.1 / 50
  means a PAL system ran at full speed.
- **Resolution** is the initial geometry reported in the log. Games can switch modes.
- **Settings and notes** explain changes from the defaults and any limits of the test.

The test used these defaults unless a row specifies an override.

| Setting | Value |
| --- | --- |
| Video driver | `rsx` |
| Vertical sync | On |
| Threaded video | Off except for Beetle VB, PUAE and vitaQuake 2 |
| Bilinear filtering | Off |
| Integer scaling | Off |
| Audio | `ps3` driver, 64 ms latency, audio sync on |

For this table, **near target** means within 3% of the listed rate. This
reporting convention allows for variation in short samples. At 60 FPS that
covers 58.2–61.8 FPS. It says nothing about audio, frame pacing or long sessions.

The original summary counted 42 full-speed tests and listed PC-88 separately
as a successful boot. Its BASIC screen measured 55.7 / 55.4, so this table
groups it with the other startup screens.
A message screen can refresh at 60 FPS while a game never starts. Those rows
have unknown game speed. RPCS3 notes refer only to the emulator.

For the evidence behind the published samples, see the [measurement log](internal/ps3-samples.tsv).
