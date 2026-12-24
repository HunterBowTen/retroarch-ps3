# External emulators: Nintendo 64, GameCube and Dreamcast

RetroRSX can list games for emulators that are PS3 applications of their own, and start those emulators for you.
They are not part of RetroRSX: you install each one yourself.

| System | Emulator | Tested with | When you choose a game |
| --- | --- | --- | --- |
| Nintendo 64 | [Salsa64](https://github.com/ricowp81/Salsa64/releases) by ricowp81 | 0.2.16; needs 0.2.9 or later | The game starts |
| GameCube | PlayCube by VIDEOGAMES SCZ | 1.0 | PlayCube opens with that game selected: press Cross to play |
| Dreamcast | [NotDC](https://github.com/Mayo1970/NotDC-PS3/releases) by Mayo1970 | 0.8.3 | NotDC opens its own disc browser: choose the game again there |

NotDC's author has [promised](https://github.com/Mayo1970/NotDC-PS3/issues/260) that the next version opens the
chosen game. RetroRSX already passes it on to versions after 0.8.3, but that can't be tested yet.

**This is experimental.** It was tried in the RPCS3 emulator with empty test files, not yet on a PS3 or with real games.
NotDC doesn't run in RPCS3, so starting it is untested.

## Set it up

1. Install the emulator's package on the PS3 and start it once from the XMB. NotDC also needs a Dreamcast BIOS:
   see [its setup](https://github.com/Mayo1970/NotDC-PS3#install-and-set-up).
2. Copy your games to one of these folders:

   | System | FAT32 USB drive | Internal drive | Files |
   | --- | --- | --- | --- |
   | Nintendo 64 | `ROMS/n64/` | `/dev_hdd0/salsa64/` | z64, n64, v64 |
   | GameCube | `ROMS/gamecube/` | `/dev_hdd0/GCISO/` | iso, gcm, rvz, ciso, gcz |
   | Dreamcast | `ROMS/dreamcast/` | `/dev_hdd0/data/NotDC/discs/` | gdi, cue, cdi, chd, mds, nrg |

3. Restart RetroRSX. The system appears in the menu. Fill its list with
   **Settings → Playlists → Manage Playlists → Refresh All Playlists**.

PlayCube looks in the folder and one level below it, so don't nest GameCube games deeper.

## Good to know

- **Quitting the emulator** goes to the XMB, not back to RetroRSX.
- **RetroRSX's features don't apply** in these games: saves, save states, filters, bezels, cheats and
  button remaps are the emulator's own.
- **NTFS and exFAT drives don't work** here: only RetroRSX can read them. ZIP and 7z files don't either.
- **"… is not installed"** means that the emulator's package is missing. RetroRSX comes back when you close the message.
- **Load Core** lists them too, as *Nintendo - GameCube (PlayCube app)* and *Sega - Dreamcast (NotDC app)*:
  this starts the emulator without a game. Salsa64 is *Nintendo - Nintendo 64 (Salsa64 app)*.
- For problems inside a game, ask the emulator's author.
