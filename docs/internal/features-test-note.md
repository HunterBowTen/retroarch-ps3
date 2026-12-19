# New RetroArch features: test note (2026-12-19)

User-facing text: `docs/online.md` (Menu language, Rewind, Run-Ahead, Cloud Sync, Menu sounds).
All of it is off by default. Nothing here has run on a PS3.

## What changed

- `scripts/build.sh`: `RA_FEATURES` gains `-DHAVE_LANGEXTRA -DHAVE_RUNAHEAD -DHAVE_CLOUDSYNC
  -DHAVE_AUDIOMIXER -DHAVE_RVORBIS -DHAVE_RWAV`; `fetch_assets` also fetches `sounds`.
- `scripts/xmb-assets.py`: copies the menu sounds (without `bgm.ogg`) to `USRDIR/assets/sounds`.
- No RetroArch patch. Rewind was already in the build.
- Test helpers: `scripts/ps3-test/rpcs3-rewindtest.sh`, `scripts/ps3-test/webdav-server.py`.

## Size (the RetroArch-only SELF of the portable package)

| Build | SELF | Per core |
|---|---|---|
| Before | 4.08 MB | |
| Run-ahead, cloud sync, mixer, database | 4.49 MB | +0.41 MB |
| The same plus menu languages | 6.67 MB | +2.59 MB |

Every core SELF carries RetroArch, so languages add about 95 MB to the full package (43 cores) and
2.2 MB to each running core's memory. If that is too much: a patch that keeps a few languages.

## RPCS3 results (720p, build of 19 December with all flags)

| Feature | Result |
|---|---|
| Menu language | `user_language = 26`: the whole menu in Ukrainian, Cyrillic drawn by the shipped font |
| Bezels | Snes9x shows the SNES bezel; at 720p with Integer Scale the game fits the window |
| Rewind | FCEUmm: the rewind indicator shows while `REWIND` is held over the network; the game goes on |
| Cloud Sync | WebDAV to `webdav-server.py` on the Mac: 32 files uploaded in 6 s. Download and conflicts not tested |
| Run-Ahead | Nestopia runs with `run_ahead_enabled`; RPCS3 gave 30 FPS with and without, so no effect was measured |
| Menu sounds | Every sound on, menu driven for a minute: stable, no log errors. Not heard (no audio capture) |
| Game database | Works (`Spacegulls` matched by CRC) but left out of the build: see below |

## Game database: why it is left out

`-DHAVE_LIBRETRODB` compiled and scanned. A scan of `ROMS/nes` rewrote the seeded NES playlist: it kept
only the game the database knows, dropped `240p Test Suite.nes`, and cleared `scan_file_exts` and
`scan_db_usage`, which Refresh Playlist relies on. The `.rdb` files for our 35 systems are 55 MB
(Amiga 12, ZX Spectrum 15, PlayStation 8, NES 6). Without them the Scan entries find nothing.

## To test on a PS3

1. Speed of each core with nothing turned on: the SELFs are 2.6 MB larger.
2. Rewind on NES, Game Boy, SNES and Genesis: FPS with it on, and a hotkey that suits a DualShock.
3. Run-Ahead on Nestopia and Gambatte: FPS.
4. Menu sounds: do they play, and does the menu keep 60 FPS.
5. Cloud Sync against a real WebDAV server, both directions.
6. Menu FPS in Ukrainian (longer strings, more glyphs).
