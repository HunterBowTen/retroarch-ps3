# USB drives and folders

## Drive format

Format USB drives for RetroRSX as **FAT32** on an **MBR** (Master Boot Record)
partition table, with one partition. The PS3 system software mounts only FAT32
USB drives, as `/dev_usb000`, `/dev_usb001` and so on. RetroRSX reads games
through those paths.

| Format | Works with RetroRSX | Notes |
| --- | --- | --- |
| FAT32, MBR | Yes | Recommended. No file can be larger than 4 GB, which no RetroRSX game reaches. |
| NTFS | No | Only some homebrew (webMAN MOD, multiMAN) reads it, for PS3 disc images. RetroRSX and the XMB can’t see the drive. |
| exFAT | No | The PS3 doesn’t support it. |
| GPT partition table | No | Use MBR. The PS3 also mounts only the first partition. |

- **macOS:** Disk Utility → *Erase*, format *MS-DOS (FAT)*, scheme *Master Boot Record*.
- **Windows:** the built-in tools won’t format a drive over 32 GB as FAT32; use a
  third-party FAT32 formatter.

Formatting erases the drive.

The drive can also hold PS3, PS2, PSP and PS1 disc images for webMAN MOD
(`PS3ISO`, `PS2ISO`, `PSPISO`, `PSXISO`). PS3 images over 4 GB must be split into
parts (`.iso.0`, `.iso.1`, ...).

## Folder layout

RetroRSX can open games from any folder. This layout keeps each system in its own
folder under `ROMS` at the root of the drive:

```
/dev_usb000/
├── ROMS/
│   ├── nes/
│   ├── snes/
│   ├── gba/
│   ├── megadrive/
│   ├── psx/
│   │   └── Game Name/
│   │       ├── Game Name.cue
│   │       └── Game Name.bin
│   ├── arcade/
│   ├── dos/
│   │   └── Game Name/
│   │       └── GAME.EXE
│   ├── ...
│   └── ports/
│       ├── doom/
│       ├── quake/
│       │   └── id1/pak0.pak
│       └── quake2/
│           └── baseq2/pak0.pak
├── PS3ISO/      (webMAN MOD, optional)
└── PSXISO/      (webMAN MOD, optional)
```

To play, choose *Load Core* and the system’s core, then *Load Content* and the
game under `/dev_usb000/ROMS/<folder>/`. A drive in another USB port may be
`/dev_usb001` or higher.

Keep each multi-file game (CD images, DOS games, Quake) in its own subfolder.
Single-file games can sit directly in the system folder. Zipped games work for most
cores; arcade games must stay zipped.

Firmware (BIOS) files don’t go on the USB drive. Put them in
`/dev_hdd0/game/RRSX00001/USRDIR/system/`.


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
| `atarijaguar/` | Atari Jaguar | Virtual Jaguar | j64, jag |
| `intellivision/` | Intellivision | FreeIntv | int, rom, bin |
| `odyssey2/` | Odyssey² / Videopac | O2EM | bin |
| `vectrex/` | Vectrex | vecx | vec, bin |
| `channelf/` | Fairchild Channel F | FreeChaF | chf, bin |
| `uzebox/` | Uzebox | uzem | uze |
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
| `c64/` | Commodore 64 | VICE x64sc, VICE x64 | d64, t64, prg, crt |
| `vic20/` | Commodore VIC-20 | VICE xvic | prg, d64, crt |
| `c128/` | Commodore 128 | VICE x128 | d64, d81, prg |
| `plus4/` | Commodore Plus/4 | VICE xplus4 | prg, d64, tap |
| `pet/` | Commodore PET | VICE xpet | prg, d64 |
| `cbm2/` | Commodore CBM-II | VICE xcbm2 | prg, d64 |
| `zxspectrum/` | ZX Spectrum | Fuse | tzx, tap, z80 |
| `zx81/` | ZX81 | 81 | p, tzx |
| `amstradcpc/` | Amstrad CPC | Caprice32, CrocoDS | dsk, cdt |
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
| `ports/cannonball/` | OutRun | Cannonball | the OutRun arcade ROM files; load any of them |

[Supported systems and cores](cores.md) gives each core’s test result.

## Copying from a Mac

macOS leaves hidden `._` files next to every file it copies to a FAT32 drive.
RetroRSX lists them as games. Remove them before you eject the drive:

```sh
dot_clean -m /Volumes/<drive name>/ROMS
```
