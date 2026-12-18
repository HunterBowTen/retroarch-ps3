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
