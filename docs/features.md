# Features

Everything RetroRSX can do, with where it was checked and where to read more.
**PS3** means it ran on a real console (firmware 4.93, Cobra 8.5); **RPCS3** means
it ran in the RPCS3 emulator.

To set one up, see [configure the main features](configuring.md).

## Playing

| Feature | What you get | Checked on | More |
| --- | --- | --- | --- |
| 47 cores | Consoles, handhelds, arcade, computers and game engines | PS3: 38 of 49 system and core pairs | [Systems and cores](cores.md) |
| PlayStation at full speed | PCSX-ReARMed with a working recompiler: 60 FPS in a 3D game | PS3 | [Choosing a core](playing-games.md#choosing-a-core) |
| 32X at full speed | PicoDrive with a working recompiler: 60 FPS, 30 without it. Needs Cobra: on HEN the recompiler stays off | PS3 (one game) | [Choosing a core](playing-games.md#choosing-a-core) |
| Dreamcast (experimental) | NotDC's engine as a core, with its recompiler. Needs your own BIOS | Not on a PS3 yet with this version of the engine; RPCS3 (a test program) | [Dreamcast](playing-games.md#dreamcast) |
| Save states | Save and load anywhere, with a small screenshot | PS3 (loading hung in mGBA and Beetle VB on 19 December; not seen again on the 21st, cause unknown) | [Save and resume](playing-games.md#save-and-resume) |
| Resume where you left off | 17 cores save on exit and load on start | PS3 for 15 cores; ProSystem and Handy in RPCS3 only | [Resume](online.md#resume-where-you-left-off) |
| Rewind | Hold a button to play backwards | PS3: full speed on NES, SNES, Mega Drive and Game Boy | [Rewind](online.md#rewind) |
| Run-Ahead | Less input lag on light cores | PS3 (NES, 1 frame, full speed) | [Run-Ahead](online.md#run-ahead) |
| Cheats | libretro's cheat collection | PS3 (the download takes about 16 minutes to unpack) | [Cheats](online.md#cheats) |
| Button remaps | Per game or per core | PS3 (a game remap saved and loaded again) | [Controller shortcuts](playing-games.md#controller-shortcuts) |
| NTFS and exFAT drives | Games on NTFS and exFAT USB drives, read-only, files over 4 GiB included | NTFS: PS3 (SNES, NES, Mega Drive and PS1 at full speed). exFAT: not on a PS3 yet, disk images only | [NTFS and exFAT](usb-drives.md#ntfs-and-exfat-drives) |
| Games from a PS3 Net Server | Games on a ps3netsrv share of your home network, read-only. New in 0.3.0 | On the PS3 over Wi-Fi and in RPCS3: a cartridge game at 60 FPS; a PlayStation disc game at the speed it has from a USB drive. Not tried on HEN or over a cable | [PS3 Net Server](ps3netsrv.md) |

## Picture and menu

| Feature | What you get | Checked on | More |
| --- | --- | --- | --- |
| Ozone menu | RetroArch's modern menu, in Basic Black or one of its colour themes; Cross confirms as on the PS3 | RPCS3 (picture); PS3 on 18 December: about 30 FPS | [Menu style](#menu-style) |
| XMB menu | The PS3-style menu, near 60 FPS: **Quick Menu → Menu → xmb** in a game, or **Settings → Drivers → Menu**; it changes at once. The portable package fetches XMB's font and icons from the downloads site the first time | PS3; the switch without a restart: RPCS3 only | [Playing games](playing-games.md) |
| RGUI menu | The plain text menu, the lightest, with color themes | RPCS3 only | [RGUI](configuring.md#rgui-the-plain-text-menu) |
| CRT filter | Scanlines or a CRT mask from the PS3's graphics chip | PS3 (speed), RPCS3 (picture) | [CRT filter](online.md#crt-filter) |
| CRT TV Picture (480i, Steadier) | Less flicker on a real CRT TV: every game line is drawn twice. For 480i and 576i, or with CRT Toolset's 240p | RPCS3 only | [CRT TV](online.md#crt-tv-240p) |
| Bezels | Console artwork in the black bars, for 15 systems, downloaded on first use | PS3 (NES at full speed), RPCS3 (picture) | [Bezels](online.md#bezels) |
| Menu languages | 36 languages, downloaded on first use | PS3 (Ukrainian) | [Menu language](online.md#menu-language) |
| Menu sounds | Sounds for OK, Cancel and scrolling | PS3 (stable; not heard yet) | [Menu sounds](online.md#menu-sounds) |
| Wallpaper | RetroRSX's own menu background | PS3 (halves the menu's frame rate) | [Wallpaper](online.md#wallpaper) |

## Library

| Feature | What you get | Checked on | More |
| --- | --- | --- | --- |
| Systems in the menu | A list per `ROMS/<system>/` folder that holds games, with the system's icon | PS3 | [Systems in the menu](online.md#systems-in-the-menu) |
| Box art | Covers and title screens, downloaded as you browse | PS3 (downloads and menu speed; picture seen in RPCS3) | [Box art](online.md#box-art) |

## Online

All of these need the PS3 connected to the internet.

| Feature | What you get | Checked on | More |
| --- | --- | --- | --- |
| Core Downloader | Add cores to the portable package from the menu | RPCS3 | [Core Downloader](online.md#core-downloader) |
| BIOS Downloader | Lists and fetches the BIOS files your cores lack | PS3 | [BIOS files](bios.md#download-missing-files-from-the-menu) |
| Netplay | Two or more players over the network, PS3 to PS3 | PS3 with RPCS3 (NES); two PS3s not tested | [Netplay](online.md#play-together-netplay) |
| RetroAchievements | Achievements for 8-bit and 16-bit games, over HTTPS | RPCS3 | [RetroAchievements](online.md#retroachievements) |
| Cloud Sync | Saves and states on your own WebDAV server | RPCS3 (upload only) | [Cloud Sync](online.md#cloud-sync) |

## Other

| Feature | What you get | Checked on | More |
| --- | --- | --- | --- |
| Installs beside RetroArch | Its own title ID (`RRSX00001`), settings and saves | PS3 | [Updating](updating.md) |
| Saves from RetroArch PSX CE | In-game saves of the older PS3 port, picked up when you start a game | PS3 (SNES, with a test save); the other systems in tests on a computer | [What carries over](updating.md#saves-from-retroarch-psx-ce) |
| Nintendo 64 | A core built from Salsa64's engine: nothing else to install. Four controllers, each with a Controller Pak, a Rumble Pak or nothing, and the cartridge's clock | PS3 (three games); accessories, controllers 2 to 4 and the clock: RPCS3 only, vibration not tried yet | [Nintendo 64](nintendo-64.md) |
| Back to multiMAN | Quit a game started from multiMAN's Retro column and return there | RPCS3 (experimental) | [multiMAN](usb-drives.md#launching-from-multiman) |

## Not supported

- **RetroArch shaders and video or audio filters.** The PS3 driver has no shader
  interface, and this build has no filters. The
  [CRT filter](online.md#crt-filter) is RetroRSX's own replacement.
- **Cores too slow for a PS3**: see [not included](cores.md#not-included).

## Menu style

To switch between Ozone, XMB and RGUI while playing, open **Quick Menu → Menu** and select
`ozone`, `xmb` or `rgui`. The game stays open. You can also use **Settings → Drivers → Menu**.

To change Ozone’s default Basic Black theme, open
**Settings → User Interface → Appearance → Color Theme**.

## Screenshots

![A system's game list with box art and a title screen](screenshots/library-box-art.png)

![The same picture with the CRT filter off, with scanlines and with the CRT mask](screenshots/crt-filter.png)

*CRT filter off, scanlines and CRT mask. Captured in RPCS3 at 720p.*

![An NES game framed by NES artwork, drawn with the CRT filter](screenshots/bezel-nes-crt.png)

*A bezel and the CRT filter around an NES game. Captured in RPCS3 at 720p.*

| Mr.Boom | NES · CRT filter | PlayStation · 240p Test Suite | Quake II demo |
| --- | --- | --- | --- |
| ![Mr.Boom player selection](screenshots/mrboom.png) | ![An NES game with the CRT filter](screenshots/nes-fceumm-crt.png) | ![PlayStation test patterns](screenshots/psx-pcsx.png) | ![Quake II demo on PS3](screenshots/quake2-vitaquake2.png) |

*Captured on a PS3 with Cobra CFW.*
