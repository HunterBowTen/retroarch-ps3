# Troubleshooting RetroRSX

Start with **Load Core → Mr.Boom (Bomberman) → Start Core** on the full package. If you reach
the player selection screen, the launcher and at least one core work. Next,
try one uncompressed NES game to check the USB drive separately.

## Installation and menus

| Symptom | What to check first |
| --- | --- |
| Package missing in Package Manager | Put the extracted `.pkg` at the USB root of a FAT32 drive: the PS3's installer can't read NTFS or exFAT. Check [FAT32 and MBR](usb-drives.md#drive-format) before considering a reformat. |
| No RetroRSX icon after installing | Look in the XMB's **Game** column, or under **Network** for 0.1.84 and older. If it's in neither, restart the PS3. |
| No cores listed | A clean portable install needs [individual cores](updating.md#add-a-core-to-portable). Check for an extra directory above `cores/`. |
| Old cores still listed | Updates leave previous files in place. Check the [current list](cores.md) before reporting a removed core. |
| Cross goes back | Try Circle. If the console normally confirms with Cross, quit, back up `retroarch.cfg` and set `menu_swap_ok_cancel_buttons = "false"`. Restart. |
| L3 + R3 does nothing | Click both sticks together. Check **Settings → Input → Hotkeys → Menu Toggle (Controller Combo)** from the main menu. |

## USB and game files

- **Drive missing** — Check whether the XMB sees it. Try a different port
  and look for `/dev_usb001/` or higher. An NTFS or exFAT drive appears below
  the `/dev_usb` entries as `/ntfs0a:/` or `/exfat0:/`. If you plugged it in
  after starting RetroRSX, open *Load Content* again. An NTFS partition larger
  than 2 TiB is not shown, and on a drive with NTFS partitions its exFAT
  partitions are not read. See [NTFS and exFAT drives](usb-drives.md#ntfs-and-exfat-drives).
- **Can't save to an NTFS or exFAT drive** — These drives are read-only. Saves,
  states and screenshots go to the PS3's internal drive.
- **Empty folder** — Select the correct core first. Check the [file extension](usb-drives.md#consoles-and-handhelds)
  and extract ordinary cartridge ZIPs. Ignore [Mac metadata files](usb-drives.md#copying-from-a-mac).
- **CD audio or tracks missing** — Open the `.cue` file in a text editor
  and compare every referenced filename with the actual tracks. Keep all
  tracks together and launch the cue sheet.
- **Arcade ZIP fails** — Leave it zipped. Check the [romset, parent and BIOS](usb-drives.md#arcade).
- **Black screen or missing firmware** — Open **Online Updater → Core System Files
  Downloader** to see which [BIOS files](bios.md#download-missing-files-from-the-menu)
  are missing and download them. For a file you copied yourself, check its
  [path](bios.md) and spelling. The general prompt is off by default. A core can still need files.
  A BASIC or C-BIOS screen after **Start Core** may simply mean no game is loaded.

## Slow games

Compare against [the same test](cores.md) before changing global settings.
On Cobra, the PS1 test suite ran near 20 FPS with the interpreter and 59.9 FPS
with the dynamic recompiler. Check **Quick Menu → Core Options → System → Dynamic
Recompiler**, restart the content and compare. If a title crashes, try disabling
it and report both results. The speed on HEN is not measured yet.

32X games need Cobra's PS3MAPI for full speed: a game ran at 60 FPS with PicoDrive's
recompiler and 30 without. On HEN the recompiler stays off, and a message on the screen says so when the game
starts. On Cobra, check **Quick Menu → Core Options → Performance → Dynamic
Recompilers**, then restart the game.

For Quake II, check 320×240 and threaded video. Quake II runs at 53–60 FPS,
depending on the scene. If you updated, check
[older overrides](updating.md#update-an-existing-installation).

DOSBox uses a dynamic recompiler and sets the CPU cycles by itself. Things to check:

- **An old game runs too fast.** Choose **fixed** for **System: CPU cycles mode** in the
  core options and set the cycles for that game.
- **You updated from 0.2.56 or earlier.** The old core's defaults were the
  interpreter and 5,000 fixed cycles. If your saved core options still said exactly
  that, RetroRSX set **System: CPU core** to **dynamic** and **System: CPU cycles
  mode** to **max** [once](updating.md#dos-after-updating). Options you had chosen
  yourself, and a game's or a folder's own options file, are as you left them: if
  DOS is still slow, set those two options there.
- **It is slow or the sound stutters.** The override `config/DOSBox-SVN/DOSBox-SVN.cfg`
  should hold `video_max_swapchain_images = "3"`: with two, the test game dropped
  from 60 to 56 FPS. RetroRSX only writes this file when you have none.
- **Is the recompiler on?** The log says `[dosbox] recompiler: available`, or
  `NOT available` and why. Without it the core runs its interpreter, which is enough
  for old games only. If the test of the recompiler once ended RetroRSX, the core
  doesn't try again while the file `/dev_hdd0/tmp/dosbox-jit-probe-running` exists:
  delete it to retry. Cobra is tested; HEN isn't.
- **The gamepad does nothing in a game, or does the wrong thing.** The gamepad is a
  keyboard by default: see [the buttons](cores.md#dos-with-a-gamepad) and how to change
  them or get the DOS joystick back.
- **A game needs a key.** Select shows a keyboard on the screen: the D-pad picks a
  key and RetroPad A (Circle by default) presses it. The game slows down while the
  keyboard is shown.
- **A game stops with a file error on an NTFS or exFAT drive.** Those drives are
  read-only, and many DOS games write a settings file into their own folder. A game
  that failed this way ran from the internal drive.

## Missing saves

Reopen the same game with the same core, filename and PS3 account. Check
**Settings → Directory** and compare with the [default paths](installing.md#where-everything-ends-up).
For a state, check the slot and core version. Back up existing files before
trying to restore anything. Saves from RetroArch PSX CE: [what carries over](updating.md#saves-from-retroarch-psx-ce).

## Report a failure

Enable **Settings → Logging → Logging Verbosity** and **Log to File**.
Reproduce the problem once. Copy `/dev_hdd0/home/<user>/retrorsx/retroarch-log.txt`
**before starting another core**, which overwrites it. If a network load fails,
restart RetroRSX before another network test. Menu loads can still work.

Use the [report template](ps3-test-checklist.md#6-send-back) in a
[GitHub issue](https://github.com/HunterBowTen/retroarch-ps3/issues).
Remove personal paths and network addresses from shared logs. Leave out
games, BIOS files and private saves.
