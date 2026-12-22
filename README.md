# RetroRSX

[![Downloads][img_downloads]][app_downloads] [![Release][img_latest]][app_latest] [![License][img_license]][app_license]

RetroRSX is RetroArch for the PlayStation 3, tuned on a real console: 43 cores, the Ozone menu with
multilingual support, a CRT filter and bezels, netplay, and cores and BIOS files you download from the menu.

It is a fork of [RetroArch](https://github.com/libretro/RetroArch), based on its development branch at
commit [`677d663`](https://github.com/libretro/RetroArch/commit/677d663b1c7cf982018f75ad91edba1102614a90)
of 16 December 2026, with our [PS3 patches](docs/patches.md) on top.

- **PlayStation games at full speed:** Tekken 3 runs at 60 FPS.
- **A modern menu:** Ozone, with systems, box art and 36 languages. Prefer the PS3's own style? Switch to
  XMB from the Quick Menu, without leaving your game.
- **Measured on a real PS3:** 34 system and core pairs ran on the console, with frame rates recorded.
- **No computer needed after install:** cores and BIOS files download from the menu.

**[Download RetroRSX 0.1.0][pkg]** · [Release notes][app_latest] · [Features](docs/features.md) ·
[Install guide](docs/installing.md) · [Configure](docs/configuring.md) · [Supported systems](docs/cores.md) ·
[Troubleshooting](docs/troubleshooting.md)

![The RetroRSX menu: Ozone](docs/screenshots/menu-ozone.png)

It installs beside the official RetroArch under its own title ID (`RRSX00001`), with separate cores,
settings and saves. The package includes a game, Mr.Boom, so you can play before you copy anything.

> **0.1.0 is not published yet.** Until it is, the download links don't work:
> [build the packages](docs/building.md) instead.

## What RetroRSX adds

**Speed**

- **PlayStation at full speed.** We fixed the dynamic recompiler for the PS3's CPU: the 240p Test Suite
  went from about 20 FPS to 59.9, and Tekken 3 from 30 to 60.
- **Ozone menu.** RetroArch's modern menu, with the systems in a sidebar, and Cross
  confirms as on the PS3's own menu. Ozone runs at about 30 FPS on a PS3 for now; the PS3-style XMB menu
  runs near 60. To switch, open **Quick Menu → Menu** in a game, or **Settings → Drivers → Menu**, and pick
  `xmb` (or `ozone` to come back). It changes at once and the game stays open. Ozone's colour themes (Basic Black by default, Nord, Dracula, Purple Rain and
  more) are under **Settings → User Interface → Appearance → Color Theme**.

**Picture**

- **CRT filter.** Scanlines or a CRT mask, drawn by the PS3's graphics chip. Switch it in the Quick Menu,
  per core or per game.
- **Bezels.** Console artwork fills the black bars beside a 4:3 game, one design per system. Off until
  you turn it on; downloaded (3.2 MB, once) the first time you do.

**Your games**

- **NTFS and exFAT USB drives, not only FAT32.** Play straight from the drive you use with your PC,
  with files over 4 GB. RetroRSX only reads these drives and never writes to them. NTFS is tested on a PS3;
  exFAT only on disk images so far. [How it works](docs/usb-drives.md#ntfs-and-exfat-drives).
- **A library, not a file browser.** Put games in `ROMS/<system>/` on a USB drive and each system appears
  in the menu, with box art and title screens downloaded as you browse.
- **Resume where you left off.** 17 console and handheld cores save when you close a game and load when
  you start it again.
- **Rewind.** Made a mistake? Hold a button and play it backwards. Turn it on per core and bind a button.
- **Cloud Sync.** Keep saves and save states on your own WebDAV server, so the same game continues on
  another device.

**Set-up without a PC**

- **Core Downloader.** Install the 10 MB portable package and add only the cores you want, from the menu.
- **BIOS Downloader.** The menu lists the [BIOS files](docs/bios.md#download-missing-files-from-the-menu)
  your cores are missing and fetches one or all of them.
- **Multilingual support.** The menu comes in 36 languages: pick one and RetroRSX downloads it.

**Online and extras**

- **Netplay.** Host or join from the menu, PS3 to PS3. All players need the same cores (the same RetroRSX
  version) and the same game file. Tested between a PS3 and
  the RPCS3 emulator with a NES game. [How to play together](docs/online.md#play-together-netplay).
- **RetroAchievements**, with Hardcore mode. Log in from the menu, over HTTPS, and earn achievements as you
  play. Unlocking one is not yet confirmed on a real PS3. [Set-up and which cores to use](docs/online.md#retroachievements).
- **Cheats.** Download libretro's cheat collection from the menu.
- **Run-Ahead** for less input lag on light cores, and optional **menu sounds**.
- **Back to multiMAN** when you quit a game started from its Retro column (experimental).

The full list with test status: [features](docs/features.md). How to turn each one on: [configure the main features](docs/configuring.md).

![A system's game list with box art and a title screen](docs/screenshots/library-box-art.png)

![The same picture with the CRT filter off, with scanlines and with the CRT mask](docs/screenshots/crt-filter.png)

*CRT Filter: Off, Scanlines, CRT. Captured in RPCS3 at 720p.*

![Spacegulls framed by NES artwork, drawn with the CRT filter](docs/screenshots/bezel-nes-crt.png)

*A bezel and the CRT filter around an NES game. Captured in RPCS3 at 720p.*

## Systems and cores

43 cores, picked and tuned for what a PS3 can run. [Every core with its measured speed](docs/cores.md).

| | Systems |
| --- | --- |
| Consoles | PlayStation, SNES, NES, Mega Drive, Master System, PC Engine, Atari 2600, 32X, Neo Geo CD, Atari 7800, SuperGrafx, Intellivision, Vectrex |
| Handhelds | Game Boy Advance, Game Boy Color, Game Boy, Game Gear, Neo Geo Pocket, WonderSwan, Virtual Boy, Atari Lynx |
| Arcade | MAME 2003-Plus, Neo Geo, CPS-1 and CPS-2, FB Alpha 2012, Midway |
| Computers | DOS, Commodore 64, Amiga, ZX Spectrum, MSX, Amstrad CPC, Atari 8-bit |
| Game engines | Doom, Quake, Quake II, Wolfenstein 3D, Cave Story, OutRun, Mr.Boom |

| Mr.Boom | NES · Spacegulls, CRT filter | PlayStation · 240p Test Suite | Quake II demo |
| --- | --- | --- | --- |
| ![Mr.Boom player selection](docs/screenshots/mrboom.png) | ![Spacegulls on the NES core with the CRT filter](docs/screenshots/nes-fceumm-crt.png) | ![PlayStation test patterns](docs/screenshots/psx-pcsx.png) | ![Quake II demo on PS3](docs/screenshots/quake2-vitaquake2.png) |

*Captured on a PS3 with Cobra CFW.*

## Play your first game

You need a PS3 that installs homebrew packages (CFW, or HEN enabled first).

1. Copy [`retrorsx-0.1.0-full.pkg`][pkg] to the root of a [FAT32 USB drive](docs/usb-drives.md#drive-format).
2. On the XMB, open **Game → Package Manager → Install Package Files → Standard** and select the package.
3. Launch **RetroRSX**, choose **Load Core → Mr.Boom (Bomberman)**, then **Start Core**.
4. Press **L3 + R3** together for the Quick Menu: **Resume**, save states or **Close Content**.

For your own games, copy them to `ROMS/<system>/` on the drive, for example `ROMS/nes/Example.nes`, and
choose **Settings → Playlists → Manage Playlists → Refresh All Playlists**. The
[USB guide](docs/usb-drives.md#folder-layout) lists the folder and file types for each system. Some cores
need [BIOS files](docs/bios.md): **Online Updater → Core System Files Downloader** fetches the missing ones.

| Package | Use it for |
| --- | --- |
| [`retrorsx-0.1.0-full.pkg`][pkg] (~250 MB) | All 43 cores. Works offline, except bezels, box art and the online features. |
| [`retrorsx-0.1.0-portable.pkg`][pkg_portable] (~10 MB) | The menu alone. Add cores with the [Core Downloader](docs/online.md#core-downloader). |

Updating? [Back up your saves](docs/updating.md#back-up-first) first.

## Tested on a real PS3

Based on RetroArch's development branch at commit
[`677d663`](https://github.com/libretro/RetroArch/commit/677d663b1c7cf982018f75ad91edba1102614a90)
(16 December 2026, newer than the 1.22.2 release), with [37 patches](docs/patches.md). We plan to
send the generally useful ones upstream; the rest are RetroRSX's own defaults and workarounds. Built with the open-source PSL1GHT SDK.

We ran each core on a PS3 with firmware 4.93 and Cobra 8.5 and measured its frame rate. Of 45 system
and core combinations, 34 ran on the console:

| Result | What the test showed |
| --- | --- |
| 27 content tests | Games, demos and test programs ran near full speed in short samples. |
| 1 slower game | Quake II ran at 53–60 FPS, depending on the scene. |
| 6 startup screens | The computers' own start screens ran near full speed; no game was tried. |
| 1 stopped for missing files | Cannonball asked for OutRun ROMs. |
| 10 untested | Waiting for a suitable test game or firmware. |

Bezels, rewind, Run-Ahead and menu languages ran on the console too. The Core Downloader and Cloud Sync
have only been tried in the RPCS3 emulator. Where each feature was checked: [features](docs/features.md).

## Where files live

Replace `<user>` with the PS3 user's folder, for example `00000001`.

| Data | Location on the PS3 |
| --- | --- |
| Games | `/dev_usb000/ROMS/<system>/` on a USB drive (`/ntfs0a:/ROMS/` or `/exfat0:/ROMS/` on [NTFS and exFAT](docs/usb-drives.md#ntfs-and-exfat-drives)), or `/dev_hdd0/ROMS/<system>/` ([folder names](docs/usb-drives.md#folder-layout)) |
| Settings | `/dev_hdd0/home/<user>/retrorsx/retroarch.cfg` |
| In-game saves | `/dev_hdd0/home/<user>/retrorsx/savefiles/` |
| Save states | `/dev_hdd0/home/<user>/retrorsx/savestates/` |
| Cores | `/dev_hdd0/game/RRSX00001/USRDIR/cores/` |
| Firmware / BIOS | `/dev_hdd0/game/RRSX00001/USRDIR/system/` |

## Documentation

**User guides**

| Guide | What's inside |
| --- | --- |
| [Features](docs/features.md) | Everything RetroRSX can do, and whether it was checked on a real PS3 |
| [Install RetroRSX, cores, BIOS files and games](docs/installing.md) | The four steps to a working set-up, with the folder structure |
| [Configure the main features](docs/configuring.md) | Short recipes: CRT filter, bezels, rewind, language, netplay and more |
| [Playing games](docs/playing-games.md) | Starting a game, controller shortcuts, choosing a core, saving |
| [Systems and cores](docs/cores.md) | Every core with its measured speed on a PS3 |
| [USB drives and folders](docs/usb-drives.md) | Drive format (FAT32, NTFS, exFAT), every folder name and file type, arcade romsets |
| [BIOS and system files](docs/bios.md) | Downloading or copying BIOS files; the file list per core |
| [Online features and extras](docs/online.md) | Each feature in detail: downloads, library, netplay, picture, saving |
| [Updating, backing up and removing](docs/updating.md) | Keeping saves safe, adding a core by hand, uninstalling |
| [Troubleshooting](docs/troubleshooting.md) | Install problems, games that won't start, slow games, missing saves |

**For builders**

| Guide | What's inside |
| --- | --- |
| [Build RetroRSX](docs/building.md) | Toolchain, build script, packages |
| [Patches and upstream work](docs/patches.md) | Each patch on top of RetroArch and its upstream status |
| [PS3 test checklist](docs/ps3-test-checklist.md) | What to check on a console before a release |
| [Releasing](docs/releasing.md) | Version numbers and the release workflow |

## Credits

- [RetroArch](https://github.com/libretro/RetroArch) and the libretro cores, by their authors.
- [PSL1GHT](https://github.com/ps3dev/PSL1GHT) and [ps3toolchain](https://github.com/ps3dev/ps3toolchain):
  the open-source PS3 SDK and toolchain.
- Menu icons and fonts from [retroarch-assets](https://github.com/libretro/retroarch-assets) (Ozone and the
  XMB Monochrome theme, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/); M+ and Inter UI fonts). The packages include its
  licence in `USRDIR/assets/COPYING`.
- Bezels from [overlay-borders](https://github.com/libretro/overlay-borders) (the "NyNy77 1080 Bezel" set,
  MIT), downloaded on first use; the download includes its licence in `overlays/bezels/LICENSE`.
- Box art from [libretro-thumbnails](https://github.com/libretro-thumbnails).
- NTFS drives through Estwald's [libntfs_ext](https://github.com/Estwald/libntfs_ext) (GPL v2 or later; the
  copy in [ManaGunZ](https://github.com/Zarh/ManaGunZ)), exFAT drives through ChaN's
  [FatFs](https://elm-chan.org/fsw/ff/) (BSD-style licence).

## License

RetroRSX is free software under the [GNU GPL v3][app_license]. Each core keeps its own licence, and some
restrict commercial use. RetroRSX is an independent build, not affiliated with libretro or Sony
Interactive Entertainment. RetroArch is a trademark of libretro.

[pkg]: https://github.com/HunterBowTen/retroarch-ps3/releases/latest/download/retrorsx-0.1.0-full.pkg
[pkg_portable]: https://github.com/HunterBowTen/retroarch-ps3/releases/latest/download/retrorsx-0.1.0-portable.pkg
[app_downloads]: https://github.com/HunterBowTen/retroarch-ps3/releases
[app_latest]: https://github.com/HunterBowTen/retroarch-ps3/releases/latest
[app_license]: LICENSE
[img_downloads]: https://img.shields.io/github/downloads/HunterBowTen/retroarch-ps3/total.svg?maxAge=3600
[img_latest]: https://img.shields.io/github/release/HunterBowTen/retroarch-ps3.svg?maxAge=3600
[img_license]: https://img.shields.io/github/license/HunterBowTen/retroarch-ps3.svg?maxAge=2592000
