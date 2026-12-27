# Games from a PS3 Net Server

New in RetroRSX 0.3.63. It was tested on a PS3 (firmware 4.93, Cobra, over Wi-Fi) and in RPCS3 on
26 December 2026: cartridge games and a PlayStation disc game ran from the share at the speed they have
from a USB drive (see [Limits](#limits)). Everything was measured over Wi-Fi; a wired connection was not.
[What was tested](internal/net-share.md).

[What it is](#what-it-is) · [Limits](#limits) · [Set it up](#set-it-up) · [Folder names](#folder-names) ·
[Game lists](#game-lists) ·
[Messages](#messages)

## What it is

ps3netsrv is the small server program that webMAN MOD, multiMAN and IRISMAN use to load PS3 games from a
computer or NAS (network storage). RetroRSX can read the same share: the server's folder appears in
*Load Content* as `/ps3net:/`, and a game there starts like a game on a USB drive.

Use [aldostools' ps3netsrv](https://github.com/aldostools/webMAN-MOD/tree/master/_Projects_/ps3netsrv),
the one that comes with webMAN MOD. Other servers of the same protocol are not tested.

## Limits

- **Home network only.** The server has no password and no encryption: anyone who reaches its port
  reads the whole shared folder. Never open that port to the internet.
- **Read-only.** RetroRSX writes nothing to the share. Saves, save states and settings stay on the PS3.
- **One program at a time.** The server keeps one connection per PS3. While webMAN MOD or multiMAN on the
  same console uses the server, RetroRSX loses its connection, and the other way round. Don't keep a
  PS3 game mounted from the server while you play from it in RetroRSX.
  (This follows from how the server works; it has not been tried on a console.)
- **The menu waits for the server.** When the server is off, opening `/ps3net:/` or a game from it waits
  up to the timeout you set (3 seconds unless changed); the folder then shows why the server could not be
  used (see [Messages](#messages)).
  Starting RetroRSX does not wait: it does not contact the server until you open something on it
  (measured on the PS3: the same start time with the server on and with it off).
- **Cartridge games are read whole into memory** when they start, so the network matters only for
  the load time: an NES game ran at 60 FPS from the share on the PS3, as from USB.
- **Disc games are read during play.** RetroRSX reads ahead of the game, up to half a megabyte, and keeps
  1 MiB of the disc in memory. On the test PS3 over Wi-Fi (about 0.9 MB/s to the server) a PlayStation game
  ran at 60 FPS while it played video from the disc, as from a USB drive; before RetroRSX read ahead it
  ran at about 42. A slower or busier network than that can still make a disc game stutter.
- **If the server or the network drops during a disc game,** the game stands still while RetroRSX waits
  for the server, for up to 15 seconds, and goes on when the server is back. After 15 seconds RetroRSX
  answers again, so you can open the menu or quit. A PlayStation game then waits like a console with an
  unreadable disc and goes on by itself when the server returns (tried with the server away for 40
  seconds).
- **Disc games from the share are checked for PlayStation only.** Disc games of other systems have not
  been tried from the share: after a longer outage they may report a disc error and need to be loaded
  again.
- A folder shows at most 20,000 files.
- If a file changes on the server while a game has it open, the game gets a read error
  rather than mixed data.

## Set it up

Everything is on one screen: **Main Menu → PS3 Net Server**, the row under Load Content. It shows these four
steps, then the settings, the connection test, **Add Games From the PS3 Net Server** and **Open the Share's
Folder**.

1. On the computer, start ps3netsrv with a folder that holds `ROMS` and `PSXISO`. Games go in
   `ROMS/<system>`, as on a USB drive: `ROMS/snes/`, `ROMS/megadrive/` and so on
   ([folder names](usb-drives.md#folder-layout)). **A share that webMAN MOD already uses works as it is**:
   see [Folder names](#folder-names). PlayStation disc images can also stay in `PSXISO/`, where webMAN MOD
   keeps them.
2. In RetroRSX, open **Main Menu → PS3 Net Server** and enter the computer's address:
   - **PS3 Net Server Address**: the computer's IP address or name, for example `192.168.1.20`. The
     address alone, without a port or folder.
   - **PS3 Net Server Port**: 38008 unless you changed it in ps3netsrv.
   - **PS3 Net Server Timeout**: 1 to 10 seconds; 3 is right for most networks.
3. Run **Test PS3 Net Server Connection**. It connects and says which of `ROMS` and `PSXISO` it found,
   or why it could not connect.
4. Run **Open the Share's Folder** to browse the games (the same folder as **Load Content → `/ps3net:/`**),
   or put the games into the systems' lists with **Add Games From the PS3 Net Server** ([Game lists](#game-lists)).

Home network only: the server has no password.

The same settings and actions are also in **Settings → Network**.

To turn the feature off, clear the address. `/ps3net:/` stays in Load Content and then shows a row that opens
the PS3 Net Server screen.

## Folder names

Under `ROMS`, RetroRSX takes a system's folder under the name it has on a USB drive and under the names
webMAN MOD uses, in upper or lower case: `ROMS/snes`, `ROMS/SNES` and `ROMS/Snes` are all the Super
Nintendo's. On a server that tells upper case from lower (Linux, most NAS), two such folders can exist
side by side: the games of both go into the system's one list.

| System's folder on a USB drive | Also taken (webMAN MOD's names) |
| --- | --- |
| `nes` | `FCEUMM`, `NESTOPIA`, `QNES` |
| `snes` | `MSNES`, `SNES9X`, `SNES9X2005`, `SNES9X2010`, `SNES9X_NEXT` |
| `gb` | `GBC`, `GAMBATTE`, `GEARBOY`, `TGBDUAL` |
| `gba` | `VBA`, `MGBA` |
| `virtualboy` | `VBOY` |
| `gameandwatch` | `GW` |
| `megadrive` | `GENESIS`, `GEN`, `MEGAD` |
| `mastersystem` | `MASTER` |
| `gamegear` | `GG` |
| `pcengine` | `PCE`, `PCECD` |
| `supergrafx` | `SGX` |
| `ngp` | `NGPC` |
| `neogeocd` | `NEOCD` |
| `neogeo` | `NEO` |
| `wonderswan` | `WSWAM`, `WSWAMC` |
| `atari2600` | `ATARI`, `STELLA` |
| `atarilynx` | `LYNX`, `HANDY` |
| `intellivision` | `INTV` |
| `vectrex` | `VECX` |
| `colecovision` | `COLECO` |
| `arcade` | `MAME`, `MAME2003`, `MAMEPLUS` |
| `msx` | `MSX2`, `BMSX`, `FMSX` |
| `c64` | `X64`, `X64SC`, `VICE` |
| `zxspectrum` | `FUSE` |
| `amstradcpc` | `CAP32` |
| `ports/doom` | `DOOM` |

Every other system's folder has the same name in both layouts (`n64`, `segacd`, `sg1000`, `pokemini`,
`atari7800`, `atari800`, `amiga` and so on). webMAN MOD's folders `FBA`, `FBNEO`, `FBA2012`, `PICO`,
`MAME2000`, `MIDWAY`, `DOSBOX` and those of systems RetroRSX has no list for are not taken: browse them in
`/ps3net:/`.

## Game lists

**Add Games From the PS3 Net Server** (Main Menu → PS3 Net Server) looks through the share's system folders
and puts their games into the list of their system, beside the games of your drives: the share's Nintendo 64
games are in "Nintendo 64", its PlayStation games (from `ROMS/psx` and from `PSXISO/`) in "PlayStation 1".
Each of them is marked: its name starts with **[ps3net]**.

- **Where they are in a list.** A list is sorted by name, so the marked games stand together: after the games
  whose names start with a digit, before those that start with a letter.
- **To see only them**, search the list for `ps3net`.
- Run it again after you add or remove games on the server. Only the share's games of a list are replaced: a
  game that left the share leaves the list, the games of your drives are not touched. A share's game that is
  still there keeps the name you gave it and the core you chose for it.
- A system that has no list yet, because no drive holds games of it, gets one.
- **Refresh Playlist** looks through your drive's folder only and leaves the share's games in the list, as does
  a manual scan of that folder (but not one with **Overwrite Playlist** on, which empties the list first).
- The games stay in the lists when the server is off: RetroRSX never checks them at start. Starting one then
  shows why the share cannot be used and does not start the game.
- If the connection fails during the scan, the lists of the systems it had not finished stay as they were,
  and a message says so.
- A folder of 3,000 games took under half a minute to scan on the PS3 over Wi-Fi.
- Box art is the system's own, found by the game's name without the mark.
- The same disc image kept in both `ROMS/psx` and `PSXISO` shows twice: remove one copy.
- Earlier builds made lists of their own for the share, "… (Network)". The first scan that runs to its end
  deletes them; core choices made in them are not carried over.

## Messages

The connection test shows these, and so does a folder of the share that could not be opened.

| Message | What to check |
| --- | --- |
| no address is set / is not an address | The address setting: a name or IP address only. With no address set, `/ps3net:/` shows a row that opens Main Menu → PS3 Net Server ([Set it up](#set-it-up)) |
| the network is not connected | The PS3's own network settings |
| does not answer / nothing at … on port … | The computer is on, ps3netsrv runs, the port matches, a firewall lets the port through. A computer whose firewall hides closed ports gives "does not answer" also when only ps3netsrv is not running |
| the connection was closed | Another program on this PS3 (webMAN MOD, multiMAN) uses the same server |
| what answers … is not a PS3 Net Server | The port belongs to another program |
| connected, but the share has no ROMS or PSXISO folder | The folder you gave to ps3netsrv |
