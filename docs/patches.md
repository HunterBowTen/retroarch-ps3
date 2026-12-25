# Patches and upstream work

RetroRSX 0.1.84 is based on RetroArch commit
[`677d663`](https://github.com/libretro/RetroArch/commit/677d663b1c7cf982018f75ad91edba1102614a90)
from 16 December 2026.

We plan to submit reusable fixes upstream. Once a pinned revision includes
a fix, drop the corresponding patch and rerun its hardware test. Package
defaults can stay local.

## Local patches

| Patch | Purpose | Status |
| --- | --- | --- |
| [0001](../patches/retroarch/0001-libco-ps3-keep-toc.patch) | Preserve libco TOC | Upstream candidate |
| [0002](../patches/retroarch/0002-ps3-psl1ght-content-argv.patch) | Pass launch arguments | Upstream candidate |
| [0003](../patches/retroarch/0003-salamander-skip-missing-core.patch) | Recover from a missing core | Upstream candidate |
| [0004](../patches/retroarch/0004-ps3-overridable-title-dirs.patch) | Configure install and user paths | Upstream candidate |
| [0005](../patches/retroarch/0005-ps3-firmware-prompt-off.patch) | Disable the firmware prompt | Local default |
| [0006](../patches/retroarch/0006-static-load-content-command.patch) | Switch cores on network load | Upstream candidate |
| [0007](../patches/retroarch/0007-rsx-no-software-framebuffer-lend.patch) | Avoid lending RSX memory | Local workaround |
| [0008](../patches/retroarch/0008-ps3-seed-default-core-overrides.patch) | Seed missing core overrides | Shipped behavior |
| [0009](../patches/retroarch/0009-ps3-menu-ok-on-enter-button.patch) | Follow PS3 button layout | Upstream candidate |
| [0010](../patches/retroarch/0010-ps3-xmb-menu-defaults.patch) | Ozone menu; XMB in Dark Purple, no menu shader | Local default |
| [0011](../patches/retroarch/0011-ps3-https-retrossl.patch) | HTTPS: RetroArch's TLS client, outside `griffin.o`; PS3 hardware random numbers | Upstream candidate |
| [0012](../patches/retroarch/0012-ps3-online-updater.patch) | Online Updater and Core Downloader, from this release | Local default |
| [0013](../patches/retroarch/0013-ps3-seed-system-playlists.patch) | Seed a system playlist for each `ROMS` folder that holds something, or from a configured PS3 Net Server share's `Roms/<system>` (`PSXISO` for PlayStation; needs 0043); remove seeded lists still empty whose folder is empty | Shipped behavior |
| [0014](../patches/retroarch/0014-ps3-thumbnails-and-extras-defaults.patch) | Thumbnails downloaded on demand, title screens, save state screenshots, core names in lists | Local default |
| [0015](../patches/retroarch/0015-ps3-thumbnails-from-github.patch) | Download thumbnails from the libretro-thumbnails repositories, matching a game's name against the repository's names (`names-<system>.txt` from the downloads site, which `scripts/thumbnail-names.py` writes): short region tags, `The X`, then the same title in another region | Local workaround |
| [0016](../patches/retroarch/0016-rsx-crt-filter.patch) | RSX driver: CRT Filter setting (Off, Scanlines, CRT) with built-in fragment programs | Upstream candidate |
| [0017](../patches/retroarch/0017-psl1ght-netplay-tcp-nodelay.patch) | Netplay sockets get `TCP_NODELAY` on PSL1GHT | Upstream candidate |
| [0018](../patches/retroarch/0018-psl1ght-toc-room.patch) | Compiles `sinc_resampler.c` outside griffin, so its `fast-math` pragma no longer turns `-fmerge-constants` back on for all of RetroArch; links with `--no-toc-sort`. With build.sh's `-fno-data-sections -fno-merge-constants`, griffin.o uses about a quarter of the 64 KiB TOC instead of 96% ([details](internal/toc-limit.md)) | Upstream candidate |
| [0019](../patches/retroarch/0019-ps3-netplay-fork-own-core.patch) | A core SELF keeps its own path as the active core after loading content (RetroArch swapped argv before `process_args`, so the salamander config's core stayed active), so netplay's restart starts the same core; *Publicly Announce Netplay* is off by default on the PS3 | Upstream candidate |
| [0020](../patches/retroarch/0020-psl1ght-return-to-multiman.patch) | A core started by multiMAN (the ROM as its only argument, with multiMAN's `RELOAD.SELF` installed) starts `RELOAD.SELF` again when you quit, as Cell SDK builds once did; the PS button still quits to the XMB, and RetroRSX's own core restarts carry the return over ([setup](usb-drives.md#launching-from-multiman)) | Upstream candidate |
| [0021](../patches/retroarch/0021-ps3-quick-menu-crt-filter.patch) | The Quick Menu of a running game lists CRT Filter | Upstream candidate |
| [0022](../patches/retroarch/0022-rsx-read-viewport-screenshots.patch) | RSX driver: `read_viewport`, so screenshots show the whole screen, the menu and the CRT filter included (with **GPU Screenshot** on) | Upstream candidate |
| [0023](../patches/retroarch/0023-ps3-picture-and-menu-defaults.patch) | Games in the core's own aspect ratio instead of 16:9; no Images tab; Import Content in the Main Menu | Local default |
| [0024](../patches/retroarch/0024-ps3-bios-downloader.patch) | Core System Files Downloader lists the BIOS files of `bios-sources.txt` that `system/` lacks and fetches them from the RetroBIOS repository ([how](bios.md#download-missing-files-from-the-menu)); `scripts/bios-sources.py` writes the list | Local only |
| [0025](../patches/retroarch/0025-ps3-language-packs.patch) | Menu languages as downloadable packs: only English is compiled in, and **Settings → User Interface → Language** fetches `lang-<number>.pack` from the downloads site ([how](online.md#menu-language)); `scripts/lang-packs.py` builds the packs | Local only |
| [0026](../patches/retroarch/0026-ps3-xmb-assets-download.patch) | The XMB menu's font and menu icons are a download: XMB fetches `xmb-assets.zip` from the downloads site when it starts without its font (the PS3 build has no **Update Assets**); `scripts/xmb-assets.py split` cuts them out of the portable package | Local only |
| [0027](../patches/retroarch/0027-ps3-bezels-download.patch) | The bezels are a download: a game with Display Overlay on whose bezel is missing fetches `bezels.zip` from the downloads site and loads the bezel when it arrives, and **Online Updater → Update Overlays** fetches the same zip; the packages keep only each core's setting that names its bezel | Local only |
| [0028](../patches/retroarch/0028-rsx-clip-menu-at-screen-edges.patch) | RSX driver: menu elements past the screen's edge are clipped instead of mirrored back onto it (Ozone's sidebar tabs reappeared over the system list), and the menu's scissor counts from the top (entries scrolled up showed in the header) | Upstream candidate |
| [0029](../patches/retroarch/0029-rsx-keep-menu-clipping-around-text.patch) | RSX driver: drawing text no longer leaves the scissor on the game's viewport: the menu flickered after leaving a 4:3 game, and text ignored Ozone's clipping | Upstream candidate |
| [0030](../patches/retroarch/0030-ps3-ntfs-exfat-usb-drives.patch) | NTFS and exFAT USB drives, read-only, as `/ntfs0a:/` and `/exfat0:/`: mounted at start, before each core runs, and when the drive list opens, through RetroRSX's [`src/usb-drives`](../src/usb-drives/) library (libntfs_ext and FatFs); the ROMS system lists look there too | Local only |
| [0031](../patches/retroarch/0031-rsx-font-vertex-fence-label.patch) | RSX driver: the font vertex pages fence on a label of their own (197); they shared 198 with the frame textures, so after a game text vertices could be rewritten while the RSX still drew them, the likely cause of flickering menu text on real hardware | Local only |
| [0032](../patches/retroarch/0032-ps3-lists-follow-a-moved-drive.patch) | Game lists, history and favorites follow a drive whose path changed (another USB port, or FAT32 reformatted to NTFS or exFAT): at start, a list whose drive is gone is pointed at the drive that holds its games | Local only |
| [0033](../patches/retroarch/0033-menu-finish-long-playlists-from-a-tab.patch) | Playlists of more than 1024 games load completely when opened from a system's tab or the sidebar; they stopped after 512 with "Loading" as the last row | Local only |
| [0034](../patches/retroarch/0034-rsx-free-video-memory-on-restart.patch) | RSX driver: closing a game no longer loses 40 MB of video memory at 1080p, and the menu's fonts take 20 MB instead of 80; Ozone's icons went missing after a game because the memory was full | Local only |
| [0035](../patches/retroarch/0035-cheevos-big-endian-word-ram.patch) | RetroAchievements read Mega Drive, Sega CD and 32X RAM in the byte order the achievements are written for; on the PS3 the two bytes of each word were the other way round | Upstream candidate |
| [0036](../patches/retroarch/0036-ps3-systems-by-popularity.patch) | The menu lists systems by popularity, PlayStation first, instead of by a manufacturer name it doesn't show ([order](online.md#order-of-the-systems)); other playlists follow in alphabetical order | Local default |
| [0037](../patches/retroarch/0037-ps3-switch-menus-from-the-quick-menu.patch) | **Quick Menu → Menu** switches between Ozone and XMB, and a change takes effect at once, with the game kept open. RGUI is left out of the build: the RSX driver shows a black screen instead of it (seen in RPCS3) | Local only |
| [0038](../patches/retroarch/0038-ps3-keep-settings-changed-in-a-game.patch) | Settings changed during a game (menu, CRT filter, bezels and the rest) stay after it closes. RetroArch does not save its settings while a core has its own (0008), so they went back | Not sent yet |
| [0039](../patches/retroarch/0039-ps3-launcher-leaves-game-lists-to-the-menu.patch) | The launcher no longer makes the system lists: it cannot see NTFS and exFAT drives, so it pointed them at `/dev_hdd0/ROMS` first | Local only |
| [0040](../patches/retroarch/0040-menu-drop-freed-system-icons.patch) | The menu no longer draws a system icon that a list refresh has freed, which could freeze the console at the end of a scan | Local only |
| [0041](../patches/retroarch/0041-ps3-tell-about-a-new-version.patch) | At a start into the menu, looks for a newer RetroRSX in the background and shows what is new, with Remind Me Later and Skip This Version; Settings > Core > Updater Settings turns it off | Local only |
| [0042](../patches/retroarch/0042-rsx-menu-text-in-its-own-width.patch) | RSX driver: letters in the lists and boxes of Ozone and XMB are no longer stretched by a third, and text stays inside its box | Not sent yet |
| [0043](../patches/retroarch/0043-ps3netsrv-network-vfs.patch) | `ps3net://` network VFS backend for PS3 Net Server: browse and stream games from a ps3netsrv share, with `ps3net_server`, `ps3net_port` and `ps3net_timeout` under Settings → Network ([how](ps3netsrv.md)) | Upstream candidate |

### Network and extras (18 December 2026)

- **HTTPS (0011):** RetroArch's own TLS client (`HAVE_SSL`, `HAVE_RETROSSL`,
  `HAVE_CRYPTO`) with its built-in CA list. The PS3 firmware's HTTPS client was
  not used: PKG Manager found it can't reach GitHub (old TLS), and its plain HTTP
  downloads never returned on hardware. The crypto and TLS sources are built as
  objects of their own, so `griffin.o`'s TOC (64 KiB per object) grows by about
  40 bytes instead of 860. Random numbers come from the lv2 kernel
  (`sysGetRandomNumber`) instead of the clock.
- **Online Updater (0012):** `HAVE_ONLINE_UPDATER` and `HAVE_UPDATE_CORES`. The core
  list URL is this version's folder on the downloads site, passed by `scripts/build.sh`
  from `versions.env` (`DOWNLOADS_SITE`, `VERSION`). RetroArch saves that URL with the
  settings, so after an update a saved one is replaced with the new version's. The list
  is `index-extended`, not `.index-extended`.
- **Playlists (0013):** `USRDIR/defaults/playlists` (from `scripts/playlists.py`) are
  copied to the user's playlists for each system whose `ROMS` folder on
  `/dev_usb000`–`007`, an NTFS or exFAT drive (patch 0030) or `/dev_hdd0` holds a file
  or folder, with that path put in.
  With PS3 Net Server configured (0043), a system with no local folder is also seeded
  from `ps3net://<server>/Roms/<system>` (PlayStation from `/PSXISO`) when that
  folder holds something; local wins and an offline server adds nothing. A seeded
  list that is still empty is removed at start when its folder is empty or gone
  (for a `ps3net://` list, only when the server is configured, reachable and the
  folder empty), and comes back once the folder holds something, so the menu shows
  only systems with games.
- **Defaults (0014):** see [online features](online.md). Each costs menu or save
  time on a PS3, still to measure.
- **Thumbnails (0015):** `thumbnails.libretro.com` listed no files and answered 404
  for known names on 18 December 2026, over HTTP and HTTPS. The same files are in
  the [libretro-thumbnails](https://github.com/libretro-thumbnails) repositories
  (`raw.githubusercontent.com/libretro-thumbnails/<system with _>/master/...`).

- **CRT filter (0016):** see `docs/internal/crt-shaders-research.md`. The game quad
  is drawn with a CRT fragment program instead of the plain one; no extra pass.
- **Netplay (0017):** PSL1GHT has no `netinet/tcp.h`, so RetroArch's
  `SET_TCP_NODELAY` compiled to nothing and netplay's small packets waited for
  Nagle's algorithm. lv2 takes `TCP_NODELAY` (1) at `IPPROTO_TCP` like BSD.
  Shipped overrides put PCSX-ReARMed and Genesis Plus GX in lockstep netplay
  (`netplay_lockstep`), as rollback keeps 124 states (540 MB and 128 MB).

The firmware prompt is off by default because OK didn’t resume loading in RPCS3.

Ozone, in its own Basic Black colours, is the default menu (0010), chosen for its look although
it is slower on a PS3; XMB stays one setting away, without a restart (0037). Measured on 18 December 2026 with the
menu idle at 720p: XMB with its own background 58 FPS, Ozone without assets 43 FPS,
Ozone with its assets 30 FPS, and XMB with any wallpaper image, 1080p or 720p, 30 FPS.
The packages ship Ozone's fonts and icons and XMB's Monochrome icons and font, trimmed to
the systems in `cores.txt` by `scripts/xmb-assets.py` (Ozone adds about 6.5 MB). The icons beside
the games come in colour in both menus, from [`assets/game-icons`](../assets/game-icons/README.md): files, not a patch.
Cores may still show their own missing-file messages.

### Fixes from hardware testing

- **No lent video memory:** the RSX driver no longer lends cores its frame
  texture. It is in uncached graphics memory, where the PPU’s `dcbz` instruction
  (used by `memset` and `memcpy`) faults, so PrBoom froze the console at a level
  start. RPCS3 doesn’t emulate that fault. A proper upstream fix would lend cached
  memory instead.
- **Gamepad layout:** the PS3 menu now follows the console’s confirm button by default.
  Existing configurations can override this with `menu_swap_ok_cancel_buttons`. The pad driver
  already puts the console’s confirm button (Cross, or Circle on Japanese consoles) on
  OK, and RetroArch’s default swap turned it back, so Cross went back and Circle
  confirmed. Upstream candidate.
- **Shipped per-core defaults:** on start, RetroArch copies any file in
  `USRDIR/defaults/config` the user doesn’t have to their config folder. RetroRSX
  uses it to turn threaded video on for Beetle VB, PUAE and vitaQuake 2. The files
  are in [defaults/config](../defaults/config).

### Core fixes

- DOSBox-SVN: libco fix, and 5,000 fixed CPU cycles by default on the PS3 (the
  default 10,000 ran at half speed).
- PCSX-ReARMed: PSL1GHT `MAXPATHLEN` fix, interpreter fallback when the dynarec
  can’t start, and two dynarec (lightrec) fixes for the PS3’s 64-bit PowerPC
  calling convention. The 240p Test Suite reached 59.9 FPS on Cobra, up from
  about 20 FPS with the interpreter. See the [lightrec diagnosis](internal/ps1-dynarec.md).
- ECWolf: big-endian build flag.
- vitaQuake 2: shrink each memory hunk to what it uses, so the game doesn’t run out
  of memory, and render at 320×240 by default on the PS3 (17 FPS at 960×544).
- blueMSX: fall back to the free C-BIOS when the MSX system ROM is missing. Its info
  file marks that ROM optional.
- Build fixes in [each core’s patch folder](../patches/cores/).

[system-files.txt](../system-files.txt) lists the free system files the package
includes for each core, such as blueMSX’s database and C-BIOS machines.

## Known issues

After a failed network load, restart RetroRSX before sending another
`LOAD_CONTENT` or `LOAD_CORE`. Menu loads still work. Keyboard input also
needs testing because of the loop errors below.

## Planned work

1. **Keyboard input:** fix the two inner loops in `input/drivers/ps3_input.c`,
   which increment `i` instead of `k` and count ports instead of key codes.
2. **GCC 13 build flag:** add `-mno-sum-in-toc` to `Makefile.psl1ght` to avoid
   `griffin.o` TOC overflow. The build script currently passes it to Make.
3. **Network commands** — Recover after failed loads without restarting.

## Core patch index

- **FBNeo** — [0001-psl1ght-keep-zlib-byte](../patches/cores/FBNeo/0001-psl1ght-keep-zlib-byte.patch), [0002-ps3-code-cache-malloc](../patches/cores/FBNeo/0002-ps3-code-cache-malloc.patch)
- **Gearboy** — [0001-ps3-unhide-snprintf](../patches/cores/Gearboy/0001-ps3-unhide-snprintf.patch)
- **Gearsystem** — [0001-ps3-unhide-snprintf-miniz-stdio](../patches/cores/Gearsystem/0001-ps3-unhide-snprintf-miniz-stdio.patch)
- **Mu** — [0001-psl1ght-no-fs-external](../patches/cores/Mu/0001-psl1ght-no-fs-external.patch)
- **blueMSX-libretro** — [0001-cbios-when-system-rom-missing](../patches/cores/blueMSX-libretro/0001-cbios-when-system-rom-missing.patch)
- **cannonball** — [0001-ps3-std-log-cxx-only](../patches/cores/cannonball/0001-ps3-std-log-cxx-only.patch)
- **dosbox-svn** — [0001-psl1ght-target](../patches/cores/dosbox-svn/0001-psl1ght-target.patch), [0002-include-string-h](../patches/cores/dosbox-svn/0002-include-string-h.patch), [0003-psl1ght-missing-libc](../patches/cores/dosbox-svn/0003-psl1ght-missing-libc.patch), [0004-libco-keep-entry-toc](../patches/cores/dosbox-svn/0004-libco-keep-entry-toc.patch), [0005-psl1ght-5000-cycles](../patches/cores/dosbox-svn/0005-psl1ght-5000-cycles.patch)
- **ecwolf** — [0001-psl1ght-big-endian](../patches/cores/ecwolf/0001-psl1ght-big-endian.patch)
- **fbalpha2012_neogeo** — [0001-burner-include-stdio](../patches/cores/fbalpha2012_neogeo/0001-burner-include-stdio.patch)
- **fuse-libretro** — [0001-psl1ght-include-path](../patches/cores/fuse-libretro/0001-psl1ght-include-path.patch)
- **libretro-crocods** — [0001-psl1ght-include-path](../patches/cores/libretro-crocods/0001-psl1ght-include-path.patch)
- **libretro-uae** — [0001-ps3-semaphores](../patches/cores/libretro-uae/0001-ps3-semaphores.patch), [0002-psl1ght-no-dlopen](../patches/cores/libretro-uae/0002-psl1ght-no-dlopen.patch), [0003-psl1ght-skip-sony-time-headers](../patches/cores/libretro-uae/0003-psl1ght-skip-sony-time-headers.patch), [0004-psl1ght-pthreads](../patches/cores/libretro-uae/0004-psl1ght-pthreads.patch), [0005-psl1ght-include-path](../patches/cores/libretro-uae/0005-psl1ght-include-path.patch)
- **mame2003-libretro** — [0001-declare-strcasecmp](../patches/cores/mame2003-libretro/0001-declare-strcasecmp.patch)
- **mame2003-plus-libretro** — [0001-declare-strcasecmp](../patches/cores/mame2003-plus-libretro/0001-declare-strcasecmp.patch)
- **mrboom-libretro** — [0001-psl1ght-build-ibxm](../patches/cores/mrboom-libretro/0001-psl1ght-build-ibxm.patch)
- **neocd_libretro** — [0001-psl1ght-own-stol](../patches/cores/neocd_libretro/0001-psl1ght-own-stol.patch), [0002-psl1ght-unhide-vsnprintf](../patches/cores/neocd_libretro/0002-psl1ght-unhide-vsnprintf.patch)
- **nestopia** — [0001-ps3-stdint-limits](../patches/cores/nestopia/0001-ps3-stdint-limits.patch)
- **pcsx_rearmed** — [0001-dynarec-init-fallback](../patches/cores/pcsx_rearmed/0001-dynarec-init-fallback.patch), [0002-psl1ght-maxpathlen](../patches/cores/pcsx_rearmed/0002-psl1ght-maxpathlen.patch), [0003-lightrec-elfv1-function-descriptors](../patches/cores/pcsx_rearmed/0003-lightrec-elfv1-function-descriptors.patch)
- **picodrive** — [0001-ps3-optional-ps3mapi](../patches/cores/picodrive/0001-ps3-optional-ps3mapi.patch)
- **scummvm** — [0001-ps3-fix-build](../patches/cores/scummvm/0001-ps3-fix-build.patch)
- **stella** — [0001-psl1ght-set-cc](../patches/cores/stella/0001-psl1ght-set-cc.patch)
- **theodore** — [0001-static-build-m3u-file](../patches/cores/theodore/0001-static-build-m3u-file.patch)
- **vice-libretro** — [0001-ps3-need-strcasestr](../patches/cores/vice-libretro/0001-ps3-need-strcasestr.patch), [0002-ps3-headers-before-macros](../patches/cores/vice-libretro/0002-ps3-headers-before-macros.patch), [0003-ps3-include-math-from-c](../patches/cores/vice-libretro/0003-ps3-include-math-from-c.patch), [0004-ps3-pthread-types-sony-only](../patches/cores/vice-libretro/0004-ps3-pthread-types-sony-only.patch), [0005-psl1ght-archive-like-ps3](../patches/cores/vice-libretro/0005-psl1ght-archive-like-ps3.patch), [0006-psl1ght-skip-sony-time-headers](../patches/cores/vice-libretro/0006-psl1ght-skip-sony-time-headers.patch), [0007-psl1ght-include-path](../patches/cores/vice-libretro/0007-psl1ght-include-path.patch)
- **vitaquake2** — [0001-psl1ght-shrink-hunks](../patches/cores/vitaquake2/0001-psl1ght-shrink-hunks.patch), [0002-psl1ght-320x240-default](../patches/cores/vitaquake2/0002-psl1ght-320x240-default.patch)
- [Core metadata · 0001-bluemsx-msx-rom-optional](../patches/core-info/0001-bluemsx-msx-rom-optional.patch)
