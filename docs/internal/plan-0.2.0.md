# Plan: features after 0.1.0

Plan of 21 December 2026. Nothing here is built into RetroRSX or has run on a PS3. Source references are to
RetroArch at the pin `677d663`. Start after 0.1.0 is released, on the same pin.

## In short

The PS3 is weak: one CPU core with two hardware threads shared by the emulator, sound and menu, and 256 MB of
main memory. So this plan takes the small part of each feature, keeps everything **off by default**, and
drops whatever costs game speed.

| Order | Feature | What we take | What we leave out | Size | Verdict |
| --- | --- | --- | --- | --- | --- |
| 1 | [Games from the network](#1-games-from-the-network) | Cartridge games first, over SMB and NFS | Big disc images, until measured | M to L | Do |
| 2 | [Sound filters](#2-sound-filters) | Equalizer, low-pass, mono | Reverb, echo, chorus, pitch | S | Do if cheap |
| 3 | [Video filters](#3-video-filters) | Scale2x, EPX; LQ2x if it fits | 2xBR, NTSC, everything 3x and 4x | S to M | Measure, then decide |
| 4 | [Netplay on the home network](#4-find-netplay-games-on-the-home-network) | The list of hosts on the LAN | — | S | Do, after netplay itself passes |
| 5 | [Replay](#5-replay) | Record inputs, play them back | Checkpoints, rewinding a replay | M | Later, only if asked for |
| 6 | [On-screen translation](#6-on-screen-translation) | — | A built-in online service | M | Later, only if asked for |
| 7 | [240p on a CRT TV](#7-240p-on-a-crt-tv) | Exact lines on SD screens, then the switch to 240p | HEN, firmware other than 4.93, 240p over HDMI | S, then M to L | Do the picture; the switch only with its author's permission |

Sound filters come before video filters because they are likely cheaper, and the video job is already
partly done: the [CRT filter](../online.md#crt-filter) runs on the graphics chip and cost no measurable speed.

## Rules for every feature

A feature ships only if it passes all of these on the PS3. RPCS3 shows that it works, never that it is
fast enough.

| Rule | Limit |
| --- | --- |
| Feature off | No difference in FPS, start-up time or memory beyond the larger program |
| Feature on, in a game | FPS within 1% of the same scene with it off, over 60 s, with no new sound dropouts |
| Speed in reserve | The core still reaches at least 120% of full speed in fast-forward (`ffspeed.sh`) with it on |
| Main memory | At most 4 MB more while a game runs, unless the feature's section says otherwise |
| Program size | At most 0.3 MB more per core for all of this plan (43 cores carry it) |
| `griffin.o`'s TOC | Stays below 50% ([toc-limit.md](toc-limit.md)) |
| Failure | No network, a wrong password or a missing file gives a message, never a hang |

The limits are proposals, to be adjusted once step 0 gives real numbers.

**One feature, one build flag** in `scripts/build.sh`, with its RetroArch code in
[files of our own](../building.md#change-retroarch). Dropping a feature is then removing a line.

## 0. Baseline

Size S. Nothing below can be judged without it.

1. Record the SELF size, `griffin.o`'s TOC and free main memory in a game for these cores: FCEUmm, Snes9x, Genesis Plus GX, mGBA,
   PCSX-ReARMed, MAME 2003-Plus.
   RetroArch can't report free memory on the PS3 (`platform_ps3.c` has no memory functions), so this needs a
   small addition first: a log line from lv2 system call 352
   (`SYSCALL_MEMORY_GET_USER_MEMORY_SIZE` in PSL1GHT, which has no function for it).
2. Record 60 s FPS and the fast-forward speed for the same six (`ps3.py fps 60`, `ffspeed.sh`).
3. Measure the console's network speed: a 50 MB download over HTTP from a computer on the LAN, over Wi-Fi and
   over a cable.

**Cores with less than 120% in reserve get no CPU features** (2 and 3).

## 1. Games from the network

**For the user:** the games stay in a shared folder on a computer or a NAS. No USB drive.

**What is there:** RetroArch has its own SMB 2/3 client (Windows, Samba, NAS) and NFS client. The Vita, 3DS and
Switch builds use them; our makefile leaves them out. On 21 December the clients and their file layers
compiled one by one with our toolchain: about 160 KB of code and 120 bytes of TOC. Linking and running are untested.

### What makes it hard on the PS3

- **How a core opens its game decides if it works.**
  - *RetroArch loads the file into memory* (most cartridge cores): should work with any core.
  - *The core opens the path through RetroArch's VFS*: reads straight from the share.
  - *The core says it has VFS but opens some files with `fopen`*: gets an `smb://` path it can't open, and fails.
    Nearly every core has `fopen` somewhere in its source, so only a test can tell.
  - *The core has no VFS*: RetroArch first copies the whole file to the cache folder. Fine for 4 MB, bad for a
    650 MB disc.
- **Memory:** each SMB connection can grow its two buffers to 1 MB each, and the default is four connections:
  about 8 MB. The 3DS build stays at 64 KB for this reason. We do the same, with two connections.
- **CPU:** SMB signs its messages, in software here. NFS has no cryptography, so it should be the faster one.
- **Waiting:** a server that is off costs up to 5 s per try. Nothing may contact the share at start-up.

### Steps

| Step | What | Done when |
| --- | --- | --- |
| 1a | Trial build: `HAVE_SMBCLIENT`, `HAVE_RETROSMB`, `HAVE_NFSCLIENT`, `HAVE_RETRONFS`. The clients as objects of their own, like the TLS code in patch 0011 | Links, starts, sizes within the limits |
| 1b | RPCS3 against a test share: browse, load an NES game, wrong password, server off, server stopped mid-game | Every case ends in a game or a message |
| 1c | Patch for the PS3: 64 KB buffers, two connections, read-ahead off, a cache folder set and cleared at start | Memory within the limit |
| 1d | PS3, cartridge cores: FCEUmm, Snes9x, mGBA, Gambatte, Beetle PCE Fast, Stella 2014 | A 4 MB game loads in under 10 s, FPS as from USB |
| 1e | PS3, cores that open files themselves: Genesis Plus GX, PicoDrive, FinalBurn Neo, MAME 2003-Plus | A table of what works; the rest shows a message |
| 1f | PS3, one disc game on PCSX-ReARMed, over Wi-Fi and cable, SMB and NFS | A decision, not a promise |
| 1g | User page: setting up a share on Windows, macOS and a NAS, and which cores work | Docs checked |

**Decide after 1d:** if SMB is much slower than NFS, or its signing slows games, recommend NFS and call SMB basic.

**Decide after 1f:** disc games are offered only if five minutes with video and music play with no stutter.
Try 512 KB of read-ahead once before giving up. Otherwise the docs say: disc games from USB or the internal drive.

**Not in this plan:** saves on the share (they stay on the PS3), filling the system lists from a share, and
hooking the clients into newlib so that every core can read them, as the [NTFS drives](usb-drives.md) do. That
hook is the way forward if 1e shows that too many cores fail. It is a project of its own, size L.

**Security:** the password is kept sealed in RetroArch's keychain file, but its key lies beside it on the PS3.
The user page should recommend a read-only account made for this.

## 2. Sound filters

**For the user:** an equalizer, softer highs for harsh chip sound, mono for one speaker.

**What is there:** the filters can be compiled in (`HAVE_DSP_FILTER`, `HAVE_FILTERS_BUILTIN`), as on the Vita and
3DS. They need small preset files (`.dsp`) on the drive to choose from.

| Step | What | Done when |
| --- | --- | --- |
| 2a | Compile in `eq`, `iir` and `panning` only. RetroArch's built-in list names every filter, so a small patch trims it | Size within the limits |
| 2b | Ship four presets: EQ, BassBoost, ChipTune-Lowpass, Mono | They show in the menu |
| 2c | PS3: each preset on Snes9x and Genesis Plus GX | Passes the rules |
| 2d | The owner listens | Sounds right, no clicks |

**Drop it** if the equalizer alone fails the speed rule. Reverb and echo are not tried: more CPU for little use.

## 3. Video filters

**For the user:** smoother pixel edges without shaders.

**What is there:** the same built-in mechanism (`HAVE_VIDEO_FILTER`). But these run on the **CPU**, on every frame:

- A 2x filter on a 256×224 game writes 229,376 pixels per frame, 13.8 million per second. The larger picture
  must then be copied to the graphics chip too, four times today's data.
- The SIMD speed-ups in the filters are for PC and ARM processors; the PS3 would run plain C.
- 2xBR and NTSC are the filters RetroArch itself counts as heavy. They are left out from the start.

| Step | What | Done when |
| --- | --- | --- |
| 3a | A small program on the PS3's CPU: milliseconds per frame for Scale2x, EPX and LQ2x at 256×224 and 320×240 | Numbers |
| 3b | **Gate:** keep only filters under 2 ms at 320×240 (a frame lasts 16.7 ms). None: stop here | Decision |
| 3c | Compile in the filters that passed, one worker thread, presets shipped | Size within the limits |
| 3d | PS3: NES, Game Boy, Mega Drive and SNES, with and without the CRT filter and a bezel | Passes the rules |

**The better way if 3b fails:** Scale2x as a fragment program on the graphics chip, next to the CRT filter of
patch 0016. It takes no CPU time. Size M, and only if someone wants it.

Not for PlayStation, arcade, Amiga or DOS cores: they have no CPU time to give.

When this ships, correct [features.md](../features.md#not-supported), which says this build has no filters.

## 4. Find netplay games on the home network

**For the user:** pick the other console from a list instead of typing its IP address.

**First:** netplay itself passed on 21 December 2026 between the PS3 and RPCS3, both ways, with presses
from both players ([test notes](features-test-note.md)). Two PS3s are still untested.

| Step | What | Done when |
| --- | --- | --- |
| 4a | Done on 21 December: the PS3 as host, then as guest, presses on both sides | Both players control the game |
| 4b | Build with `HAVE_NETPLAYDISCOVERY` | Links |
| 4c | The PS3 answers a search from RetroArch on a computer in the LAN, and finds one hosted there | Each sees the other |

It sends one small broadcast per search, and the host answers searches only while hosting, so the cost should be
nearly nothing. The PS3 firmware may not let a program receive broadcasts, as on the Vita, which can't answer
searches. **If 4c fails, drop it:** the IP address works.

RPCS3 in Docker can't test this: broadcasts don't cross Docker's network.

## 5. Replay

**For the user:** record a run and watch it again.

Recording the buttons is cheap. The rest is not: a recording starts from a save state, and checkpoints save more of
them. The recorder also needs a source file that our build only includes with the game database, which we leave out.

**Later.** If someone asks: light cores only, checkpoints off, and a test that a recording plays back the same after
a restart. Size M, for few users.

## 6. On-screen translation

**For the user:** a translation of the Japanese text on the screen.

The PS3 can't translate anything. It would send a picture of the game to a server and show the answer, so the user
must run a server on a computer or pay for an online one. Packing the picture also takes CPU time, so the game
would pause for it.

**Later.** If someone asks:

- it pauses the game, works on a button press only, and never runs by itself;
- no server address is preset, and the docs say that screenshots leave the console;
- it is tested with a server on the home network first.

## 7. 240p on a CRT TV

**For the user:** real 240p on a CRT TV through the AV Multi Out, without flicker, and in the end without a second app.

**What is there:** [CRT Toolset](https://github.com/Gabarsolon/ps3-240p) (custom firmware 4.93, not HEN) puts the
output into 240p or 288p by changing the hypervisor's timing table in memory. How it works, the risks and the test
list: [crt-240p.md](crt-240p.md).

| Step | What | Done when |
| --- | --- | --- |
| 7a | Picture: a setting that draws each game line on exactly two rows. A prototype is written and passed in RPCS3 with one Game Boy game; it is parked in [crt-240p/](crt-240p/) | It is in the build, and other systems pass in RPCS3 |
| 7b | 7a on a PS3 with a CRT TV, in 480i and with CRT Toolset's 240p on | No flicker, right shape |
| 7c | **Gate:** ask CRT Toolset's author for a GPLv3-compatible licence; the repository has none | A yes in writing. No: stop at 7b |
| 7d | The switch inside RetroRSX: off by default, 4.93 only, refuses unknown bytes, undoes itself after 15 s without a button press, restores the output on exit | 240p on and off, across core changes, with no hang |

7a costs no CPU time: the graphics chip draws the same single quad. 7d writes to the hypervisor's memory, and a mistake
can hang the console until a restart.

## Order of work

1. Release 0.1.0. None of this goes into it.
2. Finish the netplay test (4a). It is prepared and needs no new code.
3. Baseline (0).
4. Network games, steps 1a to 1d, then decide on the rest.
5. Sound filters (2) and the video filter measurement (3a, 3b). They share the build change.
6. Netplay search (4b, 4c).
7. 240p: the picture (7a, 7b) fits in anywhere, once a PS3 with a CRT TV is at hand. The switch (7d) comes last.

If time is short, do 1a to 1d and stop. Cartridge games from a shared folder are the most useful part.

## Tests

- **RPCS3:** starts, menus, messages, wrong passwords, a server that goes away.
- **PS3:** everything about speed, memory, Wi-Fi, broadcasts and sound. Follow [ps3-testing.md](ps3-testing.md).
- **After each feature:** `ps3test.sh` over the whole matrix with the feature **off**, compared with the baseline.
- **Never on the owner's own share:** use a test folder with free homebrew games, read-only.
