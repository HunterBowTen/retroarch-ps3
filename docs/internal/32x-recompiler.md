# 32X: PicoDrive's SH2 recompiler on the PS3

The 32X has two SH2 processors. PicoDrive has a recompiler for them that writes PowerPC code, with PS3 support from its
authors, but RetroRSX built it without, for want of executable memory. Since 24 December 2026
[patch 0002](../../patches/cores/picodrive/0002-ps3-sh2-recompiler.patch) turns it on.

## How it works

- **Memory:** 4 MB from Cobra's PS3MAPI (syscall 8, opcode 0x33), as in the [N64 core](n64-core-memory.md#recompiler).
  Only a 32X game asks for it; it is freed when the core closes.
- **No such memory** (no Cobra, RPCS3): the interpreter, as before. The log says which:
  `SH2 recompiler: 4096 KB at 70000000 from PS3MAPI`, or `no executable memory (80010003), using the interpreter`.
- **HEN** has the same call: its payload is a port of Cobra, and
  [its source](https://github.com/PS3Xploit/PS3HEN/blob/master/payload/ps3mapi_core.c) handles opcode 0x33 with the
  same arguments. So the recompiler should run there. Read in the source on 26 December 2026, not run on a HEN console.
- Core option *Dynamic Recompilers*, on by default.
- The makefile gives cores no `__PSL1GHT__`, so the patch has its own `PS3_DRC`; a PS3 build of the recompiler without
  it stops with an error instead of running code from ordinary memory.

## Results

Knuckles' Chaotix on the test PS3 (4.93, Cobra 8.5), 24 December 2026, target 60 FPS:

| Where | Interpreter | Recompiler |
| --- | --- | --- |
| Intro | 20–22 | 59.9–60.0 |
| First level | 30.0 (38.7 with *Max Swapchain Images* 3; 43.5 with *Frameskip* Auto as well) | 59.9–60.0 |
| First level, fast-forward | — | 131 |
| Four minutes of random play | — | 59.6–60.0 (22 readings, two different levels) |

Also right: three resets, Close Content and a new start (twice), Resume from the automatic save state, and a Mega Drive
game (Gunstar Heroes, 59.8). In RPCS3: the interpreter, with the log line above.

Not tested: other 32X games, 32X CD games, HEN, sound by ear.
