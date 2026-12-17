# RetroRSX

[RetroArch](https://github.com/libretro/RetroArch) for the PlayStation 3, built with
[PSL1GHT](https://github.com/ps3dev/PSL1GHT) and
[ps3toolchain](https://github.com/ps3dev/ps3toolchain).

RetroRSX uses its own title ID, `RRSX00001`. It can sit beside RetroArch
(`SSNE10001`), with separate cores, settings, and saves.

**No public release yet.** [Build the packages](docs/building.md#commands) or use a
local build. You need a PS3 set up to install homebrew packages (CFW or HEN).
The hardware results below come from Cobra CFW. HEN still needs testing.

## Play your first game

1. Choose `dist/retrorsx-1.22.2-rsx.1-full.pkg`. Copy it to the root of a
   [FAT32 USB drive](docs/usb-drives.md#drive-format). Back up the drive before
   formatting it. You can reuse an existing compatible drive.
2. Plug the drive into the PS3. In the XMB’s **Game** column, open **Package Manager**
   and look for **Install Package Files → Standard**. Menu names vary by firmware. Select the full package.
3. Launch **RetroRSX**. Choose **Load Core → Mr.Boom (Bomberman)**.
   Wait a few seconds for RetroRSX to restart, then choose **Start Core**.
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
[BIOS files](docs/usb-drives.md#bios-and-game-data).

## What ran on a real PS3

Tested on **17 December 2026** with PS3 firmware **4.93**, Cobra **8.5** and
RetroRSX **1.22.2-rsx.1**. Of 68 system and core combinations in the
[test results](docs/cores.md), **48 ran on the console**.

| Result | What the test showed |
| --- | --- |
| 42 at full speed | The game, demo or startup screen ran near its target frame rate during a 10-second sample. |
| 1 below target | Amiga (PUAE) reached 41–45 of 50 FPS on the AROS startup screen. |
| 1 booted to BASIC | PC-88 (QUASI88) reached BASIC. No game was tested. |
| 4 stopped for missing files | FreeIntv, bk and Numero requested BIOS files. Cannonball requested OutRun ROMs. |
| 20 untested | We lacked suitable test games or firmware. |

Every core booted in RPCS3, but the emulator missed problems on the console.
The hardware checks covered short runs. Sound quality, saves, save states and the
firmware prompt still need [manual checks](docs/ps3-test-checklist.md).

We removed Atari Jaguar, Uzebox, Commodore 128 and the cycle-exact C64 core
because they ran too slowly. **Commodore 64 is still available through VICE x64.**

## Packages and updates

| File in `dist/` | When to use it |
| --- | --- |
| `retrorsx-1.22.2-rsx.1-full.pkg` (~331 MB) | Start here for the complete set of cores. |
| `retrorsx-1.22.2-rsx.1-portable.pkg` (~4 MB) | Install the menu and add only the cores you want. There’s no in-app core downloader yet. |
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
| [Supported systems and cores](docs/cores.md) | Test games, measured speeds, startup screens and untested systems |
| [USB drives and folders](docs/usb-drives.md) | Drive format, the `ROMS` folder layout, and file types per system |
| [Building RetroRSX](docs/building.md) | Toolchain, build commands, output, core selection, repository layout |
| [Patches and upstream work](docs/patches.md) | Local RetroArch and core patches, and planned fixes |
| [PS3 test checklist](docs/ps3-test-checklist.md) | Steps for testing a release on a real PS3 |

## Credits and licenses

RetroRSX is an independent build of RetroArch and its cores. It is not affiliated
with libretro. RetroArch is a trademark of libretro.

This repository uses the [GNU General Public License v3](LICENSE). Each core keeps
its own license. Consult the core’s source for its terms. Some cores restrict
commercial use. Releases are free.
