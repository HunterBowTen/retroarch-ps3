# External emulators: Nintendo 64

RetroRSX can list games for an emulator that is a PS3 application of its own, and start that emulator for you.
It is not part of RetroRSX: you install it yourself.

| System | Emulator | Tested with | When you choose a game |
| --- | --- | --- | --- |
| Nintendo 64 | [Salsa64](https://github.com/ricowp81/Salsa64/releases) by ricowp81 | 0.2.16; needs 0.2.9 or later | The game starts |

**This is experimental.** It was tried in the RPCS3 emulator with empty test files, not yet on a PS3 or with real games.

## Set it up

1. Install the emulator's package on the PS3 and start it once from the XMB.
2. Copy your games to one of these folders:

   | System | FAT32 USB drive | Internal drive | Files |
   | --- | --- | --- | --- |
   | Nintendo 64 | `ROMS/n64/` | `/dev_hdd0/salsa64/` | z64, n64, v64 |

3. Restart RetroRSX. The system appears in the menu. Fill its list with
   **Settings → Playlists → Manage Playlists → Refresh All Playlists**.

## Good to know

- **Quitting the emulator** goes to the XMB, not back to RetroRSX.
- **RetroRSX's features don't apply** in these games: saves, save states, filters, bezels, cheats and
  button remaps are the emulator's own.
- **NTFS and exFAT drives don't work** here: only RetroRSX can read them. ZIP and 7z files don't either.
- **"… is not installed"** means that the emulator's package is missing. RetroRSX comes back when you close the message.
- **Load Core** lists it too, as *Nintendo - Nintendo 64 (Salsa64 app)*:
  this starts the emulator without a game.
- For problems inside a game, ask the emulator's author.
