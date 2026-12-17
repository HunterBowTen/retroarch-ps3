# RetroRSX

RetroRSX is [RetroArch](https://github.com/libretro/RetroArch) for the PlayStation 3, built with
[PSL1GHT](https://github.com/ps3dev/PSL1GHT) and [ps3toolchain](https://github.com/ps3dev/ps3toolchain), the SDK
upstream builds the PS3 port with. It is not affiliated with libretro: libretro publishes no PS3 builds, so this
repository builds upstream RetroArch and its cores for the PS3 and releases the result under a name of its own.
RetroArch is a trademark of libretro.

RetroRSX installs under its own title ID, `RRSX00001`, so it sits beside the official RetroArch (`SSNE10001`)
without sharing files: its cores, settings and saves stay apart.

## Status

Nothing is released yet. `scripts/build.sh --all` builds RetroArch at the pinned commit and a core for 59 of the
60 systems in `cores.txt`, 13 of them with an alternate. Every system has been booted in the RPCS3 emulator, 23
with a test program and 8 to the menu; nothing has been tested on a real PS3 yet.

## Packages

| File | What it holds |
|---|---|
| `retrorsx-<version>-full.pkg` | RetroArch with every system's default and alternate cores (about 340 MB) |
| `retrorsx-<version>-portable.pkg` | RetroArch alone (about 4 MB): it starts in the menu, with no cores |
| `cores/<core>_libretro_psl1ght.zip` | one core, laid out like `USRDIR`: unzip it into `/dev_hdd0/game/RRSX00001/USRDIR/` |

Settings and saves go to `/dev_hdd0/home/<user>/retrorsx/`, one folder per PS3 user. Firmware (BIOS files) goes to
`/dev_hdd0/game/RRSX00001/USRDIR/system/`.

The version, such as `1.22.2-rsx.1`, is the RetroArch release it is built from and the RetroRSX build of it.

## How it works

This repository holds no RetroArch or core source code. A build fetches every source at a pinned commit, applies
the patches in `patches/`, builds, and packages.

| Path | What it holds |
|---|---|
| `versions.env` | the pinned RetroArch, toolchain, PSL1GHT and core-info versions, and the release's name, version and IDs |
| `cores.txt` | the systems, each with its cores in order of preference, and each core's repository and pinned commit |
| `patches/` | changes upstream has not merged yet: `retroarch/` and `cores/<repository>/` |
| `scripts/build.sh` | the build: fetch, patch, build, package |

On the PS3 each core is its own executable: RetroArch linked with that one core. The launcher (`EBOOT.BIN`)
starts the last core used, or the first one in `USRDIR/cores`.

### Building

It needs ps3toolchain with PSL1GHT installed (the release and commit in `versions.env`), GNU Make 4 and git. It has
been run on macOS only.

```sh
PS3DEV=~/.ps3toolchain/nightly-2026-10-11/ps3dev scripts/build.sh                    # the 2048 smoke test
PS3DEV=~/.ps3toolchain/nightly-2026-10-11/ps3dev scripts/build.sh nes snes           # chosen systems
PS3DEV=~/.ps3toolchain/nightly-2026-10-11/ps3dev scripts/build.sh --all --portable   # the release packages
```

Sources go to `build/src`, logs to `build/logs`. The packages, the core zips and `results.tsv`, which says what
each core did, go to `dist/`. A second run reuses the sources and objects while the pins, patches, identity and
toolchain stay the same. A core whose library holds objects built for the host, not the PS3, counts as failed.

### Cores and fallbacks

For each system, `cores.txt` lists the newest well-maintained core first, then older ones. A core is tried in
order of preference through these checks: it builds, its size leaves enough memory, it boots, it runs at full speed
on a PS3, and it passes a hand-played check. `scripts/build.sh` runs the first check only; the others are still
done by hand. The first core that passes becomes the system's default. The next one that passes ships too, as an
alternate for games the default runs too slowly. A system with no passing core is left out of that release.

The `smoke-test` system (2048) is built to check the toolchain and is never shipped.

## Staying close to upstream

Every change to RetroArch or a core goes upstream as a pull request. Until it is merged, it waits in `patches/`.
When the pin moves past the merged change, the file is deleted. The goal is an empty `patches/` folder.

RetroArch patches waiting to go upstream:

1. libco on the PS3 keeps each thread's TOC, for programs with more than one TOC.
2. PSL1GHT builds load the content named on the command line.
3. The launcher looks for another core when the saved one is missing.
4. The PS3 install and user folder names can be set at build time.

Core patches cover DOSBox-SVN (libco on the PS3) and PCSX-ReARMed (one `MAXPATHLEN` for PSL1GHT, and the
interpreter when the dynarec cannot start), as well as the build fixes in each core's folder.

Still to do upstream, in order:

1. Keyboard input: the two inner loops in `input/drivers/ps3_input.c` step `i` instead of `k`, and count ports
   instead of key codes.
2. Random numbers: use the PS3's hardware generator (`sysGetRandomNumber`) in `libretro-common/crypto/kdf.c`.
3. HTTPS for the PS3 build (RetroArch's built-in TLS client).
4. The core downloader for the PS3 build.
5. `-mno-sum-in-toc` in `Makefile.psl1ght`: with GCC 13, `griffin.o`'s TOC overflows without it. The build passes
   it on the make line until then.
6. The PS3 build's default core download address.

## Licenses

This repository is licensed under the GNU General Public License v3 (`LICENSE`), the same as RetroArch. Each core
keeps its own license. Some, such as FinalBurn Neo, MAME 2003-Plus, Genesis Plus GX and Snes9x, do not allow
commercial use, so releases are free.
