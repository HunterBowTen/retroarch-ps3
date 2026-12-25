# 240p on a CRT TV

Researched 23 December 2026, from [Gabarsolon/ps3-240p](https://github.com/Gabarsolon/ps3-240p)
(CRT Toolset v1.6.1): its docs and source. Backlog: [plan for 0.2.0, section 7](plan-0.2.0.md#7-240p-on-a-crt-tv).
Nothing here has run on a PS3 with a CRT TV.

## In short

| Part | State |
| --- | --- |
| **Picture:** each game line on exactly two rows (a setting, **CRT TV Picture (240p)**) | Built, checked in RPCS3. For 480i/576i and for CRT Toolset's 240p/288p |
| **Switch:** RetroRSX puts the TV output into 240p itself | Local test build only, using the bundled CRT Toolset app. Hardware verification and redistribution permission remain open |

With the picture part alone, a player turns 240p on with CRT Toolset and then starts RetroRSX.

## Local CRT Toolset build

Use the modified RetroArch fork and the local CRT Toolset source folder with the
[build environment](../building.md#commands). Both inputs are read only.

```sh
scripts/build.sh --retroarch ../RetroArch --crt-toolset ../ps3-240p nes
bash scripts/crt-toolset-test.sh ../ps3-240p
```

The `-local-crt-nes` package shares the usual RetroRSX title ID. These actions are
compiled into the local cores. Downloading a release core replaces its menu with
the release menu. The normal build and its separate CRT Toolset instructions are unchanged.

1. Use analog SD output on 4.93 CFW with Cobra and PS3MAPI. Close any game.
2. Open **Settings → Video → Scaling → CRT TV Picture / 240p Setup**.
   Left and right change only the picture. OK enables line doubling and opens
   Toolset after a normal quit. If saving settings on exit is disabled, turn
   line doubling on again after returning.
3. Use **Test 240p** or **Test PAL 288p**. Confirm only if the picture is stable.
   Toolset has a 15-second timeout. **Enable** also deploys its background
   plugin to `/dev_hdd0/plugins/vsh_240p.sprx`, which can replace a previous copy.
4. Press Circle in Toolset's main menu to start RetroRSX again. The PS menu's
   Quit goes to XMB. Confirmed timing remains system-wide until reboot. The stock
   options that mention saving a boot default change a separate persistent setting.

The host test uses the generated app with mock video, input and exit calls.
It checks returning to the launcher and respecting system quit. It cannot
verify a physical signal, the plugin, or an NPDRM restart on a console.

## The picture part

Built on 23 December 2026 as a commit for the fork's `retrorsx` branch. For players: [CRT TV](../online.md#crt-tv-240p).

| Where | What |
| --- | --- |
| `retrorsx/crt_tv.h` | where the game goes, with no PS3 headers |
| `retrorsx/shaders/crt_tv.fpa` | the fragment program: smooth across, never a mix of two lines |
| `rsx_crt_tv_viewport` in `gfx/drivers/rsx_gfx.c` | puts it in place every frame, as a game can change its line count |
| `scripts/crt-tv-test.sh` | tests the placement of every line count on the computer |
| `scripts/ps3-test/crt-tv-rows.py` | counts differing row pairs in a screenshot |

The prototype kept its place when a game changed to a line count that doesn't fit, such as 240 to 256. The build
goes back to the usual place then. No test game does this, so it is checked by reading the code only.

## How CRT Toolset makes 240p

The PS3 has no 240p mode. The timing of each video mode sits in a table inside `sysmgr_ss`, a service of
the hypervisor (LV1). CRT Toolset, in memory only:

1. finds that service through LV1 peeks, and checks that its bytes are those of firmware 4.93;
2. overwrites the 480i (or 576i) entries: 522 lines a frame instead of 525 (624 instead of 625), so both
   fields have the same length and land on the same lines of the tube, plus the video encoder's setting;
3. marks the output as not set up and asks for the same mode again with another buffer format, so the
   service loads the changed entry;
4. keeps a small plugin in the XMB (VSH) that puts the mode back when something changes it.

A reboot undoes all of it.

**What this means for a program:** the frame buffer stays 720×480. The TV gets the even rows, then the odd
rows, at the same place. A game line must therefore fill two rows and start on an even one. RetroArch's Integer Scale
gets this wrong on 480 rows: 144 and 160 line games go to 3x, and a 239 line game starts on row 1.

## What a built-in switch needs

- **Permission.** The repository has no licence, so its code and tables can't be copied into RetroRSX, which is
  GPLv3. The author has to add a compatible licence or agree in writing.
- **Custom firmware 4.93 with Cobra.** The addresses are for 4.93 only; 4.92 is an open request there. No HEN: it has
  no LV1 access that is known to be safe.
- **A test on a DEX/PEX kernel.** CRT Toolset was tested on 4.93 CEX. Our test console runs 4.93 PEX.
- **Safety.** Writing to the hypervisor can hang the console. The switch must refuse on any unknown byte,
  read back every write, undo itself after 15 s without a button press, and put stock timing back on exit.
- **Restarts.** RetroRSX restarts its program when it changes cores, so the switch must recognise its own
  patched table at start and not take it for an unknown one.
- **PAL games.** 288p at 50 Hz needs the 576i entries, and a console that offers 576i.

Off by default, shown only when the firmware check passes and the output is 480i or 576i. Size M to L.

## Limits of the picture part

- It cannot tell 240p from 480i: the console reports 480 for both.
- A game over 240 lines (over 288 on 576i) and under two thirds of the screen, such as a 256 line arcade
  game on 480i, gets the usual scaling and will flicker.
- The menu is drawn for 480 rows, so in 240p thin lines and small text lose half their rows per field.
- Bezels are drawn for 16:9: at 4:3 they cover the sides of the game.

## Checked in RPCS3

23 and 24 December 2026, 720×480 output at 4:3, no bezel, whole-screen captures compared with `crt-tv-rows.py`.
Off is Integer Scale. The figure is how many of the 240 row pairs differ between the TV's two fields.

| System (core) | Off | On |
| --- | --- | --- |
| Game Boy (Gambatte) | 480×432, 39 differ | 360×288, 0 differ |
| Game Boy Advance (mGBA) | 34 differ | 0 differ |
| NES (Nestopia) | 586 wide, 0 differ | 658 wide, 0 differ |
| SNES (Snes9x) | 598 wide, 0 differ | 672 wide, 0 differ |
| Mega Drive (Genesis Plus GX) | 586 wide, 0 differ | 658 wide, 0 differ |
| PlayStation (PCSX-ReARMed) | 640 wide, 0 differ | 720 wide, 0 differ |

So the flicker fix matters most for the handhelds. For the consoles the gain is the shape: without the setting the
picture is about a tenth too narrow on an SD screen. Switched on and off from the menu with a PlayStation game running, it
returns to exactly the picture from before. At 1280×720 the picture is the same with it on and off. Other line counts are checked only by
`scripts/crt-tv-test.sh`.

## To check on a PS3 with a CRT TV

1. 480i, setting on: Game Boy, GBA, NES, SNES and Mega Drive. No line jitter; a 4:3 circle is round
   (240p Test Suite).
2. The same with CRT Toolset's 240p on: scanlines visible, no flicker, the PS button menu opens and closes.
3. A PlayStation game that switches between 240 and 480 lines.
4. Quit and change cores: 240p stays on.
