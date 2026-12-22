# Verification cheat sheet (19 December 2026)

Everything in the working tree since the last commit (`2012d89`, "Release RetroRSX version 0.1.0") and
what still has to be checked before it is committed and released: the one list of open work (the
earlier handover notes were folded into it and removed on 20 December; git history keeps them). Results
are filled in the **Status** columns as they are checked.

How to test: [ps3-testing.md](ps3-testing.md). Rules that apply to every step below:

- **Never freeze the PS3.** Core dumps are on: a crash or a hang at exit freezes the console and webMAN.
  Ask the owner before running, exiting or restarting a build that has not run on the console yet.
- Change `retroarch.cfg` only with RetroRSX closed; back up whatever you replace; outputs go to
  `~/.playwright-mcp/output/<topic>-<date>/`.

Status words: **PS3** checked on the console, **RPCS3** checked in the emulator only, **owner** needs the
owner (sound, controller, screens that can't be captured, logins), **open** not checked yet.

## Handover: where this session stopped (19 December, evening)

Read this first; the sections below hold the details. The next session continues the testing.

### Console state right now

- **RetroRSX is hung in mGBA** after a Load State (webMAN answers, "Not in XMB"). Recover it with webMAN's
  exit (`scripts/ps3-test/ps3.py quit`) after the owner says yes; it worked three times today without freezing.
- Then, with RetroRSX closed, **put audio back**: `ps3.py cfg-set audio_enable=true` (turned off for a test;
  the webMAN exit does not save the config, so it stays off until then).
- Owner settings changed today and kept: aspect Core provided, GPU Screenshot on, no Images tab, Import Content
  in the Main Menu, Display Framerate on, integer scale and the other per-core lines of section 4. Beetle VB's
  auto-resume is off in the owner's `config/Beetle VB/Beetle VB.cfg`.
- mGBA states: the old resume state is kept as `*.state.auto.broken-20261219`; `Celeste Classic (v1.0).state`
  (slot 0) is the state whose load hangs. Delete or move both before playing mGBA with resume.
- `PARAM.SFO` category is `CB`: RetroRSX moves next to PKG Manager after the PS3 restarts.
- Backups of everything replaced: `~/.playwright-mcp/output/rrsx-verify-2026-12-19/` (`backup/`,
  `console-backup/`, `system-before.json`).

### Load State hangs RetroRSX on the PS3 in some cores (19 December): not reproduced since

**21 December, evening:** did not hang again, cause unknown. Save and load in a row on the PS3 with the
build of patches 0031 to 0034: mGBA 6 of 6 (Ozone) and 2 of 2 (XMB with the FPS counter), Beetle VB 3 of 3.
The mGBA core from before patch 0031 did not hang either (2 of 2), so 0031 is not shown to be the fix. A
build that logged every step of mGBA's load finished each one. What was different on the 19th is not known.
The notes below are from then.


| Core | What happened on the PS3 |
|---|---|
| Beetle VB | auto-resume load at game start: hung (log ends at `Saving state "RAM"`, then `[Audio] Device stopped draining`) |
| mGBA | manual SAVE_STATE then LOAD_STATE, same session: hung twice (once with `audio_enable = false`); log ends after mGBA's `Loading savedata` / `Loading RTC` |
| mGBA | resume state from 18 Dec, loaded after the BIOS Downloader had added `gba_bios.bin`: "different version of the BIOS", illegal opcodes, 2.2 FPS (a BIOS change, not necessarily the same bug) |
| PCSX-ReARMed | LOAD_STATE many times (Tekken 3): fine |
| Snes9x, Genesis Plus GX, Nestopia, Gambatte | resume loads at start on 18 Dec: fine |

Known: the same save and load work in RPCS3 (`scripts/ps3-test/rpcs3-statetest.sh`), and the state the PS3
wrote loads in RPCS3, so the saved data is good and the fault is in loading on real hardware. mGBA's loader
returns normally after its last log line; RetroArch logs nothing after a good load either, so the log cannot
place the hang. Audio is ruled out (hangs with audio off). Suspects RPCS3 does not reproduce: an alignment or
cache exception (unaligned floating-point or byte-reversed access, `dcbz` on uncached memory as in patch 0007),
or uninitialized memory. Next step: an instrumented build that appends a line to a file on `/dev_hdd0/tmp`
(closed after each line) after `core_unserialize`, around the next few `retro_run` and `video_driver_frame`
calls, and inside the RSX driver's frame upload; deploy only that core and EBOOT, reproduce once with mGBA.
Before instrumenting, try the PSL1GHT heap fixes (`PSL1GHT_PICKS` in `versions.env`; the toolchain built
with them is the `-heap` install of the same nightly): `heapAllocate`/`rsxMalloc` align to 16 bytes instead
of 8, and `heapFree`/`rsxFree` no longer accept the sentinel block. A heap or RSX-memory fault fits a hang
that only real hardware shows. Rebuild everything with that `PS3DEV` (the cache key changes), deploy, and
repeat the mGBA save → load once. Until it is fixed: turn resume off for every core whose load hangs; test save and load per resume core on
the PS3 (each hang costs one webMAN exit). Beetle VB's shipped resume is already off.

**Heap toolchain tried, 19 December, PS1 session: no change.** `EBOOT.BIN`, mGBA and Beetle VB built with
`nightly-2026-10-11-heap` and no other change, uploaded over FTP and compared byte for byte. mGBA ran
Celeste Classic at 59.7 to 60.0 FPS, `SAVE_STATE` completed (528472 bytes), `LOAD_STATE` hung with the
same last log lines (`Saving state "RAM"`, mGBA's `Loading savedata`, `Loading RTC`). webMAN's exit
recovered it (fifth time today). The console's previous three files are back and verified; the new
state and the old slot-0 state are removed (copies in `console-backup/before-heap/`); audio is on again.
Log: `retroarch-log-heap-hang.txt` in the output folder. So the heap fixes are ruled out, and the
instrumented build is the next step.

### Core matrix (`ps3test.sh`, full package, 720p, CRT off, Display Framerate on)

ECWolf 35.2, vitaQuake 2 59.6, blueMSX 60.0, PUAE 50.1 (was 41–45), PCSX-ReARMed 60.1, Nestopia 60.0,
FCEUmm 60.0, Snes9x 59.5, Snes9x 2010 60.7, Genesis Plus GX 59.9, PicoDrive 59.0, Game Gear 59.9,
Gambatte 59.0, Gearboy 60.3, mGBA 2.2 (the BIOS-mismatch state above), gpSP 59.9, NeoPop 59.8,
PCE Fast 60.4, SuperGrafx 60.0, WonderSwan 60.0, Beetle VB hung (resume load). Screenshots in
`~/.playwright-mcp/output/rrsx-verify-2026-12-19/matrix/cores/`. **Not run yet:** `a2600-stella2014`,
`vectrex-vecx`, `doom-prboom`, `quake-tyrquake`, `cavestory-nxengine`, `dos-dosbox`, `arcade-mame2003_plus`,
`mrboom`, `a8-atari800`, `cpc-cap32`, `zx-fuse`, `c64-vice_x64`, `intv-freeintv`, `outrun-cannonball`
(`PS3_IP=... ./ps3test.sh <labels>`; delete their `*.state.auto` first or the run tests resume, not the core).

### Still to test

1. The save-state hang above (first).
2. Portable package as a clean install: rename `USRDIR/cores` and the user folder aside, install
   `build/stage-portable`, start, check menu and tabs, install Nestopia with the Core Downloader from
   `dist/updater` served by the Mac (`core_updater_buildbot_cores_url`), then restore. Rebuild with
   `scripts/build.sh --all --portable` first.
3. Menu flicker the owner saw in the main menu after closing Tekken 3: not reproduced yet. Compare menu FPS
   after a PS1 game (3 swapchain images in its override) with a fresh start.
4. Bezels (the PS1 session's `docs/internal/bezels-test-note.md`).
5. Owner at the console: Tekken 3 sound and input lag, multiMAN (3.5), sound with the separate resampler,
   RetroAchievements login.
6. FPS of mGBA and Gearboy colour correction and PS1 dithering off (section 4), then ship or drop them.
7. Other PS1 games with auto frameskip; the BIOS Downloader's failed-download case; CRT at 1080p on 2D cores.
8. Later: netplay crossplay with the Mac and two PS3s, Core Downloader from the published release,
   FBNeo/ScummVM after the TOC fix.
9. NTFS and exFAT drives (patch 0030): NTFS works on the PS3 (21 December: mounted, lists followed the drive,
   Snes9x, Nestopia, Genesis Plus GX and PCSX-ReARMed play from it at 60 FPS). exFAT never run on a PS3. Checklist in
   [usb-drives.md](usb-drives.md#testing-on-the-ps3).

Known limits found today: 0022 screenshots crop to the game's viewport (menus lose their edges, the FPS
counter is not captured); in RPCS3 they need Write Color Buffers; Scanlines look uneven on 480i PS1 games
scaled 2.25x (CRT looks even); RPCS3 in the container dies of memory when a core SELF is started straight
from its command line (use the launcher and `LOAD_CONTENT`).

## 1. What changed since 0.1.0's commit

| Area | Files | Summary |
|---|---|---|
| Core list | `cores.txt`, `docs/cores.md`, `docs/internal/removed-cores.md` | 18 rarely used systems and 5 alternates set aside (`#aside`); 43 cores in the full package |
| Menu | patch 0010, `scripts/xmb-assets.py`, `scripts/art/make-art.py`, `assets/menu-wallpaper.png` | XMB, Dark Purple, no wallpaper (60 FPS) |
| HTTPS | patch 0011 | RetroArch's own TLS (RetroSSL) |
| Core Downloader | patch 0012, `scripts/updater-files.py`, `release.yml`, `versions.env` | cores from this version's GitHub release |
| System playlists | patch 0013, `scripts/playlists.py` | 35 lists seeded for `ROMS/<folder>` |
| Box art, extras | patches 0014, 0015 | thumbnails from libretro-thumbnails on GitHub, save-state pictures, core names |
| CRT filter | patch 0016, 0021 | `video_rsx_crt` 0/1/2; 0021 lists it in the Quick Menu |
| Netplay | patches 0017, 0019, lockstep overrides | TCP_NODELAY; netplay restarts the right core |
| TOC | patch 0018, `scripts/build.sh` | griffin's TOC 96% → 24% |
| multiMAN | patch 0020, `scripts/ps3-test/multiman-stub/` | quit back to multiMAN when it started RetroRSX |
| Screenshots | patch 0022 | screenshots read the picture on the TV (CRT filter, menu, overlays) |
| Per-core defaults | `defaults/config/*` | resume on 19 light cores, threaded video (VB, PUAE, vitaQuake II), lockstep, PS1 speed (3 buffers, auto frameskip) |
| Docs | README, `docs/*.md`, `docs/online.md` (new), changelog | user pages for the above |
| Test tools | `scripts/ps3-test/ps3.py`, `rpcs3.sh`, `matrix.tsv`, `docs/internal/ps3-testing.md` | console and emulator drivers |

## 2. Screenshots: how they were made, and the new way

| Where | Tool | What it shows |
|---|---|---|
| RPCS3 | `scripts/ps3-test/rpcs3.sh shot` (X screenshot of the emulator window) | everything: menu, CRT filter, overlays. All CRT pictures so far (`crt-*.png`, 18 Dec) were taken this way |
| PS3, XMB | `ps3.py xmb-shot` (webMAN, 1920×1080 BMP) | the XMB only: "Not in XMB!" while a title runs |
| PS3, game running | `ps3.py shot` (RetroArch `SCREENSHOT`) | before patch 0022: the core's raw frame only (Tekken 3: 368×480, no filter) |
| PS3, patch 0022 + `video_gpu_screenshot = true` | `ps3.py shot` | the whole 1920×1080 screen as drawn: CRT filter, notifications, menu; also with no game loaded (20 Dec) |

## 3. Checks

### 3.1 Build

| Check | Status |
|---|---|
| `scripts/build.sh --all` with 0001–0024 builds every core | Mac: 43 cores, 245 MB; desmume2015, stella, mame2010 fail as before (not in the package) |
| `scripts/check-docs.py --build` and `scripts/ci/check-packages.py` pass | pass (19 Dec) |
| Portable build (`--portable`) | PS3, 20 Dec: 10 MB package installed, starts in the menu; later builds updated by FTP (the no-core SELF only) |
| GitHub release workflow builds on Linux (first run) | open (owner runs it) |

### 3.2 Picture quality and CRT filter

| Check | Status |
|---|---|
| 0022: a screenshot is the right way up, right colours (R/B not swapped), right size, CRT visible | RPCS3 (with Write Color Buffers on): right way up, colours match the window, cropped to the viewport (960×720 at 4:3, 897×672 with integer scale), CRT and Scanlines visible. PS3 open |
| 0022: screenshot with the menu open shows the menu | PS3, 20 Dec: the whole 1920×1080 screen, with or without a game (it was cropped to the game's viewport before) |
| Tekken 3: Off / Scanlines / CRT screenshots for the owner | PS3 (1080p): `t3-final-{Off,Scanlines,CRT}.png` and `-zoom` crops in `~/.playwright-mcp/output/rrsx-verify-2026-12-19/`, one paused frame. FPS 59.9 / 59.7 / 59.7. Tekken 3 is 480i scaled 2.25×: Scanlines come out uneven on it, CRT looks even |
| Genesis Plus GX and Snes9x, 240p Test Suite: Off / Scanlines / CRT at 720p | open (RPCS3 done 18 Dec) |
| Same at 1080p; FPS within 0.5 of Off | open (720p FPS done on PS3) |
| Integer scale with CRT: the beat every ~5 lines goes away | RPCS3: rows repeat every 3 px exactly, no beat; brightness 90% (Scanlines), 87% (CRT) of Off |
| 0021: CRT Filter in the Quick Menu on every core (needs the full rebuild) | PS3: entry 4 of the PS1 Quick Menu, switches live; all cores rebuilt with it |
| Decide: ship `video_gpu_screenshot = true` on the PS3 | open |
| Per-core picture defaults (aspect, smoothing, palettes, colour correction): section 4 | open |

### 3.3 PS1 (PCSX-ReARMed)

| Check | Status |
|---|---|
| Tekken 3 at 60 FPS with 3 buffers + auto frameskip | PS3 (59.6–60.1) |
| Tekken 3 sound: no crackle | owner |
| Other PS1 games, 2D and 3D, look and sound right with auto frameskip | open |
| Input lag with 3 buffers acceptable in a fighting game | owner |
| "HLE BIOS initialized" after "Loaded BIOS": is the real BIOS used? | open |
| Existing installs keep their old `PCSX-ReARMed.cfg`/`.opt`: changelog note or migration | open (decision) |
| Optional: `BUILTIN_GPU=unai` | open (later) |

### 3.4 Features from 18 December

| Check | Status |
|---|---|
| Fresh install: XMB, Dark Purple, menu 60 FPS, first-run prompt closes with Cancel | PS3 |
| Playlists seeded and refreshed, subfolders searched | PS3 |
| Box art downloads; menu FPS with a picture shown | PS3 (60.0; picture itself not seen) |
| Core Downloader from the real published release | open (needs the release) |
| Resume: auto save on quit, auto load on start; how long Quit takes | PS3 (time not measured) |
| Netplay PS3 ↔ RPCS3 | PS3 |
| Netplay between two PS3s | open (needs a second console) |
| RetroAchievements login and a game's achievement notice | owner |
| An achievement unlocks in a Mega Drive game (0035: RAM byte order; logic tested on the Mac only) | open |
| Update Cheats | PS3 (16 min to unpack) |
| Sound with the separate sinc resampler (0018): a minute on two cores | owner |
| DOSBox-SVN and MAME 2003-Plus a few minutes; save and load a state | open |
| FBNeo full and ScummVM again now the TOC is fixed | open (later) |

### 3.4a Netplay and crossplay

| Check | Status |
|---|---|
| PS3 hosts, RPCS3 joins (Mr.Boom, Nestopia) | PS3, 18 Dec |
| PS3 hosts, RetroArch on the Mac joins (same core version, same game file) | open |
| Mac hosts, PS3 joins (address typed in the menu) | open |
| Genesis Plus GX in lockstep across PS3 ↔ Mac | open |
| Two PS3s | open (needs a second console) |

### 3.4b Menu cleanup (XMB tabs)

Scrolling right in the XMB shows many tabs and icons the owner finds confusing.

| Check | Status |
|---|---|
| List every horizontal tab and its icon on a fresh install (screenshots) | RPCS3: Main, Settings, History, Favorites, Images, Netplay, Import Content, then one tab per list. The owner's PS3 has 35 lists, 19 empty |
| Hide tabs a PS3 player doesn't need (PS3: 35 lists → 22 at first start; the 6 empty left share a folder with games) | done in 0023 and 0013: no Images tab, Import Content in the Main Menu, no list for an empty folder, empty seeded lists of empty folders removed. RPCS3 fresh install: `aspect_ratio_index = 22`, `content_show_images = false`, `content_show_add_entry = 1`; seeding cases (empty folder, folder with a file, empty list + empty folder, empty list + folder with a file) all as intended |
| Every system list has a proper icon (no blank or generic icons) | open |

### 3.4d Work of 20 December

| Check | Status |
|---|---|
| Split RetroArch build (`GRIFFIN_PARTS=8`, ccache): the SELF runs | PS3: every build since runs, portable and all 43 cores |
| Box art: names matched to libretro-thumbnails (any-region fallback, patch 0015) | owner |
| Name lists, XMB font and icons (0026) and bezels (0027) download from the release | open (needs the published release; the owner's console still has the bundled files, so the downloads don't trigger there) |
| Ozone: sidebar tabs drift down when scrolled, text shows in the header (0028) | owner, 20 Dec: fixed, before and after a game |
| Menu flickers, grey sublabels appear after closing a game and 3–5 s without input | **open**: still there with 0029; catch it with a run of `ps3.py shot` |
| All 43 cores rebuilt with 0028/0029 and copied to the console | 41 copied; `vice_x64` and `vitaquake2` failed when the console went offline: copy them again before playing C64 or Quake II |

### 3.4c BIOS Downloader (patch 0024)

From [bios-downloader-test-note.md](bios-downloader-test-note.md). RPCS3 already passed: 88 files listed on an
empty `system/`, one file and Download All, all MD5s matching `bios-sources.txt`.

| Check | Status |
|---|---|
| PS3: Online Updater → Core System Files Downloader lists the missing files (fewer than 88: the package ships some) | PS3: Download All + 86 files |
| PS3: one file, then Download All; sizes and MD5s match `bios-sources.txt` | PS3: `disksys.rom` alone, then all; 88 of 88 match |
| The owner's own BIOS files (`psxonpsp660.bin` and others) stay untouched | PS3: 31 of 31 unchanged (MD5) |
| Nothing missing: what the list shows then | PS3: "No Entries to Display" (a clearer message would help) |
| A failed download (file gone, or network off): menu usable, existing file untouched, Download All goes on | open |
| Leaving the list while Download All runs | PS3: menu stays usable, downloads finish in the background (about a minute) |

### 3.5 multiMAN (patch 0020)

| Check | Status |
|---|---|
| multiMAN > Retro > NES lists USB games; one starts in RetroRSX | owner |
| `retroarch-log.txt` shows `[PS3] Started by multiMAN` | open (after the owner starts a game) |
| Quit RetroArch returns to multiMAN; PS button goes to the XMB | owner |
| 0020 deployed to every core (only fceumm and nestopia now) | open |

### 3.6 Regression sweep

| Check | Status |
|---|---|
| `ps3test.sh` matrix with the new build: FPS same as `docs/cores.md` | open |
| Clean install of the portable package, then full over it | open |
| Old SELFs left by an older install: note in the upgrade docs | open |

## 4. Picture defaults (19 December)

**Main finding:** RetroArch's `config.def.h` gives `__PS3__` `ASPECT_RATIO_16_9`, so every game was stretched
across the TV (the owner's `retroarch.cfg` has `aspect_ratio_index = "1"`). Patch 0023 makes it **Core
provided** for new installs. 0.1.0 is not published, so the owner's console is the only install with the old
value: set it there by hand (`aspect_ratio_index = "22"`).

### Global (patch 0023)

| Setting | Was | Now | Why |
|---|---|---|---|
| `aspect_ratio_index` | 1 (16:9) | 22 (Core provided) | NES 8:7, SNES/PS1 4:3, GB 10:9, Cannonball 16:9: each game's own shape |
| `video_smooth` | off | off | sharp pixels for 2D; PS1 turns it on per core |
| `video_scale_integer` | off | off globally, on per core | globally it would shrink tall pictures (PS1 480i, Vectrex) to 1x |
| `video_rsx_crt` | 0 | 0 | the owner judges the look first (screenshots, 0022) |
| `video_gpu_screenshot` | off | off; on after 0022 passes | |
| `content_show_images` | on | off | no Images tab |
| `menu_content_show_add_entry` | tab | Main Menu | no Import Content tab |

### Per core (`defaults/config/`)

| Core | Lines | Why | Cost |
|---|---|---|---|
| Nestopia, FCEUmm, QuickNES, Snes9x, Snes9x 2010, Genesis Plus GX, PicoDrive, Beetle PCE Fast, Beetle SuperGrafx, Beetle VB, Gearboy, Gambatte, TGB Dual, mGBA, gpSP, VBA Next, Beetle NeoPop, Beetle WonderSwan, Handy | `video_scale_integer = "true"` | every line the same height; 224 lines → 3x (672 of 720), 144 → 5x (720 exact), 160 → 4x. Removes the CRT filter's beat every ~5 lines | none |
| PCSX-ReARMed | `video_smooth = "true"` | 3D and 480i look better filtered | none (RSX) |
| Nestopia | `nestopia_blargg_ntsc_filter = "disabled"` | the core's default is Composite: blurry, and CPU per frame | saves CPU |
| Genesis Plus GX | `genesis_plus_gx_left_border = "left border"` | hides the Master System's blank left column | none |
| Gambatte | `gambatte_gb_colorization = "auto"` | Game Boy games in GBC/SGB colours instead of grey | none |

**To measure before shipping** (Tekken 3 benchmark, and 60 FPS checks): `mgba_color_correction = "Auto"`,
`gearboy_color_correction = "Enabled"`, `pcsx_rearmed_dithering = "disabled"` (less drawing work for the PS1
software GPU; slight banding instead of grain).

**Kept as the cores ship them:** NTSC and LCD-ghosting filters (CPU), palettes (taste), overscan cropping
(NES/SNES/MD already crop to 224 lines), computer borders, arcade (no integer scale: heights and rotation vary).

**Open questions:** whether an override's line blocks the player's later change in the menu (RetroArch saves
overrides only on request, so it should not); whether CRT should become the default for TV consoles after the
owner sees the screenshots.

## 4a. RPCS3 notes (19 December)

- The container's limit is 7.5 GB. Starting a core SELF straight from RPCS3's command line (`rpcs3.sh core`)
  now grows past it within seconds and the kernel kills RPCS3 (also with an older core binary): boot the
  launcher and use `LOAD_CONTENT` instead (about 4.4 GB in a game).
- RetroArch screenshots of the viewport (0022) are black in RPCS3 unless **Write Color Buffers** is on
  (`config.yml`); it is on in the container now. `Max LLVM Compile Threads` was lowered to 1 there
  (`config.yml.before-threads` has the old file).

## 4b. PS3 round (19 December, afternoon)

- Installed with `scripts/ps3-test/deploy.py` (new): EBOOT, 43 cores, defaults, `bios-sources.txt`; backups in
  `~/.playwright-mcp/output/rrsx-verify-2026-12-19/backup/`. The console is now at 192.168.8.153.
- `PARAM.SFO` category `CB` instead of `HG` (`scripts/build.sh`), so RetroRSX sits beside PKG Manager instead of
  among the games; the XMB shows the move after the console restarts.
- Owner's settings changed (RetroRSX closed): `aspect_ratio_index = 22`, `video_gpu_screenshot = true`,
  `content_show_images = false`, `content_show_add_entry = 1`; per-core files got the lines of section 4
  (originals in `console-backup/config/`). Display Framerate turned on in the menu, as the owner asked.

## 4c. Overnight round (21 December)

Build: `prepare-first-release` at `f4ee1e8` plus patch 0031, full package, 43 cores. Installed on the PS3
with `deploy.py` (backups in `~/.playwright-mcp/output/retrorsx-ps3-2026-12-21/backup/` and `deploy2/backup/`),
and in a new RPCS3 container (`rpcs3-up.sh`). Menu XMB, 1080p on the PS3.

**Menu text flicker after leaving a game: likely cause fixed, not confirmed.** The flicker was never reproduced here,
so the link to this bug is from reading the code. The RSX driver's
font vertex pages and its frame textures fenced on the same RSX label (198), each with its own serial.
While a game runs the frame serial runs far ahead, so afterwards every font page read as finished and the
CPU rewrote text vertices the RSX was still drawing. RPCS3 runs the command buffer in order and never
showed it (a 60 FPS recording of the idle menu after a game, compared at 640x360: no pixel changed by more
than 24 of 255 in 900 frames); `ps3.py shot`
reads finished frames only and can't show it either. Patch 0031 moves the font fence to label 197. The
menu draws correctly with it (`after31.png`). **Owner:** close a game and watch the XMB sublabels for a
minute.

| Check | Result |
|---|---|
| Matrix, 0031 build (`ps3test.sh`, 34 rows) | PS3: all at the content's rate (60, 50 for PAL, Wolfenstein 35). Cannonball stops: the OutRun files are not on the SSD |
| Quake II | PS3: 56.1 FPS over 60 s (10 s samples 53–60, by scene); the same 56.2–56.3 with the cores from before tonight and before 0031, so not a regression. `cores.md` says 59.3 |
| Master System (`genesis_plus_gx`) | PS3: 59.9 |
| Matrix in RPCS3 (`rpcs3-matrix.sh`) | RPCS3: every row plays. Sound measured with `rpcs3.sh audio`: present in every game that makes some (Doom, Quake, Quake II, Cave Story, Wolfenstein, Tobu Tobu Girl, Celeste, Spacegulls, Vectrex, Mr.Boom in a match); the test suites are silent |
| Resume (`resume-test.sh`, 15 cores) | PS3: auto load at start and auto save on close in all 15, 50–60 FPS |
| Settings, every page two deep (`menu-tour.py`) | RPCS3 (XMB only; Ozone, the default menu, was not toured): 46 pages, no failure. PS3 (XMB): 45 pages; XMB's Appearance page answered after the 4 s timeout |
| Menu paths in the docs (`doc-menu-paths.py`) | RPCS3: 12 paths were wrong and are fixed: On-Screen Display is now under User Interface, Run-Ahead, Updater Settings, Screenshot: Use GPU, Load Cheat File (Replace), Netplay → Host, Quick Menu → Reset, Core Options → System, no Update Assets in the PS3 build |
| Save configuration, game override | RPCS3: Save Current Configuration writes the change and it survives a restart; Save Game Overrides writes `config/Gambatte/<game>.cfg` |
| Audio on the PS3 | Driver starts, no underrun or error logged in a game. Not heard |
| NTFS and exFAT drives | Not tested overnight: no such drive was plugged in. NTFS tested that evening, see item 9 above |

**Open:**
- The full package has no menu-only SELF, so on a fresh install the launcher starts the menu inside the
  first core in the folder (Atari800): the footer says Atari800 and the Main Menu offers Start Core. Choose:
  ship `retroarch_libretro_psl1ght.SELF` in the full package too (about 4 MB), or keep it as is.
- Ten shipped cores have no usable game on the SSD and were not tested: FB Alpha 2012 (alienar is not in its
  set), its CPS-2 and Neo Geo builds, FBNeo CPS-1/2 and Neo Geo, NeoCD, ProSystem, Handy, MAME 2003 Midway
  and Cannonball.

Console left: tonight's build (43 cores, launcher and the menu-only SELF, all with 0031), the owner's
`retroarch.cfg` put back byte for byte, `retroarch-salamander.cfg` on the menu-only SELF, RetroRSX quit.

## 4d. Evening round (21 December): problems the owner saw

| Problem | Cause | Fix, checked on the PS3 |
|---|---|---|
| The SNES list ended at G with "Loading" | A list opened from a tab or the sidebar dropped everything after the first 512 games | 0033: all 2126 games |
| Ozone's button hints and icons gone after a game | Video memory full (239 MB): 40 MB lost at each video restart, 80 MB in font vertices | 0034: 101 MB in a game instead of 163, icons back after closing it |
| The Input entry in Settings had no icon | `xmb-assets.py` took "Libretro - Pad" for a system | Kept in the package; the icon itself not looked at yet |
| Commander Keen (DOSBox) stood still from the NTFS drive | `st_mtime` was libntfs_ext's raw NTFS time: `localtime` took 16 s for each file | `usb_ntfs_time`: 59 FPS; test `file_dates_are_unix_time` |

0034's first version hung DOSBox from the internal drive too: the driver's wait for the RSX compared a label
with a constant, so only the first wait worked. Each wait now has its own value.

The final build ran 34 of 34 matrix games from the NTFS drive at their own rate.

## 5. Console state to restore at the end

- `retroarch.cfg`: the owner's copy is `retroarch.cfg.before` in `~/.playwright-mcp/output/rrsx-ps3-2026-12-19/`.
- Tekken 3 benchmark state in `savestates/PCSX-ReARMed/`.
- Cores and `EBOOT.BIN` replaced on the console: backups in `~/.playwright-mcp/output/ps3-deploy-2026-12-19/rrsx-backup/`.
- `options.ini` for multiMAN in `/dev_hdd0/game/BLES80608/USRDIR/` (delete for multiMAN's defaults).
