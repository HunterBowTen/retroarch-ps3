# Game icons

The colour icons beside games in the lists of both menus, one per system, named after the playlist:
`ozone/` at 46×46 and `xmb/` at 256×256, the sizes of each menu's own icons. `scripts/xmb-assets.py` puts
them over the white `<system>-content.png` icons; a system without one here keeps the white icon.

They come from [retroarch-assets](https://github.com/libretro/retroarch-assets) at the commit in
`versions.env` (the repository's licence is CC BY 4.0); the Ozone ones are scaled down:

- the XMB **Dot-art** theme: most icons by Yoshi-kun (<http://yspixel.jpn.org/icon/index.html>), others by
  Tatsuya79 and other artists. Its README gives no licence of its own, and no terms were found on
  Yoshi-kun's site (22 December 2026).
- the XMB **Systematic** theme by baxysquare: Atari 2600, Vectrex and Intellivision, which Dot-art shows
  in white.

PlayStation uses Dot-art's PC Engine CD disc: its own disc is almost black and can't be seen on the menu's
dark background.
