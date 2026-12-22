# Netplay on the PS3

Linked from [the feature research](feature-research.md#6-netplay).

Research of 18 December 2026, before any test. **Since then it has run on a PS3:** see the
[test of 21 December](features-test-note.md#netplay-21-december-ps3-and-rpcs3-both-ways). Where this page
says "unverified" or "nobody has tested", that note is newer. Source references are to
RetroArch at the pin `677d663` (read with `git show 677d663:<path>`), and to the core
sources at their pins under `build/src/cores/`. **Unverified** marks what needs a test.

## Netplay in one minute

- Netplay lets two to four people play one game together over a network. Each person has
  their own PS3 or PC, and each machine runs the same emulator and the same game file.
- Only button presses travel over the network, not video. Each machine runs the game
  itself. If both start from the same moment and get the same presses, they show the
  same picture.
- One player **hosts** and the others **join** (clients). Extra people can watch as
  **spectators**.
- To hide network delay, RetroArch guesses the other player's input. If the guess was
  wrong, it jumps back a few frames and replays them. This is called **rollback**. It
  needs a save state on every frame, so it costs CPU time and memory.
- RetroArch also has a newer, cheaper mode called **lockstep**: it waits for every
  player's input before each frame. It needs no rollback, but adds a little input delay.
  Our build includes it. RetroArch 1.22.2, the current stable release, does not.
- On a home network (LAN) you type the host's IP address. Over the internet, the libretro
  **lobby** lists open games, and a **relay** server can connect players when ports
  are blocked.
- Netplay is already compiled into RetroRSX, and works between a PS3 and RPCS3.
- Best case: two PS3s on one LAN with 8-bit and 16-bit games and Mr.Boom. Playing a PS3
  against a PC may fail, because the PS3 stores numbers in a different byte order.
- Verdict: worth a cheap test (size S). Not worth big work until that test passes.

## 1. What netplay is

### Host, clients and spectators

The host starts a game and waits on TCP port 55435 (`config.def.h:2008`). Clients connect
to the host. Each player gets a controller port. A spectator receives the inputs and watches
but does not play. Up to 3 connections are allowed by default
(`DEFAULT_NETPLAY_MAX_CONNECTIONS`, `config.def.h:1735`).

When a client joins, the host sends it a save state, so both start from the same point.
After that, only inputs are sent. Every 600 frames (`DEFAULT_NETPLAY_CHECK_FRAMES`,
`config.def.h:1728`) the machines compare checksums. If they differ, the host sends a fresh
state to fix the drift.

### Why everything must match

The README at the pin states the rule (`network/netplay/README`, top): the core must be
deterministic, and the core and the content must be identical on both sides. A
deterministic core gives the same result from the same state and the same inputs.

At the pin, during the handshake:

- A different **core name** is refused (`netplay_frontend.c:1895-1904`).
- A different **core version** gives only a warning (`netplay_frontend.c:1915-1925`). The
  game may still desync or a state may fail to load.
- A different **game file** (CRC) gives only a warning (`netplay_frontend.c:1927-1940`).
- A different **RetroArch build** gives only a warning (`netplay_frontend.c:1350-1360`).
- A core that declares its states depend on byte order or platform is refused across
  platforms (`netplay_frontend.c:1326-1348`). None of our 43 cores declare this, so
  RetroArch will not stop a PS3-to-PC session even when states do not carry over.

The libretro netplay FAQ says the same things in plain words: same core version and same
content; cross-platform play "may vary", especially across endianness; PS1 and bigger systems
are not suited ([netplay FAQ](https://docs.libretro.com/guides/netplay-faq/)).

### Rollback, input delay and lockstep

**Rollback** (the default). Each frame, RetroArch saves a state, runs the frame with the
inputs it has, and guesses missing remote inputs. When the real input arrives and differs,
it loads an older state and re-runs the frames up to now, in one display frame. Evidence:
the per-frame save in `netplay_frontend.c:4395-4420`. The ring holds 62 frames on a client
and 124 on the host, each with a full state (`netplay_init_buffers`,
`netplay_frontend.c:8188-8199`; `netplay_alloc_states`, `netplay_frontend.c:7995-8016`).

**Input delay frames** (the *Input Latency Frames* settings) delay your own input by a
few frames. This gives the remote input time to arrive, so fewer rollbacks happen.

**Lockstep**, added on 27 October 2026 (commit `5361e1bc8f`), waits for all inputs
before each frame. It keeps **one** state, not one per frame (`netplay_frontend.c:7999-8006`).
It saves a state only to send it to a joiner or to resync (`netplay_frontend.c:4417-4440`).
It hides latency with up to 8 frames of input delay (`netplay_private.h:51-56`). RetroArch
uses lockstep in these cases (`netplay_wants_lockstep`, `netplay_frontend.c:8306-8313`):

- the user turns it on (`netplay_lockstep`, default off, `config.def.h:1718`);
- the core's info file does not mark its states as `deterministic`;
- the state is larger than 32 MB.

Lockstep needs netplay protocol 8 on both sides (`netplay_frontend.c:1289-1294`,
`netplay_protocol.h:26`). RetroArch 1.22.2 speaks only up to protocol 7
(`git show v1.22.2:network/netplay/netplay_protocol.h`).

### LAN and internet

- **LAN:** the client types the host's IP address. Fast and simple.
- **Internet, direct:** the host must open TCP port 55435 on the router. RetroArch can ask
  the router to do this with **UPnP** (*NAT traversal*, default off, `config.def.h:1726`).
- **Lobby:** the host can announce its game to `http://lobby.libretro.com/`
  (`file_path_special.h:55`; announce in `netplay_frontend.c:9962`; public announce is on by
  default, `config.def.h:1696`). Others see it in *Netplay → Refresh Netplay Host List*.
- **Relay (MITM) server:** when ports cannot be opened, the host connects out to a libretro
  relay, and players reach it there. Locations: New York, Madrid, São Paulo, Singapore or a
  custom one (`netplay_frontend.c:218-224`). It adds the trip to the relay to every input.
  Default off (`config.def.h:1730`).

The lobby and the relay use plain HTTP and TCP, so netplay needs no HTTPS. Checked from a
Mac on 18 December 2026: `http://lobby.libretro.com/list` answered over plain HTTP with 27
rooms. 20 ran RetroArch 1.22.2, 14 used the relay, and the top cores were gpSP (9), Snes9x (7)
and FinalBurn Neo (5). `http://lobby.libretro.com/tunnel?name=nyc` returned a relay
address. There were no PS3 rooms.

## 2. What it means on a PS3

| Setup | What it needs | Outlook |
| --- | --- | --- |
| PS3 to PS3 on a LAN | Two PS3s with the same RetroRSX package and the same game file | Most likely to work: same build, same byte order, same core commit |
| PS3 to PC | A PC with RetroArch and the **same core** built from **the same commit** as our pin. For lockstep, a RetroArch nightly from after 27 October 2026, or a build of `677d663` | Uncertain. The PS3 is big-endian and a PC is little-endian. Many cores write states in the machine's own byte order, so a PC state may not load on a PS3. No core warns about this |
| PS3 over the internet | A second player as above, port 55435 forwarded or the relay | Same as the rows above, plus relay latency |
| PS3 joins a public lobby room | The room's core and game, at the same version, with matching byte order | Unlikely for most rooms: they run 1.22.2 and buildbot core versions |

**What a PC player needs**, in detail:

1. The same core. Our core commits are pinned in [cores.txt](../../cores.txt). The PC
   player builds that core at that commit, or takes a buildbot nightly from around
   16 December 2026 and hopes it matches. Only the name is checked; a version mismatch is
   only a warning.
2. RetroArch at protocol 8 to use lockstep: a nightly after 27 October 2026. Stable 1.22.2
   can play rollback with a PS3 only if the PS3 host turns off *Netplay Analog Joypads*
   (`netplay_analog_joypads`, default on, `config.def.h:1713`). Otherwise the host refuses
   it (`netplay_frontend.c:1289-1292`).
3. The same game file (same CRC).

**Joining loads the right core.** RetroRSX is static: each core is its own program.
When you join from the lobby with a different core loaded, RetroArch restarts into the right
core and passes `-C <host>` and the game path (`tasks/task_netplay_find_content.c:503-560`;
`frontend/drivers/platform_ps3.c:608-620`). Patch 0002 keeps these arguments
(`patches/retroarch/0002-ps3-psl1ght-content-argv.patch`). The lobby finds your game file
through your playlists, so the seeded system playlists (patch 0013) help. **Unverified**
end to end on a PS3.

## 3. Costs on the PS3

The PS3 has one general-purpose core (the PPU), so the emulator, the save state and any
rollback replay share it. It has 256 MB of main memory.

**CPU, rollback mode:** one full save state every frame, even with no rollback. A late input
also re-runs up to several frames inside one frame. A core that only just reaches full
speed will drop frames. The 10-second frame counts in [cores.md](../cores.md) show the cores
reach their target speed. They do not show the spare time each frame needs for netplay. Only
PCSX-ReARMed has a fast-forward figure (119 FPS), so it has about 2x headroom.

**CPU, lockstep mode:** almost no extra emulation work. The cost is input delay, plus a
stall when the other side is late.

**Memory, rollback mode:** the host holds 124 states plus a compression buffer of 2 states
(`netplay_frontend.c:8115`). Clients hold 62.

| Core | State size | Host memory in rollback | Source |
| --- | --- | --- | --- |
| NES, Game Boy, Atari 2600, SMS/GG, PC Engine and similar | tens of KB (**unverified**) | a few MB | Typical upstream values |
| Snes9x, mGBA, gpSP | about 0.5 MB (**unverified**) | about 60 MB | Typical upstream values |
| Genesis Plus GX | 1,036 KB (`0xfd000`) | about 128 MB, half the PS3's memory | `genesis_plus_gx/core/state.h:42` |
| PCSX-ReARMed | 4.25 MB (`0x440000`) | about 540 MB, does not fit | `pcsx_rearmed/frontend/libretro.c:1276` |

PCSX-ReARMed is marked `deterministic`, and its state is under 32 MB. So RetroArch would
choose rollback and fail to allocate. It needs lockstep switched on, for example in a
per-core override. The same applies to Genesis Plus GX if 128 MB is too much next to
the menu and the game. **Unverified.**

### Which cores qualify

From the `savestate_features` in the core info files we ship (`build/stage/USRDIR/info/`)
and the rules in `core_info.c:1840-1872` and `core_info.c:3104-3125`:

| Group | Cores | Netplay mode at the pin | Fit on a PS3 |
| --- | --- | --- | --- |
| Deterministic, small states | Nestopia, FCEUmm, Gambatte, Gearboy, Beetle PCE Fast, Beetle SuperGrafx, Beetle NeoPop, Beetle WonderSwan, Stella 2014, PicoDrive, Snes9x 2010, Mr.Boom | Rollback | Best candidates. Mr.Boom needs no game file and supports up to 8 players (its README): the ideal first test |
| Deterministic, larger states | Snes9x, mGBA, gpSP, Genesis Plus GX, FinalBurn Neo (CPS and Neo Geo subsets) | Rollback | Test the frame time. Use lockstep if frames drop or memory runs out |
| Deterministic, too large to roll back | PCSX-ReARMed | Rollback (wrongly) | Lockstep only. Needs an override |
| States not marked deterministic | FB Alpha 2012 (all three), MAME 2003-Plus, MAME 2003 Midway, PUAE, VICE x64, blueMSX, Caprice32, Handy, ProSystem, vecx, PrBoom, ECWolf | Lockstep, chosen automatically | May work at low cost. Both sides need protocol 8 |
| No info entry, so treated as deterministic | FreeIntv, Fuse, Beetle VB, NeoCD; Atari800 (`savestate_features = "null"`) | Rollback | **Unverified.** Test before listing |
| No save states | DOSBox-SVN, Cannonball, NXEngine, TyrQuake, vitaQuake 2 | Refused: "core does not support netplay" (`netplay_frontend.c:10630-10640`) | No |

**gpSP link cable.** gpSP can also use the *netpacket* interface (`gpsp/libretro/libretro.c`):
a GBA link cable over the network, for example for Pokémon trading. It sends packets, not
save states, so it costs almost nothing. It may tolerate different core versions
(`netplay_frontend.c:1906-1913`). A low-cost extra. **Unverified.**

## 4. Does it work at the pin on a PS3?

| Piece | Status at the pin | Evidence |
| --- | --- | --- |
| Netplay compiled in | Yes | `Makefile.psl1ght:107` (`HAVE_NETWORKING`); `griffin/griffin.c:1876-1898` |
| Threads for lobby and NAT tasks | Yes | `Makefile.psl1ght:105` (`HAVE_THREADS`) |
| Network start | PS3 path loads the net module and waits up to 5 s for an IP | `libretro-common/net/net_compat.c:490-520` |
| TCP and UDP sockets | PS3 paths for non-blocking, close and select | `libretro-common/net/net_socket.c:191, 221, 233` |
| IPv6 | Off (`HAVE_SOCKET_LEGACY`): IPv4 only | `Makefile.psl1ght:109`; `libretro-common/include/net/net_compat.h:298-300` |
| TCP_NODELAY | **Set since patch 0017.** Before it: PSL1GHT has no `netinet/tcp.h` and defines no `TCP_NODELAY`, so `SET_TCP_NODELAY` does nothing | `netplay_frontend.c:98-107`; `net_compat.h:262-264`; searched the ps3toolchain headers |
| LAN host list | Not built: `HAVE_NETPLAYDISCOVERY` is not set for the PS3 | `Makefile.psl1ght` (absent); `Makefile.common:114-115` |
| UPnP port mapping | Built. Without `HAVE_IFINFO` it finds the local address with a UDP connect | `network/natt.c:36-100`; `tasks/task_netplay_nat_traversal.c:134-158` |
| Lobby and relay | Plain HTTP and TCP; the lobby answers over HTTP today | `file_path_special.h:55`; `netplay_frontend.c:9962, 10128`; checked 18 December 2026 |
| Restart into another core with netplay arguments | Built, and patch 0002 keeps the arguments | `tasks/task_netplay_find_content.c:503-560`; `frontend/drivers/platform_ps3.c:608-620` |

**Unverified on hardware:** everything above. No PS3 netplay reports were found
(web search, 18 December 2026). Specific unknowns:

- Whether the netplay menu works with the PS3 pad and on-screen keyboard (typing an IP).
- Whether TCP without `TCP_NODELAY` adds lag. Nagle's algorithm holds back small packets,
  and netplay sends a small input packet each frame. This may add delay or stutter.
- Whether UPnP multicast and the UDP-connect trick work in PSL1GHT's network stack.
- Whether the restart into another core keeps the connection target.
- Whether any core's state loads across PS3 and PC.
- How much frame time each core has to spare for one save state per frame.

**Known limits:** IPv4 only; no LAN host list; PS3-to-PC desyncs are not detected up front;
the PS3 must have an IP within 5 seconds of starting the network.

## 5. How RetroRSX could use it

| Step | What | Effort | Needs |
| --- | --- | --- | --- |
| 1 | **LAN smoke test.** Host Mr.Boom on the PS3, join from a second PS3 by IP. Then Nestopia or FCEUmm with a free homebrew game. Record logs, lag and desyncs. If there is no second PS3, join from a PC with a RetroArch nightly (after 27 October 2026) and Mr.Boom built from our pin | S | A second PS3, or a PC with a matching RetroArch and core |
| 2 | **Small patch:** define `TCP_NODELAY` (value 1, as in BSD) for PSL1GHT, if step 1 shows lag. Test that lv2 accepts the option | S | Step 1 results |
| 3 | **"Netplay-ready" list.** Run each candidate core in netplay on the PS3 test matrix and note frame drops and memory. Write a *Play together* page for users. Seed `netplay_lockstep = "true"` in the per-core overrides (patch 0008) for PCSX-ReARMed and, if needed, Genesis Plus GX | M | Two consoles for a few hours |
| 4 | **Internet play:** test the relay (no port forwarding) and a direct session with a forwarded port. Check that a PS3 room shows in the lobby | S | A player on another network |
| 5 | **Optional:** enable `HAVE_NETPLAYDISCOVERY` for a LAN host list (`SO_BROADCAST` exists in PSL1GHT's `net/socket.h:55`). Try the gpSP link cable | M | Steps 1 to 3 done |

**Risks:**

- Frame drops in rollback mode on cores with little spare time.
- Running out of memory with large states, possibly a crash at session start.
- PS3-to-PC desync or a failed state load, with no clear error message.
- Lag from Nagle's algorithm until step 2.
- Few players: no PS3 netplay community was found, and lobby rooms are mostly 1.22.2 on PCs.

**What the user needs:** a second PS3 with RetroRSX, or a PC running a RetroArch nightly
from after 27 October 2026 with the matching core commit. Both need the same game file.

## 6. Is it worth it?

Worth a test, not a feature push. Netplay is already in the build, so step 1 costs an
evening and two consoles. Mr.Boom, built in with up to 8 players, is a good first test. If
two PS3s play smoothly, a short user page and a list of tested cores give real value at
little cost. PS3-to-PC and public lobby play are uncertain because of byte order and
version matching. They are not worth engineering time until a simple test shows they work.
