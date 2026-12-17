# RetroRSX: PS3 test checklist

For `1.22.2-rsx.1` on a real console. The same cores already passed in RPCS3. This round checks what the emulator can't: speed, sound, PS1 fast mode, saves and the firmware prompt.

Write the result next to each line: **ok**, **slow**, **no sound**, **crash** (and what was on screen), or **skip**.

## 0. Set up

- [ ] Copy the test content to a FAT32 USB stick so it reads as `/dev_usb000/ROMS/...`. It's the `ROMS` folder in `~/.playwright-mcp/output/retrorsx-ps3-test-2026-12-17/` (92 MB).
- [ ] Note the firmware (HEN or CFW, version) and the PS3 model.
- [ ] Turn on logging: *Settings → Logging*: *Logging Verbosity* and *Log to File* on (names may differ slightly). Logs go to the `logs` folder. If something crashes, fetch the log over FTP from `/dev_hdd0/home/<user>/retrorsx/`.

## 1. Install

- [ ] Install `retrorsx-1.22.2-rsx.1-portable.pkg` (3.7 MB) first. On the XMB it should read "RetroRSX".
- [ ] If the official RetroArch (`SSNE10001`) is installed, it still starts and its settings are unchanged.
- [ ] Start the portable build. It should open the menu with no cores. Exit to the XMB.
- [ ] Install `retrorsx-1.22.2-rsx.1-full.pkg` (346 MB) over it. *Load Core* lists about 70 cores.
- [ ] `/dev_hdd0/home/<user>/retrorsx/` exists. RetroRSX keeps its settings there, not in `.../retroarch/`.

## 2. Cores

For each one: *Load Core* → the core, then *Load Content* → `/dev_usb000/ROMS/...`. Picking a core restarts RetroRSX with it; that takes a few seconds.

Check these in each game: it starts, the speed is right (no slowdown, see FPS below), the sound doesn't crackle, and the pad works. To leave, press L3+R3, then *Quick Menu → Close Content*.

To show FPS: *Settings → On-Screen Display → On-Screen Notifications → Notification Visibility → Display Framerate* (names may differ slightly). Most of these systems should hold 60 (50 on PAL).

### Fixed in the last round (most important)

| Core | File | Expected |
|---|---|---|
| ECWolf | `wolf3d/Wolfenstein 3D v1.4 (Shareware)/VSWAP.WL1` | id Software credits, then the menu. Start a game and play 1 minute. |
| vitaQuake 2 | `quake2/Q2demo/baseq2/pak0.pak` | The demo plays. Leave it **5 minutes**, since it used to run out of memory. |
| blueMSX | no content: *Start Core* | Blue C-BIOS screen, "No cartridge found". |
| PUAE (Amiga) | no content: *Start Core* | AROS "Waiting for bootable media", with no firmware prompt. |
| PCSX-ReARMed (PS1) | `psx/240pTestSuitePS1-EMU/240pTestSuitePS1-EMU.cue` | Test suite menu. See section 3 for fast mode. |

### Consoles and handhelds

| Core | File |
|---|---|
| Nestopia | `nes/240p Test Suite.nes` |
| FCEUmm | `nes/Spacegulls (v1.1).nes`: play 1 minute |
| Snes9x | `snes/240pTestSuite-SNES-latest/240pSuite.sfc` |
| Snes9x 2010 | same file |
| Genesis Plus GX | `md/240pTestSuite-MD_Genesis-latest/240pSuite-1.22.bin` |
| PicoDrive | same file |
| Gearsystem | `sms/Genesis 6 Button Controller Test by Charles MacDonald (PD).sms` |
| Genesis Plus GX (Game Gear) | `gg/ButtonTest/ButtonTest.gg` |
| Gambatte | `gb/Tobu Tobu Girl/Tobu Tobu Girl.gb`: play 1 minute |
| Gearboy | same file |
| mGBA | `gba/Celeste Classic (v1.0)/Celeste Classic (v1.0).gba`: play 1 minute |
| gpSP | same file |
| Beetle NeoPop | `ngp/Gears of Fate/Gears of Fate.ngp` |
| Beetle PCE Fast | `pce/PadTest.pce` |
| Beetle SuperGrafx | same file |
| Beetle Cygne | `wswan/swandriving.wsc` |
| Beetle VB | `vb/VB Racing (FlashBoy Version) (PVBCC).vb` |
| Stella 2014 | `a2600/Sheep It Up/sheepitup_ntsc.a26` |
| vecx | `vectrex/Bedlam (USA, Europe).vec` |
| PokeMini | `pokemini/Touhou - Bad Apple.min`: watch for sound sync |
| Uzem | `uzebox/BABTOWER.UZE` |
| LowRes NX | `lowresnx/Air_Racer.nx` |
| Virtual Jaguar | no content: *Start Core*. Shows the boot logo. |

### Games and engines

| Core | File |
|---|---|
| PrBoom | `doom/Doom (Shareware)/Doom/doom1.wad`: play 1 minute |
| TyrQuake | `quake/id1/pak0.pak`: play 1 minute |
| NXEngine | `cavestory/Cave Story (En)/Cave Story (en)/Doukutsu.exe` |
| xrick | `rick/Rick Dangerous/data.zip` |
| DOSBox-SVN | `dos/Commander Keen 1 - Marooned on Mars (1990)/KEEN1.EXE`: play 1 minute |
| MAME 2003-Plus | `arcade/alienar.zip` |
| Mr.Boom | no content: *Start Core* |

### Computers (no content, *Start Core*)

| Core | Expected |
|---|---|
| Atari800 | AltirraOS / BASIC |
| Caprice32 | Amstrad BASIC |
| Fuse | Sinclair copyright screen |
| Theodore | Thomson TO8 menu |
| VICE x64sc, x64, xvic, x128, xplus4, xpet, xcbm2 | BASIC prompt for each. Type a line to check the keyboard. |

### Expected stops (just check they don't crash)

| Core | Expected |
|---|---|
| FreeIntv + `intv/4-Tris.rom` | "put GROM/EXEC" message |
| Mu, Numero, QUASI88, bk | their own message or a black screen, then L3+R3 opens the menu |
| any one of FB Alpha 2012, FBNeo, Handy, ProSystem | *Start Core* shows the menu or a "needs content" message |

## 3. PS1 fast mode (dynarec)

RPCS3 couldn't test this, so it's new on hardware.

- [ ] With the PS1 test suite running: *Quick Menu → Core Options*. Check *Dynamic Recompiler* is on.
- [ ] Check FPS holds 60 in the test suite's menus and patterns.
- [ ] If it crashes or is slow: turn *Dynamic Recompiler* off, restart the content, and note whether the slow mode works.
- [ ] Note whether this console runs HEN or Cobra. Fast mode needs one of them.

## 4. Firmware prompt

RetroRSX turns this prompt off. In RPCS3 its OK button did nothing; this checks whether that is a real bug.

- [ ] *Settings → Core → Missing Firmware Notifications*: on.
- [ ] Load FreeIntv with `intv/4-Tris.rom`. The firmware prompt appears.
- [ ] Press OK. Does it go on to the "put GROM/EXEC" message (**OK works**), or stay stuck (**same bug as RPCS3**)?
- [ ] Turn the setting off again.

## 5. Saves and general use

- [ ] **In-game save:** in Tobu Tobu Girl (Gambatte), play until the high score is saved. Close the content, load it again, and check the score is still there.
- [ ] **Save state:** in Spacegulls, L3+R3 → *Save State*, play on, then *Load State*. You go back to the saved spot.
- [ ] **Persistent settings:** change a setting (for example the menu colour), quit to the XMB, start again. The change is kept.
- [ ] **Quit:** *Main Menu → Quit RetroRSX* returns to the XMB without freezing.
- [ ] **Exit from a game:** PS button → *Quit Game* from inside a game also returns cleanly.
- [ ] **Second pad:** with a second controller, both work in a two-player game (Mr.Boom).

## 6. Send back

- The filled-in tables.
- A photo or screenshot of anything wrong.
- `retroarch.log` from any crash.
