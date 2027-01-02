# RetroRSX

[![Downloads][img_downloads]][app_downloads] [![Release][img_latest]][app_latest] [![License][img_license]][app_license] [![PSX-Place][img_psxplace]][app_psxplace]

RetroRSX is a fork of [RetroArch](https://github.com/libretro/RetroArch) for the PlayStation 3:
47 cores, from the NES to the Nintendo 64 and the GameCube, set up to work from the first start.
Copy your games to a USB drive and each system gets a list of its own, with box art downloaded as you scroll.

- **GameCube and Nintendo 64** games start from RetroRSX's own game list. Nothing else to install.
- **Box art and a list per system:** browse in the Ozone menu, or switch to the PS3-style XMB menu or the light text menu, RGUI, without leaving your game.
- **DOS games on the PS3 controller,** many times faster than before. No keyboard needed.
- **Large drives and your home network:** games on NTFS and exFAT drives, files over 4 GB included, or on a computer at home.
- **The picture of an old TV:** a CRT filter, bezels for 15 systems, and a steadier picture on a real tube TV.
- **Beside the official RetroArch:** RetroRSX installs next to it and keeps its cores, settings and saves separate.

**[Download 0.5.0 (full)][pkg]** · [Release notes][app_latest] · [Supported systems](docs/cores.md) · [Features](docs/features.md) · [Screenshots](docs/features.md#screenshots) · [Video overview](https://youtu.be/LyGFEV59Muk)

https://github.com/user-attachments/assets/3355147f-7968-41a9-a5b8-5198ed78b059

![RetroRSX in the Ozone menu](docs/screenshots/menu-ozone.png)

## Play your first game

You need a PS3 that can install homebrew packages. Custom firmware (CFW) and HEN are both supported.

- **Full package** (~250 MB) includes all 47 cores and Mr.Boom.
- **[Portable package][pkg_portable]** (~10 MB) includes just the menu. [Download cores](docs/online.md#core-downloader) as you need them.

[Back up your saves](docs/updating.md#back-up-first) before updating.

1. Copy the full package to the root of a FAT32 USB drive and plug it into the PS3.
2. On the XMB, open **Game → Package Manager → Install Package Files → Standard** and select the package.
3. Launch **RetroRSX** from the XMB's **Game** column, choose **Load Core → Mr.Boom (Bomberman)**, then **Start Core**.
4. Press **L3 + R3** together to open the Quick Menu.

To add your own games, copy them to the [folder for each system](docs/usb-drives.md#folder-layout)
on the drive, for example `ROMS/nes/Example.nes`. Then select
**Settings → Playlists → Manage Playlists → Refresh All Playlists**.
Later, **Refresh Playlist** at the top of a system's list picks up new games for that system.
Some systems also need [BIOS files](docs/bios.md).

### Notes

- **Nintendo GameCube games now play on the PS3.** The full package includes a player built on the engine of [HarissaCube](https://github.com/kernel64/HarissaCube) by Mohamed Aymen.
  Put your discs in `ROMS/gamecube` on a FAT32, NTFS or exFAT drive: **Nintendo - GameCube** is the first system in the menu. A game runs outside the menu, and **L3 + R3** brings you back.
  Lighter games reach full speed; demanding ones run below it. [How to play](docs/playing-games.md#gamecube)
- **Sega Dreamcast joins as an experimental core,** built on the engine of [NotDC](https://github.com/Mayo1970/NotDC-PS3) by Mayo1970. It needs your own BIOS,
  and this version has not been played on a PS3 yet: games may be slow or not start. [Set-up](docs/playing-games.md#dreamcast)
- **Play games from a computer on your home network.** RetroRSX reads a [ps3netsrv](docs/ps3netsrv.md) share, the server webMAN MOD uses:
  set it up in **PS3 Net Server** in the main menu; the games stay on the computer, show up in **Load Content** as `/ps3net:/` and can be added to your systems' lists, marked **[ps3net]**. Read-only, no password: home network only.
  Tested over Wi-Fi with cartridge games and PlayStation disc games. [Set it up](docs/ps3netsrv.md#set-it-up)
- **DOS games now run many times faster.** The DOS core has a dynamic recompiler for the PS3's processor, written by
  [Gabarsolon](https://github.com/Gabarsolon/ps3-dosbox): about 138,000 CPU cycles per millisecond instead of 5,000. Tested with Quake, the heaviest game we tried.
  [Test results](docs/cores.md#computers) · [After updating](docs/updating.md#dos-after-updating)
- **DOS games are played with the PS3 controller. A keyboard is no longer required.** The buttons are the keys DOS games expect
  (arrows, Enter, Esc, Ctrl, Alt, Space), the right stick is the mouse, and **Select** opens a keyboard on the screen for every other key.
  [The buttons](docs/cores.md#dos-with-a-gamepad)
- Sega 32X games now run up to three times faster, at 60 FPS. Needs custom firmware with Cobra. On HEN they run at about half that speed, and RetroRSX says so on the screen.
  [Test results](docs/cores.md#consoles-and-handhelds)
- **CRT TV Picture (480i, Steadier)** makes games flicker less on a real tube TV, handheld games most of all. It draws every line of the
  game twice, so both halves of the TV's interlaced picture match. Connect the PS3 with an AV cable at 480i or 576i, then turn it on in the
  **Quick Menu**, below **CRT Filter**, or in **Settings → Video → Scaling**. It does nothing at 720p or 1080p: on a flat TV, use the [CRT filter](docs/online.md#crt-filter) instead.
  [How it works](docs/online.md#crt-tv-240p) (tested in the RPCS3 emulator only)
- **For a real 240p picture on a CRT TV, use [CRT Toolset](https://github.com/Gabarsolon/ps3-240p)** by Gabarsolon, a separate app for custom firmware 4.93. Turn 240p on
  there, then start RetroRSX and turn on **CRT TV Picture (480i, Steadier)**: RetroRSX can't switch the TV to 240p itself.
  [How to set it up](docs/online.md#crt-tv-240p)
- **Nintendo 64 games now play inside RetroRSX,** with nothing else to install. The core is built from the engine of [Salsa64](https://github.com/ricowp81/Salsa64) by ricowp81.
  Needs custom firmware with Cobra, or HEN (speed on HEN not measured yet). [What works](docs/nintendo-64.md)
- Coming from [RetroArch_PSX_CE](https://github.com/crystalct/RetroArch_PSX_CE)? Its in-game saves work out of the box: start a game
  and RetroRSX picks up your progress. Keep it installed until you have opened your games. [What carries over](docs/updating.md#saves-from-retroarch-psx-ce)

## Guides

- [Installation and file locations](docs/installing.md) · [USB drives](docs/usb-drives.md) · [PS3 Net Server](docs/ps3netsrv.md) · [Nintendo 64](docs/nintendo-64.md) · [Updates and backups](docs/updating.md)
- [Controls and saves](docs/playing-games.md) · [Settings](docs/configuring.md) · [Netplay and downloads](docs/online.md) · [Troubleshooting](docs/troubleshooting.md)
- [Contributing](CONTRIBUTING.md) · [Build from source](docs/building.md) · [PS3 patches](docs/patches.md) · [Test checklist](docs/ps3-test-checklist.md) · [Releasing](docs/releasing.md)

## License

RetroRSX is free software under the [GNU GPL v3][app_license]. Each core keeps its own licence, and some
restrict commercial use. RetroRSX is an independent build, not affiliated with libretro or Sony
Interactive Entertainment. RetroArch is a trademark of libretro. [Credits](docs/credits.md)

Brewology forum: [HunterBowTen](https://www.brewology.com/forum/memberlist.php?mode=viewprofile&u=405726)

[pkg]: https://github.com/HunterBowTen/retroarch-ps3/releases/latest/download/retrorsx-0.5.0-full.pkg
[pkg_portable]: https://github.com/HunterBowTen/retroarch-ps3/releases/latest/download/retrorsx-0.5.0-portable.pkg
[app_downloads]: https://github.com/HunterBowTen/retroarch-ps3/releases
[app_latest]: https://github.com/HunterBowTen/retroarch-ps3/releases/latest
[app_license]: LICENSE
[app_psxplace]: https://www.psx-place.com/resources/retrorsx.1961/
[img_downloads]: https://img.shields.io/github/downloads/HunterBowTen/retroarch-ps3/total.svg?maxAge=3600
[img_latest]: https://img.shields.io/github/release/HunterBowTen/retroarch-ps3.svg?maxAge=3600
[img_license]: https://img.shields.io/github/license/HunterBowTen/retroarch-ps3.svg?maxAge=2592000
[img_psxplace]: https://img.shields.io/badge/PSX--Place-RetroRSX-blue.svg
