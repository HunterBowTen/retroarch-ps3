# Contributing to RetroRSX

Thanks for helping. This page says where each kind of change goes, how to test it, and what a pull request
needs. Read [Where a change goes](#where-a-change-goes) first: it changed with release 0.2.56.

## What changed in 0.2.56

Up to 0.1.84, our changes to RetroArch were patch files in `patches/retroarch/`. **That folder is gone.**
The changes are now commits on the `retrorsx` branch of our RetroArch fork,
[HunterBowTen/RetroArch](https://github.com/HunterBowTen/RetroArch/commits/retrorsx), and
`RETROARCH_COMMIT` in [versions.env](versions.env) pins the commit a build uses.

Changes to the **cores** are still patch files in this repository. Nothing changed there.

If your pull request adds or edits a file in `patches/retroarch/`, see
[Move an older pull request](#move-an-older-pull-request).

## Where a change goes

| You want to change | Where | How |
| --- | --- | --- |
| RetroArch itself: menu, video, input, network, PS3 start-up | [HunterBowTen/RetroArch](https://github.com/HunterBowTen/RetroArch), branch `retrorsx` | [RetroArch changes](#retroarch-changes) |
| Which core a system uses, or a core's version | [cores.txt](cores.txt) in this repository | [Core changes](#core-changes) |
| A fix to a core's source | `patches/cores/<core repository>/` in this repository | [Core changes](#core-changes) |
| A core's name, systems or firmware list | `patches/core-info/` | A numbered patch against libretro-core-info |
| Code of our own: NTFS and exFAT drives, the Nintendo 64 core's libretro side | `src/` | Edit in place; run the tests named in [Test your change](#test-your-change) |
| Default settings, game lists, bezels, BIOS list | `defaults/`, `scripts/playlists.py`, `bezels.txt`, `bios-sources.txt` | Edit in place |
| Build, CI, test tools | `scripts/`, `.github/workflows/` | Edit in place |
| Docs and release notes | `docs/`, `README.md`, `changelog/` | Edit in place; run `python3 scripts/check-docs.py` |

A feature often needs two pull requests: one to the fork for the RetroArch code, and one here for the
docs, defaults and scripts. Link each from the other.

## RetroArch changes

1. Fork [HunterBowTen/RetroArch](https://github.com/HunterBowTen/RetroArch) on GitHub and clone your fork.
   Make a branch from `retrorsx`:

   ```sh
   git clone https://github.com/YOUR_NAME/RetroArch.git
   cd RetroArch
   git remote add retrorsx https://github.com/HunterBowTen/RetroArch.git
   git fetch retrorsx
   git checkout -b my-change retrorsx/retrorsx
   ```

2. Write the change. To keep it from conflicting with RetroArch's own updates:
   - Put new code in files of your own in the `retrorsx/` folder, and list each file in `retrorsx/retrorsx.mk`.
   - Add only short calls to RetroArch's files.
   - Don't reformat or reindent RetroArch's code.
3. Build RetroRSX with your clone and test it. Uncommitted changes and new files are included, and the clone
   is only read:

   ```sh
   scripts/build.sh --retroarch ../RetroArch nes
   ```

   The package is named `-local`. See [Building RetroRSX](docs/building.md) for the set-up.
4. Commit. Start the title with the area: `rsx:`, `ps3:`, `menu:`, `net:`, `defaults:` or `build:`.
5. Open the pull request **against `HunterBowTen/RetroArch`, branch `retrorsx`**. GitHub offers
   `libretro/RetroArch` and `master` by default: change both the base repository and the base branch.
   RetroRSX's changes are not sent to libretro.

After the merge, a maintainer puts the new commit's ID in `RETROARCH_COMMIT`. Until then no build
contains the change. Don't change `RETROARCH_COMMIT` in your own pull request here: a commit that is only
in your fork can't be pinned.

Commits on `retrorsx` are never rewritten, so base your work on its tip and rebase before you open the pull request.

## Core changes

- **Another version or another core:** edit the system's row in [cores.txt](cores.txt). Pin a full commit
  ID, never a branch. The columns are explained at the top of the file.
- **A fix to a core:** add a patch file to `patches/cores/<core repository's name>/`, numbered after the
  last one (`0003-short-name.patch`). Make it with `git diff` or `git format-patch` in a clone of the core at
  its pinned commit. Never edit `build/src/`: the build replaces it.
- **A new core** also needs a row in the tables of [docs/cores.md](docs/cores.md), its licence in
  [docs/credits.md](docs/credits.md), and a game list in `scripts/playlists.py` if it brings a new system.

Build one system with `scripts/build.sh <system>`, for example `scripts/build.sh dos`. Read
`dist/results.tsv` and `build/logs/` when a core is missing.

A core ships only if it is fast enough on a real PS3. RPCS3 shows that something works, never how fast it
is: [measure on a console](#test-your-change), or say that you couldn't.

## Test your change

Run what applies before you open the pull request. CI runs the first three by itself.

| After a change to | Run |
| --- | --- |
| Anything | `python3 scripts/check-docs.py` |
| The toolchain, `scripts/build.sh`, RetroArch | `scripts/build.sh smoke-test` |
| `src/usb-drives/` | `scripts/usb-drives-test.sh` |
| The start-up of the game lists | `scripts/playlists-test.sh` |
| The import of old saves | `scripts/import-saves-test.sh` |
| `src/external-emulators/` | `scripts/external-emulators-test.sh` |
| The Dreamcast core's flash patches (0003, 0004) | `scripts/build.sh dreamcast`, then `scripts/dreamcast-flash-test.sh` |
| The PlayStation core's patches for GNU Lightning | `scripts/build.sh psx`, then `scripts/ps1-recompiler-test.sh` |
| The shader sources of the PlayStation core's RSX renderer (patch 0020) | `scripts/build.sh psx`, then `scripts/ps1-rsx-shaders.sh`, then `scripts/build.sh psx` again |
| A core, or anything that can cost speed | The game on a PS3: FPS over at least 10 seconds, and a few minutes of play with sound |

The [PS3 test checklist](docs/ps3-test-checklist.md) lists what a release goes through.

## What a pull request needs

- **One change per pull request,** based on `master` here, or on `retrorsx` in the fork.
- **What you tested, and on what:** PS3 model, firmware, CFW or HEN, the RetroRSX version, or RPCS3. Give
  the numbers you measured, and say plainly what you did not test.
- **Docs in the same pull request:** the user's page in `docs/`, the tables in
  [docs/cores.md](docs/cores.md) for a core, and one line for [the release notes](changelog/).
  Don't change `VERSION`: the maintainer sets it for a release.
- **Licences:** code must be free to ship under the GPL v3 with RetroArch. Code that is "GPLv2 only" can't be
  released in a core. Name the source and licence of anything you bring in, and add it to
  [docs/credits.md](docs/credits.md).
- **No game files:** no ROMs, disc images or BIOS files that aren't free, in commits or in attachments.
- A new feature that costs speed or memory is **off by default**.

The maintainer merges, pins and releases. A pull request may be rebuilt in another form when it touches
code that has moved; you are credited either way.

## Move an older pull request

For a pull request opened before 0.2.56 that adds or edits `patches/retroarch/NNNN-name.patch`:

1. Set up a branch from `retrorsx` as in [RetroArch changes](#retroarch-changes), step 1.
2. Apply your patch file there. The branch already has all 42 earlier patches, so yours applies on top:

   ```sh
   git apply --3way /path/to/retroarch-ps3/patches/retroarch/0043-your-change.patch
   ```

   An edit to an existing patch (say, to `0013-…`) is no longer an edit of a patch file: make the same
   change to the code on the branch, as an ordinary commit. [docs/patches.md](docs/patches.md) links each old
   patch number to its commit.
3. Move new code into `retrorsx/` where you can, commit, and open the pull request against
   `HunterBowTen/RetroArch`, branch `retrorsx`.
4. In your pull request here, delete the files under `patches/retroarch/`, rebase on `master`, and keep the
   docs, scripts and defaults. Link the fork's pull request.

A pull request that only touches `cores.txt` and `patches/cores/` needs just a rebase on `master`.
