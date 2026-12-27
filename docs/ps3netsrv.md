# Games from a PS3 Net Server

New in RetroRSX 0.2.60. It was tested on a PS3 (firmware 4.93, Cobra, over Wi-Fi) and in RPCS3 on
26 December 2026: cartridge games and a PlayStation disc game ran from the share at the speed they have
from a USB drive (see [Limits](#limits)). Everything was measured over Wi-Fi; a wired connection was not.
[What was tested](internal/net-share.md).

[What it is](#what-it-is) · [Limits](#limits) · [Set it up](#set-it-up) · [Game lists](#game-lists) ·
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

1. On the computer, start ps3netsrv with the folder to share. Put games in it as on a USB drive:
   `ROMS/snes/`, `ROMS/megadrive/` and so on ([folder names](usb-drives.md#folder-layout)). PlayStation
   disc images can also stay in `PSXISO/`, where webMAN MOD keeps them.
2. In RetroRSX, open **Settings → Network**:
   - **PS3 Net Server Address**: the computer's name or IP address, for example `192.168.1.20`. The
     address alone, without a port or folder.
   - **PS3 Net Server Port**: 38008 unless you started the server with another.
   - **PS3 Net Server Timeout**: 1 to 10 seconds, 3 by default.
3. Choose **Test PS3 Net Server Connection**. It connects and says which of `ROMS` and `PSXISO` it found,
   or why it could not connect.
4. Browse the share in **Load Content → `/ps3net:/`**.

To turn the feature off, clear the address.

## Game lists

**Add Games From the PS3 Net Server** (Settings → Network) looks through the share's system folders
and makes a list for each one that holds games, named after the system with "(Network)" at the end, for
example "Nintendo - Super Nintendo Entertainment System (Network)". Games in `PSXISO/` get a list of their
own. USB lists are not changed.

- Run it again after you add or remove games on the server.
- The lists stay when the server is off: RetroRSX never checks them at start. A game from a
  list then fails to start with a message.
- If the connection fails during the scan, the lists you had before are kept, and a message says so.
- A folder of 3,000 games took under half a minute to scan on the PS3 over Wi-Fi.
- The lists show the box art of their system: the pictures in `thumbnails/<system name>/`, the same ones
  the USB list of that system uses.

## Messages

The connection test shows these, and so does a folder of the share that could not be opened.

| Message | What to check |
| --- | --- |
| no address is set / is not an address | The address setting: a name or IP address only |
| the network is not connected | The PS3's own network settings |
| does not answer / nothing at … on port … | The computer is on, ps3netsrv runs, the port matches, a firewall lets the port through. A computer whose firewall hides closed ports gives "does not answer" also when only ps3netsrv is not running |
| the connection was closed | Another program on this PS3 (webMAN MOD, multiMAN) uses the same server |
| what answers … is not a PS3 Net Server | The port belongs to another program |
| connected, but the share has no ROMS or PSXISO folder | The folder you gave to ps3netsrv |
