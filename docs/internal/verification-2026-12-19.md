# Verification cheat sheet (19 December 2026)

Everything in the working tree since the last commit (`2012d89`, "Release RetroRSX version 0.1.0") and
what still has to be checked before it is committed and released. It gathers the open items of
[handover-2026-12-17.md](handover-2026-12-17.md), [multiman-handover-2026-12-18.md](multiman-handover-2026-12-18.md)
and [handover-2026-12-19-ps1-crt.md](handover-2026-12-19-ps1-crt.md) in one place. Results are filled in
the **Status** columns as they are checked.

How to test: [ps3-testing.md](ps3-testing.md). Rules that apply to every step below:

- **Never freeze the PS3.** Core dumps are on: a crash or a hang at exit freezes the console and webMAN.
  Ask the owner before running, exiting or restarting a build that has not run on the console yet.
- Change `retroarch.cfg` only with RetroRSX closed; back up whatever you replace; outputs go to
  `~/.playwright-mcp/output/<topic>-<date>/`.

Status words: **PS3** checked on the console, **RPCS3** checked in the emulator only, **owner** needs the
owner (sound, controller, screens that can't be captured, logins), **open** not checked yet.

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
| PS3, game running, patch 0022 + `video_gpu_screenshot = true` | `ps3.py shot` | the viewport as drawn: CRT filter, notifications, menu |

## 3. Checks

### 3.1 Build

| Check | Status |
|---|---|
| `scripts/build.sh --all` with 0001–0024 builds every core | Mac: 43 cores, 245 MB; desmume2015, stella, mame2010 fail as before (not in the package) |
| `scripts/check-docs.py --build` and `scripts/ci/check-packages.py` pass | pass (19 Dec) |
| Portable build (`--portable`) | open |
| GitHub release workflow builds on Linux (first run) | open (owner runs it) |

### 3.2 Picture quality and CRT filter

| Check | Status |
|---|---|
| 0022: a screenshot is the right way up, right colours (R/B not swapped), right size, CRT visible | RPCS3 (with Write Color Buffers on): right way up, colours match the window, cropped to the viewport (960×720 at 4:3, 897×672 with integer scale), CRT and Scanlines visible. PS3 open |
| 0022: screenshot with the menu open shows the menu | PS3: yes, but cropped to the game's viewport (1440×1080 of the 1920×1080 menu): the menu's edges are cut. The FPS counter sits outside the viewport and is not in screenshots |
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

## 5. Console state to restore at the end

- `retroarch.cfg`: the owner's copy is `retroarch.cfg.before` in `~/.playwright-mcp/output/rrsx-ps3-2026-12-19/`.
- Tekken 3 benchmark state in `savestates/PCSX-ReARMed/`.
- Cores and `EBOOT.BIN` replaced on the console: backups in `~/.playwright-mcp/output/ps3-deploy-2026-12-19/rrsx-backup/`.
- `options.ini` for multiMAN in `/dev_hdd0/game/BLES80608/USRDIR/` (delete for multiMAN's defaults).
