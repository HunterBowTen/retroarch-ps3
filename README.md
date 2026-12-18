# RetroRSX

Play classic console, handheld, arcade and computer games on a PlayStation 3.
RetroRSX packages [RetroArch](https://github.com/libretro/RetroArch) with
**66 cores** (emulators and game engines). You can try the built-in Mr.Boom
without a game collection or load your own games from USB.

[Install](#play-your-first-game) · [Game controls](docs/playing-games.md) ·
[Supported systems](docs/cores.md) · [Troubleshooting](docs/troubleshooting.md)

| Mr.Boom | SNES · 240p Test Suite | PlayStation · 240p Test Suite | Quake II demo |
| --- | --- | --- | --- |
| ![Mr.Boom player selection](docs/screenshots/mrboom.png) | ![SNES test menu](docs/screenshots/snes-snes9x.png) | ![PlayStation test patterns](docs/screenshots/psx-pcsx.png) | ![Quake II demo on PS3](docs/screenshots/quake2-vitaquake2.png) |

Captured on a PS3 running Cobra CFW on 17 December 2026. The package includes
Mr.Boom. The other three examples use separate game or test files.

RetroRSX uses its own title ID, `RRSX00001`. It can sit beside RetroArch
(`SSNE10001`), with separate cores, settings, and saves.

RetroRSX is built on RetroArch’s development branch (`master`) as of 16 December 2026,
commit [`677d663`](https://github.com/libretro/RetroArch/commit/677d663b1c7cf982018f75ad91edba1102614a90),
not on the last official release (1.22.2, November 2025). That commit still reports
version 1.22.2. RetroRSX has version numbers of its own, starting at 0.1.0.

**No public release yet.** The GitHub source ZIP contains no installer.
[Build the packages](docs/building.md) or use an existing local build. You need a PS3 set up to install homebrew packages (CFW or HEN).
The hardware results below come from Cobra CFW. HEN still needs testing.

## Play your first game

If you use HEN, enable it first.

1. Choose `dist/retrorsx-0.1.0-full.pkg`. Copy it to the root of a
   [FAT32 USB drive](docs/usb-drives.md#drive-format). Back up the drive before
   formatting it. You can reuse an existing compatible drive.
2. Plug the drive into the PS3. In the XMB’s **Game** column, open **Package Manager**
   and look for **Install Package Files → Standard**. Menu names vary by firmware. Select the full package.
3. Launch **RetroRSX**. Choose **Load Core → Mr.Boom (Bomberman)**.
   Wait for RetroRSX to restart, then choose **Start Core**.
   The game is built in, so you can check the install without copying any games or BIOS files.
4. Press **L3 + R3** (click both sticks together) to open the **Quick Menu**.
   Choose **Resume** to keep playing or **Close Content** to switch games.

### Load a game from USB

For example, copy an NES game to `ROMS/nes/Example.nes` on the drive. Choose
**Load Core → Nintendo - NES / Famicom (Nestopia)**, then **Load Content**.
Open `/dev_usb000/ROMS/nes/` and select `Example.nes`. If the drive appears as
`/dev_usb001/` or another number, use that path instead.

The folder names are optional. See [which file to open](docs/usb-drives.md#folder-layout)
for other systems, including CD games and arcade sets. Some cores also need
[BIOS files](docs/bios.md).

### Controls at a glance

| To… | Use… |
| --- | --- |
| Confirm | Use the same button as on the XMB, usually Cross |
| Go back | Circle if Cross confirms, otherwise Cross |
| Return to the menu | L3 + R3 together |
| Resume or change games | **Quick Menu → Resume** or **Close Content** |
| Save a snapshot | **Quick Menu → Save States → Save State** where supported |

See [playing games](docs/playing-games.md) for controller remaps, second players,
save slots and choosing between cores.

## What ran on a real PS3

Tested on **17 December 2026** with PS3 firmware **4.93**, Cobra **8.5** and
RetroRSX **0.1.0** (then numbered 1.22.2-rsx.1). Of 68 system and core combinations in the
[test results](docs/cores.md), **48 ran on the console**.

| Result | What the test showed |
| --- | --- |
| 32 content tests | Games, demos and test programs ran near target during short samples. These include title screens. |
| 12 startup screens | 11 ran near target, including PC-88 BASIC. Amiga reached 41–45 of 50 FPS at the AROS screen. |
| 4 stopped for missing files | FreeIntv, bk and Numero requested BIOS files. Cannonball requested OutRun ROMs. |
| 20 untested | We lacked suitable test games or firmware. |

Every core booted in RPCS3, but the emulator missed problems on the console.
The hardware checks covered short runs. Sound quality, saves, save states and the
firmware prompt still need [manual checks](docs/ps3-test-checklist.md).

We removed Atari Jaguar, Uzebox, Commodore 128 and the cycle-exact C64 core
because they ran too slowly. **Commodore 64 is still available through VICE x64.**

## Packages and updates

Already installed? [Back up your saves](docs/updating.md#back-up-first) before updating.

| File in `dist/` | When to use it |
| --- | --- |
| `retrorsx-0.1.0-full.pkg` (~331 MB) | Start here for the complete set of cores. |
| `retrorsx-0.1.0-portable.pkg` (~4 MB) | Install the menu and add only the cores you want. There’s no in-app core downloader yet. |
| `cores/<core>_libretro_psl1ght.zip` | Add one core. Extract the ZIP and copy its folders into `/dev_hdd0/game/RRSX00001/USRDIR/`, merging them with the existing folders. |

The full build selects 56 defaults and 12 alternates from [cores.txt](cores.txt).
Genesis Plus GX and PicoDrive each serve two build targets, so the package contains
**66 distinct core executables**. See [how the counts work](docs/cores.md#how-to-read-the-results).

Installing over an older build leaves existing cores and settings in place.
Installing portable over full won’t remove any cores. If Cross and Circle still
seem reversed after updating, check `menu_swap_ok_cancel_buttons` in
`retroarch.cfg`. The new default is `false`, which follows the PS3’s confirm button.

## Where files live

Both packages use the same paths. Replace `<user>` with the PS3 user’s numeric
folder, for example `00000001`. Back up that user’s `retrorsx/` folder before
changing settings or moving saves.

| Data | Default location on the PS3 |
| --- | --- |
| Settings | `/dev_hdd0/home/<user>/retrorsx/retroarch.cfg` |
| In-game saves | `/dev_hdd0/home/<user>/retrorsx/savefiles/` |
| Save states | `/dev_hdd0/home/<user>/retrorsx/savestates/` |
| Cores | `/dev_hdd0/game/RRSX00001/USRDIR/cores/` |
| Firmware / BIOS | `/dev_hdd0/game/RRSX00001/USRDIR/system/` |

## Documentation

| Page | Contents |
| --- | --- |
| [Playing games](docs/playing-games.md) | Choose a core, map buttons, save progress and check speed |
| [BIOS reference](docs/bios.md) | Exact system file paths for all 66 cores |
| [Troubleshooting](docs/troubleshooting.md) | Missing drives, games, firmware and saves, slow games and logs |
| [Updates and backups](docs/updating.md) | Install one core, restore files or remove RetroRSX |
| [Supported systems and cores](docs/cores.md) | Test games, measured speeds, startup screens and untested systems |
| [USB drives and folders](docs/usb-drives.md) | Drive format, the `ROMS` folder layout, and file types per system |

### Testing and development

| Page | Contents |
| --- | --- |
| [Building RetroRSX](docs/building.md) | Toolchain, build commands, output, core selection, repository layout |
| [Patches and upstream work](docs/patches.md) | Local RetroArch and core patches, and planned fixes |
| [PS3 test checklist](docs/ps3-test-checklist.md) | Steps for testing a release on a real PS3 |
| [Releasing RetroRSX](docs/releasing.md) | The GitHub release workflow, its tests and publishing a release |

For the hardware setup, sample log and test scripts, see the
[December 2026 test notes](docs/internal/handover-2026-12-17.md).

## Credits and licenses

Built with [PSL1GHT](https://github.com/ps3dev/PSL1GHT) and [ps3toolchain](https://github.com/ps3dev/ps3toolchain).
RetroRSX is an independent build of RetroArch and its cores. It is not affiliated
with libretro. RetroArch is a trademark of libretro.

This repository uses the [GNU General Public License v3](LICENSE). Each core keeps
its own license. Consult the core’s source for its terms. Some cores restrict
commercial use. Releases are free.
