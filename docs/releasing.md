# Releasing RetroRSX

Releases are built on GitHub by the [release workflow](../.github/workflows/release.yml),
from the pins in [versions.env](../versions.env) and [cores.txt](../cores.txt).
Nothing from a local build goes into a release.

## Steps

1. Set `VERSION` in [versions.env](../versions.env), for example `0.3.0`. Use
   `MAJOR.MINOR.PATCH` with `MAJOR` and `MINOR` below 10 and `PATCH` below 100. The PS3
   shows it as `APP_VER` (`0.3.0` becomes `03.00`).
   Raise `MINOR` and set `PATCH` to 0 for a release with new features (0.3.0, then 0.4.0); raise `PATCH` for a
   release that only fixes things (0.3.1, 0.3.2). `MAJOR` stays 0 until the owner calls a release 1.0.
   Up to 0.2.56 `PATCH` was the number of our commits on the fork's `retrorsx` branch; it no longer is. Which
   RetroArch a release was built from is `RETROARCH_COMMIT` in versions.env and the table in [patches.md](patches.md).
2. Write the release notes in `changelog/<VERSION>.md`: a short list under **Added**,
   **Fixed** and **Known issues**, without pictures. The workflow stops without them. Update the version in the docs too. `python3 scripts/check-docs.py`
   finds the package names that still need it.
3. Commit on a branch, open a pull request and merge it into `master` when CI
   passes. `master` is protected: GitHub rejects direct pushes.
4. To test on a PS3 first: on GitHub, open **Actions → release → Run workflow** on
   `master` and untick **Publish the release**. Download the `retrorsx-<VERSION>`
   artifact from the finished run and follow the
   [PS3 test checklist](ps3-test-checklist.md).
5. Run the workflow on `master` with **Publish the release** ticked, as it is by
   default. When the run finishes, the release is public, marked as the latest, and
   the tag `v<VERSION>` is on the commit the workflow built.
6. Post the version on PSX-Place by hand: the site blocks scripts, so the workflow can't. On the
   [RetroRSX resource](https://www.psx-place.com/resources/retrorsx.1961/), open **Post an update**, tick
   **Release a new version**, enter the version and the full package, and paste the release notes as the
   update message. Then use **Edit** below the overview if its text names the old version or lacks a new feature.

There are no drafts: the last job makes the release, already public. Don't merge changes to
`.github/workflows` while a run builds: GitHub then refuses the release (HTTP 403) and
the run has to start again.

A release holds only the two packages. The repository needs **Settings → Pages →
Source: GitHub Actions**, set once. The site has the files the menu downloads and
[the landing page](#the-landing-page).

## What the workflow does

| Job | What it does |
| --- | --- |
| prepare | Reads the version, checks the release notes exist and the tag is free, runs the docs and script checks, and splits the systems into 8 groups |
| toolchain | Downloads the pinned ps3toolchain release for Linux, checks its SHA-256, builds PSL1GHT at its pin and caches the result |
| cores 1–8 | Each builds the cores of one group in parallel and uploads one zip per core |
| package | Packs the full and portable packages from those zips with `PREBUILT=prebuilt scripts/build.sh --all --portable`, then tests them |
| downloads | Puts the files the menu downloads (cores, languages, icons, bezels) on [GitHub Pages](https://pages.github.com/) with `scripts/ci/downloads-site.sh`, under `v<VERSION>/`, and checks that the site serves them. The two versions before stay available, and so does the landing page |
| release | Makes the public release with the full and portable packages, checks that both are there, and marks it as the latest. Then it starts the pages workflow, which puts the new version on [the landing page](#the-landing-page) |

The package job's tests fail the run when:

- a core that should build is missing, or the zips and packages disagree (`scripts/check-docs.py --build`);
- a package has the wrong title, title ID, version or category in `PARAM.SFO`, lacks the XMB art or the launcher, or has the wrong executables (`scripts/ci/check-packages.py`).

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
also kept as the `retrorsx-<VERSION>` artifact, so a run with
publishing unticked still produces files to test.

## Build the release's way on a Mac

`scripts/ci/setup-toolchain.sh DIR` installs the same pinned toolchain the
workflow uses, on Linux x86-64 or an Apple Silicon Mac. Then set
`PS3DEV=DIR/ps3dev` and follow [Building RetroRSX](building.md).

## The landing page

<https://hunterbowten.github.io/retroarch-ps3/> is what players find from a forum or a search: what RetroRSX
is, a download button for each package of the latest release (with its size and SHA-256), that release's notes,
screenshots, and the README's **Play your first game** and **Guides**. The first paragraph of the release notes
is shown as what is new, so it has to say that in a sentence; the menu shows the same line to players of older versions.

[scripts/site.py](../scripts/site.py) writes the page from the template in [site/](../site/). Its texts, pictures
and the video are constants at the top of the script. To add the video, set `VIDEO_ID` there, fill in the lines
below it and save the poster as `site/video-poster.jpg` (1280×720). The video takes the place of the
screenshot at the top of the page and plays there from YouTube after a click.

```sh
python3 -I scripts/site.py                       # an offline preview in build/site, from the answers saved in tests/site
python3 -m http.server -d build/site             # then open http://localhost:8000
scripts/site-test.sh                             # the tests
```

The page lives on the same GitHub Pages site as the files the menu downloads, and a deploy replaces the whole
site. So every deploy carries both:

- The [pages workflow](../.github/workflows/pages.yml) runs when `README.md`, `site/`, the screenshots, the icon or
  the page's scripts change on `master`, after every release, and by hand (**Actions → pages → Run workflow**).
  It copies every version's downloads from the live site with `scripts/ci/downloads-site.sh --mirror`, checks each
  file against the site's own SHA-256 list, adds the page with `scripts/ci/landing-page.sh` and deploys.
  It stops when the copy lacks the downloads of the latest release.
- The release workflow's downloads job adds the page too, still with the release before; the pages workflow
  replaces it a few minutes after the release is public.

The page is written in 19 languages, the ones PKG Manager has: English at the root and each other language in
its own folder (`/de/`, `/pt-br/`…), with a menu of them at the top of the page and a list in the footer.
`site/lang.js` sends a first-time visitor of the English page to their browser's language when the page has it,
and stops once they choose a language in the menu or the footer; pages in the other languages never redirect.
`LANGUAGES` in `scripts/site.py` names them. A language is two files in [site/i18n/](../site/i18n/):
`<folder>.json`, the page's texts in the shape
`english_texts()` gives, and `<folder>.html`, the README's **Play your first game** (without its notes) and
**Guides** as HTML. RetroRSX's menu names stay in English in every language, as the menu shows them.

```sh
python3 -I scripts/site.py --check               # each language: complete, and translated from this README?
```

- After a change to a text at the top of `scripts/site.py`, translate it in every `<folder>.json`: the tests
  fail when a language lacks a text, a `{name}` or a tag, or does not state the number of cores.
- After a change to those two README sections, translate it in every `<folder>.html` and put the new `source`
  mark that `--check` prints into its first line. Until then the page shows those sections in English in the
  other languages, and says so in the build's output: an old translation may be wrong, English is not.
- The release notes are shown in English in every language.

For search engines, the page carries a `sitemap.xml` that pairs every language with the others (`hreflang`),
Google Search Console's file and a description of the app and of the video in schema.org's terms. After a
deploy the pages workflow sends the addresses of every language's page to
[IndexNow](https://www.indexnow.org/), which tells Bing, Yandex, Naver and Seznam at once; `site/indexnow-key.txt`
is the key they read back from the site, and it is public. A `robots.txt` here would do nothing: crawlers read
it only at the root of `hunterbowten.github.io`.

Both workflows share one concurrency group, so a deploy never copies the downloads while another replaces them.
GitHub keeps one waiting run per group: don't push a change to the page while a release run is waiting to start,
or GitHub cancels the one that waited.
