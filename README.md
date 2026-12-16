# retroarch-ps3

Unofficial PlayStation 3 builds of [RetroArch](https://github.com/libretro/RetroArch), made with
[PS3DK](https://github.com/FirebirdTA01/PS3DK). This is not a libretro release. libretro publishes no PS3 builds,
so this repository builds upstream RetroArch for the PS3 and releases the result.

## Status

Nothing is released yet. RetroArch at the pinned commit, with the patch in `patches/`, has been built with PS3DK and
the 2048 core, and it runs in the RPCS3 emulator. It has not been tested on a real PS3, and no other core has been
built yet. There is no build script yet: the next section describes how builds will work.

## How it works

This repository holds no RetroArch or core source code. A build fetches every source at a pinned commit, applies
the patches in `patches/`, builds, and packages.

| Path | What it holds |
|---|---|
| `versions.env` | the pinned RetroArch, PS3DK and core-info commits, and the package IDs |
| `cores.txt` | the systems, each with its cores in order of preference, and each core's repository and pinned commit |
| `patches/` | changes that upstream has not merged yet, one file per upstream pull request |

On the PS3 each core is its own executable: RetroArch linked with that one core.

### Cores and fallbacks

For each system, `cores.txt` lists the newest well-maintained core first, then older ones. A core is tried in
order of preference through these checks: it builds, its size leaves enough memory, it boots, it runs at full speed
on a PS3, and it passes a hand-played check. The first core that passes becomes the system's default. The next one
that passes ships too, as an alternate for games the default runs too slowly. A system with no passing core is
left out of that release.

The `smoke-test` system (2048) is built to check the toolchain and is never shipped.

### Packages

Two packages are planned. The full package holds each system's default and alternate cores. The light package
holds only RetroArch, and downloads cores from this repository's releases through RetroArch's core downloader.

## Staying close to upstream

Every change to RetroArch or a core goes upstream as a pull request. Until it is merged, it waits in `patches/` as a
file that names its pull request. When the pin moves past the merged change, the file is deleted. The goal is an
empty `patches/` folder.

Planned upstream pull requests, in order:

1. Keyboard input: the two inner loops in `input/drivers/ps3_input.c` step `i` instead of `k`, and count ports
   instead of key codes.
2. Random numbers: use the PS3's hardware generator (`sysGetRandomNumber`) in `libretro-common/crypto/kdf.c`.
3. HTTPS for the PS3 build (RetroArch's built-in TLS client).
4. The core downloader for the PS3 build.
5. PS3DK support (`patches/retroarch/0001-ps3dk-support.patch`).
6. The PS3 build's default core download address.

## Licenses

This repository is licensed under the GNU General Public License v3 (`LICENSE`), the same as RetroArch. Each core
keeps its own license. Some, such as FinalBurn Neo, MAME 2003-Plus, Genesis Plus GX and Snes9x, do not allow
commercial use, so releases are free.
