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

32X games need Cobra's PS3MAPI (HEN has it too; speed there not measured yet) for full speed: a game ran at 60 FPS with PicoDrive's
recompiler and 30 without. Check **Quick Menu → Core Options → Performance → Dynamic
Recompilers**, then restart the game.

For Quake II, check 320×240 and threaded video. For DOSBox, the test used
5,000 cycles. Quake II runs at 53–60 FPS, depending on the scene. If you updated,
check [older overrides](updating.md#update-an-existing-installation).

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
