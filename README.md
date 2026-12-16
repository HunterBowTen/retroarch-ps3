# retroarch-ps3

Unofficial PlayStation 3 builds of [RetroArch](https://github.com/libretro/RetroArch), made with
[PS3DK](https://github.com/FirebirdTA01/PS3DK). This is not a libretro release. libretro publishes no PS3 builds,
so this repository builds upstream RetroArch for the PS3 and releases the result.

## Status

Nothing is released yet. `scripts/build.sh --all` builds RetroArch at the pinned commit and a core for 51 of the 59
systems in `cores.txt`, 14 of them with an alternate. Only the 2048 build has run, in the RPCS3 emulator; nothing
has been tested on a real PS3.

## How it works

This repository holds no RetroArch or core source code. A build fetches every source at a pinned commit, applies
the patches in `patches/`, builds, and packages.

| Path | What it holds |
|---|---|
| `versions.env` | the pinned RetroArch, PS3DK and core-info commits, and the package IDs |
| `cores.txt` | the systems, each with its cores in order of preference, and each core's repository and pinned commit |
| `patches/` | changes upstream has not merged yet: `retroarch/`, and `cores/<repository>/` for the cores |
| `scripts/build.sh` | the build: fetch, patch, build, package |
| `tools/` | `sprxlinker-opd-fill`, which points the `.opd` entries PS3DK leaves at address 0 at a trap instruction |

On the PS3 each core is its own executable: RetroArch linked with that one core.

### Building

It needs PS3DK installed, GNU Make 4, git and Python 3. It has been run on macOS only.

```sh
PS3DEV=~/.ps3dk/v0.36.0-fixes/ps3dev scripts/build.sh            # the 2048 smoke test
PS3DEV=~/.ps3dk/v0.36.0-fixes/ps3dev scripts/build.sh nes snes   # chosen systems
PS3DEV=~/.ps3dk/v0.36.0-fixes/ps3dev scripts/build.sh --all      # every system but smoke-test
```

Sources go to `build/src`, logs to `build/logs`. The PKG and `results.tsv`, which says what each core did, go to
`dist/`. A second run reuses the sources and RetroArch's objects while the pins and patches stay the same. A core
whose library holds objects built for the host, not the PS3, counts as failed.

### Cores and fallbacks

For each system, `cores.txt` lists the newest well-maintained core first, then older ones. A core is tried in
order of preference through these checks: it builds, its size leaves enough memory, it boots, it runs at full speed
on a PS3, and it passes a hand-played check. `scripts/build.sh` runs the first check only; the others are still
done by hand. The first core that passes becomes the system's default. The next one that passes ships too, as an
alternate for games the default runs too slowly. A system with no passing core is left out of that release.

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
