# Bezels: test note (2026-12-19)

User-facing text: `docs/online.md`, "Bezels". Nothing here has been built or run yet.

## What changed

- `versions.env`: `BEZELS_REPO`, `BEZELS_COMMIT` (libretro/overlay-borders, MIT).
- `scripts/build.sh`: `fetch_bezels` (sparse checkout of the "NyNy77 1080 Bezel" set, 52 MB in
  `build/src/overlay-borders`), and `new_stage` runs `scripts/bezels.py`.
- `scripts/bezels.py` + `bezels.txt`: copies 15 PNGs with their `.cfg` and the LICENSE (3.3 MB) to
  `USRDIR/overlays/bezels`, and appends `input_overlay` and `input_overlay_opacity = 1` to the
  staged default override of 21 cores. `defaults/config` in the repository is not changed.
- `scripts/ci/check-packages.py`: checks the bezels, the LICENSE and Snes9x's `input_overlay`.
- No RetroArch patch: the RSX driver already has overlays (`HAVE_OVERLAY`).

`input_overlay_enable` stays off, so nothing shows until the user turns on
**Settings → On-Screen Display → On-Screen Overlay → Display Overlay**.

## To test

1. **Build**: `scripts/build.sh` fetches the set; `check-packages.py` passes.
2. **Fresh user folder**: default overrides are seeded on first use only (patch 0008), so an
   existing `config/<Core>/<Core>.cfg` does not get the bezel line.
3. **The menu entry exists** on PS3 and Display Overlay turns the bezel on and off in a game;
   the bezel is hidden in the menu.
4. **Each system shows its own bezel** (Snes9x, Genesis Plus GX, PCSX-ReARMed, Gambatte).
5. **Speed on a PS3**, bezel on and off, 720p and 1080p: Snes9x, PCSX-ReARMed (Tekken 3),
   Genesis Plus GX. With an overlay the driver sets `sync_ui` and waits for every flip
   (see `docs/internal/feature-research.md`, 4), so a loss is expected in cores near the limit.
   A 1080p bezel is 8 MB of RSX memory.
6. **Fit.** The window in the 4:3 bezels is x 258-1660, y 17-1061 of 1920x1080; the Game Boy one
   is x 418-1508, y 62-1021. With Integer Scale on (our default for these cores) a 4:3 game is
   smaller than the window (a black band), and a Game Boy game is taller (cut top and bottom).
   Check how it looks, and whether it is better with Integer Scale off.
7. **With the CRT filter on**: the bezel should stay unfiltered.

## Open decisions for the owner

- Keep Integer Scale on with bezels, or turn it off for these cores when a bezel is on.
- A Quick Menu switch like the CRT Filter one (needs a patch); today it is three levels deep.
- Genesis Plus GX and PicoDrive show the Genesis bezel for Master System, Game Gear and 32X too.
- No Game Boy Advance bezel in the set (gpSP, mGBA, VBA Next have none).
