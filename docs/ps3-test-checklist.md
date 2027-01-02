# RetroRSX: PS3 test checklist

On 17 December 2026, RetroRSX 0.1.0 (then numbered `1.22.2-rsx.1`) ran on PS3 firmware 4.93 with
Cobra 8.5. See the [hardware results](cores.md) for frame rates and PS1 fast mode.

**Next checks** — Listen for crackling or slow music during play, then test
[the firmware prompt](#4-firmware-prompt) and [saves and controls](#5-saves-and-general-use).
These are manual checks. A frame rate alone can’t confirm them.

For each test, record the core, game, result and any steps needed to reproduce
a problem. Mark skipped tests and explain what was missing.

## 0. Set up

- [ ] Record the PS3 model, firmware version, CFW or HEN version and whether this is a clean install or an update.
- [ ] Copy your test games to a [FAT32 USB drive](usb-drives.md#folder-layout). The paths below are examples relative to `ROMS/`. Substitute your drive number and filenames.
- [ ] Back up existing settings and saves before changing them.

### How long to test

| Pass | Duration | Record |
| --- | --- | --- |
| Startup | 30 seconds | Last screen reached, time to load and any error |
| Gameplay | 5 minutes | Play a level, use the pad, listen for crackle and compare FPS |
| Stability | 30 minutes | Freezes, slowdowns, changes in audio, successful return to the menu |

These are targets for new manual runs. The [published samples](cores.md#measurement-details)
used shorter measurement windows. A startup-only pass doesn’t establish gameplay.

## 1. Install

- [ ] On a clean install, try `retrorsx-0.5.0-portable.pkg` first. Check that RetroRSX appears on the XMB and opens without emulation cores. Exit to the XMB. Skip this check if cores are already installed. Installing portable won’t remove them.
- [ ] Install `retrorsx-0.5.0-full.pkg`. Check **Load Core** for Mr.Boom, Nestopia and PCSX ReARMed. The package contains 47 distinct core executables. Updates can leave older cores in the list.
- [ ] Check that the PS3’s confirm button selects a menu item and the other face button (Cross or Circle) goes back. Record any saved button swap setting.
- [ ] Check that `/dev_hdd0/home/<user>/retrorsx/` exists. If official RetroArch (`SSNE10001`) is installed, confirm it still starts with its own settings.
- [ ] Under **Settings → Logging**, enable **Logging Verbosity** and **Log to File**. After a failure, copy `/dev_hdd0/home/<user>/retrorsx/retroarch-log.txt` before starting another core. Each start overwrites the log.

## 2. Cores

Choose **Load Core** and wait a few seconds for RetroRSX to restart. Select **Load Content** and open the file on your USB drive. For entries without a file, choose **Start Core**.

Check these in each game: it starts, the speed is right (no slowdown, see FPS below), the sound doesn't crackle, and the pad works. To leave, press L3+R3, then *Quick Menu → Close Content*.

To show FPS: *Settings → User Interface → On-Screen Notifications → Notification Visibility → Display Framerate* (names may differ slightly). Compare with the target for that test in the [results table](cores.md).

### Retest these fixes first

| Core | File | Expected |
|---|---|---|
| ECWolf | `ports/wolf3d/Wolfenstein 3D v1.4 (Shareware)/VSWAP.WL1` | id Software credits, then the menu. Start a game and play 1 minute. |
| vitaQuake 2 | `ports/quake2/Q2demo/baseq2/pak0.pak` | The demo plays. Leave it **5 minutes**, since it used to run out of memory. |
| blueMSX | no content: *Start Core* | Blue C-BIOS screen, "No cartridge found". |
| PUAE (Amiga) | no content: *Start Core* | AROS "Waiting for bootable media", with no firmware prompt. |
| PCSX-ReARMed (PS1) | `psx/240pTestSuitePS1-EMU/240pTestSuitePS1-EMU.cue` | Test suite menu. See section 3 for fast mode. |

The exact files are in `scripts/ps3-test/matrix.tsv`.

### New in 0.5.0

Seen in RPCS3 only until this list is done on a PS3.

- [ ] **Settings → Drivers → Menu → rgui**: the text menu shows at once, with readable text and the right colors. Pick **Brogrammer** under **Settings → User Interface → Appearance → Color Theme**.
- [ ] In a game, switch **Quick Menu → Menu** between `ozone`, `xmb` and `rgui` ten times. The game stays open, and History and Favorites are still there.
- [ ] RGUI over a game with the CRT filter on, and on a CRT TV at 480i or 576i if you have one.
- [ ] Nintendo 64: a game saved with 0.4.0 still has its save.
- [ ] Nintendo 64: set **Quick Menu → Core Options → Controller 1 accessory** to **Rumble Pak** in a game with vibration. The pad vibrates, and stops when the menu opens and when the game closes. Back on **Controller Pak**, the saves on it are still there.
- [ ] Nintendo 64: a second pad plays as player 2.
- [ ] Nintendo 64: a game with a clock shows the PS3's date and time.

### Consoles and handhelds

| Core | File |
|---|---|
| Nestopia | `nes/240p Test Suite.nes` |
| FCEUmm | a homebrew game in `nes/`: play 1 minute |
| Snes9x | `snes/240pTestSuite-SNES-latest/240pSuite.sfc` |
| Snes9x 2010 | same file |
| Genesis Plus GX | `megadrive/240pTestSuite-MD_Genesis-latest/240pSuite-1.22.bin` |
| PicoDrive | same file |
| Genesis Plus GX (Game Gear) | `gamegear/ButtonTest/ButtonTest.gg` |
| Gambatte | a homebrew game in `gb/`: play 1 minute |
| Gearboy | same file |
| mGBA | a homebrew game in `gba/`: play 1 minute |
| gpSP | same file |
| Beetle NeoPop | a homebrew game in `ngp/` |
| Beetle PCE Fast | `pcengine/PadTest.pce` |
| Beetle SuperGrafx | same file |
| Beetle WonderSwan | a homebrew game in `wonderswan/` |
| Beetle VB | a homebrew game in `virtualboy/` |
| Stella 2014 | a homebrew game in `atari2600/` |
| vecx | a game in `vectrex/` |
| PokeMini | a demo in `pokemini/` |
| GW | a game in `gameandwatch/` |

### Games and engines

| Core | File |
|---|---|
| PrBoom | `ports/doom/Doom (Shareware)/Doom/doom1.wad`: play 1 minute |
| TyrQuake | `ports/quake/id1/pak0.pak`: play 1 minute |
| NXEngine | `ports/cavestory/Cave Story (En)/Cave Story (en)/Doukutsu.exe` |
| DOSBox-SVN | a shareware game in `dos/`: play 1 minute |
| MAME 2003-Plus | a free game in `arcade/` |
| Mr.Boom | no content: *Start Core* |

### Computers (no content, *Start Core*)

| Core | Expected |
|---|---|
| Atari800 | AltirraOS / BASIC |
| Caprice32 | Amstrad BASIC |
| Fuse | Sinclair copyright screen |
| VICE x64 | BASIC prompt. Type a line to check the keyboard. |

### Expected stops (just check they don't crash)

| Core | Expected |
|---|---|
| FreeIntv with a game, without its BIOS files | "put GROM/EXEC" message |
| Cannonball without OutRun data | Requests the original ROM files |

## 3. PS1 fast mode (dynarec)

The 240p Test Suite reached 59.9 of 60 FPS with lightrec on Cobra and about
20 FPS with the interpreter. If the recompiler can’t start, the core falls
back to the interpreter even when the option is enabled.

- [ ] With the PS1 test suite running: *Quick Menu → Core Options*. Check *Dynamic Recompiler* is on.
- [ ] Check FPS holds 60 in the test suite's menus and patterns.
- [ ] If it crashes or is slow: turn *Dynamic Recompiler* off, restart the content, and note whether the slow mode works.
- [ ] Record the firmware, recompiler setting and measured FPS together.

## 4. Firmware prompt

The prompt is off by default. In RPCS3, pressing OK didn’t resume loading. Check whether the PS3 behaves the same way.

- [ ] *Settings → Core → Missing Firmware Notifications*: on.
- [ ] With `exec.bin` and `grom.bin` absent, load FreeIntv with a game. The firmware prompt appears.
- [ ] Press OK. Does it go on to the "put GROM/EXEC" message (**OK works**), or stay stuck (**same bug as RPCS3**)?
- [ ] Turn the setting off again.

## 5. Saves and general use

- [ ] **In-game save:** in a Game Boy game that saves (Gambatte), play until it saves. Close the content, load it again, and check the save is still there.
- [ ] **Save state:** in an NES game, L3+R3 → *Save States → Save State*, play on, then *Load State*. You go back to the saved spot.
- [ ] **Persistent settings:** change a setting (for example the menu colour), quit to the XMB, start again. The change is kept.
- [ ] **Switch menus:** in a game, *Quick Menu → Menu* → `xmb`, then back to `ozone`. The menu changes at once, and the game continues with sound and the right shape. Quit with `xmb` chosen and start again: XMB opens.
- [ ] **Quit:** *Main Menu → Quit* returns to the XMB without freezing.
- [ ] **Exit from a game:** PS button → *Quit Game* from inside a game also returns cleanly.
- [ ] **Second pad:** with a second controller, both work in a two-player game (Mr.Boom).

### Regression checks

- [ ] Repeat the install and Mr.Boom test on HEN and Cobra separately. Mark unavailable setups as skipped.
- [ ] On fresh portable, [add just Mr.Boom](updating.md#add-a-core-to-portable) and check it launches.
- [ ] Upgrade over an older build after backing up. Verify a known setting and in-game save.
- [ ] Switch NES → SNES → NES. Check a game starts each time.
- [ ] After a missing-file failure, load Mr.Boom from the menu. Record network retries separately and restart before another automated run.
- [ ] Close content and quit before reconnecting USB to another port. Browse the new mount and reopen a game.
- [ ] If you have an NTFS or exFAT drive with games under `ROMS/`: it appears in *Load Content* as `/ntfs0a:/` or `/exfat0:/`, its systems get lists in the menu, a game loads from it, and switching to another core's game on it works. See [NTFS and exFAT drives](usb-drives.md#ntfs-and-exfat-drives).
- [ ] Restart the console fully and check settings and saves again. If a second user is available, check that each user keeps independent progress.

## 6. Send back

Copy this per test into a [GitHub issue](https://github.com/HunterBowTen/retroarch-ps3/issues).
Remove user identifiers and addresses from screenshots and logs.

```text
RetroRSX version and package (full/portable/custom)
PS3 model, firmware, CFW or HEN version
Clean install or upgrade, previous version
Core, game, region, format and settings changed
Pass and duration, scene reached
Expected FPS / measured FPS
Audio and controller behavior
In-game save / state / restart results
Pass, fail or skipped (reason)
Steps to reproduce, expected and actual behavior
```

Include these when relevant.


- The completed test report.
- A photo or screenshot of anything wrong.
- `retroarch-log.txt` captured immediately after a failure.
