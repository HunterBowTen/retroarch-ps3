# Supported systems and cores

Use **Load Core** to find the emulator or game engine in the second column.
The menu may add a manufacturer or system name. The [USB guide](usb-drives.md#folder-layout)
shows which game file to open and where to put firmware.

[Consoles and handhelds](#consoles-and-handhelds) · [Arcade](#arcade) ·
[Computers](#computers) · [Game engines](#game-engines) · [Excluded systems](#not-included)

## How to read the results

The tables cover **68 system and core combinations**. Count each core in a shared
row separately. Genesis Plus GX was tested with both Mega Drive and Game Gear.
PicoDrive was tested with Mega Drive, but its 32X support is untested.

The [build list](../cores.txt) groups systems differently. It selects Genesis Plus GX
and Gearsystem for Master System. The hardware table reports Gearsystem for Master
System and Genesis Plus GX for Game Gear. The 66 distinct core files are the same.

On **17 December 2026**, 48 combinations ran on a PS3 with firmware 4.93,
Cobra 8.5 and RetroRSX 1.22.2-rsx.1. Games were on a FAT32 USB drive.
After startup, the test measured the change in RetroArch’s frame counter over
10 seconds. A blank FPS cell means there’s no measurement.

- **FPS on PS3** shows measured speed / target speed. For example, 50.1 / 50
  means a PAL system ran at full speed.
- **Resolution** is the image size before RetroArch scales it to the TV.
- **Settings and notes** explains changes from the defaults and any limits of the test.

Every core uses these RetroArch settings, unless its row says otherwise:

| Setting | Value |
| --- | --- |
| Video driver | `rsx` |
| Vertical sync | On |
| Threaded video | Off (on for three cores, below) |
| Bilinear filtering | Off |
| Integer scaling | Off |
| Audio | `ps3` driver, 64 ms latency, audio sync on |

**Full speed** means the listed test ran near its target. Of the 42 full-speed
results, 10 were measured at a computer’s startup screen. Those rows say
**Full speed (startup)**. Game speed can differ.

**Below target** means the test ran slower than intended. **Boots** records a
successful startup only. **Needs BIOS** and **Needs ROMs** mean the core stopped
at a message. Any FPS shown there measures the message screen.

**Not tested on PS3** means we couldn’t test that system with suitable content
or firmware. An RPCS3 menu result only confirms that the core opened in the emulator.

See [BIOS and game data](usb-drives.md#bios-and-game-data) for filenames and paths.

## Consoles and handhelds

| System | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Result |
| --- | --- | --- | --- | --- | --- | --- |
| NES / Famicom | Nestopia | 240p Test Suite | 59.9 / 60.1 | 602×224 | The core’s default composite NTSC filter widens the image | Full speed |
| NES / Famicom | FCEUmm | Spacegulls | 60.1 / 60.1 | 256×224 | | Full speed |
| SNES / Super Famicom | Snes9x | 240p Test Suite | 61.4 / 60.1 | 256×224 | | Full speed |
| SNES / Super Famicom | Snes9x 2010 | 240p Test Suite | 60.0 / 60.1 | 256×224 | | Full speed |
| Game Boy / Color | Gearboy | Tobu Tobu Girl | 59.8 / 59.7 | 160×144 | | Full speed |
| Game Boy / Color | Gambatte | Tobu Tobu Girl | 59.9 / 59.7 | 160×144 | | Full speed |
| Game Boy Advance | mGBA | Celeste Classic | 59.9 / 59.7 | 240×160 | | Full speed |
| Game Boy Advance | gpSP | Celeste Classic | 60.0 / 59.7 | 240×160 | | Full speed |
| Virtual Boy | Beetle VB | VB Racing | 50.3 / 50.3 | 384×224 | Threaded video: 30 FPS without it | Full speed |
| Pokémon Mini | PokeMini | Bad Apple demo | 59.9 / 60 | 384×256 | | Full speed |
| Mega Drive / Genesis | Genesis Plus GX | 240p Test Suite | 59.9 / 59.9 | 256×192 | | Full speed |
| Mega Drive / Genesis | PicoDrive | 240p Test Suite | 59.9 / 60 | 320×240 | | Full speed |
| Master System | Gearsystem | 6-button controller test | 61.5 / 59.9 | 256×192 | | Full speed |
| Game Gear | Genesis Plus GX | Button test | 58.7 / 59.9 | 160×144 | | Full speed |
| PlayStation | PCSX-ReARMed | 240p Test Suite | 59.9 / 60 | 256×240 | Dynamic Recompiler enabled (lightrec). The same test reached 20 FPS with the interpreter and up to 119 FPS with fast-forward | Full speed |
| PC Engine / TurboGrafx-16 | Beetle PCE Fast | Pad test | 59.9 / 59.8 | 256×243 | | Full speed |
| SuperGrafx | Beetle SuperGrafx | Pad test | 59.6 / 59.8 | 352×240 | | Full speed |
| Neo Geo Pocket / Color | Beetle NeoPop | Gears of Fate | 59.7 / 60.3 | 160×152 | | Full speed |
| WonderSwan / Color | Beetle WonderSwan | Swan Driving | 59.9 / 60.4 | 224×144 | | Full speed |
| Atari 2600 | Stella 2014 | Sheep It Up | 60.0 / 59.9 | 320×210 | | Full speed |
| Vectrex | vecx | Bedlam | 50.1 / 50 | 330×410 | | Full speed |
| Intellivision | FreeIntv | 4-Tris (without BIOS) | 59.9 / 60 | 352×224 | Needs the `exec.bin` and `grom.bin` BIOS; without them it stops at a message | Needs BIOS |
| 32X | PicoDrive | | | | | Not tested on PS3 |
| Game & Watch | GW | Egg (free fan-made simulation) | 59.6 / 60 | 128×128 | Draws the handheld’s artwork around the LCD | Full speed |
| Neo Geo CD | NeoCD | | | | | Not tested on PS3 (needs BIOS) |
| Atari 7800 | ProSystem | | | | | Not tested on PS3 (RPCS3: menu) |
| Atari Lynx | Handy, Beetle Lynx | | | | | Not tested on PS3 (needs BIOS) |
| Odyssey² | O2EM | | | | | Not tested on PS3 (needs BIOS) |
| Fairchild Channel F | FreeChaF | | | | | Not tested on PS3 (needs BIOS) |

## Arcade

| System | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Result |
| --- | --- | --- | --- | --- | --- | --- |
| Arcade (MAME 0.78 era) | MAME 2003-Plus | Alien Arena | 59.9 / 60 | 304×256 | | Full speed |
| Arcade (MAME 0.78 era) | MAME 2003 (0.78) | | | | Alien Arena requires MAME 2003-Plus | Not tested on PS3 |
| Midway arcade | MAME 2003 Midway (0.78) | | | | | Not tested on PS3 (RPCS3: menu) |
| Arcade (FB Alpha) | FB Alpha 2012 | | | | | Not tested on PS3 (RPCS3: menu) |
| Capcom CPS-1 / CPS-2 | FinalBurn Neo (cps12 subset), FB Alpha 2012 CPS-2 | | | | | Not tested on PS3 (RPCS3: menu) |
| Neo Geo | FinalBurn Neo (neogeo subset), FB Alpha 2012 Neo Geo | | | | | Not tested on PS3 (needs BIOS) |
| OutRun | Cannonball | | | | Requires [OutRun Revision B files](usb-drives.md#bios-and-game-data) | Needs ROMs |

## Computers

| System | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Result |
| --- | --- | --- | --- | --- | --- | --- |
| Amiga | PUAE | AROS start screen | 41–45 / 50 | 360×287 | Threaded video: 30 FPS without it | Below target |
| Commodore 64 | VICE x64 | BASIC screen | 50.1 / 50.1 | 384×272 | The fast C64 model. The exact one, x64sc, was removed: 27 FPS | Full speed (startup) |
| Commodore VIC-20 | VICE xvic | BASIC screen | 50.0 / 50.0 | 448×284 | | Full speed (startup) |
| Commodore Plus/4 | VICE xplus4 | BASIC screen | 49.9 / 49.9 | 384×288 | | Full speed (startup) |
| Commodore PET | VICE xpet | BASIC screen | 49.9 / 49.9 | 704×256 | | Full speed (startup) |
| Commodore CBM-II | VICE xcbm2 | BASIC screen | 49.6 / 49.9 | 704×250 | | Full speed (startup) |
| ZX Spectrum | Fuse | BASIC screen | 50.1 / 50 | 320×240 | | Full speed (startup) |
| Amstrad CPC | Caprice32 | BASIC screen | 50.1 / 50.1 | 768×272 | | Full speed (startup) |
| Amstrad CPC | CrocoDS | | | | | Not tested on PS3 |
| MSX / MSX2 | blueMSX | Free C-BIOS screen | 61.4 / 59.9 | 272×240 | | Full speed (startup) |
| MSX / MSX2 | fMSX | | | | | Not tested on PS3 |
| Atari 8-bit | Atari800 | AltirraOS screen | 60.0 / 59.9 | 336×240 | | Full speed (startup) |
| DOS | DOSBox-SVN | Commander Keen 1 | 59.9 / 60 | 320×200 | 5,000 fixed CPU cycles: the default 10,000 ran at 31 FPS | Full speed |
| Thomson TO8 / MO5 | theodore | BASIC screen | 50.0 / 50 | 672×432 | | Full speed (startup) |
| ZX81 | 81 | | | | | Not tested on PS3 (RPCS3: menu) |
| NEC PC-88 | QUASI88 | BASIC screen | 55.7 / 55.4 | 640×400 | | Boots |
| NEC PC-98 | Neko Project II Kai | | | | | Not tested on PS3 (needs BIOS) |
| Sharp X1 | x1 | | | | | Not tested on PS3 (needs BIOS) |
| Elektronika BK | bk | | | | Asks for `bk/MONIT10.ROM` | Needs BIOS |
| Palm OS | Mu | | | | | Not tested on PS3 (needs BIOS) |
| TI-83 | Numero | BIOS message | 59.6 / 60 | 640×480 | Asks for `ti83se.rom`, `ti83plus.rom` or `ti83.rom` | Needs BIOS |

## Game engines

| Game | Core | Tested with | FPS on PS3 | Resolution | Settings and notes | Result |
| --- | --- | --- | --- | --- | --- | --- |
| Doom | PrBoom | Shareware demo | 59.9 / 60 | 320×200 | | Full speed |
| Quake | TyrQuake | Shareware demo | 59.9 / 60 | 320×200 | | Full speed |
| Quake II | vitaQuake 2 | Demo version | 59.3 / 60 | 320×240 | Software renderer at 320×240 (17 FPS at 960×544), threaded video | Full speed |
| Wolfenstein 3D | ECWolf | Shareware | 35.1 / 35 | 320×200 | The game’s own 35 FPS | Full speed |
| Cave Story | NXEngine | Cave Story | 59.9 / 60 | 320×240 | | Full speed |
| Rick Dangerous | XRick | Rick Dangerous | 25.0 / 25 | 256×200 | The game’s own 25 FPS | Full speed |
| Mr.Boom | Mr.Boom | Built-in game | 59.9 / 60 | 320×200 | | Full speed |
| LowRes NX | lowresnx | Air Racer | 59.9 / 60 | 160×128 | | Full speed |

## Not included

- **Removed as too slow on a PS3:** Atari Jaguar (Virtual Jaguar, 12 FPS of 60),
  Uzebox (uzem, 34 of 60), Commodore 128 (VICE x128, 30 of 50) and the exact C64
  model (VICE x64sc, 27 of 50). Threaded video and other settings didn’t bring
  any of them near full speed.
- **Nintendo DS:** its core doesn’t build yet.
- **PSP, PS2 and later systems:** too heavy for RetroArch on the PS3.
