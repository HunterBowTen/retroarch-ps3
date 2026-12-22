# PS1 dynamic recompiler on PS3

PCSX-ReARMed ran at 19.5 FPS (240p Test Suite) in its interpreter. Its dynarec, lightrec,
hung the PS3 as soon as it ran PS1 code. It now runs at 59.9 FPS, and up to 119 FPS with
fast-forward.

The cause was the PS3's function-call convention (64-bit PowerPC ELFv1), which lightrec had
not been used with before. Under it a function pointer points to a descriptor (code address
and TOC), not to code. Two bugs, both fixed in core patch 0003:

1. **Blocks were entered at their descriptor.** GNU lightning puts a descriptor in front of
   generated code whose first node isn't its prolog. Lightrec added register hints before
   each block's prolog, so every block got one, but the dispatcher jumps straight to a
   block's address and ran the descriptor's data as code. The prolog now comes first;
   with `jit_tramp` it emits no instructions.
2. **Calls to `c_wrapper` read code as a descriptor.** Lightning emits every call
   ELFv1-style, but `c_wrapper` is generated code with no descriptor. Lightrec now gives it
   one.

How it was found: the memory Cobra's PS3MAPI gives (syscall 8, opcode 0x33) is executable,
proven by a two-instruction test. A trace build then logged each dispatch to a file on
the HDD, and the generated code was dumped and disassembled with `ppu-objdump`. webMAN's
`/xmb.ps3$exit` quits a hung program, so no reboot was needed between tests.

In RPCS3 the PS3MAPI call fails, so the core falls back to the interpreter there.

## Reproduce the comparison

Use the [PS1 checklist](../ps3-test-checklist.md#3-ps1-fast-mode-dynarec)
with the same cue sheet on both runs. The [sample log](ps3-samples.tsv)
records 20.0 FPS under `final` before the fix and 59.9 under `psx-default`
after [patch 0003](../../patches/cores/pcsx_rearmed/0003-lightrec-elfv1-function-descriptors.patch).
The 19.5 FPS result above came from earlier tuning. Fast-forward measures
headroom in this scene only. Other games and HEN need separate tests.

## Tekken 3 at half speed with broken sound (19 December 2026)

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

**Changed in the repository:**
- `defaults/config/PCSX-ReARMed/PCSX-ReARMed.cfg`: `video_max_swapchain_images = "3"`.
- `defaults/config/PCSX-ReARMed/PCSX-ReARMed.opt` (new): `pcsx_rearmed_frameskip_type = "auto"`.

**Already set on the owner's console:** the same two values in
`/dev_hdd0/home/00000001/retrorsx/config/PCSX-ReARMed/`. The owner's PS1 BIOS
`psxonpsp660.bin` is in `/dev_hdd0/game/RRSX00001/USRDIR/system/` and the core loads it
("auto JP BIOS"); the log still prints "HLE BIOS initialized" after it: check why.

Open checks are in [the verification table](verification-2026-12-19.md).

**To decide/fix:**
- Existing installs keep their own `PCSX-ReARMed.cfg`/`.opt` (patch 0008 only seeds
  missing files): add a changelog note telling players how to set both, or add a
  one-time migration.
- Optional, bigger win: build PCSX-ReARMed with `BUILTIN_GPU=unai` (faster software
  renderer) so heavy games reach 60 without skipping. Check big-endian correctness
  first (colours, textures), then measure with the same save state.
