# Supported systems and cores

Use **Load Core** to find the emulator or game engine in the second column.
The menu may add a manufacturer or system name. The [USB guide](usb-drives.md#folder-layout)
shows which game file to open and where to put firmware.

[Consoles and handhelds](#consoles-and-handhelds) · [Arcade](#arcade) ·
[Computers](#computers) · [Game engines](#game-engines) · [Excluded systems](#not-included)

## How to read the results

**Coverage** describes what started. **Speed** describes the 10-second frame
sample. A title screen, demo or test program counts as content. Startup means
only the computer’s own screen was tested. Neither establishes sustained gameplay.

The tables count **68 combinations** across 66 cores. Count each core in a
shared row separately. Genesis Plus GX appears for Mega Drive and Game Gear.
PicoDrive ran Mega Drive content, while 32X remains untested. The [build list](../cores.txt)
groups Genesis Plus GX under Mega Drive and Master System instead.

[Choose a core](playing-games.md#choosing-a-core) · [Find BIOS files](bios.md) ·
[Measurement details](#measurement-details)

## Consoles and handhelds

| System | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Coverage | Speed |
| --- | --- | --- | --- | --- | --- | --- | --- |
| NES / Famicom | Nestopia | 240p Test Suite | 59.9 / 60.1 | 602×224 | The core’s default composite NTSC filter widens the image | Content | Near target |
| NES / Famicom | FCEUmm | Spacegulls | 60.1 / 60.1 | 256×224 | — | Content | Near target |
| SNES / Super Famicom | Snes9x | 240p Test Suite | 61.4 / 60.1 | 256×224 | — | Content | Near target |
| SNES / Super Famicom | Snes9x 2010 | 240p Test Suite | 60.0 / 60.1 | 256×224 | — | Content | Near target |
| Game Boy / Color | Gearboy | Tobu Tobu Girl | 59.8 / 59.7 | 160×144 | — | Content | Near target |
| Game Boy / Color | Gambatte | Tobu Tobu Girl | 59.9 / 59.7 | 160×144 | — | Content | Near target |
| Game Boy Advance | mGBA | Celeste Classic | 59.9 / 59.7 | 240×160 | — | Content | Near target |
| Game Boy Advance | gpSP | Celeste Classic | 60.0 / 59.7 | 240×160 | — | Content | Near target |
| Virtual Boy | Beetle VB | VB Racing | 50.3 / 50.3 | 384×224 | Threaded video: 30 FPS without it | Content | Near target |
| Pokémon Mini | PokeMini | Bad Apple demo | 59.9 / 60 | 384×256 | — | Content | Near target |
| Mega Drive / Genesis | Genesis Plus GX | 240p Test Suite | 59.9 / 59.9 | 256×192 | — | Content | Near target |
| Mega Drive / Genesis | PicoDrive | 240p Test Suite | 59.9 / 60 | 320×240 | — | Content | Near target |
| Master System | Gearsystem | 6-button controller test | 61.5 / 59.9 | 256×192 | — | Content | Near target |
| Game Gear | Genesis Plus GX | Button test | 58.7 / 59.9 | 160×144 | — | Content | Near target |
| PlayStation | PCSX-ReARMed | 240p Test Suite | 59.9 / 60 | 256×240 | Dynamic Recompiler enabled (lightrec). The same test reached 20 FPS with the interpreter and up to 119 FPS with fast-forward | Content | Near target |
| PC Engine / TurboGrafx-16 | Beetle PCE Fast | Pad test | 59.9 / 59.8 | 256×243 | — | Content | Near target |
| SuperGrafx | Beetle SuperGrafx | Pad test | 59.6 / 59.8 | 352×240 | — | Content | Near target |
| Neo Geo Pocket / Color | Beetle NeoPop | Gears of Fate | 59.7 / 60.3 | 160×152 | — | Content | Near target |
| WonderSwan / Color | Beetle WonderSwan | Swan Driving | 59.9 / 60.4 | 224×144 | — | Content | Near target |
| Atari 2600 | Stella 2014 | Sheep It Up | 60.0 / 59.9 | 320×210 | — | Content | Near target |
| Vectrex | vecx | Bedlam | 50.1 / 50 | 330×410 | — | Content | Near target |
| Intellivision | FreeIntv | 4-Tris (without BIOS) | 59.9 / 60 | 352×224 | Needs the `exec.bin` and `grom.bin` BIOS; without them it stops at a message | Missing files | Unknown |
| 32X | PicoDrive | — | — | — | — | Untested | Unknown |
| Game & Watch | GW | Egg (free fan-made simulation) | 59.6 / 60 | 128×128 | Draws the handheld’s artwork around the LCD | Content | Near target |
| Neo Geo CD | NeoCD | — | — | — | needs BIOS | Untested | Unknown |
| Atari 7800 | ProSystem | — | — | — | RPCS3: menu | Untested | Unknown |
| Atari Lynx | Handy, Beetle Lynx | — | — | — | needs BIOS | Untested | Unknown |
| Odyssey² | O2EM | — | — | — | needs BIOS | Untested | Unknown |
| Fairchild Channel F | FreeChaF | — | — | — | needs BIOS | Untested | Unknown |

## Arcade

| System | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Coverage | Speed |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Arcade (MAME 0.78 era) | MAME 2003-Plus | Alien Arena | 59.9 / 60 | 304×256 | — | Content | Near target |
| Arcade (MAME 0.78 era) | MAME 2003 (0.78) | — | — | — | Alien Arena requires MAME 2003-Plus | Untested | Unknown |
| Midway arcade | MAME 2003 Midway (0.78) | — | — | — | RPCS3: menu | Untested | Unknown |
| Arcade (FB Alpha) | FB Alpha 2012 | — | — | — | RPCS3: menu | Untested | Unknown |
| Capcom CPS-1 / CPS-2 | FinalBurn Neo (cps12 subset), FB Alpha 2012 CPS-2 | — | — | — | RPCS3: menu | Untested | Unknown |
| Neo Geo | FinalBurn Neo (neogeo subset), FB Alpha 2012 Neo Geo | — | — | — | needs BIOS | Untested | Unknown |
| OutRun | Cannonball | — | — | — | Requires [OutRun Revision B files](usb-drives.md#bios-and-game-data) | Missing files | Unknown |

## Computers

| System | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Coverage | Speed |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Amiga | PUAE | AROS start screen | 41.1 / 50 | 360×287 | Threaded video. The published range was 41–45 across runs, versus 30 without it | Startup | Below target |
| Commodore 64 | VICE x64 | BASIC screen | 50.1 / 50.1 | 384×272 | The fast C64 model. The exact one, x64sc, was removed: 27 FPS | Startup | Near target |
| Commodore VIC-20 | VICE xvic | BASIC screen | 50.0 / 50.0 | 448×284 | — | Startup | Near target |
| Commodore Plus/4 | VICE xplus4 | BASIC screen | 49.9 / 49.9 | 384×288 | — | Startup | Near target |
| Commodore PET | VICE xpet | BASIC screen | 49.9 / 49.9 | 704×256 | — | Startup | Near target |
| Commodore CBM-II | VICE xcbm2 | BASIC screen | 49.6 / 49.9 | 704×250 | — | Startup | Near target |
| ZX Spectrum | Fuse | BASIC screen | 50.1 / 50 | 320×240 | — | Startup | Near target |
| Amstrad CPC | Caprice32 | BASIC screen | 50.1 / 50.1 | 768×272 | — | Startup | Near target |
| Amstrad CPC | CrocoDS | — | — | — | — | Untested | Unknown |
| MSX / MSX2 | blueMSX | Free C-BIOS screen | 61.4 / 59.9 | 272×240 | — | Startup | Near target |
| MSX / MSX2 | fMSX | — | — | — | — | Untested | Unknown |
| Atari 8-bit | Atari800 | AltirraOS screen | 60.0 / 59.9 | 336×240 | — | Startup | Near target |
| DOS | DOSBox-SVN | Commander Keen 1 | 59.9 / 60 | 320×200 | 5,000 fixed CPU cycles: the default 10,000 ran at 31 FPS | Content | Near target |
| Thomson TO8 / MO5 | theodore | BASIC screen | 50.0 / 50 | 672×432 | — | Startup | Near target |
| ZX81 | 81 | — | — | — | RPCS3: menu | Untested | Unknown |
| NEC PC-88 | QUASI88 | BASIC screen | 55.7 / 55.4 | 640×400 | — | Startup | Near target |
| NEC PC-98 | Neko Project II Kai | — | — | — | needs BIOS | Untested | Unknown |
| Sharp X1 | x1 | — | — | — | needs BIOS | Untested | Unknown |
| Elektronika BK | bk | — | — | — | Asks for `bk/MONIT10.ROM` | Missing files | Unknown |
| Palm OS | Mu | — | — | — | needs BIOS | Untested | Unknown |
| TI-83 | Numero | BIOS message | 59.6 / 60 | 640×480 | Asks for `ti83se.rom`, `ti83plus.rom` or `ti83.rom` | Missing files | Unknown |

## Game engines

| Game | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Coverage | Speed |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Doom | PrBoom | Shareware demo | 59.9 / 60 | 320×200 | — | Content | Near target |
| Quake | TyrQuake | Shareware demo | 59.9 / 60 | 320×200 | — | Content | Near target |
| Quake II | vitaQuake 2 | Demo version | 59.3 / 60 | 320×240 | Software renderer at 320×240 (17 FPS at 960×544), threaded video | Content | Near target |
| Wolfenstein 3D | ECWolf | Shareware | 35.1 / 35 | 320×200 | The game’s own 35 FPS | Content | Near target |
| Cave Story | NXEngine | Cave Story | 59.9 / 60 | 320×240 | — | Content | Near target |
| Rick Dangerous | XRick | Rick Dangerous | 25.0 / 25 | 256×200 | The game’s own 25 FPS | Content | Near target |
| Mr.Boom | Mr.Boom | Built-in game | 59.9 / 60 | 320×200 | — | Content | Near target |
| LowRes NX | lowresnx | Air Racer | 59.9 / 60 | 160×128 | — | Content | Near target |

## Not included

- **Removed as too slow on a PS3:** Atari Jaguar (Virtual Jaguar, 12 FPS of 60),
  Uzebox (uzem, 34 of 60), Commodore 128 (VICE x128, 30 of 50) and the exact C64
  model (VICE x64sc, 27 of 50). Threaded video and other settings didn’t bring
  any of them near full speed.
- **Nintendo DS:** its core doesn’t build yet.
- **PSP, PS2 and later systems:** too heavy for RetroArch on the PS3.

## Measurement details

On **17 December 2026**, 48 combinations ran on a PS3 with firmware 4.93,
Cobra 8.5 and RetroRSX 0.1.0 (then numbered 1.22.2-rsx.1). Games were on a FAT32 USB drive.
After startup, the test measured the change in RetroArch’s frame counter over
10 seconds. A dash in the FPS column means there’s no measurement.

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
groups it with the other startup screens. The Amiga row shows the final sample alongside its earlier range.
A message screen can refresh at 60 FPS while a game never starts. Those rows
have unknown game speed. RPCS3 notes refer only to the emulator.

For the evidence behind the published samples, see the [measurement log](internal/ps3-samples.tsv).
