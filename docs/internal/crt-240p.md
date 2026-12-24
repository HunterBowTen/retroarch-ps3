# 240p on a CRT TV

Researched 23 December 2026, from [Gabarsolon/ps3-240p](https://github.com/Gabarsolon/ps3-240p)
(CRT Toolset v1.6.1): its docs and source. Backlog: [plan for 0.2.0, section 7](plan-0.2.0.md#7-240p-on-a-crt-tv). Not in any
build, and nothing here has run on a PS3 with a CRT TV.

## In short

| Part | State |
| --- | --- |
| **Picture:** each game line on exactly two rows (a setting, **CRT TV Picture (240p)**) | Prototype, parked in [crt-240p/](crt-240p/). For 480i/576i and for CRT Toolset's 240p/288p |
| **Switch:** RetroRSX puts the TV output into 240p itself | Not started: needs the author's permission, and a console with a CRT |

With the picture part alone, a player turns 240p on with CRT Toolset and then starts RetroRSX.

## The parked prototype

A build holds every commit of the fork's `retrorsx` branch, so the prototype is kept out of it. To take it up,
move these to:

| In `crt-240p/` | Goes to |
| --- | --- |
| `rsx-crt-tv-picture.patch` | `git apply` in the RetroArch clone, on a branch from `retrorsx` ([how](../building.md#change-retroarch)) |
| `crt-tv-test.sh` | `scripts/` (tests the placement on the computer) |
| `crt-tv-test.c` | `tests/crt-tv/test.c` |
| `crt-tv-rows.py` | `scripts/ps3-test/` (counts differing row pairs in a screenshot) |

It applied on top of patches 0001 to 0042 on 23 December 2026. Then document the setting in `online.md`,
`features.md` and `patches.md`.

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
- Bezels are drawn for 16:9 and don't suit it.

## Checked in RPCS3

23 December 2026, 720×480 output, Gambatte (144 lines), whole-screen captures compared with
`crt-tv-rows.py`. Off (Integer Scale, 3x): 480×432, 31 to 39 of 240 row pairs differ between the fields. On:
360×288 from row 96, none differ. Switched on and off from the menu with the game running. Other line counts are
checked only by `scripts/crt-tv-test.sh`.

## To check on a PS3 with a CRT TV

1. 480i, setting on: Game Boy, GBA, NES, SNES and Mega Drive. No line jitter; a 4:3 circle is round
   (240p Test Suite).
2. The same with CRT Toolset's 240p on: scanlines visible, no flicker, the PS button menu opens and closes.
3. A PlayStation game that switches between 240 and 480 lines.
4. Quit and change cores: 240p stays on.
