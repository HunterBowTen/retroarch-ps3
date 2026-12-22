# Feature research for 0.2.0

The feature list as planned, then the research.

The next features, chosen on 21 December 2026, are in [the plan for 0.2.0](plan-0.2.0.md).

## The feature list (18 December 2026)

What the PS3 build can and can't do today, from its compile flags (`Makefile.psl1ght` at
677d663) and the RSX driver: **no HTTPS** (`HAVE_SSL` is missing), **no shaders** (the RSX
driver has no shader interface, though the GPU runs fragment programs), **no audio mixer** (`HAVE_AUDIOMIXER` is missing). It does
have networking, cheevos code, overlays, rewind, cheats, screenshots and gfx widgets.
The research on each item is below.

| # | Feature | What the user gets | Status on the PS3 | Cost or risk |
| --- | --- | --- | --- | --- |
| 1 | Playlists per system | Games under each system in XMB with system icons, instead of folder browsing | Done: 35 shipped playlists for the `ROMS` layout (patch 0013) | Refresh per list; hardware test |
| 2 | Resume where you left off | Auto save state on exit, auto load on start | Done for light cores (per-core overrides) | Quit timing on hardware |
| 3 | Rewind | Hold a button to go back in time | In the build | CPU and memory; per core, 8/16-bit only, needs speed tests |
| 4 | Bezels (overlays) | Artwork around 4:3 games on 16:9 TVs | The RSX driver supports overlays | Likely the same full-screen image cost as the wallpaper: test in game |
| 5 | Cheats | RetroArch's cheat database | Online Updater → Update Cheats (not shipped) | Untested |
| 6 | Netplay | Two to four players over the network | Fork bug fixed (patch 0019), announce off by default, lockstep for heavy cores | Two-console test |
| 7 | HTTPS (RetroArch's own TLS) | Unlocks 8, 9 and 10 | Done (patch 0011) | TOC no longer a limit: see [toc-limit.md](toc-limit.md) |
| 8 | Core downloader | Install cores from the menu: the portable package's missing piece | Done: cores-only zips and index on the GitHub release (patch 0012) | Works once v0.1.0 is published |
| 9 | RetroAchievements | Achievements for retro games | Done: HTTPS, off until the user logs in | Login test on hardware |
| 10 | Box art (thumbnails) | Covers in playlists | Done: on by default, from libretro-thumbnails on GitHub (patches 0014, 0015) | Menu FPS with images |
| 11 | Faster menu images | Wallpapers, thumbnails and bezels at 60 FPS | RSX driver work | Find why a full-screen texture costs a frame |
| 12 | Menu sounds | PS3-like menu sounds | Needs the audio mixer | Build size, TOC |
| 13 | CRT shaders | Scanlines, CRT look | Done: Settings → Video → Scaling → CRT Filter (patch 0016), checked in RPCS3 | FPS on hardware |
| 14 | webMAN XMB integration | Start games from the PS3's own XMB | webMAN MOD lists ROMs on the XMB for RetroArch | Whether it can target RRSX00001 |


Research of 18 December 2026. RetroArch source is quoted at the pin `677d663` (read with
`git show 677d663:<path>` in the reference clone). Line numbers are at that commit. Nothing
was run on the PS3. Anything marked **unverified** was not checked against code or a test.

## Summary

| # | Feature | Works now? | Effort | Value |
| --- | --- | --- | --- | --- |
| 1 | Playlists per system | Settings only (Manual Scan); pre-made playlists need no code | S | High |
| 2 | Resume where you left off | Settings only | S | High |
| 3 | Rewind | Settings only, per core | S (plus speed tests) | Medium |
| 4 | Bezels | Works, but probably costs the same as the wallpaper | S after #11 | Medium |
| 5 | Cheats | Works; files must be copied | S | Medium |
| 6 | Netplay | Works between a PS3 and RPCS3 (21 December 2026); two PS3s untested | M to test | Low |
| 7 | HTTPS | Needs a build change; measured TOC cost +832 bytes | M | Lets 8 use GitHub releases |
| 8 | Core downloader | Needs a build change (+16 TOC bytes); plain HTTP or HTTPS | M | High for the portable package |
| 9 | RetroAchievements | Settings only, over plain HTTP | S to test | Medium |
| 10 | Box art | Manual copy works; per-game download over HTTP is compiled in | S | Medium, blocked by #11 |
| 11 | Faster menu images | Needs driver work; one test needs none | S test, M fix | High (unlocks 4 and 10) |
| 12 | Menu sounds | Needs a build change | M | Low |
| 13 | CRT shaders | Not possible with the RSX driver | L to XL | Medium, too big for 0.2.0 |
| 14 | webMAN MOD XMB | Not today: webMAN only knows three title IDs | S in webMAN, M overall | Medium |

Three findings change the plan above:

- **HTTPS is not needed for 8, 9 and 10.** Without `HAVE_SSL`, RetroArch talks to
  `http://retroachievements.org` and `http://thumbnails.libretro.com` (see 9 and 10), and
  the core updater takes any URL. The missing pieces are the Online Updater build flags and a
  plain-HTTP host for our cores. GitHub releases are HTTPS only.
- **The pin has no `deps/mbedtls`.** HTTPS at this pin is RetroArch's own TLS client
  (`HAVE_RETROSSL` on `libretro-common/crypto`). See 7.
- **HTTPS is cheap in TOC.** Compiling griffin at the pin with the TLS client adds 832
  bytes of TOC (about 100 entries) and 0.42 MB of code. The Online Updater flags add 16
  bytes. Whether the real build has that room is the one number to check (see 7).

## 1. Playlists per system

**What the user gets:** Each system as its own column in XMB, with its icon, listing the games.
Today the user browses folders with Load Content.

**Status: settings only.** Manual Scan is compiled in (`griffin/griffin.c:2209` includes
`manual_content_scan.c`). The database scanner (Scan Directory) is not: the PS3 Makefile does
not define `HAVE_LIBRETRODB` (`Makefile.psl1ght:89-127`), so `.rdb` files are not read at all.

**Database files: not needed, and not usable.** Without `HAVE_LIBRETRODB` the Manual Scan
"System Name" list offers only *Content Directory*, *Custom* and *Auto*; the list of database
names is inside `#ifdef HAVE_LIBRETRODB` (`manual_content_scan.c:1847`). All libretro `.rdb`
files are 54 MB as a zip (`database-rdb.zip` on the buildbot, 53,666,789 bytes). Enabling
`HAVE_LIBRETRODB` adds `libretro-db/*` and `task_database_info.c` to griffin
(`griffin/griffin.c:2168-2175`, `2019-2022`); its TOC cost is in 7.

**The catch:** XMB picks a column's icon from the playlist's file name. With *Content
Directory* the playlist for `ROMS/snes` is `snes.lpl` and gets a generic icon; the icon needs
`Nintendo - Super Nintendo Entertainment System.lpl`. Typing that with the on-screen keyboard
(*Custom*) is slow.

**Proposal: ship pre-made playlists.** A playlist records its scan settings, and
*Settings > Playlists > Manage Playlists > (playlist) > Refresh Playlist* re-runs the scan from
them (`playlist.c:2549-2622` writes `scan_content_dir`, `scan_file_exts`,
`scan_search_recursively`, `scan_search_archives` and others; `menu_displaylist.c:7896`
adds *Refresh Playlist*). So the package can ship one empty playlist per system in
`docs/usb-drives.md`'s layout, named after the libretro database name, with:

- `scan_content_dir`: `/dev_usb000/ROMS/<folder>`
- `scan_file_exts`: the extensions from the core's info file
- `default_core_path`: the system's rank 1 SELF, so a game starts in the right core; playlist
  launch into another core works through patch 0002 (relaunch with the content as argv)

Open points:

- Refresh is one step per system. A small patch could refresh the shipped playlists at
  start-up when the folder exists. Effort M, and a start-up cost on a big USB drive.
- Playlists live in the user's folder (patch 0004). They would be seeded like the core
  overrides of patch 0008 (copied only when missing).
- A drive on `/dev_usb001` needs a second set or an edit. **Unverified:** whether an empty
  playlist without the `items` array loads.
- The Monochrome icons are trimmed to our systems already (`scripts/xmb-assets.py`), and the
  icon file names are the database names, so the names are known.

**Effort:** S for playlists in the package (a script beside `xmb-assets.py`), M for
auto-refresh. **Risk:** low; wrong extensions only miss files.

## 2. Resume where you left off

**What the user gets:** Leaving a game (Quit, Close Content, or PS button > Quit Game) saves a
state; starting it again loads it.

**Status: settings only.**

| Setting | Default at the pin | For resume |
| --- | --- | --- |
| `savestate_auto_save` | false (`config.def.h:1794`) | true |
| `savestate_auto_load` | false (`config.def.h:1795`) | true |
| `savestate_auto_index` | false (`config.def.h:1755`) | leave |
| `savestate_thumbnail_enable` | (key at `configuration.c:3085`) | leave off: a screenshot per save, and see 11 |

The auto state is written on close content (`retroarch.c:3720-3725`), on core unload
(`retroarch.c:4768`) and on quit (`retroarch.c:11607`). The PS button's Quit Game is
`CELL_SYSUTIL_REQUEST_EXITGAME`, which the PS3 frontend turns into a normal shutdown
(`frontend/drivers/platform_ps3.c:225-247`), so it should save too. **Unverified on hardware:**
how long the system waits after Quit Game before it kills the process, against a slow USB
save.

Caveats per core:

- **PCSX-ReARMed:** states are several MB (**unverified size**, about 4.5 MB is typical),
  a visible pause on exit to USB.
- **PUAE, VICE, DOSBox-SVN, desmume2015, mame2010:** large or fragile states. DOSBox-SVN
  and the MAME cores are known for weak save-state support upstream (**unverified** at our
  pins). Keep them off.
- **Cores with SRAM saves:** the state loads over the in-game save. A player who saved in
  the game and then loads the auto state is fine; one who expects a cold boot is surprised.
  A *Restart* in the Quick Menu gives the cold boot.

**How to ship:** two choices.

- Per-core overrides in `defaults/config/<core name>/<core name>.cfg` for tested cores
  (patch 0008 copies files the user lacks, at every start). A user who already has that
  core's override file does not get the new keys.
- Or a `config.def.h` default under `__PS3__` in a patch like 0010, then per-core overrides
  that switch it off for the cores above.

**Effort:** S. **Risk:** low to medium (bad states in a few cores).

## 3. Rewind

**What the user gets:** Hold a button to play backwards.

**Status: settings only.** `HAVE_REWIND` is set and `state_manager.c` is in griffin
(`griffin/griffin.c:1580-1581`).

| Setting | Default at the pin |
| --- | --- |
| `rewind_enable` | false (`config.def.h:1648`) |
| `rewind_buffer_size` | 20 MiB (`config.def.h:1665`) |
| `rewind_buffer_size_step` | 10 MB (`config.def.h:1668`) |
| `rewind_granularity` | 1 frame (`config.def.h:1671`) |

Rewind serializes the whole state every `rewind_granularity` frames and stores the
difference. The cost per frame is roughly a copy and a compare of the state size. The PS3 has
256 MB of main memory, so a 20 MiB buffer is fine; the CPU time is the question.

Rough state sizes (**unverified**, upstream typical values, measure on the pins):

| Cores | State size | Fit for rewind |
| --- | --- | --- |
| Nestopia, FCEUmm, QuickNES, Gambatte, Gearboy, TGB Dual, Genesis Plus GX (SMS/GG), Stella 2014, ProSystem, Handy, Beetle NeoPop, Beetle WonderSwan, FreeIntv, vecx | tens of KB | Good candidates: granularity 1 |
| Beetle PCE Fast, Beetle SuperGrafx, Beetle VB, Snes9x 2002/2005/2010, Genesis Plus GX (MD), PicoDrive | 100 KB to 1 MB | Try granularity 2 to 4 |
| Snes9x, mGBA, gpSP, VBA Next | about 0.5 MB, and the cores already use most of the frame | Test first |
| PCSX-ReARMed, desmume2015, PUAE, VICE, DOSBox, MAME and FB Alpha cores, NeoCD, ports | MB-sized or slow | No |

**How to ship:** `rewind_enable = "true"` (and a granularity) in per-core overrides seeded by
patch 0008, only for cores that keep full speed with it on a PS3. A rewind hotkey must be
bound on the pad. **Unverified:** the PS3 default bind for `input_rewind`; it is a keyboard
key on most platforms. RetroAchievements hardcore mode turns rewind off.

**Effort:** S to configure, plus one speed run per core on the test matrix. **Risk:** frame
drops in cores that were near the limit.

## 4. Bezels (overlays)

**What the user gets:** Artwork in the black bars of 4:3 games on a 16:9 TV.

**Status: works, but likely slow.** The RSX driver implements the overlay interface
(`gfx/drivers/rsx_gfx.c:2884-2893`). Each overlay image is drawn per frame as a full quad
with alpha blending, from a linear (unswizzled) A8R8G8B8 texture in RSX memory, with a depth
clear per draw (`rsx_gfx.c:2642-2668` for the draw, `rsx_render_overlay` at `2867-2882`,
texture format at `1373-1380`). That is the same kind of draw as the XMB wallpaper (see 11),
so the same cost is likely.

There is a second cost in game: with an overlay on, `sync_ui` is true
(`rsx_gfx.c:3118-3125`), and the driver then waits for the flip after every frame
(`rsx_gfx.c:3323`). Without an overlay the core's next frame overlaps the flip. So a bezel
removes that overlap even if the draw itself were free. Cores near the limit (Snes9x, mGBA,
PCSX-ReARMed) would lose speed. **Unverified on hardware.**

**Packs and licences:**

| Pack | Licence | Notes |
| --- | --- | --- |
| [libretro/overlay-borders](https://github.com/libretro/overlay-borders) | MIT (repository) | 16:9 sets, for example "NyNy77 1080 Bezel"; 265 MB repository; last change 2022 |
| [libretro/common-overlays](https://github.com/libretro/common-overlays) `borders/` | CC BY 4.0 | Simple borders; the buildbot `overlays.zip` is 28 MB with gamepad overlays |
| [The Bezel Project](https://github.com/thebezelproject/BezelProject) | None stated | Console artwork; redistribution rights unclear; do not ship |

Console artwork shows trademarks whatever the repository licence says. Point users to a pack
rather than ship one.

**Settings:** `input_overlay_enable`, `input_overlay` (path to a `.cfg`),
`input_overlay_hide_in_menu`, `input_overlay_behind_menu` (`configuration.c:2350`,
`3171-3176`). The overlay directory is `USRDIR/overlays`
(`frontend/drivers/platform_ps3.c:270-272`).

**Effort:** S after 11 is fixed. **Risk:** game speed (the flip wait), memory (a 1080p
overlay is 8 MB of RSX memory as A8R8G8B8).

## 5. Cheats

**What the user gets:** Game cheats from RetroArch's database, applied from the Quick Menu.

**Status: works; files must be copied.** `HAVE_CHEATS` is set and `cheat_manager.c` is in
griffin (`griffin/griffin.c:295-296`). The cheat folder is `USRDIR/cheats`
(`frontend/drivers/platform_ps3.c:285-287`, key `cheat_database_path` at
`configuration.c:2283`). Without the Online Updater (see 8) there is no *Update Cheats*; the
user copies `cht/<System>/` folders there and picks a file in *Quick Menu > Cheats > Load Cheat
File*.

**Source:** [libretro-database](https://github.com/libretro/libretro-database) `cht/`, licence
CC BY-SA 4.0 (repository licence). The buildbot `cheats.zip` is 39 MB
(39,430,637 bytes, 17 December 2026). Unpacked `cht/` is 180 MB in 28,717 files. For our
systems (from the GitHub tree, 18 December 2026):

| Systems | Size |
| --- | --- |
| Nintendo DS | 95 MB |
| PlayStation | 17 MB |
| SNES | 7.3 MB |
| NES and FDS | 4.2 MB |
| Mega Drive | 3.7 MB |
| MSX and MSX2 | 3.6 MB |
| ZX Spectrum | 2.9 MB |
| Game Boy and Game Boy Color | 3.6 MB |
| GBA | 0.8 MB |
| Master System, Game Gear, 32X | 1.2 MB |
| All others we ship | under 1 MB |

All our systems without Nintendo DS come to about 45 MB in 20,000 small files. Shipping that
in the PKG would make installs slow (many small files on the PS3 HDD). Better: document the
copy, or offer a separate cheats zip per release.

Settings worth a default: `apply_cheats_after_load`, `apply_cheats_after_toggle`
(`configuration.c:3077-3078`, both false by default).

**Effort:** S (docs, or a zip in the release). **Risk:** low; licence needs attribution and
share-alike for the files.

## 6. Netplay

**What the user gets:** Two players over the network, one hosting.

**Status: works between a PS3 and RPCS3** ([test of 21 December 2026](features-test-note.md#netplay-21-december-ps3-and-rpcs3-both-ways)); two PS3s untested. `HAVE_NETWORKING` brings in `netplay_frontend.c`,
LAN scan and NAT traversal (`griffin/griffin.c:1876-1898`). Sockets work on the PS3
(`net_socket.c` and `net_compat.c` have PS3 paths), `HAVE_THREADS` is set, and patch 0002
keeps the `-H`/`-C` netplay arguments untouched. The lobby and the relay servers use plain
TCP, so no HTTPS is needed.

Limits:

- Both sides need the same core at the same version and the same content. Other platforms'
  builds of a core are often a different version, so PS3 to PC works only when the versions
  match. PS3 to PS3 is the realistic case.
- Netplay rolls back by loading states, so it costs like rewind, or more. Only the cheap
  cores of 3 are candidates.
- No PS3 netplay reports were found (searched 18 December 2026). **Unverified** in practice.

**Effort:** M to test (two consoles). **Risk:** low to ship as is; low value.

## 7. HTTPS

**What it means at the pin.** There is no bundled mbedTLS: `deps/` at `677d663` has no
`mbedtls` folder. `Makefile.common:678-690` says "Nothing is bundled": the choices are

- `HAVE_RETROSSL`: RetroArch's own TLS 1.2 and 1.3 client on the clean-room crypto in
  `libretro-common/crypto` (`net_socket_ssl_retro.c` header comment);
- `HAVE_BEARSSL` or a system mbedTLS: linked libraries, which PSL1GHT does not provide.

Vita, Switch, 3DS and others build `HAVE_RETROSSL` with `HAVE_CRYPTO`
(`Makefile.vita:83-86`). For the PS3 this needs `-DHAVE_SSL -DHAVE_RETROSSL -DHAVE_CRYPTO` in
`Makefile.psl1ght`'s flags (patch) or in our `RA_CFLAGS`.

**What griffin adds:** `libretro-common/crypto/{crypto,kdf,pk,x509}.c` under `HAVE_CRYPTO`
(`griffin/griffin.c:301-307`), `net_socket_ssl_retro.c` and `network/tls_log.c`
(`griffin/griffin.c:2187-2191`), and `net/cacert.h` (a CA bundle, 708 KB of source, mostly
read-only data). Source sizes: crypto 281 KB, TLS client 117 KB.

**Entropy:** on the PS3, `kdf.c:544-560` seeds its random numbers from the clock and stack
addresses ("Weak, and the only thing available"). The PS3 has a kernel random-number
syscall (lv2 syscall 984, `sys_ss_random_number_generator`, **unverified** in PSL1GHT's
headers); a small patch could use it.

**TOC:** measured by compiling `griffin.c` at the pin with PSL1GHT's GCC 13 and
`-mno-sum-in-toc`, without our patches (their own TOC cost is small):

| Variant | Extra flags | `.toc` bytes | Of 64 KiB | Change | Code and data |
| --- | --- | --- | --- | --- | --- |
| base | none (the PS3 flags plus `HAVE_COMMAND`, `HAVE_NETWORK_CMD`) | 62,944 | 96.0% | | 7.74 MB |
| ssl | `HAVE_SSL HAVE_RETROSSL HAVE_CRYPTO` | 63,776 | 97.3% | +832 | +0.42 MB |
| updater | `HAVE_ONLINE_UPDATER HAVE_UPDATE_CORES HAVE_UPDATE_ASSETS HAVE_UPDATE_CORE_INFO` | 62,960 | 96.1% | +16 | +4 KB |
| mixer | `HAVE_AUDIOMIXER HAVE_RWAV` | 64,136 | 97.9% | +1,192 | +0.26 MB |
| rdb | `HAVE_LIBRETRODB` | 65,080 | 99.3% | +2,136 | +0.34 MB |

The base here is 96%, not the 91% in the build notes: these objects were built from the
unpatched pin, with `ppu-objdump -h`'s `.toc` size. Use the changes, not the totals. HTTPS
costs only about 100 TOC entries (832 bytes): with `-mno-sum-in-toc` the crypto tables are
reached through section anchors rather than one TOC entry each. It fits if the real build
has 832 bytes left; **verify** with the real build's numbers. The Online Updater is almost
free: the core updater code is already compiled under `HAVE_NETWORKING`; the flags only add
menu entries. The audio mixer costs more TOC than HTTPS, and the database scanner most of
all: at the real build's 91% it would just fit, with nothing left for anything else.

**Mitigations if it does not fit:**

- `-mminimal-toc`: one TOC pointer per object to a private table; costs one extra load per
  global access. Our build already needs libco's TOC kept (patch 0001), so test it with the
  libco switch.
- Split crypto and TLS out of griffin into their own object files. Each object has its own
  64 KiB TOC limit; the linker merges them into TOC groups. **Risk:** the scummvm and fbneo
  notes in `cores.txt` say relocations fail at a TOC group boundary, so more groups may hit
  the same linker failure.
- `-mcmodel=medium` or `large`: GCC 13 on 64-bit PowerPC supports it, and it removes the
  64 KiB limit for data addressed through the TOC. **Unverified** with PSL1GHT's linker
  script and the SELF tools.

**PSL1GHT's own SSL:** PSL1GHT does ship `libssl.a`, `libhttp.a` and headers (`ssl/ssl.h`,
`http/http.h`, `http/https.h` in the toolchain). They wrap the firmware's `cellSsl` and
`cellHttp` modules. `ssl.h` has only init and certificate helpers; the TLS session itself is
inside `cellHttp`. RetroArch's `net_http.c` wants a socket-level TLS API (`ssl_socket_*`), so
using the firmware would mean a second HTTP transport for `https://` URLs, not a drop-in
backend. The firmware's TLS versions and CA list are old (**unverified**: no source found for
which TLS version firmware 4.9x speaks); `httpsInit` takes our own CA list.

**Effort:** M if the real build has the 832 bytes, L if it does not. **Risk:** the TOC limit; HTTPS speed on the
PPU (a handshake with RSA or ECDSA costs CPU time).

## 8. Core downloader

**What the user gets:** *Online Updater > Core Downloader*: install or update cores from the
menu. The portable package becomes usable without a PC.

**How it works at the pin:**

- The menu entry needs `HAVE_ONLINE_UPDATER` and `HAVE_UPDATE_CORES`
  (`menu/menu_displaylist.c:9578-9586`, `17602-17612`, `menu_displaylist_online_updater_shown`
  at `17776`). `Makefile.psl1ght` sets neither, so the Online Updater is hidden on the PS3
  today. The 3DS, also a static platform with one executable per core, sets both
  (`Makefile.ctr:208`).
- The URL is `core_updater_buildbot_cores_url` (`configuration.c:2274`); the PS3 default is
  empty (`config.def.h:2387`). The updater reads `<url>/.index-extended` (lines of date, CRC
  and file name; `tasks/task_core_updater.c:711`) and downloads `<url>/<name>.zip`.
- A zip is extracted into the cores folder (`tasks/task_core_updater.c:1182-1205`), and the
  core's info file is looked up in the info folder (`core_updater_list.c:640-700`).

**Fit with our releases:**

- Our per-core zips are laid out like USRDIR (`cores/`, `info/`, system files). The updater
  would put `cores/x.SELF` into `cores/cores/`. We need a second zip per core with only the
  SELF at the root, and the info files shipped in the package (or `HAVE_UPDATE_CORE_INFO`).
- Static build: each "core" is a whole RetroArch SELF. Replacing the running core's SELF is
  the case to test.
- **Plain HTTP is enough** for the protocol: `net_http` speaks HTTP without `HAVE_SSL`, and
  the buildbot itself still serves HTTP (checked: `http://buildbot.libretro.com/...`
  answered 200 on 18 December 2026). But **GitHub redirects HTTP to HTTPS**
  (`http://github.com` answers 301 to `https://`), and release downloads are HTTPS only. So
  without 7 we need an HTTP mirror: for example GitHub Pages on a custom domain with "Enforce
  HTTPS" off (github.io itself forces HTTPS), or any static host that serves HTTP.
  **Unverified:** whether `net_http` follows a redirect to HTTPS and fails cleanly.
- Integrity over plain HTTP rests on the CRC in `.index-extended`. RetroArch has
  `HAVE_CORE_SIGNATURES` (`griffin/griffin.c:1647-1655`), which needs `HAVE_CRYPTO`: a way to
  get signed cores without HTTPS. **Unverified** how it is configured.

**TOC:** see 7 (the "updater" row).

With HTTPS (7) the updater could read GitHub release assets directly. GitHub answers a
release download with a redirect to `objects.githubusercontent.com`, so `net_http` must
follow it (**unverified**).

**Effort:** M (flags, a release index, a host, a test on hardware). **Risk:** TOC;
hosting; a broken download replacing a working core (the updater can keep a backup,
`core_updater_auto_backup`).

## 9. RetroAchievements

**What the user gets:** Achievements, leaderboards and rich presence on retroachievements.org.

**Status: settings only, over plain HTTP.** `HAVE_CHEEVOS` is set and rcheevos is in griffin
(`griffin/griffin.c:223-283`). Without `HAVE_SSL` the host is
`http://retroachievements.org` (`cheevos/cheevos.c:2091-2099`). The server still answers
plain HTTP: a request to `http://retroachievements.org/dorequest.php` on 18 December 2026
returned JSON (`"unsupported_client"` for curl's user agent), not a redirect. **Unverified:**
login from the PS3 build, and whether the server accepts RetroArch's PS3 user agent.

Requirements and costs:

- Login sends the password over plain HTTP. After the first login RetroArch keeps a token
  (`cheevos_token`, `configuration.c:2187`). Say this in the docs, or wait for 7.
- Hardcore mode (on by default, `configuration.c:3038`) disables save states, rewind,
  cheats and slow motion.
- rcheevos reads core memory every frame: small for 8 and 16-bit systems. Badge images are
  downloaded and drawn: another image cost in the menu (see 11).

Cores in our build listed by RetroAchievements
([emulator support page](https://docs.retroachievements.org/general/emulator-support-and-issues.html),
read 18 December 2026): FCEUmm, QuickNES, Snes9x, Gambatte, Gearboy, mGBA, VBA Next, Beetle
VB, Genesis Plus GX, PicoDrive (some 32X games), FinalBurn Neo (some boards), NeoCD, Beetle
NeoPop, Beetle PCE Fast (not SuperGrafx), Beetle SuperGrafx, Stella, Stella 2014, ProSystem,
Handy, Beetle WonderSwan, blueMSX, FreeIntv (crashes on reset), vecx, Caprice32. The page's
changelog says DeSmuME 2015 was removed. Not listed there (**unverified**): Nestopia, Snes9x
2002/2005/2010, TGB Dual, gpSP, FB Alpha 2012, PCSX-ReARMed, Atari800, PUAE, VICE, Fuse,
DOSBox, MAME.

**Effort:** S to test. **Risk:** password over HTTP; menu image speed.

## 10. Box art (thumbnails)

**What the user gets:** Box art, title screens and snapshots beside playlist entries.

**Where they go:** `USRDIR/thumbnails/<playlist name>/Named_Boxarts/<entry label>.png`
(`frontend/drivers/platform_ps3.c:288-290`), with `Named_Snaps` and `Named_Titles` beside it.
The playlist name is the database name from 1, so pre-made playlists help here too. Entry
labels must match the thumbnail file names (characters `&*/:`<>?\|` become `_`).

**Manual copy works today.** Source:
[libretro-thumbnails](https://github.com/libretro-thumbnails/libretro-thumbnails), one
repository per system.

**Download:** per-entry *Download Thumbnails* in the playlist entry menu is under
`HAVE_NETWORKING` only (`menu/menu_displaylist.c:6900-6927`), and `task_pl_thumbnail_download.c`
is in griffin (`griffin/griffin.c:1898`). Without `HAVE_SSL` it uses
`http://thumbnails.libretro.com` (`file_path_special.h:57-59`). The whole-playlist
downloader is in the Online Updater (`HAVE_ONLINE_UPDATER`, see 8). `network_on_demand_thumbnails`
(default false, `config.def.h:1914`) downloads as you scroll.
**Unverified:** on 18 December 2026 the server answered over HTTP but returned 404 for two
known file names, over HTTP and HTTPS alike; the server layout may have changed.

**Menu FPS risk:** high. A thumbnail is a texture drawn every frame, like the wallpaper. Box
art is smaller than full screen, so it may cost less. Test with 11.

**Effort:** S (docs) now. **Risk:** menu speed.

## 11. Faster menu images

**What the user gets:** A wallpaper, thumbnails and bezels without dropping to 30 FPS.

**How the driver draws a menu image** (`gfx/drivers/rsx_gfx.c` at the pin):

- Textures are loaded once (`rsx_load_texture_data`, `1418-1430`) into RSX local memory as
  **linear** A8R8G8B8 with **one mip level** (`rsx_texture_describe`, `1373-1380`).
- Every gfx_display draw (`gfx_display_rsx_draw`, `543-660`) sets the viewport, invalidates
  the texture cache (`595`), reloads texture state, writes the vertices, reloads the vertex
  program and **clears the depth buffer** (`657`) before drawing. XMB makes dozens of these
  draws per frame (icons, text boxes).
- XMB draws its background with blending on in both cases (`menu/drivers/xmb.c:8465-8491`):
  a 1x1 white texture tinted with the theme gradient when there is no wallpaper, the
  wallpaper texture when there is one. Same quad, same blending: the only difference is the
  texture fetch from a large linear image.
- In the menu, the frame waits for the previous flip before drawing (`rsx_gfx.c:3134-3139`)
  and again for its own flip after presenting (`3323`, because `sync_ui` is true). CPU work
  and GPU work are not overlapped: each frame must do both inside one 16.7 ms vblank.

**Likely cause:** XMB without a wallpaper runs at 57-58 FPS, so a menu frame already takes
almost all of the 16.7 ms. Any extra GPU time pushes every frame past the vblank, and the
fully serialized flip turns that into 30 FPS. Ozone without assets at 43 FPS is the in-between
case: some frames miss. The extra GPU time with an image is the texture fetch from a big
linear, unmipmapped A8R8G8B8 texture (1.5x minified for a 1080p wallpaper on a 720p screen).
The RSX texture cache works poorly on linear layouts. This is an inference from the code,
**unverified on hardware**.

**Tests to try, cheapest first:**

1. **No code: a DXT1 `.dds` wallpaper with mipmaps.** The driver uploads DXT blocks directly
   (`rsx_load_texture_compressed`, `3534-3620`; used by `video_driver_texture_load`,
   `gfx/video_driver.c:9307-9322`), and the wallpaper picker accepts `.dds` (`HAVE_RDDS` is
   set; `menu_displaylist.c:21119-21123`). DXT1 is 1/8 of the bytes, and mipmaps avoid the
   minification. Two notes in the code: the compressed path declines under threaded video
   (`rsx_gfx.c:3552`), so test with *Threaded Video* off; and the comment at `3591-3593` warns
   that red and blue may come out swapped on hardware. If this reaches about 58 FPS, the
   cause is texture bandwidth.
2. **No code: a tiny wallpaper** (for example 320x180 PNG). If that is also at 58 FPS, the
   texture size is the cause; if it is at 30, the cost is elsewhere (blending or a per-frame
   CPU cost).
3. **Driver: let the menu overlap.** Drop the post-present `rsx_wait_flip` for menu frames
   when there are three buffers, like the game path (`overlap`, `rsx_gfx.c:3127`). The frame
   budget becomes the larger of CPU and GPU time instead of their sum. This alone may bring
   XMB with a wallpaper back to 60.
4. **Driver: cut per-draw work.** Do not clear Z in every `gfx_display_rsx_draw` (the menu
   has no depth test; one clear per frame in `rsx_clear_surface` is enough), skip
   `rsxInvalidateTextureCache` and the program reload when the texture and program did not
   change, and draw opaque backgrounds with blending off.
5. **Driver: swizzle static textures.** Convert menu textures to the RSX swizzled layout at
   load (power-of-two sizes; pad), or generate mip levels for linear ones.

Measuring: time `rsx_wait_flip` on the CPU, or write RSX labels before and after the menu
draws and read them back (`rsxSetWriteBackendLabel` is used already at `3313`).

**Effort:** S for tests 1 and 2 (an image on the USB drive), M for 3 to 5 (driver patches,
upstream candidates). **Risk:** low for the tests; for the patches, regressions in RPCS3 and
in the game path.

## 12. Menu sounds

**What the user gets:** Sounds on OK, Cancel, scrolling and notices, and optional background
music.

**Status: needs a build change.** `HAVE_AUDIOMIXER` is not set. It adds
`libretro-common/audio/audio_mixer.c` (121 KB of source), `tasks/task_audio_mixer.c` (81 KB),
`audio_mix.c`, and with the menu `gfx/gfx_music_visualizer.c` (39 KB) and `fft.c`
(`griffin/griffin.c:1415-1416`, `2161-2163`, `959-960`, `1505-1512`). Each decoder is a
further flag: `HAVE_RWAV` (`rwav.c`, 45 KB), `HAVE_RVORBIS` (`rvorbis.c`, 232 KB), `HAVE_RFLAC`
(already in for CHD), `HAVE_RMP3`.

**Sound files:** retroarch-assets `sounds/` has `ok.ogg`, `cancel.ogg`, `notice.ogg`,
`up.ogg`, `down.ogg` and others (5 to 15 KB each; `bgm.ogg` is 1.2 MB). Their licence file
says CC BY-NC 3.0, credit ViRiX Dreamcore: free to ship in a free package, not for commercial
use. RetroArch picks the files by base name and any supported extension
(`audio/audio_driver.c:12686-12740`), so converting them to WAV needs only `HAVE_RWAV`,
not the large Vorbis decoder.

**TOC:** see 7 (the "mixer" row, mixer plus WAV).

Settings: `audio_enable_menu`, `audio_enable_menu_ok`, `_cancel`, `_notice`, `_scroll`,
`_bgm` (`configuration.c:3101-3105`).

**Effort:** M. **Risk:** TOC; mixing cost in the audio thread (small).

## 13. CRT shaders

**Status: not possible with the current RSX driver.** `rsx_set_shader` returns false
(`rsx_gfx.c:3696-3697`), `get_current_shader` is NULL, and the driver draws the game with a
fixed pair of precompiled programs (`gfx/drivers/rsx_shaders/precompiled/modern_opaque.*`,
`modern_alpha_blend.*`). The Makefile builds no `cgcomp` step: "ordinary builds never invoke
cgcomp/Cg" (`Makefile.psl1ght:66`).

**What it would take:**

- A shader backend for the RSX: load fragment and vertex programs, set uniforms (`MVP`,
  `TextureSize`, `InputSize`, `OutputSize`, `FrameCount`), and render to intermediate
  surfaces for multi-pass presets.
- Shader binaries: the RSX runs NV40-class microcode. Shaders would have to be compiled
  offline (Cg to RSX microcode with PSL1GHT's `cgcomp`, or a translator from slang/GLSL), so
  only a fixed, shipped list of presets is realistic.
- The old Cell SDK driver had Cg shaders (`shaders_cg` is still the PS3 shader folder,
  `frontend/drivers/platform_ps3.c:267-269`), so single-pass presets like `crt-easymode` or
  scanlines ran on the PS3 years ago (**unverified** for the PSL1GHT driver).

A cheaper look-alike: a scanline overlay image (4), which has the same speed problem as 11.

**Effort:** L to XL. **Risk:** high. Not for 0.2.0.

## 14. webMAN MOD XMB integration

**What the user gets:** ROMs listed in the PS3's own XMB under webMAN's ROMS column, started
with one press.

**How webMAN MOD does it** (source read on GitHub, `aldostools/webMAN-MOD`, 18 December 2026):

- webMAN lists ROMs from `/dev_hdd0/ROMS`, `/dev_usbNNN/ROMS` and network shares, one XMB
  folder per system (`include/scan/games_xml.h`, `roms_path[]` at line 797). Folder names are
  its own: `SNES`, `NES`, `GB`, `GBA`, `MEGADRIVE`, `GENESIS`, `PCE`, `MSX`, `NEOGEO`, `ATARI2600`,
  and so on; it also tries the lower-case name (`games_xml.h:1029-1035`).
- The ROMS column is shown only if PKG/ROM Launcher (`PKGLAUNCH`) and a RetroArch folder are
  installed (`games_xml.h:751-762`).
- Starting a ROM: webMAN mounts PKGLAUNCH as the disc, writes the ROM path to
  `PKGLAUNCH/USRDIR/launch.txt`, and maps `/dev_bdvd/PS3_GAME/USRDIR/cores` to RetroArch's
  cores (`include/mount/mount_misc.h:154-199`). PKGLAUNCH then picks a core by folder name or
  extension and calls `sysProcessExitSpawn2(core SELF, {rom path})`
  (`_Projects_/pkglaunch/main.c:476-497`, `862-873`).

**The title ID problem:** RetroArch's folder is hard-coded to three IDs
(`_Projects_/pkglaunch/main.c:13-15`):

```
/dev_hdd0/game/RETROARCH/USRDIR/cores   (suffix _libretro_ps3.SELF)
/dev_hdd0/game/SSNE10000/USRDIR/cores   (suffix _libretro_ps3.SELF)
/dev_hdd0/game/SSNE10001/USRDIR/cores   (suffix _libretro_psl1ght.SELF)
```

There is no setting for another ID. `RRSX00001` is not found, so webMAN hides the ROMS
column. Our SELF names (`<core>_libretro_psl1ght.SELF`) match the third entry's suffix, and
most of our core names are in PKGLAUNCH's tables (snes9x, nestopia, fceumm, gambatte, mgba,
genesis_plus_gx, picodrive, mednafen_*, stella2014, handy, prosystem, bluemsx, cap32, prboom,
tyrquake, puae, vice_x64 and others).

**How the ROM path is passed:** as the first argument of the spawned SELF. Patch 0002 takes
the first non-empty argument as the content, so a launch from PKGLAUNCH should load the ROM.
**Unverified on hardware.**

**Options:**

1. **Upstream: a pull request to webMAN MOD** adding `RRSX00001` (suffix
   `_libretro_psl1ght.SELF`) to `main.c`, `games_xml.h`, `mount_misc.h` and `mount_net.h`.
   Small code change; depends on the maintainer.
2. **Install as `SSNE10001`:** our package's title ID would collide with the libretro
   PSL1GHT build, which is what patch 0004 and the RRSX ID avoid. Not recommended.
3. **webMAN path remapping** (`/remap.ps3`, or a boot script) of `SSNE10001` to
   `RRSX00001`. **Unverified** whether it survives PKGLAUNCH's checks and the ROMS scan.

Also: PKGLAUNCH copies its own `retroarch.cfg` templates (`retroarch.bak`, `retroarch.cce`)
into the mapped disc folder; RetroRSX reads its own config from its user folder (patch
0004), so those templates should not apply. **Unverified.** webMAN's folder names differ from
ours in places (`MASTER` against `mastersystem`, `LYNX` against `atarilynx`, `psx` is not a
RetroArch folder for webMAN: `PSXISO` goes to the PS3's own PS1 emulator).

**Effort:** S in webMAN, M overall (PR, a test, docs for folder names). **Risk:** depends on a
third party.

## Ranked recommendation for 0.2.0

| Rank | Feature | Why |
| --- | --- | --- |
| 1 | Resume (2) | Settings only, high value. Turn on for tested cores through overrides; off for PS1, DOS, computers, arcade. |
| 2 | Playlists per system (1) | High value, S effort: shipped playlists with scan records, Refresh to fill them. |
| 3 | Menu image tests (11, tests 1 and 2) | Two images on a USB drive answer why images cost a frame. They decide 4 and 10. |
| 4 | Rewind for 8-bit cores (3) | Settings only after a speed run per core. |
| 5 | Core downloader (8) with HTTPS (7) | The portable package's missing piece. With HTTPS the index and cores-only zips can live on GitHub releases; without it, an HTTP host. Both cost little TOC (measured in 7). Test TLS speed and GitHub's redirect on hardware. |
| 6 | RetroAchievements (9) | Settings only; a hardware login test first. Document the plain-HTTP login. |
| 7 | Cheats (5) | Docs or a separate zip; low risk. |
| 8 | Menu driver fixes (11, tests 3 to 5) | M effort, upstream candidates; unlock wallpapers, box art and bezels. |
| 9 | webMAN MOD (14) | A small upstream PR; outside our control. |
| 10 | Box art (10), bezels (4) | After 8. |
| 11 | HTTPS alone (7) | If not done with 5: privacy of the RetroAchievements login. |
| 12 | Menu sounds (12) | Low value, build and TOC cost. |
| 13 | Netplay (6) | Works in principle, niche, CPU heavy. |
| 14 | CRT shaders (13) | Driver work, not for 0.2.0. |
