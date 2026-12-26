# Button glyphs

The PS3 controller's buttons as the menus show them: in Ozone's footer (OK, Back, Search, Help) and
beside the binds in **Settings → Input**. `xmb/` holds them at 256×256, the set both menus read on the
PS3, and `ozone/` at 46×46, Ozone's own small set, under the file names RetroArch loads:

| File | Button |
|---|---|
| `input_BTN-D.png`, `-R`, `-L`, `-U` | Cross, Circle, Square, Triangle |
| `input_SELECT.png`, `input_START.png` | Select (a bar), Start (an arrow), as printed on the controller |
| `input_LB.png`, `input_RB.png`, `input_LT.png`, `input_RT.png` | L1, R1, L2, R2 |
| `input_DPAD-U.png`, `-D`, `-L`, `-R` | the D-pad with one direction lit |

`scripts/xmb-assets.py` puts them over the generic icons of retroarch-assets, which show four dots for
every face button. They are white with an alpha channel, because the menus tint icons with the theme's
colour. The PNGs are drawn by `scripts/button-glyphs.py` (our own work, no outside art): change a shape
there and run it again.
