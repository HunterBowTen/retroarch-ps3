# USB drives and folders

[Drive format](#drive-format) · [Folder layout](#folder-layout) · [File selection](#which-file-to-open) ·
[Consoles](#consoles-and-handhelds) · [Arcade](#arcade) · [Computers](#computers) · [Ports](#game-engines-ports) ·
[multiMAN](#launching-from-multiman)

## Drive format

A USB drive with **one FAT32 partition** and an **MBR** (Master Boot Record)
partition table works best: the PS3 reads it itself. RetroRSX also reads
[NTFS and exFAT drives](#ntfs-and-exfat-drives). If your drive already works, skip to
the [folder layout](#folder-layout).

**Back up the drive first. Formatting erases its contents.**

- On macOS, open Disk Utility, choose **View → Show All Devices**, select the
  external USB device and choose **Erase**. Set the format to **MS-DOS (FAT)**
  and the scheme to **Master Boot Record**.
- On Windows, choose **FAT32**. If the formatter only offers NTFS or exFAT,
  use a FAT32 formatter that supports the size of your drive.

On FAT32 each file must be smaller than 4 GiB.

### NTFS and exFAT drives

RetroRSX reads NTFS and exFAT drives itself, **read-only**: you can keep games on
a drive you also use with a computer, and files can be larger than 4 GiB.

- In *Load Content*, each NTFS partition appears below the `/dev_usb` entries as
  `/ntfs0a:/`: USB port 0, first partition. The second partition is `/ntfs0b:/`, and a drive
  in the next port is `/ntfs1a:/`. An exFAT drive appears as `/exfat0:/`.
- MBR and GPT drives both work. On a drive with NTFS partitions, other partitions
  (exFAT ones included) are not read.
- Nothing is written to these drives. Saves, save states and screenshots stay on
  the PS3's internal drive.
- Only the first 2 TiB of a drive can be read (at the usual 512-byte sectors). An
  NTFS partition larger than that is not shown at all. On a larger exFAT drive, a
  game stored past that point fails to load.
- A Windows drive left hibernated by Fast Startup can still be read.
- A damaged entry on an NTFS drive (one left by a copy that was cut short, or with a name no path can spell)
  is left out of its folder's list; the rest of the folder shows. The log has a line starting
  `NTFS: skipped an entry` for it.
- You can plug a drive in, or pull it out and put it back, while RetroRSX runs: its games start
  from your lists, *Refresh Playlist* works, and the drive appears the next time you open
  *Load Content*. A new system list for it needs a restart. A game that is running when its
  drive is pulled out stops reading: close it and start it again.
- Moved the drive to another port, or reformatted it from FAT32 with the same folders? Restart
  RetroRSX: your lists, history and favorites follow the drive to its new path.
- `ROMS/<system>/` folders on these drives get [system lists](online.md#systems-in-the-menu)
  in the menu, as on a FAT32 drive.
- Install the RetroRSX package itself from a FAT32 drive, because the PS3's installer can't read
  NTFS or exFAT.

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
`/dev_usb001` or higher. On an [NTFS or exFAT drive](#ntfs-and-exfat-drives), the game is under
`/ntfs0a:/ROMS/<folder>/` or `/exfat0:/ROMS/<folder>/`.

With these folder names, each system with a folder also gets its own list in the
menu, with box art: see [systems in the menu](online.md#systems-in-the-menu).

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
  Choose **Load Core → Mr.Boom (Bomberman) → Start Core**.

### BIOS and game data

RetroRSX can [download missing BIOS files from its menu](bios.md#download-missing-files-from-the-menu).
See the [BIOS reference](bios.md) for exact filenames and required or optional
flags for every core. The default PS3 folder is `/dev_hdd0/game/RRSX00001/USRDIR/system/`.
Keep ordinary games on USB.

**OutRun (Cannonball)** needs the original Revision B game files. On a computer,
extract the support archive described in the [Cannonball guide](https://docs.libretro.com/library/cannonball/)
and copy its contents to `ROMS/ports/cannonball/`. Place your extracted Revision B
files beside `CannonBall.game`, checking names against `roms needed.txt`.
Open `CannonBall.game`. This build lacks an in-app downloader. The PS3 test
reached the missing-ROM message only.

The tables below list common file types. A listed format doesn’t guarantee that
a particular game has been tested. See the [PS3 results](cores.md) for coverage.

### Consoles and handhelds

| Folder | System | Cores | Files |
| --- | --- | --- | --- |
| `psx/` | PlayStation | PCSX-ReARMed | cue + bin, chd, pbp |
| `n64/` | Nintendo 64 | Salsa64 ([what works](nintendo-64.md)) | z64, n64, v64 |
| `gamecube/` | GameCube (FAT32 or internal drive only) | [HarissaCube player](playing-games.md#gamecube), full package | iso, gcm, ciso |
| `dreamcast/` | Dreamcast | NotDC ([set-up](playing-games.md#dreamcast)) | gdi, cue + bin, cdi, chd |
| `snes/` | SNES / Super Famicom | Snes9x, Snes9x 2010 | sfc, smc |
| `nes/` | NES / Famicom | Nestopia, FCEUmm | nes, fds |
| `megadrive/` | Mega Drive / Genesis | Genesis Plus GX, PicoDrive | md, bin, gen, smd |
| `gba/` | Game Boy Advance | mGBA, gpSP | gba |
| `gb/` | Game Boy / Game Boy Color | Gearboy, Gambatte | gb, gbc |
| `mastersystem/` | Master System | Genesis Plus GX | sms |
| `gamegear/` | Game Gear | Genesis Plus GX | gg |
| `segacd/` | Sega CD / Mega-CD | Genesis Plus GX | cue + bin, chd; needs the [BIOS](bios.md#common-cases) |
| `sg1000/` | SG-1000 | Genesis Plus GX | sg |
| `pcengine/` | PC Engine / TurboGrafx-16 | Beetle PCE Fast | pce, cue + bin (CD) |
| `atari2600/` | Atari 2600 | Stella 2014 | a26, bin |
| `sega32x/` | 32X | PicoDrive | 32x |
| `ngp/` | Neo Geo Pocket / Color | Beetle NeoPop | ngp, ngc |
| `neogeocd/` | Neo Geo CD | NeoCD | cue + bin, chd |
| `wonderswan/` | WonderSwan / Color | Beetle WonderSwan | ws, wsc |
| `virtualboy/` | Virtual Boy | Beetle VB | vb |
| `atarilynx/` | Atari Lynx | Handy | lnx |
| `atari7800/` | Atari 7800 | ProSystem | a78 |
| `supergrafx/` | SuperGrafx | Beetle SuperGrafx | sgx, pce |
| `intellivision/` | Intellivision | FreeIntv | int, rom, bin |
| `vectrex/` | Vectrex | vecx | vec, bin |
| `colecovision/` | ColecoVision | blueMSX | col; needs the [BIOS](bios.md#common-cases) |
| `pokemini/` | Pokémon Mini | PokeMini | min |
| `gameandwatch/` | Game & Watch | GW | mgw |

### Arcade

A **romset** is the collection of files a specific emulator version expects.
MAME and FinalBurn can require different files for the same game. Renaming a
ZIP won’t convert it. For MAME 2003-Plus start with a 0.78 set.

A **clone** is a variant, such as another region. A split set stores shared
files in the **parent** game. Keep both ZIPs together and launch the clone.
Some boards also need a BIOS ZIP. For example, a Neo Geo clone may need
three archives in one folder — the clone, its parent and `neogeo.zip`.

| Folder | System | Cores | Files |
| --- | --- | --- | --- |
| `arcade/` | Arcade | MAME 2003-Plus, MAME 2003 (0.78), MAME 2003 Midway (0.78), FB Alpha 2012 | zip (romset matching the core) |
| `neogeo/` | Neo Geo | FinalBurn Neo (neogeo subset), FB Alpha 2012 Neo Geo | zip, with neogeo.zip in the same folder |
| `cps/` | Capcom CPS-1 / CPS-2 | FinalBurn Neo (cps12 subset), FB Alpha 2012 CPS-2 | zip |

### Computers

| Folder | System | Cores | Files |
| --- | --- | --- | --- |
| `dos/` | DOS | DOSBox-SVN | one folder per game; load its .exe |
| `c64/` | Commodore 64 | VICE x64 | d64, t64, prg, crt |
| `amiga/` | Amiga | PUAE | adf, hdf, lha |
| `zxspectrum/` | ZX Spectrum | Fuse | tzx, tap, z80 |
| `msx/` | MSX / MSX2 | blueMSX | rom, dsk |
| `amstradcpc/` | Amstrad CPC | Caprice32 | dsk, cdt |
| `atari800/` | Atari 8-bit | Atari800 | atr, xex, car |

### Game engines (ports)

| Folder | System | Cores | Files |
| --- | --- | --- | --- |
| `ports/doom/` | Doom | PrBoom | wad |
| `ports/quake/` | Quake | TyrQuake | id1/pak0.pak; load the pak |
| `ports/quake2/` | Quake II | vitaQuake 2 | baseq2/pak0.pak; load the pak |
| `ports/wolf3d/` | Wolfenstein 3D | ECWolf | one folder per game with ecwolf.pk3; load a .wl1 or .wl6 |
| `ports/cavestory/` | Cave Story | NXEngine | the game folder; load Doukutsu.exe |
| `ports/cannonball/` | OutRun | Cannonball | [CannonBall.game and extracted Revision B files](#bios-and-game-data) |

[Supported systems and cores](cores.md) gives each core’s test result.

## Launching from multiMAN

multiMAN’s Retro column can start RetroRSX cores directly. multiMAN’s defaults
point at another RetroArch build, so change the core lines in
`/dev_hdd0/game/BLES80608/USRDIR/options.ini` (back the file up first):

```ini
snes_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/snes9x_libretro_psl1ght.SELF
genp_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/genesis_plus_gx_libretro_psl1ght.SELF
fceu_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/fceumm_libretro_psl1ght.SELF
vba_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/mgba_libretro_psl1ght.SELF
fba_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/fbalpha2012_libretro_psl1ght.SELF
pce_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/mednafen_pce_fast_libretro_psl1ght.SELF
wsw_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/mednafen_wswan_libretro_psl1ght.SELF
prb_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/prboom_libretro_psl1ght.SELF
```

The full package has all eight cores. The portable package has none of them
until you add them with the Core Downloader. Each line needs its core installed.
`vba_self` uses mGBA because RetroRSX has no VBA Next. gpSP
(`gpsp_libretro_psl1ght.SELF`) is the alternative.

multiMAN looks for games in its own folders: `/dev_usb00*/ROMS/<name>`,
`/dev_hdd0/ROMS/<name>` with the names `snes`, `gen`, `fceu`, `vba`, `fba`,
`pce`, `wsw` and `prb`, and the folder in each `*_roms=` line. To share one
drive with RetroRSX’s [folder layout](#folder-layout), point the `*_roms=`
lines at RetroRSX’s folders, for example:

```ini
snes_roms=/dev_usb000/ROMS/snes
genp_roms=/dev_usb000/ROMS/megadrive
fceu_roms=/dev_usb000/ROMS/nes
vba_roms=/dev_usb000/ROMS/gba
```

multiMAN shows a cover for a game when an image with the game’s file name
(`.jpg` or `.png`) is beside it or in
`/dev_hdd0/game/BLES80608/USRDIR/covers_retro/<name>/`. RetroRSX’s own box art
is separate and stays in its thumbnails folder.

When a core was started by multiMAN, quitting RetroRSX (*Quit RetroArch*)
starts multiMAN again. Quitting with the PS button goes to the XMB. If you
load another game with content from RetroRSX’s menu, the return to multiMAN
carries over to that core.

## Copying from a Mac

If you see duplicate games starting with `._`, select the entry without that
prefix. To remove the extra metadata files before ejecting the drive, replace
`MY USB` below with your volume name. Check the path first and keep the quotes.

```sh
dot_clean -m "/Volumes/MY USB/ROMS"
```
