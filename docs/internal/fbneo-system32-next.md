# Sega System 32: next steps

A handoff, written on 24 December 2026 after the Nintendo 64 core went through the same steps. Goal: System 32 games start
from their own list in RetroRSX's menu, at full speed on the PS3.

**Read first:** [ps3-testing.md](ps3-testing.md), [fbneo-system32.md](fbneo-system32.md) (what the core is),
[fbneo-system32-tests.md](fbneo-system32-tests.md) (the test cases S32-01 to S32-13, used below).

## Where it stands

- The core `fbneo_segas32` is built: `dist/retrorsx-0.1.84-local-fbneo_segas32-core.zip` (8.5 MB program). Step 2 is
  done: it starts on the PS3 without a game. **Its speed is unknown, and speed decides everything after step 3.**
- Its line in `cores.txt` (`arcade-segas32`) is commented out. There is no games folder, list or icon yet.
- **No free game exists as far as we know:** a search on 24 December 2026 (two rounds) found no System 32 homebrew and nothing released by
  Sega. This differs from Nintendo 64, which had free games to test with.
- Several features share this working tree, uncommitted: Nintendo 64, external emulators and this one.

## Rules

- The owner commits. No git command that changes the repository, no worktrees. List the files you touched.
- One session on the PS3 at a time: check `ps3.py status` and the lock first. If the lock is held, ask the owner.
- Don't touch the owner's games, saves or settings. **Never send `SAVE_STATE` in one of their games:** it can replace their slot 0.
  Their System 32 sets are fine to test with once they name the folder, but ask before S32-09, or use a slot they agree to.
- ROMs come from the owner. Don't download commercial ROM sets, and never put ROMs in the repository. Ask before any download.

## Steps

### 1. A game to test with

1. Search once more for free homebrew, ten minutes at most (System 32, Multi 32, V60 homebrew; MAME and arcade developer
   forums). Show the owner file, source, size and licence before downloading.
2. If there is none, ask the owner for their own FinalBurn Neo sets, `ga2` first, then `radm` and `orunners`. Ask early: steps 2
   and 4 don't need a game, step 3 does.
3. On the Mac: `scripts/ps3-test/segas32-roms.py check ga2.zip`. The names differ from MAME 2003-Plus's.

### 2. Start the core without a game (15 minutes)

Copy only this core and its info file to the installed RetroRSX ("Set up" in the test document), no new package. Run
S32-01 and S32-02 with the empty `ga2.zip` that `segas32-roms.py no-game` writes. This proves that the program starts and that
the menu comes back.

### 3. Measure the speed, before any menu work

S32-03 to S32-06 with `ga2`, then `radm` and `orunners`. Load by command: `ps3.py load`, `ps3.py wait-playing`, `ps3.py fps`.

- Measure **in play**, not in the attract mode, three times.
- If the average is just under the target or jumps between two values, look at the time per frame before blaming the emulator.
  On Nintendo 64, Styx ran at 40 instead of 60 only because the core waited for the screen:
  `video_max_swapchain_images = "3"` for that core alone fixed it (`src/n64-core/core.cfg`). Try that first here too.
- Then the core's own options, in the order given in the test document.

**Decide with the owner:** at least 97% in play, go on. 80 to 97%, try the settings. Below that, stop, keep the line commented out
and record the numbers in `fbneo-system32.md` and `removed-cores.md`. That is the project's rule for slow cores.

### 4. Put it in the menu

It is a normal core, so none of Nintendo 64's special handling (`BUILTIN`, `EXTERNAL`) is needed:

| File | Change |
| --- | --- |
| `cores.txt` | uncomment `arcade-segas32` |
| `scripts/playlists.py` | a row beside the CPS one: `("Sega - System 32", "segas32", "arcade-segas32", "zip\|7z", False, False)` |
| RetroArch fork, `menu/menu_displaylist.c` | the same name in `ps3_playlists_by_popularity`, after `"Capcom - CPS-1 and CPS-2"`. A name missing there is not placed by popularity |
| `scripts/thumbnail-names.py` | the name in the set of systems left out (arcade sets) |
| Icon | there is none with this name in RetroArch's assets, and `xmb-assets.py` keeps only icons named after a core's database. Look at what the CPS list shows on the PS3, and do the same or better |
| `docs/cores.md`, `docs/bios.md`, `docs/usb-drives.md`, `docs/online.md` | a row each: measured FPS, no BIOS, the folder `ROMS/segas32/`, the place in the menu |

The folder must not be `ROMS/arcade`: it belongs to MAME 2003-Plus, whose sets differ. Subfolder search is off for arcade sets.

Checks: `scripts/playlists-test.sh`, `scripts/check-docs.py`, `scripts/ci/check-packages.py`, and
`scripts/external-emulators-test.sh` if `playlists.py` changed.

### 5. Build and install

The menu is inside every core, so a change to the fork needs all of them linked again (about 6.5 minutes):

```sh
scripts/build.sh --all --retroarch ../RetroArch
scripts/n64-core.sh build/n64-inputs/salsa64-src build/n64-inputs/n64-shaders
cp build/n64-core/salsa64_libretro_psl1ght.SELF build/n64-core/ps3-test/
scripts/ps3-test/n64.py stage
scripts/ps3-test/ps3.py quit
scripts/ps3-test/n64.py update
```

- Set `PS3DEV` as for any build. The N64 lines keep that core in the test build: without them the update would leave an older one.
- Wait ten seconds after `quit`. `n64.py update` copies the whole build over FTP in about five minutes: run it in the background.
- To try one change, copy only the cores you will start: `ps3.py put`, a few seconds each.
- Way back: install the release's full PKG.

### 6. Play from the menu

1. Games into `ROMS/segas32/`, start RetroRSX: the list appears by itself, but only when that folder exists.
2. Fill it: **Settings → Playlists → Manage Playlists → Sega - System 32 → Refresh Playlist**.
3. `scripts/ps3-test/menu-play.py "Sega - System 32" ga2` starts a game the way a person does.
4. Go from System 32 to NES and back. `GET_STATUS` must name the running game each time.
5. The rest of the test cases: S32-07 to S32-13. Sound and controls need a person.

### 7. Report and tidy up

Results into the table in `fbneo-system32-tests.md`, the state into `fbneo-system32.md`. Restore `retroarch.cfg`, free the
lock, tell the owner what stays on the PS3.

## What cost time on Nintendo 64

- **A list covers one folder.** When both drives have the folder, the USB drive wins, and only when the list is first made. Put the
  test games where the list points, or delete the list so that it is made again.
- **webMAN's FTP listing lags:** a new file can be missing from it. Download the file to check. `ps3.py shot` can return the previous
  screenshot for the same reason: compare the clock in the picture.
- **The first launch request can be ignored:** check `GET_STATUS`, then launch again.
- **The first menu press after closing a game can be swallowed.** `menu-play.py` repeats it.
- **One console script at a time.** Two at once mix up their answers.
- **After a crash, fetch the log before starting RetroRSX:** the next start overwrites it.
- **A game started from a list kept the previous core's name** (`GET_STATUS` said `nintendo_64` for an NES game). Fixed in the fork's
  `retroarch.c`, uncommitted. If it comes back, that core was built before the fix.
