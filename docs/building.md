# Building RetroRSX

Builds have been run on macOS only.

## Requirements

- ps3toolchain with PSL1GHT installed, matching the release and commit in
  [versions.env](../versions.env).
- GNU Make 4 or newer (`gmake` or `make`).
- Git, `zip` and Perl (for the FinalBurn Neo subsets).
- Internet access to fetch the pinned sources.

## Commands

Run from the repository root. Set `PS3DEV` to your toolchain installation:

```sh
export PS3DEV="$HOME/.ps3toolchain/nightly-2026-10-11/ps3dev"
```

Build the 2048 smoke test to check the toolchain:

```sh
scripts/build.sh
```

Build selected systems using their names from [cores.txt](../cores.txt):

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

## Output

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

## Core selection and testing

[cores.txt](../cores.txt) lists candidate cores for each system in preference order.
The build script tries them in that order:

1. The first core that builds and links becomes the default.
2. The next core that builds and links becomes the alternate.
3. Remaining candidates are skipped. A system with no successful core is omitted.

A core can serve more than one system. For `1.22.2-rsx.1`, the full build
selected 56 defaults and 12 alternates. Genesis Plus GX and PicoDrive each
appear twice, leaving 66 distinct executables. To check a new full build,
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

## Repository layout

This repository contains build scripts and patches. RetroArch and core sources are
fetched at pinned commits during the build.

| Path | Purpose |
| --- | --- |
| [versions.env](../versions.env) | RetroArch, toolchain, PSL1GHT, and core-info pins; package name, version, and IDs |
| [cores.txt](../cores.txt) | Systems, core preference order, source repositories, pinned commits, and build arguments |
| [patches/retroarch/](../patches/retroarch/) | Local RetroArch patches |
| [patches/cores/](../patches/cores/) | Local core patches, grouped by source repository |
| [scripts/build.sh](../scripts/build.sh) | Fetch, patch, compile, link, and package |

On the PS3, each core is a separate executable linked with RetroArch. The launcher
(`EBOOT.BIN`) starts the last core used, falling back to the first executable in
`USRDIR/cores/` if the saved core is missing or failed to start.
