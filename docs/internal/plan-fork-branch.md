# Plan: RetroArch changes on a fork branch

Plan of 23 December 2026. **Steps 1 to 3 are done** except for the PS3 check; step 4 has begun. The goal is to **avoid conflicts** between our
changes, and to make them easier to edit. Players see no difference.

## Results of steps 1 to 3 (23 December 2026)

- The branch holds 42 commits and ends at `2a55941`. Its fingerprint matches.
- RetroArch built from the branch is byte for byte the same as RetroArch built from the patch files, both with a core
  and without one (`retroarch_psl1ght.elf`, 0 bytes differ).
- GitHub Actions is off in the fork.
- CI on GitHub builds from the fork.
- Open: a short check on the PS3.

## In short

- Our 42 RetroArch patches become 42 commits on a branch, `retrorsx`, of
  [HunterBowTen/RetroArch](https://github.com/HunterBowTen/RetroArch). `versions.env` pins one commit of it.
- The RetroArch version stays at `677d663`. The move must not change a single source line, and
  [one command proves it](#2-prove-that-nothing-changed).
- After that, our own code moves out of RetroArch's files into files of our own. The branch ends conflicts
  among our own patches; this step prevents most conflicts with a newer RetroArch.
- The patches for cores and core info stay as files.
- Nothing is sent to RetroArch.

Best time: before the first feature of [the 0.2.0 plan](plan-0.2.0.md), as each feature adds a patch.

## Why

The 42 patches add 2,562 lines and remove 136, in 44 files. Each patch only fits on top of the ones before it, and many
change the same files:

| File | Patches that change it |
| --- | --- |
| `frontend/drivers/platform_ps3.c` | 9: 0002, 0004, 0008, 0013, 0019, 0020, 0030, 0039, 0041 |
| `config.def.h` | 8: 0009, 0010, 0012, 0014, 0016, 0019, 0023, 0041 |
| `gfx/drivers/rsx_gfx.c` | 7: 0007, 0016, 0028, 0029, 0031, 0034, 0042 |
| `menu/menu_displaylist.c` | 7: 0016, 0021, 0024, 0033, 0036, 0037, 0041 |
| `Makefile.psl1ght` | 7: 0011, 0012, 0016, 0018, 0025, 0030, 0037 |
| `frontend/drivers/platform_ps3_paths.c` | 5: 0004, 0008, 0013, 0030, 0032 |

So a change to an early patch can break later ones, and every edit means making a patch file again.

## Will there still be conflicts?

| When | Today | After the move |
| --- | --- | --- |
| Adding or fixing something on the same RetroArch version | Possible: an edited patch can break the ones after it | None on a single branch: the fix is a new commit on top |
| Two feature branches that change the same lines | Possible | Possible, resolved by Git's normal merge |
| Moving to a newer RetroArch | Possible; the build stops with "does not apply" | Possible, but Git shows the exact lines, and [step 4](#4-move-our-code-into-our-own-files) makes it rarer |

Conflicts cannot be ruled out in the last case: RetroArch may change the lines we changed. On 19 December
2026, 2 of the 24 patches we had then did not fit the newest RetroArch.

### Rules that avoid conflicts

1. **New code goes into our own files**, in a `retrorsx/` folder that RetroArch does not have. RetroArch cannot
   conflict with a file it does not have.
2. **RetroArch's files get only hooks:** a call of one or a few lines into our code.
3. **Never rewrite or reorder commits** on `retrorsx`. A fix is a new commit on top.
4. **Never reformat or tidy RetroArch's code.** Every changed line is a possible conflict.
5. **Keep feature branches short**, and merge one before starting another in the same files.
6. **Our default settings stay in one block**, not spread over `config.def.h`.

## The new structure

**Branch and tags** in the fork:

| Name | Purpose | Rule |
| --- | --- | --- |
| `master` | RetroArch's own code | Never commit to it |
| `retrorsx` | `677d663` plus our commits | Never rewritten |
| `retrorsx-<version>`, such as `retrorsx-0.2.0` | The source of a release | Never moved or deleted: the GPL asks us to offer a release's source, and old releases must still build |

Tags must not look like `v0.2.0`: RetroArch has a workflow that starts on `v*.*` tags.

**Commits.** One feature or fix each. The subject starts with its area, and the message says why:

| Area | For |
| --- | --- |
| `rsx:` | Graphics driver, menu drawing, CRT filter |
| `ps3:` | Start-up, paths, drives, launching |
| `menu:` | Lists, settings, icons |
| `net:` | HTTPS, downloads, netplay |
| `defaults:` | Default settings only |
| `build:` | Makefile, griffin, TOC |

**Old numbers.** Scripts and notes mention patches by number ("patch 0013"). Each imported commit keeps its number in a
last line, `RetroRSX-Patch: 0013`, and [patches.md](../patches.md) keeps its table with the numbers. So the
existing mentions need no edits. New commits get no number.

## Steps

### 1. Import the patches

1. In the `PS3/RetroArch` clone, create `retrorsx` at `677d663`.
2. For each patch in order: apply it and commit. 26 patches have a subject and text to use as the message. The other 16
   (0004 to 0019) have none, so their messages come from the table in patches.md.
3. Use a small script for this, so that it can be repeated if a check fails. It is not kept.

Before the first push, **turn GitHub Actions off in the fork** (Settings, Actions). At least one of RetroArch's
workflows runs on any branch, and we don't need them: our own CI builds the pinned commit.

### 2. Prove that nothing changed

`git rev-parse retrorsx^{tree}` must print:

```text
3f033623a5374fd3879d321db5cf9f9b5bbb3f39
```

This is the fingerprint of `677d663` with today's patches 0001 to 0042, computed on 23 December 2026. The same
fingerprint means that every file is identical. **If a patch is added or changed before the move, compute it again**
by applying all patches to a temporary index and running `git write-tree`.

### 3. Switch the build

| File | Change |
| --- | --- |
| `versions.env` | `RETROARCH_REPO` is the fork, `RETROARCH_COMMIT` the full commit ID. A new `RETROARCH_BASE` records `677d663` for the docs |
| `scripts/build.sh` | RetroArch is fetched with no patch folder. Cores and core info keep theirs |
| `scripts/build.sh` | New option `--retroarch DIR`: build from a local clone, **uncommitted changes included** |
| `scripts/check-docs.py` | No change: it checks the patch files that are left |
| `docs/patches.md`, `docs/online.md`, `docs/internal/usb-drives.md` | Links to patch files become links to commits |
| `docs/patches.md` | Remove the plan to submit fixes upstream and the "Upstream candidate" labels |
| `docs/building.md` | The new layout, and how to edit RetroArch |
| `patches/retroarch/` | Deleted last, once everything below passes. Git history keeps it |

`--retroarch` matters most for daily work. Without it, every test build would need a commit and a push first.
It must copy the clone's files into `build/src/`, never build inside the clone, and a release build must refuse it.

**Checks:**

- [x] The fingerprint matches
- [x] A full and a portable build pass on the Mac, and CI's smoke test passes on GitHub
- [x] `scripts/playlists-test.sh`, `scripts/check-docs.py` and `scripts/ci/check-packages.py` pass
- [ ] One short check on the PS3: start, open the menu, run one game, quit

A full PS3 test round is not needed, as the source and the programs are the same.

**To go back:** revert the one commit in this repository. The patch files and the old pin return together.

### 4. Move our code into our own files

This is the step that prevents conflicts with a newer RetroArch. Do it after the switch, one part at a time, each with its own PS3 test, because these commits do change the source.
RetroArch's files should keep only short calls into ours.

| First candidates | Lines we add | Moves to | State |
| --- | --- | --- | --- |
| `frontend/drivers/platform_ps3_paths.c` | 349, now 14 | `retrorsx/playlists.c`: system lists, moved drives | Moved 23 December 2026; tested in RPCS3, not on the PS3 yet |
| `tasks/task_pl_thumbnail_download.c` | 307 | `retrorsx/`: matching thumbnail names | Open |
| `frontend/drivers/platform_ps3.c` | 194 | `retrorsx/`: launch arguments, multiMAN, version check | Open |

`rsx_gfx.c` (331 lines) stays as it is: most of that is fixes inside the driver's own functions. `config.def.h` could
get one block of ours at its end instead of edits spread over the file.

New files are listed in `retrorsx/retrorsx.mk` and compiled as objects of their own, not inside `griffin.o`, which also keeps its
[TOC](toc-limit.md) small. It is done when each of our features in RetroArch's files is down to its hooks,
and before the first move to a newer RetroArch.

## Daily work after the move

1. Edit RetroArch in `PS3/RetroArch`, on `retrorsx` or a feature branch.
2. Build with `scripts/build.sh --retroarch ../RetroArch SYSTEM` and test.
3. Commit and push in the fork.
4. Put the new commit ID in `versions.env` and commit that here.
5. At a release, tag the pinned commit `retrorsx-<version>`.

Steps 3 to 5 are the owner's. The cost of the move is here: a RetroArch change now needs a commit in two
repositories, and forgetting step 4 leaves it out of the build. A `--retroarch` build prints how many commits
the clone is ahead of the pin.

## Moving to a newer RetroArch, later

A separate job, never mixed with this move. On 17 December 2026 a newer RetroArch no longer
linked for the PS3: its TOC was too big.
Patch 0018 has since made room, but this was not tried again with all of today's patches.

1. Create a new branch, such as `retrorsx-2027-02`, from the chosen RetroArch commit.
2. Replay our commits on it with `git rebase --onto` or `git cherry-pick`, and fix each conflict where it happens.
3. Build, then run the full [PS3 test round](ps3-testing.md).
4. Pin the new branch. The old one stays, so going back is one line in `versions.env`.

As nothing goes to RetroArch, we carry all our changes for good. Moving every few months
keeps each move small.

## Decisions for the owner

| Question | Suggestion |
| --- | --- |
| Release from the fork? This replaces the decision of 16 December 2026 to use it only for pull requests | Yes |
| Do it before the 0.2.0 features? | Yes, steps 1 to 3 |
| When to do step 4? | Right after the switch, the three files above first; new features follow the rules from the start |
| `docs/internal/crt-240p/rsx-crt-tv-picture.patch`, not in the build yet | Leave it out of the move; it becomes a commit when 240p is built |
