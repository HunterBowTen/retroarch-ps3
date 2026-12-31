# Credits

- [RetroArch](https://github.com/libretro/RetroArch) and the libretro cores, by their authors.
- [Salsa64](https://github.com/ricowp81/Salsa64) by ricowp81 (GPLv2 or later; its graphics library rsxkit is MIT): the engine of the
  Nintendo 64 core. Its three GPLv2-only files are not in RetroRSX.
- [PSXonPS3](https://github.com/Calyps0man/pcsx_rearmed_for_ps3) by Calyps0man and its continuation
  [another_pcsx_rearmed_for_ps3](https://github.com/fendimaharsi0-sketch/another_pcsx_rearmed_for_ps3) by
  fendimaharsi0-sketch, two PS3 ports of PCSX-ReARMed: fixes to the PlayStation core's recompiler (Lightrec,
  LGPL 2.1 or later, and GNU Lightning, LGPL 3 or later) and to its disc and BIOS code (GPL 2 or later), carried
  over as [core patches](patches.md#core-fixes), and the idea of using the PS3's own PS1 BIOS. PSXonPS3's
  renderer for the PS3's graphics chip and its shaders (GPL 2 or later) are the PlayStation core's *RSX 2x*
  renderer, made to draw in RetroArch's RSX context, with the hooks it needs in the core's GPU code. None of
  their front end or SPU code is in RetroRSX.
- [NotDC](https://github.com/Mayo1970/NotDC-PS3) by Mayo1970 (GPLv3): the Dreamcast core's engine.
- [PSL1GHT](https://github.com/ps3dev/PSL1GHT) and [ps3toolchain](https://github.com/ps3dev/ps3toolchain):
  the open-source PS3 SDK and toolchain.
- Menu icons and fonts from [retroarch-assets](https://github.com/libretro/retroarch-assets) (Ozone and the
  XMB Monochrome theme, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/); M+ and Inter UI fonts). The packages include its
  licence in `USRDIR/assets/COPYING`.
- Colour game icons from the same repository: the XMB Dot-art theme (most by
  [Yoshi-kun](http://yspixel.jpn.org/icon/index.html), others by Tatsuya79 and other artists) and the
  Systematic theme by [baxysquare](https://github.com/baxysquare/baxy-retroarch-themes). Which icon comes
  from where: [assets/game-icons](../assets/game-icons/README.md).
- Bezels from [overlay-borders](https://github.com/libretro/overlay-borders) (the "NyNy77 1080 Bezel" set,
  MIT), downloaded on first use; the download includes its licence in `overlays/bezels/LICENSE`.
- Box art from [libretro-thumbnails](https://github.com/libretro-thumbnails).
- NTFS drives through Estwald's [libntfs_ext](https://github.com/Estwald/libntfs_ext) (GPL v2 or later; the
  copy in [ManaGunZ](https://github.com/Zarh/ManaGunZ)), exFAT drives through ChaN's
  [FatFs](https://elm-chan.org/fsw/ff/) (BSD-style licence).
- The PS3 Net Server share: the idea, the request packing and the first settings come from a pull request by
  [Olliek5](https://github.com/Olliek5) (its files carry the MIT licence). The protocol is that of
  [ps3netsrv](https://github.com/aldostools/webMAN-MOD/tree/master/_Projects_/ps3netsrv) (GPL v3); none of its code is in RetroRSX.
- DOS through [ps3-dosbox](https://github.com/Gabarsolon/ps3-dosbox) by Gabarsolon (GPL v2 or later):
  DOSBox by the DOSBox Team, its libretro port, and a PowerPC recompiler based on the one by jmarsh,
  retro100 and dborth in [dosbox-wii](https://github.com/dborth/dosbox-wii).
