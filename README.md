# RetroRSX

[RetroArch](https://github.com/libretro/RetroArch) for the PlayStation 3, built with
[PSL1GHT](https://github.com/ps3dev/PSL1GHT) and
[ps3toolchain](https://github.com/ps3dev/ps3toolchain).

RetroRSX uses its own title ID, `RRSX00001`. It can sit beside RetroArch
(`SSNE10001`), with separate cores, settings, and saves.

## Status

**No release yet. No testing on a real PS3 yet.**

| Check | Current result |
| --- | --- |
| Full build | 70 cores for 59 of the 60 systems in [cores.txt](cores.txt); 13 systems also have an alternate |
| RPCS3 | All 70 cores booted with no crash: 45 run a test game or the system’s own screen, 25 stop at a BIOS or game we can’t ship |
| Real PS3 | Untested; compatibility and full-speed gameplay are unverified ([checklist](docs/ps3-test-checklist.md)) |

A successful build does not establish that a core is playable. See
[supported systems and cores](docs/cores.md) for each core’s result.

## Getting started

1. Install `retrorsx-<version>-full.pkg` on the PS3 (HEN or CFW).
2. Format a USB drive as FAT32 on an MBR partition table, and copy your games into
   the [folder layout](docs/usb-drives.md#folder-layout) (`/ROMS/<system>/`).
3. Copy any firmware (BIOS) files the cores need to
   `/dev_hdd0/game/RRSX00001/USRDIR/system/`.
4. Start RetroRSX, choose *Load Core*, then *Load Content* and the game on
   `/dev_usb000/ROMS/`.

## Packages and file locations

The build produces these files in `dist/`. Sizes are approximate.

| File | Contents |
| --- | --- |
| `retrorsx-<version>-full.pkg` | RetroArch with each system’s default and alternate cores; about 340 MB |
| `retrorsx-<version>-portable.pkg` | RetroArch with no emulation cores; opens the menu; about 4 MB |
| `cores/<core>_libretro_psl1ght.zip` | One core and its info file, when available; extract into `/dev_hdd0/game/RRSX00001/USRDIR/` |

“Portable” means the package has no emulation cores. Settings and saves still use
the PS3 user’s folder.

| Data | Location on the PS3 |
| --- | --- |
| Cores | `/dev_hdd0/game/RRSX00001/USRDIR/cores/` |
| Settings and saves | `/dev_hdd0/home/<user>/retrorsx/` (separate for each PS3 user) |
| Firmware / BIOS files | `/dev_hdd0/game/RRSX00001/USRDIR/system/` |

Versions follow `<RetroArch version>-rsx.<build>`, for example `1.22.2-rsx.1`.

## Documentation

| Page | Contents |
| --- | --- |
| [Supported systems and cores](docs/cores.md) | Every system, its cores, the game each was tested with, and its speed on a real PS3 |
| [USB drives and folders](docs/usb-drives.md) | Drive format, the `ROMS` folder layout, and file types per system |
| [Building RetroRSX](docs/building.md) | Toolchain, build commands, output, core selection, repository layout |
| [Patches and upstream work](docs/patches.md) | Local RetroArch and core patches, and planned fixes |
| [PS3 test checklist](docs/ps3-test-checklist.md) | Steps for testing a release on a real PS3 |

## Credits and licenses

RetroRSX is an independent build of RetroArch and its cores. It is not affiliated
with libretro. RetroArch is a trademark of libretro.

This repository uses the [GNU General Public License v3](LICENSE). Each core keeps
its own license; consult the core’s source for its terms. Some cores restrict
commercial use. Releases are free.
