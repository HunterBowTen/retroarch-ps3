# Building RetroRSX

The tested host is an Apple Silicon Mac. The commands use Bash or zsh,
Xcode Command Line Tools and Homebrew. Other hosts are unverified. If you
already have the pinned toolchain with PSL1GHT, [skip to the build](#commands).

## Set up a Mac

A local full build occupied about 9.7 GiB under `build/` and 1 GiB under
`dist/` including previous packages. Allow additional space for the SDK, source
downloads and temporary files. Use a path without spaces.

1. Install Command Line Tools with `xcode-select --install` if needed. Install
   [Homebrew](https://brew.sh/) if you don’t already have it. Open a new terminal.
2. Install host tools and clone the repository. If you already have a checkout,
   change into its root instead of cloning again.

   ```sh
   brew install make libelf gmp openssl@3 pkgconf
   git clone https://github.com/HunterBowTen/retroarch-ps3.git
   cd retroarch-ps3
   command -v git zip unzip curl perl shasum gmake
   ```

3. From the repository root, run the block below in a fresh SDK directory.
   It reads [the pins](../versions.env), downloads the
   [arm64 archive](https://github.com/ps3dev/ps3toolchain/releases/tag/nightly-2026-10-11)
   and checks its SHA-256 before extracting. It stops if the SDK directory
   already exists. Keep an existing installation or choose a different `T`.

   ```sh
   (
     set -e
     . ./versions.env
     T="$HOME/.ps3toolchain/$PS3TOOLCHAIN_RELEASE"
     mkdir -p "$HOME/.ps3toolchain"
     mkdir "$T"
     cd "$T"
     file=ps3dev-macos-ARM64.tar.gz
     curl -fL "https://github.com/ps3dev/ps3toolchain/releases/download/$PS3TOOLCHAIN_RELEASE/$file" -o "$file"
     printf '%s  %s\n' "$PS3TOOLCHAIN_SHA256" "$file" | shasum -a 256 -c -
     tar -xzf "$file"
     git clone "$PSL1GHT_REPO" PSL1GHT
     cd PSL1GHT
     git checkout --detach "$PSL1GHT_COMMIT"
     git cherry-pick -n $PSL1GHT_PICKS
     export PS3DEV="$T/ps3dev" PSL1GHT="$T/ps3dev"
     export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin:$(brew --prefix make)/libexec/gnubin:$PATH"
     gmake install-ctrl
     gmake -j4
     gmake install
     ppu-gcc --version
     command -v pkg sfo
   )
   ```

Expect GCC 13.2.0 and both tools under `ps3dev/bin`. A checksum error means
the archive differs from the pin. Check the release name and download again
before continuing. The SDK build follows [PSL1GHT](https://github.com/ps3dev/PSL1GHT).

## Commands

Run from the repository root. Set `PS3DEV` to your toolchain installation:

```sh
export PS3DEV="$HOME/.ps3toolchain/nightly-2026-10-11/ps3dev"
```

Build the 2048 smoke test to check the toolchain:

```sh
scripts/build.sh
```

Most of a build's time is compiling RetroArch, which the build cuts into 8 parts
compiled side by side (`scripts/split-griffin.py`). On the test Mac (10 cores,
5 jobs) the portable package took 2 minutes 36 seconds from scratch, about a minute
after a change to one RetroArch file, and 18 seconds when RetroArch's code had not
changed. The last two need [ccache](https://ccache.dev/) (`brew install ccache`).
Check `build/logs/link-2048.log` for progress. A full build takes longer.

Look for `dist/retrorsx-0.5.0-smoke-test.pkg` and an `ok` row for
2048 in `dist/results.tsv`. This package shares the application ID with full
and portable. Use a separate test installation if you plan to run it.

Build selected systems using their names from [cores.txt](../cores.txt):

```sh
scripts/build.sh nes snes
```

Build all systems and also produce the package without emulation cores:

```sh
scripts/build.sh --all --portable
```

The stock PSL1GHT packer stops at 1,024 entries. For larger packages, `scripts/pack.py` builds
a local copy with room for 4,096 entries from the pinned PSL1GHT sources, downloading the three
files if needed. It checks the package listing against the staging directory before replacing the output.

The full build also needs `rsync`. It runs `scripts/gamecube-player.sh` to build HarissaCube separately
with PSL1GHT and package its source in `USRDIR/gamecube/source.zip`. The player is excluded from the
Core Downloader and portable package. The older private experiment that links RetroArch and HarissaCube
together must stay out of releases.

Use `scripts/build.sh --portable` to build only the package without emulation cores.
The build compiles RetroArch through ccache whenever it is installed, as the
[release workflow](releasing.md#caches) does; `USE_CCACHE=0` turns it off.
After a change to RetroArch, only the parts holding changed files recompile. A local build
also reuses its compiled RetroArch and cores while their pins and patches stay the same.
Run `scripts/build.sh --help` for options. `JOBS` sets parallel compilation (default:
half the CPU cores), for example `JOBS=4 scripts/build.sh nes`. `GRIFFIN_PARTS=1`
compiles RetroArch as one file, as before.

## Output

**Back up any ZIPs you want to keep.** A build that selects systems, including
the smoke test, replaces `dist/cores/` and `dist/results.tsv`. A portable-only
build leaves them alone. Existing PKGs with the same name get replaced.


| Path | Contents |
| --- | --- |
| `build/src/` | Downloaded sources, the cores' with local patches applied |
| `build/logs/` | Fetch, compile, link, and packaging logs |
| `dist/` | Generated PKG files |
| `dist/cores/` | Individual core ZIP files |
| `dist/updater/` | The Core Downloader's files, which the release workflow puts on the downloads site: `index-extended` and one `<core>_libretro_psl1ght.SELF.zip` per core (written by `scripts/updater-files.py` with full) |
| `dist/results.tsv` | Each core’s build result and selected role for the latest build with systems |

Sources and objects are reused while their pinned inputs, patches, build identity,
and toolchain stay the same. Libraries containing objects compiled for the host
instead of the PS3 are rejected.

## Core selection and testing

[cores.txt](../cores.txt) lists candidate cores for each system in preference order.
The build script tries them in that order:

1. The first core that builds and links becomes the default.
2. The next core that builds and links becomes the alternate.
3. Remaining candidates are skipped. A system with no successful core is omitted.

A core can serve more than one system. For 0.5.0, the full build
selects 42 defaults and 7 alternates. Genesis Plus GX and PicoDrive each
appear twice, leaving 47 distinct executables. To check a new full build,
run these commands before building a smaller selection:

```sh
awk -F '\t' '$4 == "ok" { print $3 }' dist/results.tsv | sort -u | wc -l
find build/stage/USRDIR/cores -name '*.SELF' | wc -l
```

The counts should agree. A successful build only confirms that a core linked.
See the [hardware results](cores.md) and [manual checks](ps3-test-checklist.md)
for speed, audio and saves.

The `smoke-test` system (2048) checks the toolchain. It is excluded from `--all`
release packages.

## Verify or troubleshoot

Every push to a pull request runs these checks on GitHub by itself (the
[ci workflow](../.github/workflows/ci.yml)): the docs and scripts, the NTFS and exFAT
drive tests, and the smoke-test build. Releases are built by hand (see [releasing](releasing.md)).

Run `python3 scripts/check-docs.py` from a checkout with Python 3.9 or later.

After a change to the NTFS and exFAT code in `src/usb-drives/`, run `scripts/usb-drives-test.sh`. It runs
that code on disk images instead of USB drives, in about 20 seconds: on Linux directly, on a Mac in Docker.
It fetches libntfs_ext and FatFs itself the first time (`scripts/fetch-usb-drives.sh`), and applies the
patches in `patches/libntfs_ext/` to libntfs_ext; a changed patch fetches and builds it again. See
[the drive tests](internal/usb-drives.md#synthetic-drive-tests).
After a change to the PS3 Net Server code in `src/net-share/`, run `scripts/net-share-test.sh`: it runs that
code in Docker against a fake server and the real ps3netsrv. See [its tests](internal/net-share.md#tests-on-a-computer).
After `scripts/build.sh --all --portable`, add `--build` to compare the staged
files, ZIPs and [BIOS reference](bios.md). Use `--write-bios` only when you
want to regenerate the firmware table. Review the diff before committing.

| Failure | First check |
| --- | --- |
| `no ppu-gcc` or missing `ppu_rules` | Check `PS3DEV` points at the extracted `ps3dev` directory and that SDK installation finished. |
| GNU Make too old | Run `gmake --version`. The script prefers `gmake` when available. |
| Missing core | Look up its result in `dist/results.tsv` and read the matching `build/logs/` file. One failed candidate can leave a usable alternate. |
| Link failure | Read `build/logs/link-<core>.log`. Keep the PS3 flags from the build script. |
| Package failure | Check `build/logs/pkg.log` and the available disk space. |

For a clean rebuild, stop all builds and move `build/` and `dist/` to separate
backup locations outside the checkout. Run the full command again. This
downloads the pinned sources again. Never edit files in `build/src/`: the build script
replaces a source folder when its inputs change. To edit RetroArch, see below; save an edit to a core as a patch.

## Change RetroArch

Our changes are on the `retrorsx` branch of [HunterBowTen/RetroArch](https://github.com/HunterBowTen/RetroArch).
Sending a change as a pull request? Follow [CONTRIBUTING.md](../CONTRIBUTING.md); the steps below are the maintainer's.

1. In a clone of it, edit on `retrorsx` or on a branch made from it.
2. Build with your clone, uncommitted changes and new files included, and test:

   ```sh
   scripts/build.sh --retroarch ../RetroArch nes
   ```

   The package is named `-local`. The clone is only read.
3. Commit there and push. Start the title with the area: `rsx:`, `ps3:`, `menu:`, `net:`, `defaults:` or `build:`.
4. Put the new commit's full ID in `RETROARCH_COMMIT` in `versions.env`. Until then, builds don't contain the change.
5. When a release is out, tag the commit it used `retrorsx-<version>` in the fork, and never move or delete that tag.
   Don't use `v<version>`: RetroArch has a workflow for such tags.

To keep changes from conflicting, put new code in our own `retrorsx/` folder (list each file in
`retrorsx/retrorsx.mk`) and add only short calls to RetroArch's files, never rewrite commits that are pushed to `retrorsx`, and never reformat RetroArch's code.

## Repository layout

This repository contains build scripts and core patches. RetroArch and core sources are
fetched at pinned commits during the build.

| Path | Purpose |
| --- | --- |
| [versions.env](../versions.env) | RetroArch, toolchain, PSL1GHT, core-info, libntfs_ext and FatFs pins; package name, version, and IDs |
| [cores.txt](../cores.txt) | Systems, core preference order, source repositories, pinned commits, and build arguments |
| [patches/cores/](../patches/cores/) | Local core patches, grouped by source repository |
| [scripts/build.sh](../scripts/build.sh) | Fetch, patch, compile, link, and package |
| [src/external-emulators/](../src/external-emulators/) | Launchers for emulators that are PS3 applications of their own ([how they work](internal/external-emulators.md)); none ships in this release |
| [src/n64-core/](../src/n64-core/) | The libretro side of the Nintendo 64 core; the engine is Salsa64's, fetched at the commit in cores.txt. Its compiled shaders are in [third_party/rsxkit-shaders](../third_party/rsxkit-shaders/) |
| [src/net-share/](../src/net-share/) | RetroRSX's own code for a PS3 Net Server share ([status](internal/net-share.md)), linked into every core |
| [src/usb-drives/](../src/usb-drives/) | RetroRSX's own code for NTFS and exFAT USB drives, built with libntfs_ext and FatFs (pinned in versions.env) |
| [patches/libntfs_ext/](../patches/libntfs_ext/) | Our fixes to libntfs_ext, applied when it is fetched |

On the PS3, each core is a separate executable linked with RetroArch. The launcher
(`EBOOT.BIN`) starts the last core used, falling back to the first executable in
`USRDIR/cores/` if the saved core is missing or failed to start.
