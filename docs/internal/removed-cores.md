# Removed cores

Internal notes on cores taken out of RetroRSX because they ran too slowly on a real PS3.
Their rows stay in [cores.txt](../../cores.txt), commented out, so the pins are kept.

**Rule:** a core is removed once tuning can't bring it near full speed on real hardware.
Before trying a core listed here again, check whether something below has changed, such as
a new core or a faster renderer.

## How speed was measured

- **Console:** PS3 on firmware 4.93 PEX with Cobra 8.5, RetroRSX 1.22.2-rsx.1.
- **Method:** each core ran its test content for 15–25 seconds. Then RetroArch's
  `frame_count` was read twice over the network, 10 seconds apart, giving frames shown per
  second.
- **Target:** the system's own refresh rate. 50 FPS is full speed for a PAL machine.

## Removed on 2026-12-17

| Core | System | Tested with | Measured | Full speed | What was tried |
|---|---|---|---|---|---|
| Virtual Jaguar (`virtualjaguar`) | Atari Jaguar | Boot logo, no game | 12.3 FPS (9.8 with threaded video) | 60 | It's the only Jaguar core, and the logo alone runs at a fifth of full speed. Threaded video didn't help. |
| Uzem (`uzem`) | Uzebox | Babylon Tower | 20.9 FPS (34.0 with threaded video) | 59.94 | Cycle-exact AVR emulation at 720×448, no faster mode. It ran at 29.7 FPS while drawing into RetroArch's video memory; RetroArch patch 0007 stopped that, since it can freeze other cores. Threaded video, which rescued Beetle VB, still left it at about half speed. |
| VICE x64sc (`vice_x64sc`) | Commodore 64 (alternate) | BASIC screen | 27.3 FPS | 50 | The cycle-exact C64 model. The C64 keeps VICE x64, which runs at 51.6 FPS. |
| VICE x128 (`vice_x128`) | Commodore 128 | BASIC screen | 29.8 FPS | 50 | The only C128 core, and VICE has no faster C128 model. |

## Fixed: the PS1 dynarec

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

## Rescued by tuning

Cores that were too slow at first and are kept because a shipped default fixed them.
The defaults live in [defaults/config](../../defaults/config) and reach each user on first start
(RetroArch patch 0008).

| Core | Before | After | Fix |
|---|---|---|---|
| vitaQuake 2 | 17.5 FPS of 60 | 59.4 | 320×240 instead of 960×544 (core patch 0002), plus threaded video |
| Beetle VB | 30 FPS of 50.27 | 50.3 | Threaded video |
| DOSBox-SVN | 31.6 FPS of 60 (Keen) | 59.9 | 5,000 fixed cycles instead of 10,000 (core patch 0005) |
| PUAE (Amiga) | 30 FPS of 50 | 41–45 | Threaded video. Still short of full speed. Lighter settings (lores, no collisions, no sound interpolation) added about 1 FPS and cost compatibility, so they aren't shipped. |

Threaded video isn't on for every core: it made mGBA (60 → 57.2), VICE x64 (51.6 → 48.7) and
NXEngine (60 → 58.5) slower.
