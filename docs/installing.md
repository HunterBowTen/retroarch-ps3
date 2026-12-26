# Install RetroRSX, cores, BIOS files and games

Four things make a working set-up: the RetroRSX package, a core for each system,
that system's BIOS when it needs one, and your games in the right folders.

You need a PS3 that installs homebrew packages (CFW; expected to work on HEN, not yet tested).

## 1. RetroRSX

| Package | Size | Choose it when |
| --- | --- | --- |
| `retrorsx-0.2.56-full.pkg` | ~250 MB | You want all 46 cores at once. Works offline, except bezels, box art and the online features. |
| `retrorsx-0.2.56-portable.pkg` | ~10 MB | You want the menu alone and will add cores yourself. |

1. Copy the package to the root of a [FAT32 USB drive](usb-drives.md#drive-format). The PS3's
   installer reads only FAT32. Your games can also be on an
   [NTFS or exFAT drive](usb-drives.md#ntfs-and-exfat-drives).
2. On the XMB, open **Game → Package Manager → Install Package Files → Standard**
   and select it.
3. Launch **RetroRSX** from the XMB's **Game** column. To check the install, choose **Load Core → Mr.Boom
   (Bomberman)**, then **Start Core** (full package).

Updating an older install? [Back up your saves first](updating.md#back-up-first).
Coming from RetroArch PSX CE? [Your saves carry over](updating.md#saves-from-retroarch-psx-ce).

## 2. Cores

A core is the emulator for one system. The full package already has every core.
For the portable package, add the ones you want:

- **From the menu (PS3 online):** **Main Menu → Online Updater → Core Downloader**,
  then pick a core. [Details](online.md#core-downloader).
- **No internet on the PS3:** install the full package. If you
  [build RetroRSX yourself](building.md), you can also
  [add single cores by hand](updating.md#add-a-core-to-portable).

A core only works with the RetroRSX version it was built for. Which core plays
which system, and how fast: [systems and cores](cores.md).

Cores live in `/dev_hdd0/game/RRSX00001/USRDIR/cores/`.

## 3. BIOS files

Most cartridge systems need none. Some systems need a BIOS (Intellivision,
Game Boy Advance with gpSP, Amiga, Neo Geo), and some play better with one
(PlayStation, PC Engine CD, Famicom Disk System).

- **From the menu (PS3 online):** **Main Menu → Online Updater → Core System Files
  Downloader** lists the files you lack. Pick one, or **Download All Missing Files**.
- **By hand:** copy your own file to `/dev_hdd0/game/RRSX00001/USRDIR/system/`,
  keeping the exact name and any subfolder.

Add a BIOS before you play that system: a save state made without it may not load
once it's there. File names per core, and what's required or optional:
[BIOS and system files](bios.md).

## 4. Games

Put your games in one folder per system under `ROMS` at the root of the USB drive. On an
[NTFS or exFAT drive](usb-drives.md#ntfs-and-exfat-drives), the root is `/ntfs0a:/` or
`/exfat0:/` instead of `/dev_usb000/`:

```
/dev_usb000/
└── ROMS/
    ├── nes/
    ├── snes/
    ├── gb/
    ├── gba/
    ├── megadrive/
    ├── psx/
    │   └── Game Name/
    │       ├── Game Name.cue
    │       └── Game Name.bin
    ├── arcade/
    └── ports/
        └── doom/
```

| Kind | Folders | What to copy |
| --- | --- | --- |
| Cartridge consoles and handhelds | `nes/`, `snes/`, `gb/`, `gba/`, `megadrive/`, `mastersystem/`, `gamegear/`, `pcengine/` and others | The game file (`.nes`, `.sfc`, `.gba`, …); ZIP and 7z also work |
| CD systems | `psx/`, `segacd/`, `pcengine/`, `neogeocd/` | A `.cue` with all its `.bin` tracks in one folder, or one `.chd` |
| Arcade | `arcade/`, `neogeo/`, `cps/` | The ZIP as it is, from the romset the core expects; Neo Geo needs `neogeo.zip` beside it |
| Computers | `amiga/`, `c64/`, `zxspectrum/`, `amstradcpc/`, `msx/`, `atari800/`, `dos/` | Disk or tape images; for DOS, one folder per game |
| Game engines | `ports/doom/`, `ports/quake/`, `ports/quake2/`, `ports/wolf3d/`, `ports/cavestory/` | The game's data files |

The full list, with every folder name and file type:
[USB drives and folders](usb-drives.md#folder-layout).

Then show the games in the menu:

1. Open **Settings → Playlists → Manage Playlists → Refresh All Playlists**.
2. Each system with a folder now has its own list, with box art. After you copy more games
   for a system, choose **Refresh Playlist** at the top of its list.
   [How the lists work](online.md#systems-in-the-menu).

Or start any file directly: **Load Core**, pick the core, then **Load Content**
and the game.

Games can also sit on the internal drive in `/dev_hdd0/ROMS/`.

## Where everything ends up

Replace `<user>` with the PS3 user's folder, for example `00000001`.

| Data | Location on the PS3 |
| --- | --- |
| Cores | `/dev_hdd0/game/RRSX00001/USRDIR/cores/` |
| BIOS files | `/dev_hdd0/game/RRSX00001/USRDIR/system/` |
| Games | `/dev_usb000/ROMS/` (`/ntfs0a:/ROMS/` or `/exfat0:/ROMS/` on NTFS and exFAT) or `/dev_hdd0/ROMS/` |
| Settings | `/dev_hdd0/home/<user>/retrorsx/retroarch.cfg` |
| Saves and save states | `/dev_hdd0/home/<user>/retrorsx/savefiles/` and `savestates/` |

Something not working? See [troubleshooting](troubleshooting.md).
