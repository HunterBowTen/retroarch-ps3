# The PlayStation RSX renderer's shaders, compiled

The 38 shader programs that the PlayStation core's RSX renderer draws with: 3 vertex programs (`*.vpo`) and
35 fragment programs (`*.fpo`). Their Cg source is from
[PSXonPS3](https://github.com/Calyps0man/pcsx_rearmed_for_ps3) by Calyps0man (`ps3/src/shaders`, branch `ps3`
at `97cc92a2`) and comes into the core with
[its patches](../../patches/cores/pcsx_rearmed/) as `frontend/ps3rsx/shaders`. Licence: GPL 2 or later,
[COPYING](COPYING).

They are kept here compiled because PSL1GHT's `cgcomp` needs Nvidia's Cg toolkit, which neither a Mac nor
GitHub's machines have. `scripts/build.sh` links them into the core; without this folder the core is built
without the RSX renderer.

To make them again after a change to the sources: `scripts/ps1-rsx-shaders.sh` (Docker). It compiles each
variant the renderer uses, checks every fragment program with PSXonPS3's `fpcheck.py`, and replaces the
files here.

| Files | What |
|---|---|
| `hwr.vpo`, `hwr_fast.vpo` | the vertex program, for the two sets of fragment programs |
| `hwr_f*.fpo`, `hwr_mf*.fpo` | fragment programs that decode VRAM's bytes themselves; `mf`: with the mask check |
| `hwr_ff*.fpo`, `hwr_fmf*.fpo` | the same, where the texture unit decodes VRAM: the set used when it passes the self-test |
| `quad.vpo`, `blit.fpo` | a plain textured rectangle, for copies between the renderer's own surfaces |
