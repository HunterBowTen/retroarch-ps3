# Playing games

[First installation](../README.md#play-your-first-game) · [USB folders](usb-drives.md) · [Fix a problem](troubleshooting.md)

A **core** is the emulator or game engine. **Content** is the game file you open
with it. The full package includes Mr.Boom, so you can try the controls immediately.

## Start or change a game

1. Choose **Load Core**. For a built-in game like Mr.Boom, wait for the menu to
   return and select **Start Core**. For your own game, choose **Load Content**.
2. Open your USB drive (`/dev_usb000/`, or `/ntfs0a:/` and `/exfat0:/` for
   [NTFS and exFAT](usb-drives.md#ntfs-and-exfat-drives)) and [select the right file](usb-drives.md#which-file-to-open).
   For a PlayStation disc with several tracks, open the cue sheet once.
3. To change games, save in the game first. Click both sticks and choose
   **Close Content**. Open **Load Content** again for the same system, or
   **Load Core** for another emulator. A brief restart when changing cores is normal.
4. To finish, close the game and use **Main Menu → Quit**.
   Wait for the XMB before unplugging the drive.

## Controller shortcuts

| Action | Default |
| --- | --- |
| Move through menus | Directional pad |
| Confirm | The PS3 confirm button, usually Cross |
| Back | Circle if Cross confirms, otherwise Cross |
| Open the Quick Menu | Press L3 and R3 together |
| Return to the game | Quick Menu → Resume |

To change a game's buttons, open **Quick Menu → Controls → Port 1 Controls**.
Change one mapping and resume to test it. Under **Manage Remap Files**, choose
**Save Game Remap File** to limit the change to that title. A core remap affects
other games using the same emulator. For a second player, connect the second
controller, check Port 2 and try a two-player game such as Mr.Boom.

## Choosing a core

| System | Try first | Alternative |
| --- | --- | --- |
| SNES | Snes9x | Snes9x 2010 |
| NES | Nestopia | FCEUmm |
| Mega Drive | Genesis Plus GX | PicoDrive |
| Game Boy Advance | mGBA | gpSP |
| Game Boy / Color | Gearboy | Gambatte |
| Arcade | Match the archive to the emulator | MAME 2003-Plus for 0.78 sets |
| Master System / Game Gear / SG-1000 / Sega CD | Genesis Plus GX | — |

These are starting points from the [build list](../cores.txt) and [hardware tests](cores.md).
For 32X use PicoDrive. It ran at full speed on custom firmware with Cobra, and at half speed without it ([results](cores.md#consoles-and-handhelds)).

### PlayStation: this core or the PS3's own emulator

The PS3 already plays PS1 discs with Sony's emulator, and it is faster and more
compatible than PCSX-ReARMed. PCSX-ReARMed draws in software, so heavy 3D scenes
skip frames to keep full speed. Pick by what you want:

- **PCSX-ReARMed** for save states, fast-forward, the
  [CRT filter](online.md#crt-filter), per-game button remaps, `.chd` and `.pbp` files, and
  one menu for all your systems.
- **The PS3's own emulator** to play a demanding 3D game at the best speed and
  sound, or when a game misbehaves in PCSX-ReARMed.

### GameCube

The full package includes the HarissaCube player. Put unpacked ISO, GCM or CISO discs
in `ROMS/gamecube` on a FAT32, NTFS or exFAT USB drive, or in `/dev_hdd0/ROMS/gamecube`. Restart RetroRSX, refresh the
**Nintendo - GameCube** playlist and select a game. No separate installation or BIOS is needed.
The playlist is first in the menu and stays there when no drive has GameCube games.
Network shares, RVZ and GCZ are unsupported.

The player uses controller 1. Cross, Square, Circle and Triangle map to A, B, X and Y.
R1 is Z, L2 and R2 are the triggers, and the right stick is the C stick.
Save in the game, then press **L3 + R3** to flush the card and return to RetroRSX.
The Quick Menu, save states and RetroArch filters are unavailable.

**Back up the shared memory card before uninstalling RetroRSX.** All users of this installation share
`/dev_hdd0/game/RRSX00001/USRDIR/gamecube/saves/MemoryCardA.raw`. Older test builds used a different card.
If a previous GameCube playlist opens PlayCube, back up and remove that list, then restart RetroRSX.

Expect slowdowns, audio gaps and graphics errors. The PS3 uses the recompiler by default.
For RPCS3, create an empty file named `interpreter` in `USRDIR/gamecube` to use the slower interpreter
and enable `player.log` for diagnostics.

### Dreamcast

Dreamcast games run in the NotDC core. **This is experimental:** this version of its engine has not been played on a PS3 yet.
Games may be slow, have sound or picture errors, or not start.

1. Copy your own BIOS, `dc_boot.bin` (exactly 2 MB), to `/dev_hdd0/game/RRSX00001/USRDIR/system/dc/`. Create `dc` if it's missing.
   Your `dc_flash.bin` (128 KB) can go there too; it is optional.
2. Copy your games to `ROMS/dreamcast` on a FAT32, NTFS or exFAT drive, or on the internal drive: `.gdi`, `.cdi`, `.chd`, or a `.cue`
   with its `.bin` files. FAT32 can't hold files of 4 GB or more; Dreamcast discs are smaller.
3. Restart RetroRSX and open the Dreamcast list. Fill it with **Settings → Playlists → Manage Playlists → Refresh All Playlists**.

- **Buttons:** Cross is A, Circle B, Square X, Triangle Y. L2 and R2 are the triggers; L1 and R1 press them all the way.
- **Saving:** games save to a memory card (VMU) file in RetroRSX's saves folder, the same one for all games. There are no save states.
- **Speed:** keep **Quick Menu → Core Options → Processor** on Recompiler and **SPUs** on On. The Interpreter runs at about half speed even in a
  simple test, so use it only to find out why a game doesn't start.
- **If a game freezes or shows a black screen:** set **Quick Menu → Core Options → Memory access by page fault** to Off and start the game again.
- Not tested: HEN, rumble.

## Save and resume

**In-game saves** use the game's own save feature. Save normally, close content
and reopen the same game with the same core and PS3 account. Check that your
progress survived before relying on it.

**Save states** capture a moment in a running game. If supported, open
**Quick Menu → Save States**, choose an unused **State Slot** and select **Save State**. After
playing a little longer, select the same slot and **Load State** to return.
Loading replaces your current progress, and a new save in that slot replaces
the old state. If you disabled the submenu, look in the Quick Menu itself.

Keep a regular in-game save too. States can depend on the exact core and
version. [Back up both folders](updating.md#back-up-first) before updating.
Persistence still needs a full PS3 test.

## Check performance

Enable **Settings → User Interface → On-Screen Notifications → Notification
Visibility → Display Framerate**. Compare the same scene with the target in
[the results table](cores.md). A 50 FPS PAL title can be running perfectly.

Start with the shipped settings. Threaded video helps Beetle VB, PUAE and
vitaQuake 2 but slowed some other cores in testing. For PS1, check **Quick
Menu → Core Options → System → Dynamic Recompiler**. Even when enabled, the core can
fall back to the slower interpreter. See [slow games](troubleshooting.md#slow-games).
