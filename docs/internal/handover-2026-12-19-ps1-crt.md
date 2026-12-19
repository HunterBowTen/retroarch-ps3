# Handover 2026-12-19: PS1 speed, CRT filter access, screenshots, multiMAN

Work from one evening on the real PS3 (4.93 DEX + Cobra, Wi-Fi, webMAN MOD 1.47.50h,
USB drive with ROMs at `/dev_usb001/ROMS/`). Nothing below is committed. Read the whole
file before touching the console.

## Rules for the console

- The owner asked: **do not freeze the PS3.** Core dumps are on, so a crash or a hang at
  process exit freezes the console and webMAN; only the power button recovers it.
  Ask the owner before any step that exits, spawns or restarts with untested code.
- Do not poll webMAN's `/home.ps3mapi` while a title starts (froze the console before).
- RetroRSX saves `retroarch.cfg` on exit: change it only while RetroRSX is closed
  (`scripts/ps3-test/ps3.py cfg-set` does that; quit first).
- Test outputs go to `~/.playwright-mcp/output/`, never into the repository.

## 1. PS1 (PCSX-ReARMed): Tekken 3 at half speed with broken sound

**Cause, measured on the console** (same scene from a save state, high-resolution
character close-up, 368x480 interlaced):

| Setup | FPS |
|---|---|
| Before: vsync, 2 swapchain images, no frameskip | 30 |
| Audio resampler nearest instead of sinc | 30 (no effect: it runs on the audio thread) |
| Cheaper SPU (no interpolation, no reverb), PS1 clock 50 | no effect |
| vsync off, no frameskip | 46-51 |
| vsync off, frameskip | 60 |
| `video_max_swapchain_images = 3` | 47-51 |
| **3 swapchain images + `pcsx_rearmed_frameskip_type = auto`** | **59.6-60.1** |
| Same, applied only through the PCSX-ReARMed override (global back at 2) | **59.6-60.0** |

The emulation fits in a frame; the drawing (the core's P.E.Op.S. software GPU, its
default on PSL1GHT because no `BUILTIN_GPU` is set) pushes heavy frames a bit past
16.7 ms, and vsync with 2 images rounds every late frame to 33 ms. The sound stutters
because the game runs at half speed. With 3 images the RSX driver lets the core work
overlap the previous flip (`overlap` in `rsx_frame`; the RSX still waits for the flip
with `gcmSetWaitFlip`, so no tearing).

**Changed in the repository (uncommitted):**
- `defaults/config/PCSX-ReARMed/PCSX-ReARMed.cfg`: `video_max_swapchain_images = "3"`.
- `defaults/config/PCSX-ReARMed/PCSX-ReARMed.opt` (new): `pcsx_rearmed_frameskip_type = "auto"`.

**Already set on the owner's console:** the same two values in
`/dev_hdd0/home/00000001/retrorsx/config/PCSX-ReARMed/`. The owner's PS1 BIOS
`psxonpsp660.bin` is in `/dev_hdd0/game/RRSX00001/USRDIR/system/` and the core loads it
("auto JP BIOS"); the log still prints "HLE BIOS initialized" after it: check why.

**To verify:**
- [ ] The owner listens to Tekken 3: no crackle at 60 FPS.
- [ ] Other PS1 games (2D and 3D) still look and sound right with frameskip auto.
- [ ] Input lag with 3 images is acceptable in a fighting game (one frame more).
- [ ] "HLE BIOS initialized" after "Loaded BIOS": is the real BIOS used?

**To decide/fix:**
- Existing installs keep their own `PCSX-ReARMed.cfg`/`.opt` (patch 0008 only seeds
  missing files): add a changelog note telling players how to set both, or add a
  one-time migration.
- Optional, bigger win: build PCSX-ReARMed with `BUILTIN_GPU=unai` (faster software
  renderer) so heavy games reach 60 without skipping. Check big-endian correctness
  first (colours, textures), then measure with the benchmark below.

## 2. CRT filter hard to find

The owner could not find the CRT filter (Settings > Video > Scaling > CRT Filter).

**Changed:** `patches/retroarch/0021-ps3-quick-menu-crt-filter.patch` (new) lists
**CRT Filter** in the Quick Menu of a running game, above Core Options.

**Verified:** built into the PS1 core only and deployed; the owner saw CRT Filter in
the Quick Menu on the console.

**To do:**
- [ ] Rebuild all cores (`scripts/build.sh --all`) so every core has it; add 0021 to
  `docs/patches.md`; mention it in `docs/online.md` (CRT filter section) and the changelog.
- [ ] The owner wants to judge the quality of **Scanlines** and **CRT** with screenshots:
  needs item 3.

## 3. Screenshots with the CRT filter

RetroArch's screenshots on the PS3 save only the core's frame: the RSX driver had no
`read_viewport`, so no CRT filter, menu or overlay is captured. webMAN screenshots work
only on the XMB ("Not in XMB!").

**Changed:** `patches/retroarch/0022-rsx-read-viewport-screenshots.patch` (new) adds
`rsx_read_viewport`: it waits for the RSX to go idle (`rsx_wait_rsx_idle`), takes the
buffer last flipped (`buffers[(currentBuffer + RSX_MAX_BUFFERS - 1) % RSX_MAX_BUFFERS]`,
or the menu buffer when `menu_frame_enable`), and writes the viewport as bottom-up BGR24
(`vp.pos` counts rows from the bottom; the buffer is XRGB from the top). It applies
cleanly (`patch --dry-run`). **It was never built:** the build was stopped.

**To do:**
- [ ] `scripts/build.sh psx`, deploy `build/out/pcsx_rearmed_libretro_psl1ght.SELF` to
  `/dev_hdd0/game/RRSX00001/USRDIR/cores/` (back up the console's copy first).
- [ ] `video_gpu_screenshot` defaults to `false` (`config.def.h`); set it to `true` on the
  console with RetroRSX closed, then `ps3.py shot NAME` during a game.
- [ ] Check the PNG: right colours (not swapped R/B), right way up, CRT filter visible.
- [ ] Take Tekken 3 shots with CRT Filter Off, Scanlines and CRT (change it in the Quick
  Menu, or `video_rsx_crt` 0/1/2 in `retroarch.cfg` with RetroRSX closed) and send them
  to the owner for the quality check.
- [ ] Decide whether to ship `video_gpu_screenshot = true` as a PS3 default.

## 4. multiMAN round trip (patch 0020) on the real console

Patch 0020 (quit back to multiMAN) passed 5 cases in RPCS3 with a stand-in RELOAD.SELF;
never on the console with real multiMAN.

**State on the console:** multiMAN 4.91 MOD installed (`BLES80608`), started once, so
`USRDIR/RELOAD.SELF` exists. `/dev_hdd0/game/BLES80608/USRDIR/options.ini` (new; there
was none, delete it to go back to multiMAN's defaults) holds:

```ini
fceu_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/fceumm_libretro_psl1ght.SELF
fceu_roms=/dev_usb001/ROMS/nes
```

Only `fceumm` and `nestopia` on the console carry 0020 (deployed 2026-12-19).

**To verify** (multiMAN's screens cannot be captured remotely: ask the owner to drive it):
- [ ] multiMAN > Retro > NES lists the USB games; starting one loads it in RetroRSX.
- [ ] `retroarch-log.txt` (Log to File is on) shows `[PS3] Started by multiMAN`.
- [ ] Quick Menu > Quit RetroArch lands back in multiMAN, not the XMB.
- [ ] Quitting with the PS button goes to the XMB.
- [ ] If multiMAN passes more than the ROM path, 0020's detection misses it: fix there.

## Console state to clean up afterwards

- `retroarch.cfg`: `network_cmd_enable`, `log_to_file`, `log_verbosity` were turned on
  for testing; FPS display was toggled on in the running session. Restore what the
  owner wants (the original is kept outside the repo as `retroarch.cfg.before` in the
  test output folder `~/.playwright-mcp/output/rrsx-ps3-2026-12-19/`).
- A Tekken 3 save state made for benchmarking:
  `/dev_hdd0/home/00000001/retrorsx/savestates/PCSX-ReARMed/Tekken 3 (USA).state` (+ `.png`).
- The console's previous `pcsx_rearmed`, `fceumm`, `nestopia` cores and `EBOOT.BIN` are
  backed up in `~/.playwright-mcp/output/ps3-deploy-2026-12-19/rrsx-backup/`.

## Benchmark used

Load the state above and read `GET_OPTION frame_count` over 8 s, three times. One run:

```bash
cd scripts/ps3-test; export PS3_HOST=<console IP>
python3 ps3.py quit; sleep 12                       # then cfg-set / edit the .opt
python3 ps3.py launch                               # repeat until `status` answers
python3 ps3.py load pcsx_rearmed "/dev_usb001/ROMS/psx/Tekken 3 (USA)/Tekken 3 (USA).cue"
python3 ps3.py wait-playing 90; sleep 6
python3 ps3.py cmd LOAD_STATE; sleep 3
for i in 1 2 3; do python3 ps3.py fps 8; done
```

`frame_count` counts every frame the core runs, skipped ones included, so it is the
game's speed. With vsync on, results are rounded to whole vblanks (30, 48, 60).
