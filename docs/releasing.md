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
3. Commit and push to `master`.
4. On GitHub, open **Actions → release → Run workflow** on `master`. Leave
   **Make the draft GitHub release** ticked. Untick it to build and check only.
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
| toolchain | Downloads the pinned ps3toolchain release for Linux, checks its SHA-256, builds PSL1GHT at its pin and caches the result |
| cores 1–8 | Each builds the cores of one group in parallel and uploads one zip per core |
| package | Packs the full and portable packages from those zips with `PREBUILT=prebuilt scripts/build.sh --all --portable`, then tests them |
| release | Makes the draft release with both packages, every core zip, the build results and `SHA256SUMS` |

The package job's tests fail the run when:

- a core that should build is missing, or the zips and packages disagree (`scripts/check-docs.py --build`);
- a package has the wrong title, title ID or version in `PARAM.SFO`, lacks the XMB art or the launcher, or has the wrong executables (`scripts/ci/check-packages.py`).

Each core group's results table is on the run's summary page. Logs are kept for
14 days as artifacts named `logs-cores-<n>` and `logs-package`. The packages are
also kept as the `retrorsx-<VERSION>` artifact, so a run with the draft
unticked still produces files to test.

## Build the release's way on a Mac

`scripts/ci/setup-toolchain.sh DIR` installs the same pinned toolchain the
workflow uses, on Linux x86-64 or an Apple Silicon Mac. Then set
`PS3DEV=DIR/ps3dev` and follow [Building RetroRSX](building.md).
