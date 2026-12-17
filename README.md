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
[supported systems](#supported-systems-and-cores) for each core’s result, and
[core selection and testing](#core-selection-and-testing) for how cores are chosen.

## Supported systems and cores

The full package includes all of these. The names are the ones in RetroRSX’s
*Load Core* list. Where a system has two cores, the first is the default and the
second is the alternate.

RPCS3 result:
- **Runs:** a free test game or program played.
- **Boots:** the system’s own start screen (BASIC, BIOS logo) with no game.
- **Needs BIOS:** the core started and asks for firmware we can’t ship. Put it in
  `/dev_hdd0/game/RRSX00001/USRDIR/system/`.
- **Menu:** the core loads, but no free test game was available to try.

### Consoles and handhelds

| System | Cores | RPCS3 result |
| --- | --- | --- |
| NES / Famicom | Nestopia, FCEUmm | Runs |
| SNES / Super Famicom | Snes9x, Snes9x 2010 | Runs |
| Game Boy / Game Boy Color | Gearboy, Gambatte | Runs |
| Game Boy Advance | mGBA, gpSP | Runs |
| Virtual Boy | Beetle VB | Runs |
| Pokémon Mini | PokeMini | Runs |
| Game & Watch | GW | Menu |
| Mega Drive / Genesis | Genesis Plus GX, PicoDrive | Runs |
| Master System / Game Gear | Genesis Plus GX, Gearsystem | Runs |
| 32X | PicoDrive | Not tested separately |
| PlayStation | PCSX-ReARMed | Runs |
| PC Engine / TurboGrafx-16 | Beetle PCE Fast | Runs |
| SuperGrafx | Beetle SuperGrafx | Runs |
| Neo Geo Pocket / Color | Beetle NeoPop | Runs |
| Neo Geo CD | NeoCD | Needs BIOS |
| WonderSwan / Color | Beetle WonderSwan | Runs |
| Atari 2600 | Stella 2014 | Runs |
| Atari 7800 | ProSystem | Menu |
| Atari Lynx | Handy, Beetle Lynx | Needs BIOS |
| Atari Jaguar | Virtual Jaguar | Boots |
| Intellivision | FreeIntv | Needs BIOS |
| Odyssey² | O2EM | Needs BIOS |
| Vectrex | vecx | Runs |
| Fairchild Channel F | FreeChaF | Needs BIOS |
| Uzebox | uzem | Runs |

### Arcade

| System | Cores | RPCS3 result |
| --- | --- | --- |
| Arcade (MAME 0.78 era) | MAME 2003-Plus, MAME 2003 (0.78) | Runs (MAME 2003-Plus) |
| Midway arcade | MAME 2003 Midway (0.78) | Menu |
| Arcade (FB Alpha) | FB Alpha 2012 | Menu |
| Capcom CPS-1 / CPS-2 | FinalBurn Neo (cps12 subset), FB Alpha 2012 CPS-2 | Menu |
| Neo Geo | FinalBurn Neo (neogeo subset), FB Alpha 2012 Neo Geo | Needs BIOS |
| OutRun | Cannonball | Menu (needs the OutRun ROMs) |

### Computers

| System | Cores | RPCS3 result |
| --- | --- | --- |
| Amiga | PUAE | Boots (built-in AROS) |
| Commodore 64 | VICE x64sc, VICE x64 | Boots |
| Commodore VIC-20 | VICE xvic | Boots |
| Commodore 128 | VICE x128 | Boots |
| Commodore Plus/4 | VICE xplus4 | Boots |
| Commodore PET | VICE xpet | Boots |
| Commodore CBM-II | VICE xcbm2 | Boots |
| ZX Spectrum | Fuse | Boots |
| ZX81 | 81 | Menu |
| Amstrad CPC | Caprice32, CrocoDS | Boots |
| MSX / MSX2 | blueMSX, fMSX | Boots (free C-BIOS) |
| Atari 8-bit | Atari800 | Boots (built-in AltirraOS) |
| DOS | DOSBox-SVN | Runs |
| Thomson TO8 / MO5 | theodore | Boots |
| NEC PC-88 | QUASI88 | Needs BIOS |
| NEC PC-98 | Neko Project II Kai | Needs BIOS |
| Sharp X1 | x1 | Needs BIOS |
| Elektronika BK | bk | Needs BIOS |
| Palm OS | Mu | Needs BIOS |
| TI-83 | Numero | Needs BIOS |

### Game engines

| Game | Core | RPCS3 result |
| --- | --- | --- |
| Doom | PrBoom | Runs |
| Quake | TyrQuake | Runs |
| Quake II | vitaQuake 2 | Runs |
| Wolfenstein 3D | ECWolf | Runs |
| Cave Story | NXEngine | Runs |
| Rick Dangerous | XRick | Runs |
| Mr.Boom | Mr.Boom | Runs (built in) |
| LowRes NX | lowresnx | Runs |

Not included: Nintendo DS, whose core doesn’t build yet. PSP, PS2 and other later
systems are too heavy for RetroArch on the PS3.

## USB drives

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

On macOS, use Disk Utility’s *MS-DOS (FAT)* format with the *Master Boot Record*
scheme. On Windows, built-in tools won’t format a drive over 32 GB as FAT32; use
a third-party FAT32 formatter. Formatting erases the drive.

Put games in any folder, for example `/ROMS/<system>/`, and open them with
*Load Content*. A drive in a different USB port may get a different number, such as
`/dev_usb001` instead of `/dev_usb000`.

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

## Build

Builds have been run on macOS only.

### Requirements

- ps3toolchain with PSL1GHT installed, matching the release and commit in
  [versions.env](versions.env).
- GNU Make 4 or newer (`gmake` or `make`).
- Git and `zip`.
- Internet access to fetch the pinned sources.

### Commands

Run from the repository root. Set `PS3DEV` to your toolchain installation:

```sh
export PS3DEV="$HOME/.ps3toolchain/nightly-2026-10-11/ps3dev"
```

Build the 2048 smoke test to check the toolchain:

```sh
scripts/build.sh
```

Build selected systems using their names from [cores.txt](cores.txt):

```sh
scripts/build.sh nes snes
```

Build all systems and also produce the package without emulation cores:

```sh
scripts/build.sh --all --portable
```

Use `scripts/build.sh --portable` to build only the package without emulation cores.
Run `scripts/build.sh --help` for options. Set `JOBS` to limit parallel compilation,
for example `JOBS=4 scripts/build.sh nes`.

### Output

| Path | Contents |
| --- | --- |
| `build/src/` | Downloaded sources with local patches applied |
| `build/logs/` | Fetch, compile, link, and packaging logs |
| `dist/` | Generated PKG files |
| `dist/cores/` | Individual core ZIP files |
| `dist/results.tsv` | Each core’s build result and selected role for the latest build with systems |

Sources and objects are reused while their pinned inputs, patches, build identity,
and toolchain stay the same. Libraries containing objects compiled for the host
instead of the PS3 are rejected.

### Core selection and testing

[cores.txt](cores.txt) lists candidate cores for each system in preference order.
The build script tries them in that order:

1. The first core that builds and links becomes the default.
2. The next core that builds and links becomes the alternate.
3. Remaining candidates are skipped. A system with no successful core is omitted.

These roles reflect build results. Before release, each selected core still needs
manual checks for memory use, booting, full-speed gameplay, and hands-on play on a
real PS3. An alternate may perform better for games that run slowly on the default.

The `smoke-test` system (2048) checks the toolchain. It is excluded from `--all`
release packages.

## Repository layout

This repository contains build scripts and patches. RetroArch and core sources are
fetched at pinned commits during the build.

| Path | Purpose |
| --- | --- |
| [versions.env](versions.env) | RetroArch, toolchain, PSL1GHT, and core-info pins; package name, version, and IDs |
| [cores.txt](cores.txt) | Systems, core preference order, source repositories, pinned commits, and build arguments |
| [patches/retroarch/](patches/retroarch/) | Local RetroArch patches |
| [patches/cores/](patches/cores/) | Local core patches, grouped by source repository |
| [scripts/build.sh](scripts/build.sh) | Fetch, patch, compile, link, and package |

On the PS3, each core is a separate executable linked with RetroArch. The launcher
(`EBOOT.BIN`) starts the last core used, falling back to the first executable in
`USRDIR/cores/` if the saved core is missing or failed to start.

## Upstream work

The goal is to submit each RetroArch and core change upstream, then remove its
local patch once the pinned commit includes the fix.

### Local patches

RetroArch patches awaiting submission:

- Preserve each libco thread’s TOC (Table of Contents register) for programs that
  use multiple TOCs.
- Load command-line content in PSL1GHT builds.
- Fall back to another core when the saved core is missing.
- Allow PS3 install and user folder names to be set at build time.

RetroRSX-only RetroArch patch, not for upstream: the missing-firmware prompt is off
by default, because in RPCS3 its OK button doesn’t resume the load. Cores without
their firmware show their own message instead.

Core patches:
- DOSBox-SVN: libco fix.
- PCSX-ReARMed: PSL1GHT `MAXPATHLEN` fix, and interpreter fallback when the dynarec
  can’t start.
- ECWolf: big-endian build flag.
- vitaQuake 2: shrink each memory hunk to what it uses, so the game doesn’t run out
  of memory.
- blueMSX: fall back to the free C-BIOS when the MSX system ROM is missing. Its info
  file marks that ROM optional.
- Build fixes in [each core’s patch folder](patches/cores/).

[system-files.txt](system-files.txt) lists the free system files the package
includes for each core, such as blueMSX’s database and C-BIOS machines.

### Planned fixes, in priority order

1. **Keyboard input:** fix the two inner loops in `input/drivers/ps3_input.c`,
   which increment `i` instead of `k` and count ports instead of key codes.
2. **Random numbers:** use the PS3 hardware generator (`sysGetRandomNumber`) in
   `libretro-common/crypto/kdf.c`.
3. **HTTPS:** enable RetroArch’s built-in TLS client for the PS3 build.
4. **Core downloader:** enable it for the PS3 build.
5. **GCC 13 build flag:** add `-mno-sum-in-toc` to `Makefile.psl1ght` to avoid
   `griffin.o` TOC overflow. The build script currently passes it to Make.
6. **Download URL:** set the PS3 build’s default core download address.

## Credits and licenses

RetroRSX is an independent build of RetroArch and its cores. It is not affiliated
with libretro. RetroArch is a trademark of libretro.

This repository uses the [GNU General Public License v3](LICENSE). Each core keeps
its own license; consult the core’s source for its terms. Some cores restrict
commercial use. Releases are free.
