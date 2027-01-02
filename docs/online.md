# Online features and extras

[New versions](#new-versions) · [Core Downloader](#core-downloader) · [Systems in the menu](#systems-in-the-menu) ·
[Box art](#box-art) · [Resume where you left off](#resume-where-you-left-off) ·
[RetroAchievements](#retroachievements) · [Cheats](#cheats) · [Play together](#play-together-netplay) ·
[CRT filter](#crt-filter) · [Bezels](#bezels) · [Wallpaper](#wallpaper) ·
[Menu language](#menu-language) · [Rewind](#rewind) · [Run-Ahead](#run-ahead) ·
[Cloud Sync](#cloud-sync) · [Menu sounds](#menu-sounds) ·
[Language, rewind, Cloud Sync and more](#language-rewind-cloud-sync-and-more)

Most of these features come from RetroRSX's [patches](patches.md) or from
RetroArch features that RetroRSX's build switches on.
The online features need the PS3 connected to the internet. RetroRSX talks HTTPS
through RetroArch's own TLS client, with the certificate list built into RetroRSX:
the PS3 firmware's TLS is too old for GitHub. [Features](features.md) lists what was tested on a real PS3
and what only in the RPCS3 emulator.

## New versions

When RetroRSX starts into its menu, it looks in the background for a newer version on the project's
downloads site (`latest.txt`: the version and one line on what is new). If there is one, a box shows it:

- **Remind Me Later** closes the box; it comes back at the next start.
- **Skip This Version** hides this version for good; the one after it is shown again.

Nothing is downloaded or installed: get the package from the
[releases](https://github.com/HunterBowTen/retroarch-ps3/releases) and
[update as usual](updating.md). Without internet, or when a launcher starts a game directly, there is no
check. To turn it off: **Settings → Core → Updater Settings → Tell Me About New Versions**.

## Core Downloader

**Main Menu → Online Updater → Core Downloader** lists the cores of this release
and installs one with a press. It's how the portable package gets its cores
without a computer. **Update Installed Cores** in the same menu replaces your
cores with this release's when they differ.

- The list and the cores come from this version's folder on the project's downloads site
  (`https://hunterbowten.github.io/retroarch-ps3/v<version>/`):
  `index-extended` and one `<core>_libretro_psl1ght.SELF.zip` per core.
- Each core is a whole RetroRSX program, so a core only works with the same
  version of RetroRSX. The downloader only offers cores of your version.
- The download holds the core only. The free system files some cores use
  (blueMSX's databases, C-BIOS and ColecoVision settings) are not in it. For MSX and ColecoVision, unpack
  [blueMSX's full zip](https://hunterbowten.github.io/retroarch-ps3/v0.5.0/bluemsx_libretro_psl1ght.zip)
  [by hand](updating.md#add-a-core-to-portable), or use the full package.
- On the first start RetroArch may ask to download "downloadable files (menu assets,
  controller profiles, core info, databases)". RetroRSX ships what it needs:
  choose **Cancel**.
- Under **Settings → Core → Updater Settings** (or `core_updater_auto_backup`), RetroArch
  can keep a backup of a core it replaces.

## Systems in the menu

RetroRSX ships an empty list (playlist) for each system in the
[USB folder layout](usb-drives.md#folder-layout). When RetroRSX starts and finds
`ROMS/<folder>` on a USB drive (`/dev_usb000` to `/dev_usb007`, or an
[NTFS or exFAT drive](usb-drives.md#ntfs-and-exfat-drives)) or `/dev_hdd0/ROMS`
with something in it, it adds that system's list to the menu, with the system's icon.
Empty folders get no list, so the menu shows only systems you have games for. Each list
covers one folder: if several drives have the system, a USB drive comes before `/dev_hdd0`. To fill a list:

1. Go to **Settings → Playlists → Manage Playlists**.
2. Choose **Refresh All Playlists**, or one system and then **Refresh Playlist**.
   RetroRSX scans the folders for each system's file types, also inside ZIP and
   7z files for cartridge systems.

Refresh again after you copy new games: **Refresh Playlist**, the first row of a system's
own list, does it for that system. Games start in the system's default core
(the full package) or ask for a core (the portable package). A list you delete
comes back at the next start while its folder exists: rename the folder to hide
a system. Lists already in your `playlists` folder are never replaced.

| Folder | Lists |
| --- | --- |
| `psx/` | PlayStation: `.cue`, `.chd`, `.pbp`, `.m3u` |
| `snes/` | Super Nintendo |
| `nes/` | Nintendo Entertainment System (`.nes`), Famicom Disk System (`.fds`) |
| `megadrive/`, `gba/` | Mega Drive, Game Boy Advance |
| `gb/` | Game Boy (`.gb`), Game Boy Color (`.gbc`) |
| `arcade/`, `neogeo/`, `cps/` | MAME 2003-Plus, Neo Geo, CPS-1 and CPS-2 (ZIP sets) |
| `mastersystem/`, `gamegear/`, `sg1000/` | Master System, Game Gear, SG-1000 |
| `segacd/` | Sega CD: `.cue`, `.chd`, `.m3u` |
| `pcengine/` | PC Engine (`.pce`), PC Engine CD (`.cue`, `.chd`) |
| `ports/doom/` | Doom (`.wad`) |
| `atari2600/`, `sega32x/` | Atari 2600, 32X |
| `ngp/`, `neogeocd/` | Neo Geo Pocket Color and Neo Geo Pocket, Neo Geo CD |
| `c64/`, `amiga/`, `zxspectrum/`, `msx/`, `amstradcpc/` | C64, Amiga, ZX Spectrum, MSX, Amstrad CPC |
| `wonderswan/`, `virtualboy/` | WonderSwan Color and WonderSwan, Virtual Boy |
| `atarilynx/`, `atari7800/`, `supergrafx/`, `atari800/` | Atari Lynx, Atari 7800, SuperGrafx, Atari 8-bit |
| `intellivision/`, `vectrex/`, `colecovision/` | Intellivision, Vectrex, ColecoVision |
| `pokemini/`, `gameandwatch/` | Pokémon Mini, Game & Watch (the list is named *Handheld Electronic Game*) |

Games may sit in subfolders (one folder per game is fine), except in `arcade/`, `neogeo/`,
`cps/` and `ports/doom/`, where only the top of the folder is read.

DOS and the other game engines have no list: start them with **Load Content**.

### Order of the systems

The menu lists systems by popularity, not by name: Nintendo 64, PlayStation 1, Dreamcast, DOS, SNES, Game Boy Advance,
Mega Drive, NES, Game Boy Color, Game Boy, arcade, Neo Geo and CPS come first, then the less common consoles,
handhelds and computers. Playlists you make yourself follow in alphabetical order.

Games of a [PS3 Net Server](ps3netsrv.md#game-lists) share are in the lists of their systems, marked
**[ps3net]**.

**To put the systems in your own order**, move to a system in Ozone's sidebar and press **L2** to move it up or
**R2** to move it down; the bottom row shows the two buttons while the cursor is on a system. Hold the button to move it further. Your own playlists move the same way. The order is
saved at once in `menu-order.txt` in the playlists folder, and XMB's tabs and the Playlists page use it too. A
system whose drive is unplugged keeps its place for when it comes back. To go back to our order, delete that
file while RetroRSX is closed.

- L2 and R2 move a system only in the sidebar. In a list of games they still jump to the next first letter.
- With **Settings → Playlists → Sort Playlists After Name Truncation** on, the sidebar is sorted by name and
  systems cannot be moved.
- XMB has no buttons for this yet: set the order in Ozone.

The PlayStation list is shown as **PlayStation 1**. Its file is still `Sony - PlayStation.lpl`, so its icon, box
art and your games are unchanged.

## Box art

Box art and title screens show beside a list's games. RetroRSX downloads them as
you browse a list (**Settings → Playlists → On-Demand Thumbnail Downloads**), from
the [libretro-thumbnails](https://github.com/libretro-thumbnails) collection. To
fetch a whole list at once, use **Online Updater → Playlist Thumbnails Updater**.
Images go to `/dev_hdd0/game/RRSX00001/USRDIR/thumbnails/`.

- A picture is found by the game's name in the list. Names like libretro's (the No-Intro
  and Redump names, for example `Game Name (USA)`) match directly. Other names
  still find one for most consoles and handhelds: RetroRSX reads short region tags
  (`(NA)` as `(USA)`, `(JP)` as `(Japan)`), `The X` as `X, The`, and otherwise takes the
  same title from another region. For that it fetches a list of the collection's names
  for each system from the downloads site, the first time it looks for that system's box art.
  Translations, hacks and prototypes often have no picture.
- **Images cost menu speed on a PS3.** If the menu feels slow, turn them off under
  **Settings → User Interface → Appearance**: **Primary Thumbnail** and
  **Secondary Thumbnail** to **OFF** (`menu_thumbnails = "0"`,
  `menu_left_thumbnails = "0"` in `retroarch.cfg`).

## Resume where you left off

For these cores RetroRSX saves a state when you leave a game (Close Content,
Quit, or the PS button's Quit Game) and loads it when you start the game again:
Nestopia, FCEUmm, Snes9x, Snes9x 2010, Gearboy, Gambatte, gpSP,
Genesis Plus GX, PicoDrive, Beetle PCE Fast, Beetle SuperGrafx, Beetle NeoPop,
Beetle WonderSwan, Stella 2014, ProSystem, Handy and VecX.

On a PS3, 15 of them saved on exit and loaded on start at full speed. ProSystem
and Handy were checked in RPCS3 only.

- It's off for PlayStation, DOS, computers, arcade and game engines: their states
  are large or unreliable. It's also off for Beetle VB (Virtual Boy): with its
  threaded video, loading a state as the game started hung RetroRSX on a PS3.
- It's off for mGBA too: on 19 December 2026 loading a save state froze RetroRSX on a PS3.
  Repeated tries on 21 December worked, for mGBA and Beetle VB, but the cause is unknown.
  Rely on the game's own saves, or play with gpSP, where resume works.
- For a cold start, choose **Quick Menu → Reset**.
- The setting comes from a file per core in your `config/<core>/` folder, copied on
  first use; a file you already have keeps your settings. To turn it on or off
  for a core, set `savestate_auto_save` and `savestate_auto_load` to `"true"` or
  `"false"` in `config/<core>/<core>.cfg`.
- Save states also get a small screenshot now (`savestate_thumbnail_enable`).

## RetroAchievements

[RetroAchievements](https://retroachievements.org) adds achievements to many
8-bit and 16-bit games. RetroRSX doesn't log in for you:

1. Create an account on retroachievements.org from a computer or phone.
2. In RetroRSX, open **Settings → Achievements**, turn on **Achievements**, and
   enter your **Username** and **Password** with the on-screen keyboard.
3. Start a game. A notice shows the game's achievements.

The login goes over HTTPS. After it, RetroArch keeps a login token in
`retroarch.cfg`: don't share that file.

**Hardcore mode** is on by default. It turns off save states, resume and
rewind, and using a cheat pauses it. To keep them, turn Hardcore off in the same
menu: you still earn achievements, but they count as softcore.

**Which core to use.** RetroAchievements supports
[only some cores](https://docs.retroachievements.org/general/emulator-support-and-issues.html);
others may miss achievements. Among RetroRSX's:

| System | Core for achievements |
| --- | --- |
| PlayStation | None: PCSX-ReARMed is not on the list |
| SNES | Snes9x, not the 2002, 2005 or 2010 versions |
| NES | FCEUmm. Nestopia, the default, is not on the list |
| Mega Drive, Master System, Game Gear, Sega CD | Genesis Plus GX |
| Game Boy Advance | mGBA |
| Game Boy, Game Boy Color | Gambatte or Gearboy |
| 32X | PicoDrive; some games have problems |

**Not yet confirmed on a real PS3:** unlocking an achievement, in Hardcore or
softcore. If one doesn't unlock, report the game, the core and whether Hardcore
was on.

## Cheats

**Online Updater → Update Cheats** downloads libretro's cheat collection
(about 40 MB) into `USRDIR/cheats`. It unpacks to tens of thousands of small
files: about 15 minutes on a PS3, with the menu slow meanwhile. Instead you can copy only your systems'
folders from [libretro-database `cht/`](https://github.com/libretro/libretro-database/tree/master/cht)
to `/dev_hdd0/game/RRSX00001/USRDIR/cheats/`. In a game, choose
**Quick Menu → Cheats → Load Cheat File (Replace)**. The cheat files are
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/), by the libretro-database contributors.

## Play together (netplay)

Netplay lets two or more players play one game over the network, each on their
own console: one **hosts**, the others **join**. Only button presses travel; both
sides run the same game.

- **Both sides need the same core from the same RetroRSX version, and the same
  game file.** PS3 to PS3 is the case to expect to work. A PC with RetroArch may
  not match: different core versions or byte order break the session.
- **Host:** load a game, then **Netplay → Host → Start Netplay Host**
  (the Netplay tab of the menu). On a home network, give the other player
  your PS3's IP address (XMB: **Settings → Network Settings → Settings and
  Connection Status List**).
- **Mr.Boom and other cores without a game file:** hosting or joining restarts
  RetroRSX in its menu; choose **Start Core** once more and the session begins.
- **Join:** **Netplay → Connect to Netplay Host**, enter the host's address, with
  the same core and game loaded. Over the internet, the host can use a relay
  server (**Settings → Network → Use Relay Server**) when port 55435 can't be
  forwarded, and the room shows in **Refresh Netplay Host List**.
- **Best cores:** light 8-bit and 16-bit ones: Nestopia, FCEUmm, Gambatte,
  Gearboy, Beetle PCE Fast, Stella 2014, PicoDrive, Snes9x 2010 and Mr.Boom, which
  needs no game file and takes up to 8 players. Genesis Plus GX and PCSX-ReARMed
  play in **lockstep** mode (a little input delay, no rewinding of frames),
  because their rollback needs more memory than a PS3 has.
- **Public lobby:** rooms stay off libretro's public list unless you turn on
  **Settings → Network → Publicly Announce Netplay** (off by default). For play
  over the internet through the list, turn it on before hosting.
- **Tested on 21 December 2026** between a PS3 and the RPCS3 emulator, not yet between two
  PS3s: a two-player NES game in FCEUmm stayed in step at full speed, with the PS3 as host and
  as guest. The CPU-heavy cores (SNES with Snes9x, GBA, PlayStation) may drop frames.
- **Mr.Boom can drift apart:** players join and their buttons arrive, but in the test the two
  screens stopped showing the same thing.

## CRT filter

**Quick Menu → CRT Filter** (while a game runs), or **Settings → Video → Scaling →
CRT Filter**, gives games a CRT look:
**Scanlines** darkens the gaps between the game's lines, **CRT** adds softer
lines and an aperture-grille mask. Menus are not affected. It's off by default
and works per core or per game through overrides (`video_rsx_crt`: `0` off,
`1` scanlines, `2` CRT). It looks best with **Integer Scale** on, which RetroRSX
turns on for the console and handheld cores. On a PS3 at 720p it costs no
measurable speed (Genesis Plus GX, Snes9x and a PlayStation game stayed at 60 FPS).

To keep a picture of it, turn on **Settings → Saving → Screenshot: Use GPU**:
screenshots then show what the TV shows, CRT filter included, instead of only
the game's own frame.

## CRT TV (240p)

For a real CRT TV on the PS3's AV Multi Out, turn on **Quick Menu → CRT TV Picture (480i, Steadier)** (while a
game runs), or the same option in **Settings → Video → Scaling**. Every line of the game then fills exactly two rows of the screen, so the
TV's two fields show the same picture and it doesn't flicker. While it's in use, **Integer Scale** and
the **CRT Filter** do nothing. It's off by default, and does nothing at 720p or 1080p.

**For real 240p, the CRT Toolset app must be installed**: RetroRSX can't switch the TV to 240p itself. Without
the app RetroRSX works as usual, in the PS3's own modes.

- **480i or 576i** (the PS3's own SD modes): turn the setting on. The picture is steady, but the TV still
  alternates its two fields.
- **Real 240p or 288p:** install [CRT Toolset](https://github.com/Gabarsolon/ps3-240p/releases/latest),
  turn 240p on there, then start RetroRSX. A restart of the PS3 turns 240p off again. The limit to custom firmware 4.93
  is CRT Toolset's own (it doesn't support HEN); RetroRSX's setting has no such limit.

Games with more lines than fit twice (over 240, or over 288 in 576i) can still flicker, and thin lines in the
menu lose detail in 240p. Bezels are drawn for widescreen TVs: turn them off. This has been tested in the RPCS3
emulator only, not on a CRT TV yet.

## Bezels

A bezel is artwork that fills the black bars beside a 4:3 game on a 16:9 TV. RetroRSX
has one for each of 15 systems: NES, SNES, Game Boy, Genesis, PlayStation,
PC Engine, SuperGrafx, Atari 2600, 7800 and Lynx, Neo Geo Pocket, WonderSwan,
Virtual Boy, Vectrex and Amiga. They're off by default. To turn them on, choose
**Quick Menu → Bezels → Display Overlay** (while a game runs), or **Settings → User Interface →
On-Screen Overlay → Display Overlay**; the same switch turns them off.

The bezels are not in the packages: the first time a game starts with Display
Overlay on, RetroRSX downloads them (3.2 MB, once) from the downloads site, and the bezel
appears when they have arrived. **Online Updater → Update Overlays** fetches them
too, for example to have them before taking the PS3 offline.

On a PS3 a NES game kept full speed with its bezel on; the picture was checked in
RPCS3. Two tips:

- **Speed.** With an overlay on, RetroRSX waits for each frame to reach the TV before
  it starts the next. A core that is already near its limit (Snes9x, PCSX-ReARMed) may
  drop frames.
- **A gap or a cut edge.** The bezels fit a game that fills the screen's height.
  With **Integer Scale** on, most games are smaller than the bezel's window, so a
  black band shows between them, and Game Boy games are taller, so the bezel
  covers their top and bottom lines. Turn **Settings → Video → Scaling → Integer
  Scale** off to fit the game to the bezel.

The artwork is the "NyNy77 1080 Bezel" set from
[libretro/overlay-borders](https://github.com/libretro/overlay-borders) (MIT licence).
The Game Boy Advance cores have no bezel: the set has none. To use another bezel, copy
its `.png` and `.cfg` to `/dev_hdd0/game/RRSX00001/USRDIR/overlays/` and pick it under
**Quick Menu → Bezels → Overlay Preset**.

## Wallpaper

RetroRSX's own menu background is in the package but not on by default, because
any menu image halves the menu's frame rate on a PS3. To try it, choose
**Settings → User Interface → Appearance → Background Image** and pick
`assets/wallpapers/retrorsx.png`, or set
`menu_wallpaper = "/dev_hdd0/game/RRSX00001/USRDIR/assets/wallpapers/retrorsx.png"`
in `retroarch.cfg`. Set it back to empty to remove it.

## Language, rewind, Cloud Sync and more

These are RetroArch's own features, switched on in RetroRSX's build. All are off
until you turn them on. [Features](features.md) lists where each was tested.

| Feature | Where | Notes |
| --- | --- | --- |
| [Menu language](#menu-language) | **Settings → User Interface → Language** | 36 languages. Only English is in the package: RetroRSX downloads a language pack (0.4 MB) the first time you pick another one. |
| Rewind | **Settings → Frame Throttle → Rewind** | Costs speed and 20 MB of memory, so use it with 8-bit and 16-bit cores. It has no controller button by default: bind one under **Settings → Input → Hotkeys → Rewind**. |
| Cloud Sync | **Settings → Saving → Cloud Sync** | Copies saves, save states and core settings to a WebDAV server you run, at start-up. In our test it uploaded 32 files in 6 seconds; downloading back is next to test. |
| Run-Ahead | **Settings → Latency** | Less input lag. The core computes each frame twice, so only light cores keep full speed. |
| Menu sounds | **Settings → Audio → Menu Sounds** | Sounds for OK, Cancel, scrolling and notices. Tested on a PS3 and in RPCS3, but not yet listened to. |

## Menu language

**Settings → User Interface → Language** switches the menu to one of RetroArch's 36
translations. Only English is inside the package: the first time
you pick another language, RetroRSX downloads its language pack (about 0.4 MB) from
this version's release, then switches the menu. That needs the PS3 connected to the
internet once per language; afterwards the pack stays in
`/dev_hdd0/game/RRSX00001/USRDIR/lang/`. Without a connection the menu stays in
English until the pack is there. RetroRSX's own entries (CRT Filter, the BIOS
download list) stay in English.

## Rewind

**Settings → Frame Throttle → Rewind → Rewind Support** lets you step a game back in
time. It's off by default: RetroRSX saves the game's state every frame while it's on,
which costs speed and up to 20 MB of memory. Use it with the 8-bit and 16-bit cores.
A controller has no rewind button until you give it one under **Settings → Input →
Hotkeys → Rewind**. On a PS3, NES, SNES, Mega Drive and Game Boy games kept full
speed with it on.

## Run-Ahead

**Settings → Latency → Run-Ahead** hides a game's built-in input lag
by running each frame more than once. That doubles the core's work, so keep it to the
light cores (NES, Game Boy, Master System). Off by default. A NES game kept full speed
on a PS3 with one frame of Run-Ahead.

## Cloud Sync

**Settings → Saving → Cloud Sync** copies your saves, save states and per-core
settings to a WebDAV server when RetroRSX starts, and brings newer files back: the
same saves on the PS3 and on RetroArch on a computer. Set the driver to `webdav` and
enter the server's URL, user name and password. Off by default. A first sync of 32
files took 6 seconds in RPCS3; downloading back is next to test.

## Menu sounds

**Settings → Audio → Menu Sounds** plays a sound when you confirm, cancel or scroll.
Off by default. The sounds are RetroArch's own (`USRDIR/assets/sounds`). They load
and the menu stays stable in RPCS3, where the test ran without audio.
