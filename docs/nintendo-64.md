# Nintendo 64

RetroRSX plays Nintendo 64 games in a core of its own, built from the engine of
[Salsa64](https://github.com/ricowp81/Salsa64) by ricowp81. You install nothing extra.

Not every game works: expect picture errors in some, and games that don't start.
The picture and accessory options below were tried in the RPCS3 emulator only, not yet on a PS3.

## Play a game

1. Copy your games to `ROMS/n64/` on a USB drive or the internal drive. The files are z64, n64 or v64; ZIP and 7z
   files don't work, so unpack them first.
2. In RetroRSX, select **Settings → Playlists → Manage Playlists → Refresh All Playlists**.
3. Open **Nintendo - Nintendo 64** in the menu and choose a game.

| N64 | PS3 controller |
| --- | --- |
| Control Stick | Left stick |
| A, B | Cross, Square |
| Z | L2 |
| L, R | L1, R1 |
| C buttons | Right stick |
| Start, Control Pad | Start, D-pad |

Four players can play. A game sees all four controllers as plugged in, also those you don't have. If a game doesn't
like that, take one out: **Quick Menu → Controls → Port 2 Controls → Device Type → None**.
**Manage Remap Files → Save Game Remap File**, in the same place as the ports, keeps that for the game.

## What to expect

| | |
| --- | --- |
| Tested on | A PS3 with custom firmware 4.93 and Cobra 8.5. HEN is supported; the speed there is not measured yet |
| Speed | A European game held 49.9 of 50 pictures a second. That is the core's fast mode, which works on custom firmware with Cobra, and on HEN (speed there not measured yet). If the fast mode can't start, games are far too slow to play |
| Picture | Drawn by the PS3's graphics chip at 640×480, twice the N64's resolution |
| Saves | The game's own saves work (cartridge saves and a Controller Pak for each controller). They are written when you close the game |
| Clock | A game with a clock in its cartridge gets the PS3's date and time. If you set another time in the game, it is kept with the save |
| Not supported | Save states, rewind, cheats and the Transfer Pak |
| European games | Run at 50 Hz, as on a European console. On a 60 Hz screen every fifth picture is shown twice, which looks slightly uneven when the camera moves |

## Settings

In a game, open **Quick Menu → Core Options**:

| Option | Choices | What it does |
| --- | --- | --- |
| Processor | Recompiler, Interpreter | Interpreter is the slow mode, for finding faults. Applies on **Restart** |
| Drawing resolution | 640x480, 320x240 | 320x240 is the N64's own resolution, for a game that is too slow. Applies when you start the game again |
| Picture filter | Smooth, Sharp | Sharp shows hard pixel edges |
| Aspect ratio | 4:3, 16:9 | 16:9 stretches the picture to a wide screen |
| Crop the borders | Off, Small, Medium, Large | Cuts the flickering edges some games have; the rest fills the screen |
| Controller 1 accessory | Controller Pak, Rumble Pak, None | What is plugged into the controller: memory for saves, or vibration |
| Controller 2, 3 and 4 accessory | None, Controller Pak, Rumble Pak | The same for the other players |

### Controller Pak or Rumble Pak

As on the N64, a controller holds one of them at a time.

- You can change it while you play: back in the game, the old one is pulled out and the new one is in after about half
  a second. Right after a save to the Controller Pak, the core waits a second longer.
- **Change it only when the game isn't saving or loading,** or when it asks you to.
- What is saved on a Controller Pak stays in the save file while the Rumble Pak is in, and is back when you
  choose Controller Pak again.
- Some games look for the accessory only when they start: then use **Restart** after the change.
- For vibration, the PS3's own **Settings → Accessory Settings → Controller Vibration Function** must be on too.

Salsa64's other settings (CRT filters, cheats, its own button mapping) are not here: RetroRSX has its own
[CRT filter](online.md#crt-filter), bezels and button remapping in the Quick Menu.

## Good to know

- **A few games show no picture, and some have wrong lighting.** The parts of Salsa64 that draw them have a
  licence (GPL version 2 only) that doesn't allow them in RetroRSX.
- **Games over 32 MB** are read from the drive while you play, so a slow drive can cause short pauses.
- **If a game doesn't start or looks wrong,** try **Quick Menu → Core Options → Processor → Interpreter**, then
  **Restart**. It is much slower, but tells you whether the fast mode is the cause.
- The separate Salsa64 app has more features than this core. RetroRSX no longer starts it; you can still install
  and use it on its own.
