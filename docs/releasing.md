# Releasing RetroRSX

Releases are built on GitHub by the [release workflow](../.github/workflows/release.yml),
from the pins in [versions.env](../versions.env) and [cores.txt](../cores.txt).
Nothing from a local build goes into a release.

## Steps

1. Set `VERSION` in [versions.env](../versions.env), for example `0.1.1`. Use
   `MAJOR.MINOR.PATCH` with `MINOR` and `PATCH` below 10. The PS3 shows it as
   `APP_VER` (`0.1.1` becomes `00.11`).
2. Write the release notes in `changelog/<VERSION>.md`. The workflow stops
   without them. Update the version in the docs too. `python3 scripts/check-docs.py`
   finds the package names that still need it.
3. Commit on a branch, open a pull request and merge it into `master` when CI
   passes. `master` is protected: GitHub rejects direct pushes.
4. On GitHub, open **Actions → release → Run workflow** on `master`. Leave
   **Make the draft GitHub release** ticked. Untick it to build and check only.
   The draft appears at once, empty, and gets its files at the end: don't publish it
   before the run has finished. Merging into `master` meanwhile is fine.
5. When the run finishes, open **Releases** and find the draft `v<VERSION>`.
   Download both packages and test them on a PS3 with the
   [PS3 test checklist](ps3-test-checklist.md).
6. If the checks pass, edit the draft and choose **Publish release**. Publishing
   creates the tag `v<VERSION>` on the commit the workflow built. If they fail,
   delete the draft, fix the problem and run the workflow again.

## What the workflow does

| Job | What it does |
| --- | --- |
| prepare | Reads the version, checks the release notes exist and the tag is free, runs the docs and script checks, and splits the systems into 8 groups |
| draft | Makes the draft release, still empty. Done first because GitHub refuses it once a merge has changed `.github/workflows`. Stops the run if `v<VERSION>` exists with files; replaces the empty draft of a failed run |
| toolchain | Downloads the pinned ps3toolchain release for Linux, checks its SHA-256, builds PSL1GHT at its pin and caches the result |
| cores 1–8 | Each builds the cores of one group in parallel and uploads one zip per core |
| package | Packs the full and portable packages from those zips with `PREBUILT=prebuilt scripts/build.sh --all --portable`, then tests them |
| release | Uploads into the draft both packages, every core zip, the Core Downloader's `index-extended` and `*.SELF.zip` files, the build results and `SHA256SUMS` |

The package job's tests fail the run when:

- a core that should build is missing, or the zips and packages disagree (`scripts/check-docs.py --build`);
- a package has the wrong title, title ID or version in `PARAM.SFO`, lacks the XMB art or the launcher, or has the wrong executables (`scripts/ci/check-packages.py`).

### Caches

RetroArch for the PS3 compiles as one large file on a single CPU core, which takes
about 9 minutes in every job. Each job keeps compiled RetroArch with
[ccache](https://ccache.dev/) between runs (`USE_CCACHE=1` in
[build.sh](../scripts/build.sh)), so RetroArch is only recompiled after a new
pin, patch or flag. The first run, and the first after such a change, take the
full time. Each job's summary shows the cache's hits and misses.

Built cores are kept between runs too, about 75 MB for all of them. A core is
compiled again only when its pin or make arguments in `cores.txt`, its patches or
the toolchain change; the log says `built before, unchanged` for the others.
Every core is still linked with the current RetroArch.

To build everything from scratch, delete the `cores-` caches under
**Actions → Caches** before the run.

The cache makes the menu's build date the date of the first compile, not of the
package. GitHub deletes caches unused for 7 days, so the first release after a
longer pause takes the full time.

### Logs and results

Each core group's results table is on the run's summary page. Logs are kept for
14 days as artifacts named `logs-cores-<n>` and `logs-package`. The packages are
also kept as the `retrorsx-<VERSION>` artifact, so a run with the draft
unticked still produces files to test.

## Build the release's way on a Mac

`scripts/ci/setup-toolchain.sh DIR` installs the same pinned toolchain the
workflow uses, on Linux x86-64 or an Apple Silicon Mac. Then set
`PS3DEV=DIR/ps3dev` and follow [Building RetroRSX](building.md).
