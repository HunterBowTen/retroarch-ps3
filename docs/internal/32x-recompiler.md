# 32X: PicoDrive's SH2 recompiler on the PS3

The 32X has two SH2 processors. PicoDrive has a recompiler for them that writes PowerPC code, with PS3 support from its
authors, but RetroRSX built it without, for want of executable memory. Since 24 December 2026
[patch 0002](../../patches/cores/picodrive/0002-ps3-sh2-recompiler.patch) turns it on.

## How it works

- **Memory:** 4 MB from Cobra's PS3MAPI (syscall 8, opcode 0x33), as in the [N64 core](n64-core-memory.md#recompiler).
  Only a 32X game asks for it; it is freed when the core closes.
- **No such memory** (no Cobra, RPCS3): the interpreter, as before. The log says which:
  `SH2 recompiler: 4096 KB at 70000000 from PS3MAPI`, or `no executable memory (80010003), using the interpreter`.
- **HEN:** the core does not ask there. It checks for HEN first (syscall 8 with 0x1337) and goes straight to the
  interpreter. HEN's payload is a port of Cobra, and
  [its source](https://github.com/PS3Xploit/PS3HEN/blob/master/payload/ps3mapi_core.c) handles opcode 0x33 with the
  same arguments, so the call may work there: read in the source on 26 December 2026, never run on a HEN console.
  The N64 core's way on HEN is a code cache at the end of the text segment (`scripts/build.sh`), not done for 32X.
- **The player is told** ([patch 0003](../../patches/cores/picodrive/0003-ps3-say-when-32x-is-slow.patch), 30 December
  2026): without the recompiler's memory the core shows "32X runs slowly here: its fast mode needs Cobra custom
  firmware" for ten seconds, once per start. A forum report of slow 32X games came from a console where nothing said why.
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

## Patch 0003 on the console (31 December 2026)

The core with patch 0003, copied over FTP to the test PS3 (4.93, Cobra 8.5), Knuckles' Chaotix resumed from its
automatic save state:

- 60.0 FPS; the log says `SH2 recompiler: 4096 KB at 70000000 from PS3MAPI`.
- No message on the screen (whole-screen screenshot taken as the game started).

In RPCS3 (interpreter): the message shows at the bottom left when the 32X game starts, and a Mega Drive program with
the same core shows none.

Not tested: the message on a console (it needs one without Cobra's PS3MAPI), HEN, heavier 32X games.
