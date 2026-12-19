# Online features and extras

[Core Downloader](#core-downloader) · [Systems in the menu](#systems-in-the-menu) ·
[Box art](#box-art) · [Resume where you left off](#resume-where-you-left-off) ·
[RetroAchievements](#retroachievements) · [Cheats](#cheats) · [Play together](#play-together-netplay) ·
[CRT filter](#crt-filter) · [Wallpaper](#wallpaper)

New in the builds after 18 December 2026 (patches 0011 to 0017 in [patches](patches.md)).
The online features need the PS3 connected to the internet. RetroRSX talks HTTPS
through RetroArch's own TLS client, with the certificate list built into RetroRSX:
the PS3 firmware's TLS is too old for GitHub. **These features were tested in the
RPCS3 emulator only so far, not on a PS3.**

## Core Downloader

**Main Menu → Online Updater → Core Downloader** lists the cores of this release
and installs one with a press. It's how the portable package gets its cores
without a computer. **Update Installed Cores** in the same menu replaces your
cores with this release's when they differ.

- The list and the cores come from this version's GitHub release
  (`https://github.com/HunterBowTen/retroarch-ps3/releases/download/v<version>/`):
  `index-extended` and one `<core>_libretro_psl1ght.SELF.zip` per core.
- Each core is a whole RetroRSX program, so a core only works with the same
  version of RetroRSX. The downloader only offers cores of your version.
- The download holds the core only. The free system files some cores use
  (blueMSX's databases and C-BIOS) are only in the per-core zips:
  [add them by hand](updating.md#add-a-core-to-portable) for MSX.
- On the first start RetroArch may ask to download "downloadable files (menu assets,
  controller profiles, core info, databases)". RetroRSX ships what it needs:
  choose **Cancel**.
- Under **Settings → Core → Core Updater** (or `core_updater_auto_backup`), RetroArch
  can keep a backup of a core it replaces.

## Systems in the menu

RetroRSX ships an empty list (playlist) for each system in the
[USB folder layout](usb-drives.md#folder-layout). When RetroRSX starts and finds
`ROMS/<folder>` on a USB drive (`/dev_usb000` to `/dev_usb007`) or `/dev_hdd0/ROMS`,
it adds that system's list to the menu, with the system's icon. To fill it:

1. Go to **Settings → Playlists → Manage Playlists**.
2. Choose **Refresh All Playlists**, or one system and then **Refresh Playlist**.
   RetroRSX scans the folders for each system's file types, also inside ZIP and
   7z files for cartridge systems.

Refresh again after you copy new games. Games start in the system's default core
(the full package) or ask for a core (the portable package). A list you delete
comes back at the next start while its folder exists: rename the folder to hide
a system. Lists already in your `playlists` folder are never replaced.

| Folder | Lists |
| --- | --- |
| `nes/` | Nintendo Entertainment System (`.nes`), Famicom Disk System (`.fds`) |
| `snes/`, `gba/`, `virtualboy/` | Super Nintendo, Game Boy Advance, Virtual Boy |
| `gb/` | Game Boy (`.gb`), Game Boy Color (`.gbc`) |
| `megadrive/`, `mastersystem/`, `gamegear/`, `sega32x/` | Mega Drive, Master System, Game Gear, 32X |
| `psx/` | PlayStation: `.cue`, `.chd`, `.pbp`, `.m3u` |
| `pcengine/` | PC Engine (`.pce`), PC Engine CD (`.cue`, `.chd`) |
| `supergrafx/`, `neogeocd/` | SuperGrafx, Neo Geo CD |
| `ngp/`, `wonderswan/` | Neo Geo Pocket and Color, WonderSwan and Color |
| `atari2600/`, `atari7800/`, `atarilynx/`, `atari800/` | Atari 2600, 7800, Lynx, 8-bit |
| `intellivision/`, `vectrex/` | Intellivision, Vectrex |
| `arcade/`, `neogeo/`, `cps/` | MAME 2003-Plus, Neo Geo, CPS-1 and CPS-2 (ZIP sets) |
| `amiga/`, `c64/`, `zxspectrum/`, `amstradcpc/`, `msx/` | Amiga, C64, ZX Spectrum, Amstrad CPC, MSX |
| `ports/doom/` | Doom (`.wad`) |

Games may sit in subfolders (one folder per game is fine), except in `arcade/`, `neogeo/`,
`cps/` and `ports/doom/`, where only the top of the folder is read.

DOS and the other game engines have no list: start them with **Load Content**.

## Box art

Box art and title screens show beside a list's games. RetroRSX downloads them as
you browse a list (**Settings → Playlists → On-Demand Thumbnail Downloads**), from
the [libretro-thumbnails](https://github.com/libretro-thumbnails) collection. To
fetch a whole list at once, use **Online Updater → Playlist Thumbnails Updater**.
Images go to `/dev_hdd0/game/RRSX00001/USRDIR/thumbnails/`.

- A picture is found by the game's name in the list, so names must match
  libretro's (the No-Intro and Redump names, for example `Super Mario World (USA)`).
- **Images cost menu speed on a PS3.** If the menu feels slow, turn them off under
  **Settings → User Interface → Appearance**: **Primary Thumbnail** and
  **Secondary Thumbnail** to **OFF** (`menu_thumbnails = "0"`,
  `menu_left_thumbnails = "0"` in `retroarch.cfg`).

## Resume where you left off

For these cores RetroRSX saves a state when you leave a game (Close Content,
Quit, or the PS button's Quit Game) and loads it when you start the game again:
Nestopia, FCEUmm, Snes9x, Snes9x 2010, Gearboy, Gambatte, mGBA, gpSP, Beetle VB,
Genesis Plus GX, PicoDrive, Beetle PCE Fast, Beetle SuperGrafx, Beetle NeoPop,
Beetle WonderSwan, Stella 2014, ProSystem, Handy and VecX.

- It's off for PlayStation, DOS, computers, arcade and game engines: their states
  are large or unreliable.
- For a cold start, choose **Quick Menu → Restart**.
- The setting comes from a file per core in your `config/<core>/` folder, copied on
  first use. A file you already had (Beetle VB's from 0.1.0) keeps your settings:
  add `savestate_auto_save = "true"` and `savestate_auto_load = "true"` yourself.
  To turn it off for a core, set both to `"false"` in `config/<core>/<core>.cfg`.
- Save states also get a small screenshot now (`savestate_thumbnail_enable`).

## RetroAchievements

[RetroAchievements](https://retroachievements.org) adds achievements to many
8-bit and 16-bit games. RetroRSX doesn't log in for you:

1. Create an account on retroachievements.org from a computer or phone.
2. In RetroRSX, open **Settings → Achievements**, turn on **Achievements**, and
   enter your **Username** and **Password** with the on-screen keyboard.
3. Start a game. A notice shows the game's achievements.

The login goes over HTTPS. After it, RetroArch keeps a login token in
`retroarch.cfg`: don't share that file. **Hardcore mode** (on by default) turns off
save states, so resume and rewind don't work in it; turn Hardcore off in the same
menu to keep them. Which cores support achievements: see
[RetroAchievements' list](https://docs.retroachievements.org/general/emulator-support-and-issues.html).

## Cheats

**Online Updater → Update Cheats** downloads libretro's cheat collection
(about 40 MB) into `USRDIR/cheats`. It unpacks to tens of thousands of small
files: about 15 minutes on a PS3, with the menu slow meanwhile. Instead you can copy only your systems'
folders from [libretro-database `cht/`](https://github.com/libretro/libretro-database/tree/master/cht)
to `/dev_hdd0/game/RRSX00001/USRDIR/cheats/`. In a game, choose
**Quick Menu → Cheats → Load Cheat File**. The cheat files are
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/), by the libretro-database contributors.

## Play together (netplay)

Netplay lets two or more players play one game over the network, each on their
own console: one **hosts**, the others **join**. Only button presses travel; both
sides run the same game.

- **Both sides need the same core from the same RetroRSX version, and the same
  game file.** PS3 to PS3 is the case to expect to work. A PC with RetroArch may
  not match: different core versions or byte order break the session.
- **Host:** load a game, then **Quick Menu → Netplay → Start Netplay Host**
  (or the Netplay column in the menu). On a home network, give the other player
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
- Untested on a PS3 so far. Expect the CPU-heavy cores (SNES with Snes9x, GBA,
  PlayStation) to drop frames.

## CRT filter

**Quick Menu → CRT Filter** (while a game runs), or **Settings → Video → Scaling →
CRT Filter**, gives games a CRT look:
**Scanlines** darkens the gaps between the game's lines, **CRT** adds softer
lines and an aperture-grille mask. Menus are not affected. It's off by default
and works per core or per game through overrides (`video_rsx_crt`: `0` off,
`1` scanlines, `2` CRT). It looks best with **Integer Scale** on, which RetroRSX
turns on for the console and handheld cores. On a PS3 at 720p it costs no
measurable speed (Genesis Plus GX, Snes9x and Tekken 3 stayed at 60 FPS).

To keep a picture of it, turn on **Settings → Video → Output → GPU Screenshot**:
screenshots then show what the TV shows, CRT filter included, instead of only
the game's own frame.

## Wallpaper

RetroRSX's own menu background is in the package but not on by default, because
any menu image halves the menu's frame rate on a PS3. To try it, choose
**Settings → User Interface → Appearance → Background Image** and pick
`assets/wallpapers/retrorsx.png`, or set
`menu_wallpaper = "/dev_hdd0/game/RRSX00001/USRDIR/assets/wallpapers/retrorsx.png"`
in `retroarch.cfg`. Set it back to empty to remove it.
