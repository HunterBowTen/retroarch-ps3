# USB drives and folders

## Drive format

Use a USB drive with **one FAT32 partition** and an **MBR** (Master Boot Record)
partition table. If your drive already works, skip to the [folder layout](#folder-layout).

**Back up the drive first. Formatting erases its contents.**

- On macOS, open Disk Utility, choose **View → Show All Devices**, select the
  external USB device and choose **Erase**. Set the format to **MS-DOS (FAT)**
  and the scheme to **Master Boot Record**.
- On Windows, choose **FAT32**. If the formatter only offers NTFS or exFAT,
  use a FAT32 formatter that supports the size of your drive.

RetroRSX uses the USB paths mounted by the PS3. Use FAT32 with MBR even if
another homebrew app can read NTFS. Avoid exFAT and GPT. Each file must be
smaller than 4 GiB.

## Folder layout

RetroRSX can open games from any folder. This layout keeps each system in its own
folder under `ROMS` at the root of the drive:

```
/dev_usb000/
└── ROMS/
    ├── nes/
    ├── snes/
    ├── gba/
    ├── megadrive/
    ├── psx/
    │   └── Game Name/
    │       ├── Game Name.cue
    │       └── Game Name.bin
    ├── arcade/
    ├── dos/
    │   └── Game Name/
    │       └── GAME.EXE
    ├── ...
    └── ports/
        ├── doom/
        ├── quake/
        │   └── id1/pak0.pak
        └── quake2/
            └── baseq2/pak0.pak
```

To play, choose *Load Core* and the system’s core, then *Load Content* and the
game under `/dev_usb000/ROMS/<folder>/`. A drive in another USB port may be
`/dev_usb001` or higher.

### Which file to open

- **Cartridges** — Open the game file itself, such as `.nes` or `.gba`. If a ZIP
  won’t open, extract it first.
- **CD games** — Keep the `.cue` and all its `.bin` tracks in one folder and open
  the `.cue`. If a track is missing, check the filenames inside the cue sheet.
  For a single `.chd` file, select it directly with a core that supports CHD.
- **Arcade** — Keep MAME and FinalBurn sets zipped with their original filenames.
  Choose a set that matches the core. For Neo Geo, keep `neogeo.zip` beside
  the game ZIP and open the game.
- **DOS and game engines** — Keep the whole game folder together. Select the
  executable or data file listed in the tables. Mr.Boom needs no files.
  Choose **Load Core → Mr.Boom → Start Core**.

### BIOS and game data

A BIOS is firmware that a core may need to start a system. Copy it to
`/dev_hdd0/game/RRSX00001/USRDIR/system/` on the PS3 with a file manager or FTP.
Keep the spelling, case and any subfolders shown below. The missing-firmware
prompt is off by default, so a core may show its own error instead.

| Core | What to put in `system/` |
| --- | --- |
| FreeIntv | Both `exec.bin` and `grom.bin` |
| bk | `bk/MONIT10.ROM` for the monitor. Other modes may request more files. |
| Numero | One of `ti83se.rom`, `ti83plus.rom` or `ti83.rom` |
| Handy | `lynxboot.img` |
| Beetle PCE Fast | `syscard3.pce` for Super CD-ROM² games |
| blueMSX | The full package and the blueMSX ZIP already include C-BIOS and the database. |

For other cores, check the matching `.info` file in `USRDIR/info/`. Look for
`firmware0_path`, `firmware1_path` and the corresponding `_opt` entries.
Some files are optional or specific to one model.

**OutRun (Cannonball)** uses game data on USB. Extract your OutRun Revision B set
into `ROMS/ports/cannonball/`. Check the filenames against `roms needed.txt` in
the [Cannonball support package](https://docs.libretro.com/library/cannonball/).
Place an empty file named `outrun.game` beside the extracted files and open it
with Cannonball. The PS3 test reached the missing-ROM message only.

The tables below list common file types. A listed format doesn’t guarantee that
a particular game has been tested. See the [PS3 results](cores.md) for coverage.

### Consoles and handhelds

| Folder | System | Cores | Files |
| --- | --- | --- | --- |
| `nes/` | NES / Famicom | Nestopia, FCEUmm | nes, fds |
| `snes/` | SNES / Super Famicom | Snes9x, Snes9x 2010 | sfc, smc |
| `gb/` | Game Boy / Game Boy Color | Gearboy, Gambatte | gb, gbc |
| `gba/` | Game Boy Advance | mGBA, gpSP | gba |
| `virtualboy/` | Virtual Boy | Beetle VB | vb |
| `pokemini/` | Pokémon Mini | PokeMini | min |
| `gameandwatch/` | Game & Watch | GW | mgw |
| `megadrive/` | Mega Drive / Genesis | Genesis Plus GX, PicoDrive | md, bin, gen, smd |
| `mastersystem/` | Master System | Genesis Plus GX, Gearsystem | sms |
| `gamegear/` | Game Gear | Genesis Plus GX, Gearsystem | gg |
| `sega32x/` | 32X | PicoDrive | 32x |
| `psx/` | PlayStation | PCSX-ReARMed | cue + bin, chd, pbp |
| `pcengine/` | PC Engine / TurboGrafx-16 | Beetle PCE Fast | pce, cue + bin (CD) |
| `supergrafx/` | SuperGrafx | Beetle SuperGrafx | sgx, pce |
| `ngp/` | Neo Geo Pocket / Color | Beetle NeoPop | ngp, ngc |
| `neogeocd/` | Neo Geo CD | NeoCD | cue + bin, chd |
| `wonderswan/` | WonderSwan / Color | Beetle WonderSwan | ws, wsc |
| `atari2600/` | Atari 2600 | Stella 2014 | a26, bin |
| `atari7800/` | Atari 7800 | ProSystem | a78 |
| `atarilynx/` | Atari Lynx | Handy, Beetle Lynx | lnx |
| `intellivision/` | Intellivision | FreeIntv | int, rom, bin |
| `odyssey2/` | Odyssey² / Videopac | O2EM | bin |
| `vectrex/` | Vectrex | vecx | vec, bin |
| `channelf/` | Fairchild Channel F | FreeChaF | chf, bin |
| `lowresnx/` | LowRes NX | lowresnx | nx |

### Arcade

| Folder | System | Cores | Files |
| --- | --- | --- | --- |
| `arcade/` | Arcade | MAME 2003-Plus, MAME 2003 (0.78), MAME 2003 Midway (0.78), FB Alpha 2012 | zip (romset matching the core) |
| `neogeo/` | Neo Geo | FinalBurn Neo (neogeo subset), FB Alpha 2012 Neo Geo | zip, with neogeo.zip in the same folder |
| `cps/` | Capcom CPS-1 / CPS-2 | FinalBurn Neo (cps12 subset), FB Alpha 2012 CPS-2 | zip |

### Computers

| Folder | System | Cores | Files |
| --- | --- | --- | --- |
| `amiga/` | Amiga | PUAE | adf, hdf, lha |
| `c64/` | Commodore 64 | VICE x64 | d64, t64, prg, crt |
| `vic20/` | Commodore VIC-20 | VICE xvic | prg, d64, crt |
| `plus4/` | Commodore Plus/4 | VICE xplus4 | prg, d64, tap |
| `pet/` | Commodore PET | VICE xpet | prg, d64 |
| `cbm2/` | Commodore CBM-II | VICE xcbm2 | prg, d64 |
| `zxspectrum/` | ZX Spectrum | Fuse | tzx, tap, z80 |
| `zx81/` | ZX81 | 81 | p, tzx |
| `amstradcpc/` | Amstrad CPC | Caprice32, CrocoDS | dsk, cdt (Caprice32 only) |
| `msx/` | MSX / MSX2 | blueMSX, fMSX | rom, dsk |
| `atari800/` | Atari 8-bit | Atari800 | atr, xex, car |
| `dos/` | DOS | DOSBox-SVN | one folder per game; load its .exe |
| `thomson/` | Thomson TO8 / MO5 | theodore | fd, k7, m7 |
| `pc88/` | NEC PC-88 | QUASI88 | d88 |
| `pc98/` | NEC PC-98 | Neko Project II Kai | hdi, fdi, d98 |
| `x1/` | Sharp X1 | x1 | dx1, 2d, d88 |
| `bk/` | Elektronika BK | bk | bin |
| `palm/` | Palm OS | Mu | prc, pdb |
| `ti83/` | TI-83 | Numero | 8xp |

### Game engines (ports)

| Folder | System | Cores | Files |
| --- | --- | --- | --- |
| `ports/doom/` | Doom | PrBoom | wad |
| `ports/quake/` | Quake | TyrQuake | id1/pak0.pak; load the pak |
| `ports/quake2/` | Quake II | vitaQuake 2 | baseq2/pak0.pak; load the pak |
| `ports/wolf3d/` | Wolfenstein 3D | ECWolf | one folder per game with ecwolf.pk3; load a .wl1 or .wl6 |
| `ports/cavestory/` | Cave Story | NXEngine | the game folder; load Doukutsu.exe |
| `ports/xrick/` | Rick Dangerous | XRick | data.zip |
| `ports/cannonball/` | OutRun | Cannonball | [outrun.game and extracted Revision B files](#bios-and-game-data) |

[Supported systems and cores](cores.md) gives each core’s test result.

## Copying from a Mac

If you see duplicate games starting with `._`, select the entry without that
prefix. To remove the extra metadata files before ejecting the drive, replace
`MY USB` below with your volume name. Check the path first and keep the quotes.

```sh
dot_clean -m "/Volumes/MY USB/ROMS"
```
