# Updating, backing up and removing RetroRSX

Both packages use title ID `RRSX00001`. The official RetroArch installation
uses `SSNE10001`. Check the ID before copying, replacing or removing files.

## Back up first

1. Close the game and quit RetroRSX. With a PS3 file manager or FTP, find
   `/dev_hdd0/home/<user>/retrorsx/` for each account you use. The numeric
   folder differs between users. Check the modified time of a known save
   or configuration if you're unsure.
2. Copy the entire folder to another device under the account number and date.
   Keep `savefiles/` (in-game progress), `savestates/` (snapshots),
   `retroarch.cfg`, `config/` and `remaps/` together. If you changed the save
   locations under **Settings → Directory**, copy those folders too.
3. Separately copy `/dev_hdd0/game/RRSX00001/USRDIR/system/` and any games you
   added under the install folder. Keep your old installer. Compare file counts
   and sizes before proceeding.

## Update an existing installation

Install the new [full package](../README.md#play-your-first-game) over the old
one. Start Mr.Boom, then open a familiar game and check your in-game save.
Old cores can remain visible. Installing portable over full also leaves them
in place.

RetroRSX is in the XMB's **Game** column since 0.2.56. Up to 0.1.84 it was under
**Network**. If the icon hasn't moved after the update, restart the PS3.

Existing overrides take priority. If one core behaves differently from the
[measured settings](cores.md), quit and back up its `config/<core>/` folder.
Move the relevant `.opt` (core options) or `.cfg` (override) out of that folder,
one at a time. Relaunch and compare. Restore the original if it made no
difference. The installer only seeds missing override files.

## Saves from RetroArch PSX CE

RetroRSX finds the in-game saves of [RetroArch_PSX_CE](https://github.com/crystalct/RetroArch_PSX_CE)
(RetroArch PSX-Place Community Edition) by itself. When you start a game that has no save in RetroRSX yet,
it copies the old one to the folder of the core you use, `savefiles/<core>/`. The old files stay as they
are, and a save you already have in RetroRSX is never replaced.

- Keep the game's file name: saves are found by it.
- Keep RetroArch PSX CE installed until you have opened each game once in RetroRSX. Deleting it on the XMB
  deletes its saves too, so [back up](#back-up-first) `/dev_hdd0/game/RETROARCH/USRDIR/savefiles/` first.
- If you chose another save folder there, RetroRSX reads it from its settings. Saves kept beside the games
  are not found: copy them to that `savefiles/` folder.

| Carries over | Does not |
| --- | --- |
| Cartridge saves (`.srm`) of all systems, Game Boy Advance saves made with VBA Next included | Save states: they depend on the core's version |
| Sega CD, Famicom Disk System and Neo Geo Pocket saves | Settings, playlists and button remaps |
| Doom, Quake and Cave Story saves | Computer systems' disks and memory cards (Amiga, C64, DOS and others) |
| High scores and settings of FB Alpha 2012 and MAME 2003-Plus games | Those of FinalBurn Neo and other MAME versions |
| The clock of Game Boy games, with the same core (Gearboy or Gambatte) | The clock with another core: set it again in the game |

To import a save again, quit RetroRSX, delete the game's file in `savefiles/<core>/` and start the game.

## The menu after updating

New installations start in the Ozone menu. An update keeps
your saved settings, so an older installation stays on its previous menu. To switch,
open **Settings → Drivers → Menu**, or **Quick Menu → Menu** in a game, and pick `ozone`. The
menu changes at once. RGUI, the plain text menu, is no longer included: if it was your menu,
RetroRSX starts in Ozone.

Ozone runs at about 30 FPS on a PS3. For a menu near 60 FPS pick `xmb` instead, without a
wallpaper: an image halves its frame rate.

## Add a core to portable

![Portable package installation completed on the PS3](screenshots/portable-install.png)

On a fresh installation, portable opens the menu without emulation cores.
With the PS3 online, use **Online Updater → Core Downloader** ([how](online.md#core-downloader)).
Otherwise use ZIPs from the same build, as below.

1. Quit RetroRSX. Extract `dist/cores/mrboom_libretro_psl1ght.zip` on your
   computer. Copy its contents into `/dev_hdd0/game/RRSX00001/USRDIR/`.
   Merge the folders. Replacing whole directories can remove other cores.
2. Check the final layout. There should be no extra ZIP-name folder.

   ```text
   USRDIR/
   ├── cores/mrboom_libretro_psl1ght.SELF
   └── info/mrboom_libretro.info
   ```

3. Merge any supplied `system/` folder too, especially for blueMSX. Restart
   RetroRSX and choose **Load Core → Mr.Boom (Bomberman) → Start Core**.

## Restore or remove

For a restore, quit first. Copy backed-up saves into the matching user's
folder, then restore any required firmware to `USRDIR/system/`, or
[download it again from the menu](bios.md#download-missing-files-from-the-menu). Open one
game with its original core before bringing back older settings. If a state
fails after an upgrade, try the original core version and keep the backup.

For a clean reinstall or removal, verify the backup, then use **Triangle →
Delete** on the **RetroRSX** entry in the XMB's Game column (**Network** up to 0.1.84). Treat everything
inside its install folder as disposable only after checking the backup.
Keep the separate user folders until you have verified your restored games.
Never remove the PS3 account or its entire home directory.
