# Handover: multiMAN compatibility (18 December 2026)

multiMAN has a Retro column that starts libretro cores directly. These notes cover what it expects, how RetroRSX
fits today, and what is left to decide. They are based on three public sources:

- the `options_default.ini` that ships as plain text in the multiMAN package
- deank's last public multiMAN source (2010–2011, MIT-style licence)
- RetroArch's own PS3 frontend

No RetroRSX file was changed and nothing was tested on the PS3.

## What multiMAN expects

The Retro column reads one core path and one ROM folder per system from multiMAN's
`/dev_hdd0/game/BLES80608/USRDIR/options.ini`:

| Key | multiMAN default | ROM folder default |
|---|---|---|
| `snes_self` | `/dev_hdd0/game/RETROARCH/USRDIR/cores/snes9x_libretro_ps3.SELF` | `snes_roms=/dev_hdd0/ROMS/SNES` |
| `genp_self` | `.../genesis_plus_gx_libretro_ps3.SELF` | `/dev_hdd0/ROMS/GENESIS` |
| `fceu_self` | `.../fceumm_libretro_ps3.SELF` | `/dev_hdd0/ROMS/NES` |
| `vba_self` | `.../vba_next_libretro_ps3.SELF` | `/dev_hdd0/ROMS/GBA` |
| `fba_self` | `.../fbalpha2012_libretro_ps3.SELF` | `/dev_hdd0/ROMS/FBA` |
| `pce_self` | `.../mednafen_pce_libretro_ps3.SELF` | `/dev_hdd0/ROMS/PCE` |
| `wsw_self` | `.../mednafen_wswan_libretro_ps3.SELF` | `/dev_hdd0/ROMS/WSWAM` |
| `prb_self` | `.../prboom_libretro_ps3.SELF` | `/dev_hdd0/ROMS/DOOM` |

It also scans `/dev_hdd0/ROMS/<system>` and `/dev_usb00*/ROMS/<system>`, using the short names `snes`, `gen`,
`fceu`, `vba`, `fba`, `pce`, `wsw` and `prb`.

Covers:
- Covers sit in `/dev_hdd0/game/BLES80608/USRDIR/covers_retro/<system>/` or next to the ROM, named exactly like the
  ROM with `.jpg` or `.png`.
- 408×180 gives the best result.
- PNG is limited to 408×408. JPG width must be even, up to 3264×3264.

## How RetroRSX fits today

| Point | Status |
|---|---|
| Title ID | RetroRSX uses `RRSX00001`, so multiMAN's `RETROARCH` defaults never find it |
| Core file names | RetroRSX ships `<core>_libretro_psl1ght.SELF`; multiMAN's defaults use `_libretro_ps3.SELF` |
| Cores | 7 of 8 have a RetroRSX core. No `vba_next`, so use `mgba` or `gpsp`. `mednafen_pce` becomes `mednafen_pce_fast` |
| Launch with a ROM | Should work: patch 0002 makes PSL1GHT builds take the content path from the launch arguments. **Untested from multiMAN** |
| Return to multiMAN on exit | **Not in our build.** `frontend/drivers/platform_ps3.c` defines `MULTIMAN_SELF_FILE` (`/dev_hdd0/game/BLES80608/USRDIR/RELOAD.SELF`) inside `#ifndef __PSL1GHT__`, so the hook is compiled out even though `Makefile.psl1ght` passes `-DHAVE_MULTIMAN`. Leaving a core goes back to the XMB |

## options.ini lines for RetroRSX (draft, untested)

```ini
snes_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/snes9x_libretro_psl1ght.SELF
genp_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/genesis_plus_gx_libretro_psl1ght.SELF
fceu_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/fceumm_libretro_psl1ght.SELF
vba_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/mgba_libretro_psl1ght.SELF
fba_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/fbalpha2012_libretro_psl1ght.SELF
pce_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/mednafen_pce_fast_libretro_psl1ght.SELF
wsw_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/mednafen_wswan_libretro_psl1ght.SELF
prb_self=/dev_hdd0/game/RRSX00001/USRDIR/cores/prboom_libretro_psl1ght.SELF
```

Only the full package has all of these cores. Check the portable package's core list before documenting it.

## Next steps

1. On the PS3 with multiMAN installed: set the lines above, start one ROM per system from the Retro column, and
   record whether the core loads the ROM. Check argument order too: upstream's multiMAN branch reads `argv[2]` as
   multiMAN's SELF path.
2. If launching works, add the snippet to [docs/usb-drives.md](../usb-drives.md) or a short "Launch from
   multiMAN" section in the README.
3. Decide on the return hook:
   - (a) leave it: exit goes to the XMB
   - (b) patch `platform_ps3.c` so PSL1GHT builds can return to `RELOAD.SELF` with `sysProcessExitSpawn2`, and offer
     it upstream like patch 0002
4. Optional: point the playlist seeding (patch 0013) and thumbnail lookup at multiMAN's `ROMS/<system>` folder
   names and `covers_retro` images, so one ROM and cover layout serves both apps.

## Other ideas from multiMAN's UI, for later

- **Downscale filter.** Below 1280 px output, multiMAN draws textures with a Gaussian convolution filter, which keeps
  menu art clean at 720p/480p. This is a possible tweak for the RSX menu path in `gfx/drivers/rsx_gfx.c`.
- **Versioned caches.** It keeps binary caches with a magic and version header and drops them on mismatch. Its menu
  columns are cached on disk for a fast start.

## Update, later on 18 December: return hook done, tested in RPCS3 only

- Patch [0020](../../patches/retroarch/0020-psl1ght-return-to-multiman.patch) brings the return back for PSL1GHT
  builds. A core counts as started by multiMAN when `RELOAD.SELF` exists and its arguments are one existing
  content path (what multiMAN's public source passes), or when `RELOAD.SELF` is named after the content (the
  `argv[2]` contract upstream once asked for). *Quit RetroArch* then spawns `RELOAD.SELF`. The PS button still
  goes to the XMB. RetroRSX's own core switches pass a second argument, `RELOAD.SELF` or `--ps3-relaunch`, so the
  return carries over and a switch is never taken for multiMAN.
- The upstream Cell SDK check could never match: it compared `argv[2]` with the title ID and also tested that
  string as a path. The exit hook itself was removed upstream in 2014.
- RPCS3, with the stand-in `RELOAD.SELF` from `scripts/ps3-test/multiman-stub/` (`rpcs3.sh multiman`):
  started by the stand-in with the ROM, FCEUmm loads it, and *Quit* starts the stand-in again. A switch to
  Nestopia with `LOAD_CONTENT` keeps the return. A start that carries `--ps3-relaunch` does not return, and
  neither does a start without `RELOAD.SELF` installed.
- The `options.ini` lines are in [usb-drives.md](../usb-drives.md#launching-from-multiman), with `*_roms=` lines
  that point multiMAN at RetroRSX's folders instead of moving playlists or covers.
- Still open, on the PS3 with multiMAN: whether multiMAN 4.x passes only the ROM path (a newer multiMAN that also
  passes other arguments would not be detected; the log line `[PS3] Started by multiMAN` shows it), the PS
  button path, and each of the eight cores from the Retro column.
- RPCS3 notes: RPCS3 empties `/dev_hdd0/tmp` at every boot, so the stand-in keeps its files beside
  `RELOAD.SELF`. In the container, the Vulkan renderer on llvmpipe ran out of memory at boot (about 900 MB/s
  growth, killed after 8 s, for old cached cores too); OpenGL ran fine, so this test used OpenGL.
