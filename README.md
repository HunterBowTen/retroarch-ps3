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
| Full build | 59 of the 60 systems in [cores.txt](cores.txt) have a core that builds; 13 also have an alternate |
| RPCS3 | Every system has been booted in the emulator; 23 with a test program and 8 to the menu |
| Real PS3 | Untested; compatibility and full-speed gameplay are unverified |

A successful build does not establish that a core is playable. See
[core selection and testing](#core-selection-and-testing) for how cores are chosen.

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

Core patches include DOSBox-SVN’s libco fix, PCSX-ReARMed’s PSL1GHT `MAXPATHLEN`
fix and interpreter fallback when the dynarec cannot start, and build fixes in
[each core’s patch folder](patches/cores/).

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
