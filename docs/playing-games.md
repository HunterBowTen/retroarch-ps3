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
| NES | Nestopia | FCEUmm, used for Spacegulls |
| Mega Drive | Genesis Plus GX | PicoDrive |
| Game Boy Advance | mGBA | gpSP |
| Game Boy / Color | Gearboy | Gambatte |
| Arcade | Match the archive to the emulator | Alien Arena ran with MAME 2003-Plus |
| Master System / Game Gear / SG-1000 / Sega CD | Genesis Plus GX | — |

These are starting points from the [build list](../cores.txt) and [hardware tests](cores.md).
For 32X use PicoDrive. Knuckles' Chaotix ran at full speed on custom firmware with Cobra, and at half speed without it ([results](cores.md#consoles-and-handhelds)).

### PlayStation: this core or the PS3's own emulator

The PS3 already plays PS1 discs with Sony's emulator, and it is faster and more
compatible than PCSX-ReARMed. PCSX-ReARMed draws in software, so heavy 3D scenes
skip frames to keep full speed. Pick by what you want:

- **PCSX-ReARMed** for save states, fast-forward, the
  [CRT filter](online.md#crt-filter), per-game button remaps, `.chd` and `.pbp` files, and
  one menu for all your systems.
- **The PS3's own emulator** to play a demanding 3D game at the best speed and
  sound, or when a game misbehaves in PCSX-ReARMed.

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
