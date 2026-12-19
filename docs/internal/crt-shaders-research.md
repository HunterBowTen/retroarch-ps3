# CRT look on the PS3: research

Linked from [the handover notes](handover-2026-12-17.md#feature-ideas-for-020-18-december-2026).

Researched 18 December 2026 against RetroArch `677d663` (with our patches 0001–0010),
PSL1GHT `b457f95` and the toolchain in `~/.ps3toolchain/nightly-2026-10-11/ps3dev`.
Line numbers are for `gfx/drivers/rsx_gfx.c` at `677d663` unless a path says otherwise.
"Unverified" marks what nobody has measured or run yet.

## Short answer

- **Possible: yes.** "Not possible" in the feature table only holds for RetroArch's
  generic shader system (`.cg`/`.slang` presets loaded at run time). A CRT look itself
  needs only a different fragment program for the one quad that draws the game.
- **Best route: A**, a built-in CRT fragment program in the RSX driver, picked by a
  setting, off by default. It costs no extra pass, no extra texture and no CPU time:
  the game quad is drawn anyway, only its program changes. Add the cores' own
  Blargg NTSC options (route C) for composite colour bleed on top.
- **Effort:** S for one fixed scanline + mask program with an on/off setting; M for
  two or three looks with a few tuned parameters. Route B (runtime `.cg` presets) is L.
- **Risk:** low to medium. No Cg compiler on this Mac, so the program is written in
  RSX assembly (cgcomp assembles it without Cg, tested). The look and the FPS need
  RPCS3 and the real PS3. The 30 FPS wallpaper problem is a menu problem and should
  not apply in game (see [why a full-screen image costs a frame](#why-a-full-screen-image-costs-a-frame)).
- **Not recommended:** route D (scanline overlay image) and route C's RetroArch
  software filters. Both work, both look worse, and D turns off a speed feature.

## How the driver draws a frame today

- **Programs.** Two vertex/fragment program pairs, written in Cg
  (`gfx/drivers/rsx_shaders/modern_opaque.vcg/.fcg`, `modern_alpha_blend.vcg/.fcg`)
  and committed precompiled (`gfx/drivers/rsx_shaders/precompiled/*.vpo/.fpo`).
  `Makefile.psl1ght:66-72` embeds them with `bin2o`; the build never runs cgcomp.
  `precompiled/README.md` says they were built with NVIDIA Cg 3.1 and PSL1GHT cgcomp.
  `tools/rsx_shaders.py --check` verifies hashes. Slots: `RSX_MAX_SHADERS 2` (line 69),
  `RSX_SHADER_MENU` (opaque, used for the game) and `RSX_SHADER_STOCK_BLEND` (alpha,
  used for menus, fonts, overlays), set up in `rsx_init_shader()` (lines 1869-1914).
- **Game frame.** `rsx_frame()` (lines 3089-3330). The core's frame is copied by the
  PPU into an RSX local memory texture (`rsx_load_texture_data()`, line 1418,
  `memcpy` at 1426) or drawn where the threaded wrapper put it
  (`rsx_frame_mem_view()`, line 1455). Then `rsx_set_texture()` (2448-2456) binds it to
  the opaque program's sampler and `rsx_draw_vertices()` (2499-2565) draws one
  full-viewport quad. The fragment program is `modern_opaque.fcg`: one `tex2D`, alpha 1.
- **Filtering.** Bilinear or nearest from `video_smooth` (`rsx_set_filtering()`, 3453;
  `rsx_texture_describe()`, 1398-1413). Textures are linear (not swizzled),
  `GCM_TEXTURE_FORMAT_LIN` (1379), one mip level, RGB565 or XRGB8888.
- **Shader interface.** None. `rsx_set_shader()` returns false (3696-3697); the poke
  interface has `get_current_shader` = NULL (3649); `video_gcm` has no
  `shader_load_begin/step` (3715-3740). The struct has unused `shader` and
  `shader_data` fields (228-229). `Makefile.psl1ght` defines no `HAVE_CG`,
  `HAVE_GLSL`, `HAVE_SLANG` or `HAVE_SHADERPIPELINE`, so `griffin.c:514-558` leaves out
  the preset parser and every shader backend.
- **Where a CRT program goes.** In the game draw: `rsx_draw_vertices()` loads the
  vertex program, sets `modelViewProj` and loads the fragment program (2558-2560).
  A CRT mode only swaps those two programs and passes the game's texture size. It
  covers the three game paths in `rsx_frame()`: the core's frame, the threaded
  wrapper's frame memory and hardware-rendered images (`rsx_draw_hw_image()`, 2928).

### Why a full-screen image costs a frame

Measured (handover): XMB idles at 57-58 FPS, and 30 FPS with a 720p or 1080p wallpaper.
Reading the code, the likely cause is that the menu is already at about 16.5 ms of
GPU time, and vsync turns anything over 16.7 ms into 33.3 ms (30 FPS). The menu
waits for the flip every frame (`rsx_wait_flip()` at 3324 when `sync_ui`).

Where the menu's time likely goes (unverified, from the code):

- **A full depth clear per draw.** `gfx_display_rsx_draw()` calls
  `rsxClearSurface(GCM_CLEAR_Z)` before every draw (657), as do the font draw (1011),
  the game quad (2562), the menu texture quad (2634) and each overlay (2665). The
  surfaces are plain linear (`GCM_SURFACE_TYPE_LINEAR`, 1807) with no tiled or
  compressed depth region set up, so each clear probably writes the whole depth
  buffer: 3.7 MB at 720p, about 0.18 ms at RSX's 20.8 GB/s. XMB issues tens to
  hundreds of draws a frame. Nothing reads depth (depth test is off), so these clears
  can go. This alone may explain both the 57-58 ceiling and the wallpaper drop.
- **The wallpaper texture.** A linear (unswizzled) 32-bit texture with one mip
  level. A 1080p image drawn at 720p is minified without mipmaps, which reads the
  texture with poor cache locality. A 720p image is a 1:1 read of 3.7 MB plus the
  blended write. Not huge alone, but enough to push 16.5 ms over 16.7 ms.
- **Not the upload.** The wallpaper is uploaded once (`rsx_load_texture_internal()`,
  2059), not per frame.

In game the picture is different: one colour+depth clear, one quad, one more depth
clear, and the menu is not drawn. The GPU is mostly idle, so a heavier fragment
program on the game quad fits. That is a prediction to measure, not a measurement.

## Route A: built-in CRT programs in the RSX driver (recommended)

**What.** One or more extra fragment programs (and one vertex program that passes the
texture size), embedded like `modern_opaque`. A setting picks Off / Scanlines / CRT.
The game quad uses the picked program. No preset parser, no render targets.

**Toolchain (tested 18 December 2026).**
- `~/.ps3toolchain/nightly-2026-10-11/ps3dev/bin/cgcomp` is a native arm64 tool.
  From Cg source it fails: "Unable to load Cg, aborting." NVIDIA's Cg library
  (closed, deprecated 2012, x86 only) is not installed.
- From assembly (`cgcomp -f -a` / `-v -a`) it works without Cg. The parser is in
  `~/.ps3toolchain/nightly-2026-10-11/src/PSL1GHT/tools/cgcomp/source/fpparser.cpp`
  and `vpparser.cpp`. It takes Cg's fp40/vp40 output dialect (`!!ARBfp1.0` +
  `OPTION NV_fragment_program2`, `f[TEX0]`, `o[COLR]`, `c[n]`, `H`/`R` registers,
  `#var` comment lines for named parameters, `#const` lines for literal constants).
- So: write the programs in that assembly, or get Cg 3.1 (x86 Linux, or the macOS
  framework under Rosetta) to compile Cg once and commit the output, as upstream did
  for `modern_*`. Downloading Cg needs the user's go-ahead.

**What RSX can do.** RSX is an NV47-class GPU (GeForce 7800 family): 24 fragment
pipelines at 500 MHz, profile fp40. fp40 has everything the cheap CRT shaders use:
`TEX` with bilinear filtering, `FRC`/`FLR`, `MAD`, `LRP`, `POW`/`EX2`/`LG2`, `SIN`/`COS`,
`DDX`/`DDY`, the window position (`WPOS`), fp32 and faster fp16 (`H` registers).
What it lacks, and how to live with it:
- No texture size query (`textureSize`): pass the size as a constant or attribute.
- No integer maths: use `FRC`/`FLR` (all CRT shaders do).
- Branching is slow: write branch-free code (the cheap shaders are).
- Fragment program constants live inside the program code. PSL1GHT patches them
  with an inline transfer (`rsxSetFragmentProgramParameter()`,
  `ppu/librsx/commands_impl.h:847` in the PSL1GHT sources). Changing one while a
  draw in flight uses the same program is a hazard. Vertex constants have no such
  problem, so per-frame values (texture size) should go through the vertex program.

**Budget.** 24 pipelines x 500 MHz / 60 FPS is about 200 M pipeline cycles per frame:
about 215 per pixel at 720p and 95 at 1080p, if nothing else ran (theory, not a
measurement). Each pipeline issues roughly one or two vec4 ALU operations per cycle,
and texture fetches from a small (256x224) source texture hit the texture cache.

**Candidate shaders** (all in libretro's `common-shaders` (Cg) and `glsl-shaders`;
instruction counts are estimates from the sources, unverified on RSX):

| Shader | Look | Texture fetches | ALU, about | Fits 720p/1080p at 60 FPS? |
| --- | --- | --- | --- | --- |
| `scanline` / `scanlines-sine-abs` | Dark lines between source lines | 1 | 5-10 | Yes / yes |
| `zfast_crt` | Scanlines, mask, mild blur, brightness boost | 1 (bilinear trick) | 20-25 | Yes / yes |
| `crt-pi` | Scanlines, shadow mask, gamma, bloom | 1-2 | 25-35 | Yes / likely |
| `crt-easymode` | Sharp horizontal filter, scanlines, mask | 4-8 | 60-90 | Likely / unclear |
| `crt-lottes-fast` | Lottes' scanlines and mask, gamma | 3-6 | 50-80 | Likely / unclear |
| `crt-geom` | Curvature, corners, scanlines | 6-12 | 100+ | No at 1080p, doubtful at 720p |

`crt-geom` and `crt-lottes` were written in the Cg era and ran on the old PS3 build
(route B history below), so fp40 can run them; speed on PS3 is not on record.

**Recommendation for 0.2.0.** Two looks, written to stay under about 30 instructions:
- **Scanlines:** brightness follows each source line's centre (a Gaussian-like
  falloff with a dark gap), horizontal sharpness from the existing bilinear sample.
- **CRT:** the same plus an aperture-grille mask (three-column RGB pattern from
  `WPOS.x`) and a brightness boost to win back what the mask takes, in the spirit of
  `zfast_crt`/`crt-pi`.

**Setting.** A new unsigned setting, `video_rsx_crt` (0 Off, 1 Scanlines, 2 CRT),
default 0, in Settings > Video > Scaling next to Bilinear Filtering. RetroArch's
settings are single-source rows (`settings/settings_def_*.h`); a row needs the
struct field (`configuration.h`), a default (`config.def.h`), a menu row
(`menu/menu_displaylist.c`) and a sublabel row (`menu/cbs/menu_cbs_sublabel.c`).
The driver reads it per frame, so it applies without a restart. Per-core overrides
already work for any setting.

**Effort:** S (one or two days with testing). **Risk:** the hand assembly is new to
us; the look needs tuning on a real TV; scanlines look uneven unless the vertical
scale is an integer or the line count is high (720p: 3.2 px per 224-line row).
Integer scaling (`video_scale_integer`) fixes that at the cost of a smaller picture.

## Route B: RetroArch's shader system with `.cg` presets

**Runtime compiling: not available.** PSL1GHT has no Cg compiler for the PS3 and no
PSGL. cgcomp is a host tool that loads NVIDIA's closed Cg library at build time
(tested above). Sony's SDK had a runtime compiler (`libcgc`, used through
`cgRTCgcInit()`), but that SDK is proprietary and cannot be used for our builds.

**How the old PS3 build did it.** RetroArch's PS3 port up to 2020 was built with
Sony's SDK: `Makefile.ps3` at `v1.7.5` links `-lPSGL -lPSGLcgc -lcgc` and defines
`HAVE_PSGL -DHAVE_CG -DHAVE_CG_RUNTIME_COMPILER -DHAVE_FILTERS_BUILTIN`
([Makefile.ps3 at v1.7.5](https://github.com/libretro/RetroArch/blob/v1.7.5/Makefile.ps3)).
`gl_cg_init()` called `cgRTCgcInit()` under `HAVE_CG_RUNTIME_COMPILER`
([shader_gl_cg.c at v1.7.5](https://github.com/libretro/RetroArch/blob/v1.7.5/gfx/drivers_shader/shader_gl_cg.c)).
So `.cg` presets compiled on the console at load time, through PSGL (Sony's OpenGL ES).
`Makefile.ps3` was deleted on 2020-12-19 in
[870707dbe8](https://github.com/libretro/RetroArch/commit/870707dbe8) ("Remove obsolete
`__CELLOS_LV2__` references - use PSL1GHT instead"). The SDK build could not be made
in the open; PSL1GHT could, but it has neither PSGL nor `libcgc`, and the new RSX
driver was written without a shader backend. (The reason is inferred from the
commit; our local clone is shallow and starts at 2026-10-21.)

**What route B would take with PSL1GHT.**
1. A shader backend for the RSX driver: `set_shader`, `shader_load_begin/step`,
   `get_current_shader`, with `HAVE_SHADERPIPELINE` and the preset parser
   (`gfx/video_shader_parse.c`). The parser is only built with `HAVE_CG`/`HAVE_GLSL`/
   `HAVE_HLSL`/`HAVE_SLANG` (`griffin.c:514`), so it needs a new flag or a fake one.
2. Multi-pass: render targets in local memory (RSX renders into a linear surface and
   samples it as a texture with no copy), `scale_type`, `float_framebuffer`,
   `frame_count`, history and `PREV` textures as presets ask.
3. Precompiled programs only: compile each `.cg` pass on a PC with Cg 3.1 and cgcomp,
   ship `.vpo`/`.fpo` beside the preset, and teach the backend to load those instead
   of source. Parameters (`#pragma parameter`) map to program constants.
4. TOC cost: the preset parser and backend add globals to `griffin.o`, whose TOC is
   already at 62,952 of 65,536 bytes (96%, measured in the portable build's
   `griffin.o` with `ppu-size -A`; the feature list's 91% was measured without our
   patches). The network work may need the same room.

**Effort:** L (weeks). **Risk:** high: TOC room, a precompile pipeline for hundreds
of passes, and most of the library is too slow for RSX anyway. Worth it only if
users ask for many presets.

## Route C: CPU filters and the cores' own options

**RetroArch software filters: not in the build.** `gfx/video_filter.c:368-450` has the
built-in list (`scanline2x`, `blargg_ntsc_snes`, `phosphor2x`, ...), but only with
`HAVE_VIDEO_FILTER` and `HAVE_FILTERS_BUILTIN` (`griffin/griffin.c:1438-1439`), and
`Makefile.psl1ght` defines neither. The old SDK build had `HAVE_FILTERS_BUILTIN`.
Turning them on means both flags in `RA_FEATURES` (`scripts/build.sh:244`), shipping
the `.filt` files, and TOC room.

Cost on the Cell PPU (unverified): `scanline2x` writes 4 output pixels per source
pixel and doubles both sizes, so the PPU uploads 4x the data each frame (about
0.9 MB at 32-bit for 512x448). The PPU is in-order and shares its time with the core.
`blargg_ntsc_snes` is heavier per pixel. RetroArch can split a filter over threads,
but the PPU has only two. This costs core speed for a look that the GPU gives for free.

**Cores' own NTSC filters: in the build, worth using.** These are core options, so
no RetroArch change. They give composite colour bleed and artefacts, not scanlines:

| Core | Option | Values | Default |
| --- | --- | --- | --- |
| Nestopia | `nestopia_blargg_ntsc_filter` | disabled, composite, svideo, rgb, monochrome | composite |
| FCEUmm | `fceumm_ntsc_filter` (built when `HAVE_NTSC=1`, its Makefile default, also for psl1ght) | disabled, composite, svideo, rgb, monochrome | disabled |
| Genesis Plus GX | `genesis_plus_gx_blargg_ntsc_filter` | disabled, monochrome, composite, svideo, rgb | disabled |
| Snes9x | `snes9x_blargg` | disabled, monochrome, rf, composite, s-video, rgb | disabled |
| Snes9x 2010 | `snes9x_2010_blargg` | same as Snes9x | disabled |
| Stella | `stella_filter` (TV effects) | disabled, composite, s-video, rgb, badly adjusted | disabled |
| Gambatte, Genesis Plus GX | LCD ghosting (`gambatte_mix_frames`, `genesis_plus_gx_lcd_filter`) | handheld LCD look | disabled |

Sources: each core's `libretro_core_options.h` at the commit pinned in `cores.txt`
(for example [Nestopia](https://github.com/libretro/nestopia/blob/d071ee07c39b5501bb7de5122beae05e11649fc6/libretro/libretro_core_options.h),
[Genesis Plus GX](https://github.com/libretro/Genesis-Plus-GX/blob/51348f65738b0c75f4b8b4488fbc67645e3769af/libretro/libretro_core_options.h),
[Snes9x](https://github.com/libretro/snes9x/blob/af870e0e46e02c64818d02db221040cc06d4aafc/libretro/libretro_core_options.h)).
Measured: Nestopia's default composite filter (602x224 output) runs at 59.9 FPS on the
PS3 ([cores.md](../cores.md)). The others are unmeasured; Snes9x's filter is the
heaviest. Combined with route A's scanlines, this is the classic composite-CRT look.

## Route D: a scanline overlay image

**Works today, no code.** `HAVE_OVERLAY` is on and the driver draws overlays
(`rsx_render_overlay()`, 2867; `rsx_draw_overlay_vertices()`, 2642-2669) as blended
textured quads with the alpha-blend program. A full-screen PNG of dark lines with
alpha, set as the overlay, darkens every other band of pixels.

**Cost.** One full-screen blended quad: a texture read and a framebuffer read and
write, about 11 MB a frame at 720p (under 1 ms at 20.8 GB/s), plus a depth clear.
In game that likely fits. But an enabled overlay also sets `sync_ui` in `rsx_frame()`
(3118-3124), so every frame waits for the flip (3323-3324) and the core no longer
overlaps the previous flip, even with more than two swap images. That may cost the slow cores (PS1, Virtual
Boy) more than the drawing does (unverified).

**Look.** Fixed lines in screen pixels, not tied to the game's lines. At 720p a
224-line game is 3.21 px per line, so fixed lines beat against the picture (uneven
or moiré) unless integer scaling is on and the overlay matches that exact scale.
No mask, no brightness boost, the picture just gets darker. It also uses the overlay
slot that bezels (feature 4) want.

**Verdict.** A stopgap at best. Route A gives a better look for less.

## Other PS3 emulators with CRT effects

- **SNES9x PS3, Genesis Plus PS3, FCEU PS3, VBA PS3, FBA PS3** (about 2010-2012, the
  authors who went on to RetroArch): built with Sony's SDK, PSGL and the runtime Cg
  compiler, with `.cg` shaders on disk. The SNES9x PS3 readme lists built-in shaders
  including "Curved CRT", HQ2x, 2xSaI and SuperEagle
  ([readme copy](https://www.scribd.com/document/387120744/Ps3-Snes9x-Readme)).
- **SSNES / RetroArch PS3** (2011-2020): the same approach, with the libretro Cg shader
  library, much of it written for PS3 where Cg was the only shader language
  ([filthypants, Dec 2011](https://filthypants.blogspot.com/2011/12/cg-pixel-shaders-for-ssnes.html);
  [SSNES going multi-platform](https://forums.libretro.com/t/ssnes-is-going-multi-platform-ps3-360-wii-android/46)).
- **PSL1GHT-era homebrew** (the current RetroArch PSL1GHT port included): no runtime
  shaders found. Everything legal on PSL1GHT precompiles programs at build time, as
  `modern_*` does.

Nothing reusable as-is: all shader-capable PS3 emulators depended on the SDK.

## First step: prototype and measure

Prototype route A with two built-in programs and the `video_rsx_crt` setting
(see [Prototype](#prototype) below), then:

**Look check in RPCS3** (after the network work frees the container):
1. Build the portable package with the patch, install it in RPCS3.
2. Load the 240p Test Suite on Genesis Plus GX and Snes9x (`docs/ps3-test-checklist.md`
   has the files). Settings > Video > Scaling > CRT Filter: Off, Scanlines, CRT.
3. Screenshot each mode on the grid and the colour bars; check the lines follow the
   game's 224 lines, the mask has no moiré, brightness is close to Off.
4. Check the menu, fonts and overlays still draw (they use the other program).

**FPS on the PS3** (the method in the handover's "How to test on the PS3"):
1. Enable network commands (`network_cmd_enable`), launch a core and content.
2. Read `frame_count` over UDP 55355 at the start and end of 10 seconds, for each
   mode, at 720p and 1080p, with vsync on. Off is the baseline.
3. Cores: Snes9x and Genesis Plus GX (light), PCSX-ReARMed and Beetle VB (heaviest
   that reach full speed), Nestopia with its composite filter (widest texture).
4. Pass: each mode within 0.5 FPS of Off. If 1080p fails, try the program with `H`
   (fp16) registers, then fall back to Scanlines only at 1080p.
5. While there, test the menu hypothesis: comment out the per-draw
   `rsxClearSurface(GCM_CLEAR_Z)` in `gfx_display_rsx_draw()` and read XMB FPS with
   and without the wallpaper. If it reaches 60, feature 11 is solved too.

## Prototype

Built 18 December 2026, not yet run on RPCS3 or the PS3. It lives outside the repo, in the
session scratchpad (`crt/` there): `rsx-crt.patch`, the shader sources and binaries in
`shaders/`, a README and the build log. To use it, copy the patch to
`patches/retroarch/` under the next free number (0015 today: the network work added
0011-0014) and list it in `docs/patches.md`. It was made against 0001-0010 and also
applies on top of 0011-0014 (`git apply --check`); it carries the three program binaries
as a git binary patch.

**What it adds.**
- Setting **Settings > Video > Scaling > CRT Filter**, key `video_rsx_crt`:
  0 Off (default), 1 Scanlines, 2 CRT. Shown only with `HAVE_GCM`; read every frame.
- Programs, hand-written assembly assembled with `cgcomp -a`:
  - `crt.vpa`: `modern_opaque`'s vertex program plus TEXCOORD1 = (y in source lines,
    1/height). The driver passes the game texture's size in the quad's colour attribute,
    so no fragment constants are patched at run time.
  - `crt_scanlines.fpa` (13 instructions, 1 texture fetch): samples each source line at
    its centre, beam `exp2(-8 d²)`, x1.35 brightness.
  - `crt_crt.fpa` (21 instructions, 1 texture fetch): softer beam `exp2(-6 d²)`, x1.6,
    plus an aperture-grille mask from `WPOS.x mod 3` (other channels at 0.65).
- Driver: `rsx_init_crt_shaders()` (optional; the plain picture stays if loading fails),
  `rsx_crt_mode()` per frame, program and texture unit choice in `rsx_draw_vertices()` and
  `rsx_set_texture()`. Covers the core's frame, the threaded wrapper's frame and
  hardware-rendered images. Menus, fonts and overlays are untouched.

**Checks done.**
- cgcomp's assembler matches Cg: `modern_opaque.fcg` written as assembly assembles to the
  committed `modern_opaque.fpo` except one precision bit on the constant alpha. The vertex
  program's position maths matches `modern_opaque.vpo`. Pitfall: the sampler must be
  written `texture[0]`; with `TEX0` cgcomp silently drops the `TEX` instruction.
- The portable RetroArch (`HAVE_STATIC_DUMMY=1`, `build.sh`'s flags) compiles and links,
  no new warnings. `griffin.o`'s TOC: 62,952 bytes before, 63,000 after (+48; 96.1% of
  64 KiB, 2,536 bytes left).

**Still to do.** The look check in RPCS3 and the FPS run on the PS3 above; tune the
constants (`#const` lines in the `.fpa` files) on a real TV; then decide whether it ships.
