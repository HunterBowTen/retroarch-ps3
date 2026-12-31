# RetroRSX's changes to RetroArch and the cores

RetroRSX 0.3.0 is based on RetroArch commit
[`677d663`](https://github.com/libretro/RetroArch/commit/677d663b1c7cf982018f75ad91edba1102614a90)
from 16 December 2026.

Our changes to RetroArch are commits on the
[`retrorsx` branch](https://github.com/HunterBowTen/RetroArch/commits/retrorsx) of our fork;
`versions.env` pins the commit a build uses. [Change RetroArch](building.md#change-retroarch) shows how to
edit them. Changes to the cores are patch files in [patches/](#core-patch-index).
To send a change of your own, see [CONTRIBUTING.md](../CONTRIBUTING.md).

## RetroArch changes

The first 42 commits were patch files until December 2026. The scripts and notes still call them by
those numbers, such as "patch 0013", and each commit carries its number in its last line. The area is the start
of the commit's title. Newer commits have no number.

| Patch | Area | Purpose |
| --- | --- | --- |
| [0001](https://github.com/HunterBowTen/RetroArch/commit/df1f9efc65aa6a0b25fc0db493497e7a1aad7350) | ps3 | Preserve libco TOC |
| [0002](https://github.com/HunterBowTen/RetroArch/commit/4cce207e9009184c3687a4ad1597d5c5da275f7e) | ps3 | Pass launch arguments |
| [0003](https://github.com/HunterBowTen/RetroArch/commit/a0bca9b34e73e71618d6ac7bae1688ddb643296d) | ps3 | Recover from a missing core |
| [0004](https://github.com/HunterBowTen/RetroArch/commit/1cd96f1e720357f466ff05d10bfe0b81de042289) | ps3 | Configure install and user paths |
| [0005](https://github.com/HunterBowTen/RetroArch/commit/3a323dafe560c11d1c7d8aa430931fd6abb18e7c) | defaults | Disable the firmware prompt |
| [0006](https://github.com/HunterBowTen/RetroArch/commit/c13d26a11084ce1437f79213ba79046979b4ccf3) | ps3 | Switch cores on network load |
| [0007](https://github.com/HunterBowTen/RetroArch/commit/eda603c317df4c573b702081cb387ac4836fa273) | rsx | Avoid lending RSX memory |
| [0008](https://github.com/HunterBowTen/RetroArch/commit/1d95fd60abe8b812959a5ad5a93a495317fa2caa) | ps3 | Seed missing core overrides |
| [0009](https://github.com/HunterBowTen/RetroArch/commit/9f0c71188258c2879977901d80d348c5c4b6e81b) | ps3 | Follow PS3 button layout |
| [0010](https://github.com/HunterBowTen/RetroArch/commit/870a4b11b27eddaa41d2f23392ed3618d95c4208) | defaults | Ozone menu; XMB in Dark Purple, no menu shader |
| [0011](https://github.com/HunterBowTen/RetroArch/commit/c46ab254cae2e3c2994da3b9e1313026a923277a) | net | HTTPS: RetroArch's TLS client, outside `griffin.o`; PS3 hardware random numbers |
| [0012](https://github.com/HunterBowTen/RetroArch/commit/9aa9c5349cde7cc048e85eff081350fe51710692) | net | Online Updater and Core Downloader, from this release |
| [0013](https://github.com/HunterBowTen/RetroArch/commit/1771843e22e80a00d6a9a20e581fa9f9f0b74894) | ps3 | Seed a system playlist for each `ROMS` folder that holds something; remove seeded lists still empty whose folder is empty |
| [0014](https://github.com/HunterBowTen/RetroArch/commit/9b81d9776277fd1a5b8dd200c48b8f0c4587250c) | defaults | Thumbnails downloaded on demand, title screens, save state screenshots, core names in lists |
| [0015](https://github.com/HunterBowTen/RetroArch/commit/58b94d9d7bc3eb0d228de0a6912eee98576073b0) | net | Download thumbnails from the libretro-thumbnails repositories, matching a game's name against the repository's names (`names-<system>.txt` from the downloads site, which `scripts/thumbnail-names.py` writes): short region tags, `The X`, then the same title in another region |
| [0016](https://github.com/HunterBowTen/RetroArch/commit/6b9e58053712d8d3e18873dd940c8f93fc5bfd9c) | rsx | RSX driver: CRT Filter setting (Off, Scanlines, CRT) with built-in fragment programs |
| [0017](https://github.com/HunterBowTen/RetroArch/commit/0c1de3f1ec03229465712bcb63d3650c7b55033d) | net | Netplay sockets get `TCP_NODELAY` on PSL1GHT |
| [0018](https://github.com/HunterBowTen/RetroArch/commit/4bf42ff797b451e7465f548ef1a93fdfdd02a8af) | build | Compiles `sinc_resampler.c` outside griffin, so its `fast-math` pragma no longer turns `-fmerge-constants` back on for all of RetroArch; links with `--no-toc-sort`. With build.sh's `-fno-data-sections -fno-merge-constants`, griffin.o uses about a quarter of the 64 KiB TOC instead of 96% ([details](internal/toc-limit.md)) |
| [0019](https://github.com/HunterBowTen/RetroArch/commit/2e9fd949af6f08f9b590c5a822142f1f55df5d77) | net | A core SELF keeps its own path as the active core after loading content (RetroArch swapped argv before `process_args`, so the salamander config's core stayed active), so netplay's restart starts the same core; *Publicly Announce Netplay* is off by default on the PS3 |
| [0020](https://github.com/HunterBowTen/RetroArch/commit/7a6b629c48e2db15b15ba740eba7fe8b4739b309) | ps3 | A core started by multiMAN (the ROM as its only argument, with multiMAN's `RELOAD.SELF` installed) starts `RELOAD.SELF` again when you quit, as Cell SDK builds once did; the PS button still quits to the XMB, and RetroRSX's own core restarts carry the return over ([setup](usb-drives.md#launching-from-multiman)) |
| [0021](https://github.com/HunterBowTen/RetroArch/commit/4c0d71aca3242e62262619c35cb6f1a28d73fc28) | menu | The Quick Menu of a running game lists CRT Filter |
| [0022](https://github.com/HunterBowTen/RetroArch/commit/1f6ab281000b8be95d826d87cb07bda8d56da646) | rsx | RSX driver: `read_viewport`, so screenshots show the whole screen, the menu and the CRT filter included (with **GPU Screenshot** on) |
| [0023](https://github.com/HunterBowTen/RetroArch/commit/a71a1c094d2703ab1f9355d66a5468b61b423201) | defaults | Games in the core's own aspect ratio instead of 16:9; no Images tab; Import Content in the Main Menu |
| [0024](https://github.com/HunterBowTen/RetroArch/commit/81d142538c9df57d28b5069a85e041739c35b261) | net | Core System Files Downloader lists the BIOS files of `bios-sources.txt` that `system/` lacks and fetches them from the RetroBIOS repository ([how](bios.md#download-missing-files-from-the-menu)); `scripts/bios-sources.py` writes the list |
| [0025](https://github.com/HunterBowTen/RetroArch/commit/103b7425d27783d6ff4b48b23f8b7440e778cf5c) | menu | Menu languages as downloadable packs: only English is compiled in, and **Settings → User Interface → Language** fetches `lang-<number>.pack` from the downloads site ([how](online.md#menu-language)); `scripts/lang-packs.py` builds the packs |
| [0026](https://github.com/HunterBowTen/RetroArch/commit/feb660ed078e45a45d4d7d71a8ea50694a389b84) | net | The XMB menu's font and menu icons are a download: XMB fetches `xmb-assets.zip` from the downloads site when it starts without its font (the PS3 build has no **Update Assets**); `scripts/xmb-assets.py split` cuts them out of the portable package |
| [0027](https://github.com/HunterBowTen/RetroArch/commit/9bbf0932eb044250fcac7a5e305f1ccaa794b82d) | net | The bezels are a download: a game with Display Overlay on whose bezel is missing fetches `bezels.zip` from the downloads site and loads the bezel when it arrives, and **Online Updater → Update Overlays** fetches the same zip; the packages keep only each core's setting that names its bezel |
| [0028](https://github.com/HunterBowTen/RetroArch/commit/ae6edbd7276cec65caca4e70958990f5c2b29320) | rsx | RSX driver: menu elements past the screen's edge are clipped instead of mirrored back onto it (Ozone's sidebar tabs reappeared over the system list), and the menu's scissor counts from the top (entries scrolled up showed in the header) |
| [0029](https://github.com/HunterBowTen/RetroArch/commit/48bbba6f00d24b4157727df3b06525ab9dd217b3) | rsx | RSX driver: drawing text no longer leaves the scissor on the game's viewport: the menu flickered after leaving a 4:3 game, and text ignored Ozone's clipping |
| [0030](https://github.com/HunterBowTen/RetroArch/commit/db76dbc86b5a70f6c7dbfb13c81e1cd799b83399) | ps3 | NTFS and exFAT USB drives, read-only, as `/ntfs0a:/` and `/exfat0:/`: mounted at start, before each core runs, and when the drive list opens, through RetroRSX's [`src/usb-drives`](../src/usb-drives/) library (libntfs_ext and FatFs); the ROMS system lists look there too |
| [0031](https://github.com/HunterBowTen/RetroArch/commit/bd354f2d1fd6907dc954d0c79f654a69f2986abf) | rsx | RSX driver: the font vertex pages fence on a label of their own (197); they shared 198 with the frame textures, so after a game text vertices could be rewritten while the RSX still drew them, the likely cause of flickering menu text on real hardware |
| [0032](https://github.com/HunterBowTen/RetroArch/commit/9798bbe2dcf7408fabe4ea2ac62832d71702f034) | ps3 | Game lists, history and favorites follow a drive whose path changed (another USB port, or FAT32 reformatted to NTFS or exFAT): at start, a list whose drive is gone is pointed at the drive that holds its games |
| [0033](https://github.com/HunterBowTen/RetroArch/commit/2f11905426fdb3ecaf3448270f0ece5fb4702716) | menu | Playlists of more than 1024 games load completely when opened from a system's tab or the sidebar; they stopped after 512 with "Loading" as the last row |
| [0034](https://github.com/HunterBowTen/RetroArch/commit/c8b23af1f0a0cc63b3440b8ba901de94c67398ff) | rsx | RSX driver: closing a game no longer loses 40 MB of video memory at 1080p, and the menu's fonts take 20 MB instead of 80; Ozone's icons went missing after a game because the memory was full |
| [0035](https://github.com/HunterBowTen/RetroArch/commit/fdbd192491bcb22b6d00b62d7923608db5c49477) | net | RetroAchievements read Mega Drive, Sega CD and 32X RAM in the byte order the achievements are written for; on the PS3 the two bytes of each word were the other way round |
| [0036](https://github.com/HunterBowTen/RetroArch/commit/cfae364744b4118b04c6fe74c044305d464e5cb1) | menu | The menu lists systems by popularity, PlayStation first, instead of by a manufacturer name it doesn't show ([order](online.md#order-of-the-systems)); other playlists follow in alphabetical order |
| [0037](https://github.com/HunterBowTen/RetroArch/commit/da9e4c5ff467c4d42d785db5aeee45c882676a25) | menu | **Quick Menu → Menu** switches between Ozone and XMB, and a change takes effect at once, with the game kept open. RGUI is left out of the build: the RSX driver shows a black screen instead of it (seen in RPCS3) |
| [0038](https://github.com/HunterBowTen/RetroArch/commit/9a11751be8e640589d546ce5459280f8309b2e91) | ps3 | Settings changed during a game (menu, CRT filter, bezels and the rest) stay after it closes. RetroArch does not save its settings while a core has its own (0008), so they went back |
| [0039](https://github.com/HunterBowTen/RetroArch/commit/326286e6561af298116091ab50893f3e51a791df) | ps3 | The launcher no longer makes the system lists: it cannot see NTFS and exFAT drives, so it pointed them at `/dev_hdd0/ROMS` first |
| [0040](https://github.com/HunterBowTen/RetroArch/commit/a855ca0e752e14431f383121e1ca9392b7392184) | menu | The menu no longer draws a system icon that a list refresh has freed, which could freeze the console at the end of a scan |
| [0041](https://github.com/HunterBowTen/RetroArch/commit/e674af36e1011eadc62a361beaa62fe6a8ffda16) | net | At a start into the menu, looks for a newer RetroRSX in the background and shows what is new, with Remind Me Later and Skip This Version; Settings > Core > Updater Settings turns it off |
| [0042](https://github.com/HunterBowTen/RetroArch/commit/2a5594120059513391fc8ae07263d90e64b4e340) | rsx | RSX driver: letters in the lists and boxes of Ozone and XMB are no longer stretched by a third, and text stays inside its box |
| [358d388](https://github.com/HunterBowTen/RetroArch/commit/358d388182) | ps3 | Launchers named `external_*` start emulators that are applications of their own ([external emulators](internal/external-emulators.md); none in this release): RetroRSX never starts with one, and their game lists use the emulator's own folder on the internal drive |
| [56e2730](https://github.com/HunterBowTen/RetroArch/commit/56e2730593) | ps3 | A game started from a playlist uses its own core's info for rewind and netplay, not that of the core before |
| [c8d4a3f](https://github.com/HunterBowTen/RetroArch/commit/c8d4a3f366) | ps3 | A game without a save gets the one RetroArch PSX CE has for it, copied to the running core's save folder ([what carries over](updating.md#saves-from-retroarch-psx-ce)); `retrorsx/import_saves.c` |
| [a837e9e](https://github.com/HunterBowTen/RetroArch/commit/a837e9e483) | ps3 | Places in the menu order for the Sega CD, SG-1000, ColecoVision, Pokémon Mini and Game & Watch lists |
| [4caa658](https://github.com/HunterBowTen/RetroArch/commit/4caa65835c) | menu | Mega Drive comes third in the menu order, after the SNES |
| [013fd95](https://github.com/HunterBowTen/RetroArch/commit/013fd9529a) | ps3 | **CRT TV Picture (480i, Steadier)** only doubles lines and starts no other app; On-Screen Overlay is **Bezels** in the Quick Menu, below the CRT options |
| [6e9c2a3](https://github.com/HunterBowTen/RetroArch/commit/6e9c2a305d) | ps3 | A tap for developers that streams a running game's sound, frame timing and pictures to a computer. Only in builds made with `AVTAP=1`, never in a release |
| [b0c405e](https://github.com/HunterBowTen/RetroArch/commit/b0c405e5a6) | menu | **Refresh Playlist** is the first row of a system's list |
| [ca7ba97](https://github.com/HunterBowTen/RetroArch/commit/ca7ba975fa) | menu | Menu text stays readable at 480p and 576p |
| [8e2e908](https://github.com/HunterBowTen/RetroArch/commit/8e2e9080c4) | menu | Ozone's footer draws the button glyphs at full brightness |
| [bc3c572](https://github.com/HunterBowTen/RetroArch/commit/bc3c572510) | menu | Nintendo 64 comes first in the menu order |
| [630193a](https://github.com/HunterBowTen/RetroArch/commit/630193a871) | dos | The DOS core's old saved options are reset once after the update: the dynamic recompiler, automatic CPU cycles and the right stick as the mouse. Only a file that still holds the old defaults is changed |
| [cc62567](https://github.com/HunterBowTen/RetroArch/commit/cc62567456) | ps3 | A core's default controls (`defaults/remaps/<core>/<core>.rmp`) are copied to the user's remaps once, when they have none for the core |
| [3ab46c5](https://github.com/HunterBowTen/RetroArch/commit/3ab46c5d2a) | menu | A playlist named `DOS` comes after PlayStation in the menu order |
| [0405797](https://github.com/HunterBowTen/RetroArch/commit/0405797e5c) | ps3 | Games from a [PS3 Net Server](ps3netsrv.md) share: the folder `/ps3net:/` in Load Content, the address, port and timeout in Settings → Network, a connection test, and **Add Games From the PS3 Net Server**, which puts the share's games into the systems' lists, marked "[ps3net]". Links the library of `src/net-share/` |
| [3a8fc0c](https://github.com/HunterBowTen/RetroArch/commit/3a8fc0c110) | menu | The user's own order of the systems: **L2** and **R2** move the system under the cursor up and down in Ozone's sidebar, saved in `menu-order.txt` in the playlists folder ([order](online.md#order-of-the-systems)), with **Move Up** and **Move Down** in the footer. The order moved from `menu_displaylist.c` to `retrorsx/system_order.c`; Game Boy Advance comes before Mega Drive; the PlayStation list is shown as "PlayStation 1" |
| [e87fc69](https://github.com/HunterBowTen/RetroArch/commit/e87fc69390) | ps3 | The configuration is written when a game is started from a game list: that path ended the menu's program without a quit, so a setting changed just before (the PS3 Net Server address) never reached the started core |
| [c4dee49](https://github.com/HunterBowTen/RetroArch/commit/c4dee49c3c) | ps3 | The share's games go into the systems' own lists, marked `[ps3net]`; folders are found in any case and under webMAN MOD's names; a **PS3 Net Server** screen in the main menu holds the set-up steps, the settings, the test and the scan |
| [a50477b](https://github.com/HunterBowTen/RetroArch/commit/a50477b8b9) | ps3 | The count of the share's games in a list no longer depends on the order in which a compiler evaluates two calls: built for x86-64 it counted none, which the game list tests showed |
| none | rsx | CRT TV Picture (480i, Steadier): on a 480 or 576 row screen each game line fills exactly two rows, so both fields of a CRT TV match. In the Quick Menu and Settings → Video → Scaling |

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
  A seeded list that is still empty is removed at start when its folder is empty or
  gone, and comes back once the folder holds something, so the menu shows only
  systems with games.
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
The buttons in Ozone's footer (OK, Back, Search) and in the input settings are the PS3 controller's own, Cross, Circle,
Square, Triangle, Select, Start, L1 to R2 and the D-pad, from [`assets/button-glyphs`](../assets/button-glyphs/README.md):
RetroArch's icons show the same four dots for every face button.
Cores may still show their own missing-file messages.

### Fixes from hardware testing

- **No lent video memory:** the RSX driver no longer lends cores its frame
  texture. It is in uncached graphics memory, where the PPU’s `dcbz` instruction
  (used by `memset` and `memcpy`) faults, so PrBoom froze the console at a level
  start. RPCS3 doesn’t emulate that fault. A proper fix would lend cached
  memory instead.
- **Gamepad layout:** the PS3 menu now follows the console’s confirm button by default.
  Existing configurations can override this with `menu_swap_ok_cancel_buttons`. The pad driver
  already puts the console’s confirm button (Cross, or Circle on Japanese consoles) on
  OK, and RetroArch’s default swap turned it back, so Cross went back and Circle
  confirmed.
- **Shipped per-core defaults:** on start, RetroArch copies any file in
  `USRDIR/defaults/config` the user doesn’t have to their config folder. RetroRSX
  uses it to turn threaded video on for Beetle VB, PUAE and vitaQuake 2, and to give
  DOSBox-SVN three swapchain images. The files are in [defaults/config](../defaults/config).
- **Shipped default controls:** `USRDIR/defaults/remaps/<core>/<core>.rmp` is copied to the
  user's remap folder the first time that core starts, unless they have a remap file for it;
  a note beside it (`<core>.rmp.default`) keeps it from being copied again, so a remap the
  user changed or deleted stays that way. RetroRSX uses it to make the gamepad a
  [keyboard for DOS](cores.md#dos-with-a-gamepad). The files are in
  [defaults/remaps](../defaults/remaps).

### Core fixes

- DOSBox-SVN: built from [ps3-dosbox](https://github.com/Gabarsolon/ps3-dosbox), the
  libretro core with a dynamic recompiler for the PS3's CPU. It carries its PS3 fixes
  itself and sets the CPU cycles by itself. The one patch here turns the right stick's
  mouse on by default, for RetroRSX's [gamepad controls](cores.md#dos-with-a-gamepad).
- PCSX-ReARMed: PSL1GHT `MAXPATHLEN` fix, interpreter fallback when the dynarec
  can’t start, and two dynarec (lightrec) fixes for the PS3’s 64-bit PowerPC
  calling convention. The 240p Test Suite reached 59.9 FPS on Cobra, up from
  about 20 FPS with the interpreter. See the [lightrec diagnosis](internal/ps1-dynarec.md).
  For a disc image on a PS3 Net Server share (a path under `/ps3net:/`) only, a sector that fails with an
  I/O error is tried again instead of being reported as a disc error, so a game goes on after the server
  was away; images on USB and the internal disk are read as before.

  Patches 0005 to 0013, 0015 and 0016 carry fixes over from two other PS3 ports of the same engine:
  [PSXonPS3](https://github.com/Calyps0man/pcsx_rearmed_for_ps3) by Calyps0man and its continuation
  [another_pcsx_rearmed_for_ps3](https://github.com/fendimaharsi0-sketch/another_pcsx_rearmed_for_ps3) by
  fendimaharsi0-sketch, whose commits they were taken from. Each patch names its commit. All of them build, and
  the three for the PowerPC emitter (0007, 0015, 0016) pass the [emitter tests](../scripts/ps1-recompiler-test.sh);
  none has run on a PS3 yet.

  | Patch | What it fixes | From the other ports |
  | --- | --- | --- |
  | 0005 | The recompiler took a value for sign-extended after an AND when it was not, and a branch went the wrong way | Yes |
  | 0006 | A word read from an unaligned address was not sign-extended: a crash | Yes |
  | 0007 | The PowerPC emitter: an unsigned load at offset 0 was signed, and four stores used the offset as the base register | Yes |
  | 0008 | With the code buffer full, the recompiler failed for good; it now frees the other blocks | Yes |
  | 0009 | A read or write of unmapped memory ended the emulator; it now reads all ones and goes on, as the interpreter does | Yes |
  | 0010 | Stores through bad pointers could overwrite the emulator's own memory | Yes |
  | 0011 | The recompiler's interpreter could write register 0; limits on the branch tables and the length of a block | Yes; the table limits are written anew |
  | 0012 | Loops that wait on a hardware status register are skipped, so the BIOS logo and some waits run at full speed. It changes timing | Yes |
  | 0013 | `.lsd` protection files beside `.sbi`; a `.cue` that names its tracks in another case (internal disk and FAT32 drives) | Yes |
  | 0014 | With no BIOS file, the core reads the PS3's own PS1 BIOS, `/dev_flash/ps1emu/ps1_rom.bin`, where it is. A BIOS file in the system folder still wins, and *HLE* in the core's BIOS option stays the built-in one | No: the idea is PSXonPS3's, the code is ours |
  | 0015 | No microcoded instructions in the recompiled code (slow on the PS3's processor). **Measure FPS before a release** | Yes |
  | 0016 | Conditional branches reach further than 32 KB; each costs one instruction more. **Measure FPS before a release** | Yes |
  | 0017 | Not a fix, a measurement: the core option *Log Frame Times* (off by default) writes once a second how long a frame takes and how much of it is drawing | No |

  Patches 0018 to 0023 add a second renderer, for the PS3's graphics chip, at twice the PlayStation's resolution
  each way. It is [PSXonPS3](https://github.com/Calyps0man/pcsx_rearmed_for_ps3)'s renderer by Calyps0man (GPL 2 or
  later), made to draw in RetroArch's RSX context. It is a core option, *Renderer (Restart)*, and *RSX 2x* unless
  the player changes it (patch 0023): with *Software* none of it is started. On a PS3 it held 59 to 60 FPS in games
  that the software renderer ran at 30 to 35; [the plan](internal/plan-future.md#step-1e-the-state-on-28-december-2026)
  has the test and what it did not cover.

  | Patch | What it adds | From PSXonPS3 |
  | --- | --- | --- |
  | 0018 | gpulib: optional hooks for a front end that draws with the host's graphics chip. All unset unless the renderer runs | Yes: three of its core patches put together |
  | 0019 | dfxvideo: a textured polygon that the front end draws still sets the texture page | Yes |
  | 0020 | The renderer and its shader sources, as they are (this patch compiles nothing) | Yes, unchanged but for comments |
  | 0021 | The renderer draws in the frontend's RSX context: memory from RetroArch's RSX buffer, targets sized for 2x (19 MiB of RSX memory in place of 120), RetroArch shows the picture, so its filters, bezels and menu work | The changes are ours |
  | 0022 | The core option, the calls from the core's libretro side, the build. If the renderer cannot start, the software renderer draws and the log says why. No frameskip while it draws | No |
  | 0023 | *RSX 2x* is the option's default: on a PS3 the software renderer's drawing held 3D games at half speed | No |

  Its 38 shader programs are kept compiled in [third_party/psxonps3-shaders](../third_party/psxonps3-shaders/),
  because the compiler doesn't exist for a Mac; `scripts/ps1-rsx-shaders.sh` makes them again in Docker.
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

- **FBNeo** — [0001-psl1ght-keep-zlib-byte](../patches/cores/FBNeo/0001-psl1ght-keep-zlib-byte.patch), [0002-ps3-code-cache-malloc](../patches/cores/FBNeo/0002-ps3-code-cache-malloc.patch), [0003-sega-system-32-subset](../patches/cores/FBNeo/0003-sega-system-32-subset.patch)
- **Gearboy** — [0001-ps3-unhide-snprintf](../patches/cores/Gearboy/0001-ps3-unhide-snprintf.patch)
- **Gearsystem** — [0001-ps3-unhide-snprintf-miniz-stdio](../patches/cores/Gearsystem/0001-ps3-unhide-snprintf-miniz-stdio.patch)
- **Mu** — [0001-psl1ght-no-fs-external](../patches/cores/Mu/0001-psl1ght-no-fs-external.patch)
- **blueMSX-libretro** — [0001-cbios-when-system-rom-missing](../patches/cores/blueMSX-libretro/0001-cbios-when-system-rom-missing.patch)
- **cannonball** — [0001-ps3-std-log-cxx-only](../patches/cores/cannonball/0001-ps3-std-log-cxx-only.patch)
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
- **Salsa64** — [0001-libretro-core](../patches/cores/Salsa64/0001-libretro-core.patch): Salsa64's engine as the Nintendo 64 core; its libretro side is `src/n64-core`, and three GPLv2-only files are left out
- **NotDC-PS3** — [0001-libretro-core](../patches/cores/NotDC-PS3/0001-libretro-core.patch): NotDC as a core; its libretro side is `src/dreamcast-core`. [0002-core-knows-its-commit](../patches/cores/NotDC-PS3/0002-core-knows-its-commit.patch): the core gets the NotDC commit it is built from, to set aside a settings file that an older NotDC wrote. [0003-flash-save-keeps-the-running-values](../patches/cores/NotDC-PS3/0003-flash-save-keeps-the-running-values.patch): the region, language and TV system chosen for a disc stay in the running console after the flash is saved; the core saves it after the first field, and the BIOS then read the flash file's own values, PAL for a disc of the USA with a European flash file. [0004-flash-follows-the-discs-own-area](../patches/cores/NotDC-PS3/0004-flash-follows-the-discs-own-area.patch): that choice reads the area symbols the disc has, not the "JUE" the image reader hands to the BIOS, so a disc of Europe alone gets PAL
- **pcsx_rearmed** — [0001-dynarec-init-fallback](../patches/cores/pcsx_rearmed/0001-dynarec-init-fallback.patch), [0002-psl1ght-maxpathlen](../patches/cores/pcsx_rearmed/0002-psl1ght-maxpathlen.patch), [0003-lightrec-elfv1-function-descriptors](../patches/cores/pcsx_rearmed/0003-lightrec-elfv1-function-descriptors.patch), [0004-cdrom-retry-io-error](../patches/cores/pcsx_rearmed/0004-cdrom-retry-io-error.patch), [0005-lightrec-and-sign-extension-flag](../patches/cores/pcsx_rearmed/0005-lightrec-and-sign-extension-flag.patch), [0006-lightrec-sign-extend-unaligned-load](../patches/cores/pcsx_rearmed/0006-lightrec-sign-extend-unaligned-load.patch), [0007-lightning-ppc-load-store-fixes](../patches/cores/pcsx_rearmed/0007-lightning-ppc-load-store-fixes.patch), [0008-lightrec-code-buffer-full-free-all](../patches/cores/pcsx_rearmed/0008-lightrec-code-buffer-full-free-all.patch), [0009-lightrec-unmapped-access-goes-on](../patches/cores/pcsx_rearmed/0009-lightrec-unmapped-access-goes-on.patch), [0010-lightrec-keep-bad-pointer-stores-inside](../patches/cores/pcsx_rearmed/0010-lightrec-keep-bad-pointer-stores-inside.patch), [0011-lightrec-register-zero-and-table-bounds](../patches/cores/pcsx_rearmed/0011-lightrec-register-zero-and-table-bounds.patch), [0012-lightrec-skip-status-polling-loops](../patches/cores/pcsx_rearmed/0012-lightrec-skip-status-polling-loops.patch), [0013-cdriso-lsd-files-and-cue-any-case](../patches/cores/pcsx_rearmed/0013-cdriso-lsd-files-and-cue-any-case.patch), [0014-ps3-own-bios-fallback](../patches/cores/pcsx_rearmed/0014-ps3-own-bios-fallback.patch), [0015-lightning-ppc-no-microcoded-instructions](../patches/cores/pcsx_rearmed/0015-lightning-ppc-no-microcoded-instructions.patch), [0016-lightning-ppc-long-conditional-branches](../patches/cores/pcsx_rearmed/0016-lightning-ppc-long-conditional-branches.patch), [0017-ps3-log-frame-times](../patches/cores/pcsx_rearmed/0017-ps3-log-frame-times.patch), [0018-gpulib-front-end-hooks](../patches/cores/pcsx_rearmed/0018-gpulib-front-end-hooks.patch), [0019-dfxvideo-texture-page-of-front-end-polygons](../patches/cores/pcsx_rearmed/0019-dfxvideo-texture-page-of-front-end-polygons.patch), [0020-rsx-renderer-from-psxonps3](../patches/cores/pcsx_rearmed/0020-rsx-renderer-from-psxonps3.patch), [0021-rsx-renderer-on-the-frontend-context](../patches/cores/pcsx_rearmed/0021-rsx-renderer-on-the-frontend-context.patch), [0022-rsx-renderer-core-option](../patches/cores/pcsx_rearmed/0022-rsx-renderer-core-option.patch), [0023-rsx-renderer-is-the-default](../patches/cores/pcsx_rearmed/0023-rsx-renderer-is-the-default.patch)
- **picodrive** — [0001-ps3-optional-ps3mapi](../patches/cores/picodrive/0001-ps3-optional-ps3mapi.patch), [0002-ps3-sh2-recompiler](../patches/cores/picodrive/0002-ps3-sh2-recompiler.patch)
- **ps3-dosbox** — [0001-psl1ght-right-stick-mouse](../patches/cores/ps3-dosbox/0001-psl1ght-right-stick-mouse.patch)
- **scummvm** — [0001-ps3-fix-build](../patches/cores/scummvm/0001-ps3-fix-build.patch)
- **stella** — [0001-psl1ght-set-cc](../patches/cores/stella/0001-psl1ght-set-cc.patch)
- **theodore** — [0001-static-build-m3u-file](../patches/cores/theodore/0001-static-build-m3u-file.patch)
- **vice-libretro** — [0001-ps3-need-strcasestr](../patches/cores/vice-libretro/0001-ps3-need-strcasestr.patch), [0002-ps3-headers-before-macros](../patches/cores/vice-libretro/0002-ps3-headers-before-macros.patch), [0003-ps3-include-math-from-c](../patches/cores/vice-libretro/0003-ps3-include-math-from-c.patch), [0004-ps3-pthread-types-sony-only](../patches/cores/vice-libretro/0004-ps3-pthread-types-sony-only.patch), [0005-psl1ght-archive-like-ps3](../patches/cores/vice-libretro/0005-psl1ght-archive-like-ps3.patch), [0006-psl1ght-skip-sony-time-headers](../patches/cores/vice-libretro/0006-psl1ght-skip-sony-time-headers.patch), [0007-psl1ght-include-path](../patches/cores/vice-libretro/0007-psl1ght-include-path.patch)
- **vitaquake2** — [0001-psl1ght-shrink-hunks](../patches/cores/vitaquake2/0001-psl1ght-shrink-hunks.patch), [0002-psl1ght-320x240-default](../patches/cores/vitaquake2/0002-psl1ght-320x240-default.patch)
- [Core metadata · 0001-bluemsx-msx-rom-optional](../patches/core-info/0001-bluemsx-msx-rom-optional.patch)
- [Core metadata · 0002-fbneo-segas32](../patches/core-info/0002-fbneo-segas32.patch)
- [Core metadata · 0003-notdc](../patches/core-info/0003-notdc.patch)
- [Core metadata · 0004-bluemsx-colecovision-bios](../patches/core-info/0004-bluemsx-colecovision-bios.patch)
- **libntfs_ext** (NTFS drives; applied by `scripts/fetch-usb-drives.sh`) — [0001-unreadable-entry-does-not-hide-its-folder](../patches/libntfs_ext/0001-unreadable-entry-does-not-hide-its-folder.patch): a folder with one entry that cannot be read (a name no path can spell, a file record that cannot be opened) is listed without that entry, and the log names it; before, the folder did not open. [0002-colon-in-a-file-name](../patches/libntfs_ext/0002-colon-in-a-file-name.patch): a file with a colon in its name opens
