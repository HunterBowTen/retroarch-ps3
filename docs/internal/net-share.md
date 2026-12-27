# Games from a PS3 Net Server share (26 December 2026)

RetroRSX reads a ps3netsrv share read-only as `/ps3net:/`. User docs: [Games from a PS3 Net Server](../ps3netsrv.md).
The idea, the protocol packing and the first settings come from a pull request by Olliek5 (see [credits](../credits.md));
the code here is written anew for RetroRSX's layout.

**Status (26 December 2026):** the library passes its tests on a computer, builds for the PS3 and is linked into
every core when the RetroArch being built has `retrorsx/net_share.c`: the pinned RetroArch has it since fork commit
`0405797` (RetroRSX 0.2.60). A test build from the fork's working tree ran in RPCS3 and on the PS3: see
[On the PS3 and in RPCS3](#on-the-ps3-and-in-rpcs3). Cartridge games are fine. Since the library reads ahead on a
thread of its own (the evening of 26 December), the disc game that ran at 42 FPS from the share runs at 60, as from
the USB drive, and goes on after the server was away: see [Reading ahead and a server that goes away](#reading-ahead-and-a-server-that-goes-away).
All console numbers are from Wi-Fi; the console will not be put on a cable, so there is no wired measurement.

## How it works

| Part | Where | What |
|---|---|---|
| Protocol | [`src/net-share/netiso.c`](../../src/net-share/netiso.c) | the six requests used (open, read, stat, open folder, two folder listings), every reply checked, one absolute deadline per exchange |
| Share | [`net_share.c`](../../src/net-share/net_share.c) | one connection; 64 open files and 16 folders of ours over the server's one active file; reconnect and retry once; folder listings kept 30 s; small files read whole at open; short reads through four windows of 256 KiB that a thread fills ahead of the reader; a read waits up to 15 s for a lost server |
| Hook | [`net_hook.c`](../../src/net-share/net_hook.c) | newlib's `__syscalls` table, chained with what was there (the USB drives' hook); writes answer "read-only"; the VFS's folder calls |
| Sockets, locks, thread, clock | [`ns_port.c`](../../src/net-share/ns_port.c) | PS3 and Linux branches |
| PS3 build | `scripts/build-net-share.sh OUT`, called from `scripts/build.sh` | `build/out/net-share/libps3netshare.a` and its header; exported as `PS3_NET_SHARE` for RetroArch's makefile. About 45 KB of code and data; a core's SELF grew by 26 to 27 KB against 0.2.56 (limit: 0.3 MB) |
| PlayStation core | [patch 0004](../../patches/cores/pcsx_rearmed/0004-cdrom-retry-io-error.patch) | a sector of an image under `/ps3net:/` that fails with an I/O error is tried again about seven times a second, instead of the game being told of a disc error; an image anywhere else is read as before the patch |
| RetroArch | uncommitted changes in the fork: `retrorsx/net_share.c`, settings rows, `platform_ps3.c`, the VFS, `retrorsx/playlists.c` | settings, connection test, `/ps3net:/` in the drive list, the scan into "(Network)" lists, closing the connection before a core starts |

What the real server does, found by reading and running it (aldostools' ps3netsrv, pinned in
`tests/net-share/Dockerfile`):

- One connection per client address: a second one from the same PS3 closes the first.
- A failed "open file" closes the connection, so the library asks for the file's state first.
- "Open file" on a folder succeeds on Linux; the library refuses folders itself.
- The short listing request (4,096 entries at most) closes the server's folder handle; the long one needs the
  folder opened again. The library uses both and joins them, since each hides entries the other shows.
- Each reply leaves in two sends without `TCP_NODELAY`. On Linux that costs 41 ms per small exchange. The
  library therefore asks for listing entries 64 at a time and fetches file data in pieces of 64 KiB, whatever
  the size of the read. On the PS3 over Wi-Fi a piece takes 75 to 85 ms.

## A share laid out for webMAN MOD, and the menu's own how-to (27 December)

**Not compiled for the PS3 and not seen on a console or in RPCS3 yet.** Compiled on Linux with the share
turned on (the fork's menu files and `retrorsx/net_share.c`), and the folder and list code is tested there.

**Folders.** webMAN MOD asks a `/net` share for `ROMS/<NAME>` in capitals, with names of its own (`roms_path[]`
in its `include/scan/games_xml.h`; which emulator a name stands for is in its `_Projects_/pkglaunch/main.c`).
The scan now lists the share's `ROMS` once and takes, for each of our lists, every folder there that is the list's
USB folder in any case or one of webMAN's names for it. The table is `retrorsx_net_share_webman[]` in the fork's
`retrorsx/net_share_names.h` (libc only, so it is tested on a computer); the user page shows it. One listing
replaces a `stat` per system; `ports/doom` costs one more listing when the share has a `ports` folder. Nothing
changed at start-up: the scan is still the only caller.

Left out on purpose: `FBA`, `FBNEO`, `FBA2012` (all of FinalBurn's arcade sets, where our list of the folder `cps`
is Capcom's boards only), `PICO` (PicoDrive: Mega Drive, 32X or Pico games), `MAME2000` and `MIDWAY` (other set
versions than MAME 2003-Plus), `CD32`, `ATARI5200`, `DOSBOX` (no list of ours for DOS) and every system we have no
list for.

**Several folders of one system.** RetroArch's scan takes one folder per list, so every folder of the share that
holds a system's games (ours, webMAN MOD's, each spelling, and `PSXISO` for PlayStation) is scanned into a list of
its own that lasts for the scan; see [The share's games in the systems' own lists](#the-shares-games-in-the-systems-own-lists).
Paths are the server's own spelling, from the listing, and `snes/a.sfc` and `SNES/a.sfc` on a server that tells the
cases apart are two games.

**The how-to in the menu.**

| Where | What |
|---|---|
| Load Content | the row `/ps3net:/` is always there, with the sublabel "Games on a computer in your home network (ps3netsrv)" |
| Main menu | the row **PS3 Net Server** after Load Content (and after Load Special, when a core has subsystems), sublabel "Play games from a computer on your home network." It is `PS3NET_LIST`, an action row of `settings_def_netplay_ports.h`; OK pushes the list with its own label, as Load Content does |
| Main Menu → PS3 Net Server (`DISPLAYLIST_PS3NET_LIST`) | five information rows (`retrorsx_net_share_guide()`: four steps and "Home network only: the server has no password"), then Address, Port, Timeout, **Test PS3 Net Server Connection**, **Add Games From the PS3 Net Server**, **Open the Share's Folder** (`PS3NET_BROWSE`: the file browser at `/ps3net:/`, pushed as Load Content's row pushes it) |
| `/ps3net:/` with no address set | two rows of text that point to Main Menu → PS3 Net Server, and the row **PS3 Net Server**, which opens that screen |
| Settings → Network | a first row **How to Use the PS3 Net Server**, the four steps as its sublabel; OK shows the next step as a message |
| The share's settings | new sublabels with example values |
| Connection test | success says what to do next; "does not answer", "no computer named", "not connected" and "no address" each name one fix |

The owner's first console test (27 December) found the how-to inside `/ps3net:/` hard to find, so the steps moved
to the screen of the main menu; Settings → Network keeps its rows, the same settings shown in two places. Not seen
on a console or in RPCS3 yet: the new screen, its row in the main menu, the information rows (shown as System
Information shows its rows) and the browse row.

The rows are plain menu rows on purpose: the menu's dialog boxes are private to `menu_driver.c`, and a new kind of
screen would be plumbing nobody could test this round. No Quick Menu row: it exists only while a game runs.

## The share's games in the systems' own lists

The owner's console test (27 December) of the "(Network)" lists, one per system beside the system's own, ended in a
change of design: no lists of the share. Its games are in the system's ordinary list ("Nintendo - Nintendo 64.lpl"),
their labels marked `[ps3net] `, so one system is one row of the menu.

**The scan** (`retrorsx/net_share.c`). For every list template of `defaults/playlists`, the folders of the share that
hold the system's games are found as before. Each gets a list made from the template with the folder for
`@ROMS@/<folder>`, named "<System> (ps3net scan N).lpl", and RetroArch's own scan (the refresh of a list, a chain of
`task_push_dbscan_chain`) fills it: the same file endings, the same names as for a drive. The lists must be in the
playlist folder (the refresh takes no other), so they can show in the menu while the scan runs; they are deleted
when it ends, and what a scan cut off by a power cut left is deleted when the next one starts.

When the chain ends, each system whose scans all ran with the server there gets its list rewritten by
`retrorsx_net_share_mix()` (`retrorsx/net_share_names.h`, pure text, tested on a computer):

- the list's games that are not on the share (path not below `/ps3net:/`) are copied as they are, in their order;
- its games of the share that no scan found are dropped;
- a game of the share it already had is copied as it is, so a label the user changed and a core chosen for the
  game stay;
- a new one is taken from its scan, its label given the mark and its `db_name` the system's list.

A game is told by its path, letter for letter. A system without a list gets one from its template for the internal
drive's folder (`ps3_playlist_seed_absent()` in `retrorsx/playlists.c`); a system that has games of the share in its
list and no folder on the share any more loses them, but only after a scan that ran to its end. A scan during which
the connection failed leaves its system's list untouched. After a scan that ran to its end the "… (Network…)" lists
of the test builds are deleted.

**What must not lose them.**

| What runs | Why the share's games stay |
|---|---|
| Start of RetroRSX (`ps3_user_playlists_seed`) | it never scans; it looks at paths as text. A list with only the share's games is not empty, so it is not removed. When a drive has the system's games now, the list is made again from the template for that drive, with the share's games carried over, so that Refresh Playlist looks at the drive. `scripts/playlists-test.sh` counts the calls on the share: none |
| Refresh Playlist, a manual scan of the folder, Clean Playlist | all three ask `playlist_content_path_is_valid()` whether a game's file is there; for a path on the share it now says yes without looking (`playlist.c`), so nothing waits for a server and nothing is dropped while it is off |
| A manual scan with Overwrite Playlist on | empties the list, the share's games with it: RetroArch's own meaning of that option, left alone |

**Starting one.** `action_ok_playlist_entry_collection` asks `retrorsx_net_share_can_start()` first: no address, a
server that does not answer or a file that is gone give the share's own message and no start. With the server there
it costs one request.

**Labels.** Lists are sorted by label with `strcasecmp`, so the block of `[ps3net]` games is after the names that
start with a digit or with punctuation below `[`, and before the letters. The menu's search matches a typed text
anywhere in the label, in any case (`compat_strcasestr`), so `ps3net` finds them. Box art goes by the label without
the mark (`retrorsx_net_share_label()` in `gfx_thumbnail.c`); the system is the list's, so the "(Network)" name
handling in the thumbnail code, Ozone and XMB is gone, and so is the network-lists-first order of
`retrorsx/system_order.c`.

Not run on a console or in RPCS3: all of this section. On a computer: the mixing, the start-up rule and the names.

## Reading ahead and a server that goes away

**Why the disc game was slow.** The PlayStation core reads the image with stdio on the game's thread. newlib's
stdio reads in pieces of the block size the share reports, 64 KiB, so every 28 sectors the game waited one
request (75 ms and more on the test Wi-Fi): 60 FPS became 42.

**Windows.** A read of up to 64 KiB is answered from four windows of 256 KiB (1 MiB for all open files
together, allocated at the first such read and freed when the last file closes), each filled in pieces of
64 KiB. A read whose bytes are in a window takes only a second, short lock and copies them: it never waits
for the network or for a thread that does. Longer reads (a core loading a whole file) go to the server
directly, as before.

**The thread.** When a file's short reads follow one another, a thread of the library (`netshr`, 128 KiB of
stack, priority 1000, one step ahead of the main thread) fetches the pieces that follow the last read, up to
512 KiB ahead, one request at a time through the same connection and lock as everything else. It asks for the
piece nearest to a reader first, gives way when another thread waits for the lock, ends two seconds after the
last such read and is started again by the next. A file being read keeps the windows from its position on;
two files read in turn (a data track and a music track) get two windows each. Reads all over a file are not
read ahead of.

**A server that goes away.** A read that needs the server and finds it gone (no answer, refused, connection
closed, no network) waits, asking once a second, for up to 15 s (`NS_PATIENCE`), then fails with `EIO`. From
then on reads of what is not in memory fail at once, and the thread asks the server every two seconds for
what the reader wanted; the first answer ends that state. Only the first wait blocks RetroArch (no menu for
up to 15 s plus one timeout). A file whose size or date differs when the server is back fails for good and
its windows are dropped: old and new bytes are never mixed. Opening a folder, a stat and opening a file do
not wait: they fail after one timeout, as before.

**Why the game stood still for good.** After a failed read PCSX-ReARMed reports a disc error to the game and
pauses its drive; the game tested never asked again. With patch 0004 the core tries the sector again instead,
so RetroArch keeps running and the game goes on when the read works. The patch does this only when the
image's path starts with `/ps3net:/` and the read failed with `EIO` (the rule is one function,
`retrorsx_read_comes_back` in the header the patch adds); on a USB drive or the internal disk a read error is
a disc error at once, as in the unpatched core.

**Other disc cores.** Only the PlayStation core was run from the share and only it has such a patch. Sega CD
and PC Engine CD games were not started from the share. For those cores the 15 s wait is all that stands
between an outage and a failed read, and what each core and its games do after a failed read is not known.

## Tests on a computer

`scripts/net-share-test.sh [TEST-NAME]`: in Docker, with ASAN and UBSAN, against a fake server that can
misbehave ([`tests/net-share/fake_server.py`](../../tests/net-share/fake_server.py)) and the real ps3netsrv
built in the image; `names_test` (23 checks of the folder names against the real server, which on Linux
tells upper from lower case, and of the joining of lists) runs when the RetroArch at hand has
`retrorsx/net_share_names.h`. On 26 December: 32 tests pass twice (the share's hook installed before and after
another hook) and a third time under the thread sanitizer with no report, and 11 disc checks pass. `n64_test`: a Nintendo 64 game read by its core's own lines (`src/n64-core/game_file.h`), whole and in 256 KB pages from a thread, against the real server, with the address and the thread sanitizer.

| Case | Test |
|---|---|
| No contact before first use | `nothing is contacted before the share is used` |
| Two files read in turn | `two files read in turn (ps3netsrv)`, `two files read in turn (fake server)` |
| Stat, list and scan while a file is open | `stat, list and scan while a file is open` |
| A reply that comes after the deadline | `a reply later than the timeout` |
| Server stopped and started; cut off by a second connection | `the server stopped and started mid-file`, `cut off by a second connection from this address` |
| File changed on the server | `a file changed on the server while open` |
| 22 games in a folder; connection cut during a scan | `22 games in subfolders`, `the connection cut in the middle of a scan` (the library's part: the folders that failed are counted as errors) |
| 4,095, 4,096 and 5,000 entries, a broken link | `4,095, 4,096 and 5,000 entries, and a broken link` |
| A 5 GiB file | `a 5 GiB file` |
| Broken and hostile replies | `broken and hostile replies` |
| Ten failed opens | `ten failed opens in a row` |
| Two threads | `two threads reading two files (ps3netsrv)`, `two threads reading two files (fake server)` |
| Reading ahead: sector reads at a game's pace from a server that takes 50 ms a request; a jump; whole 64 KiB pieces | `a disc image read on is read ahead of`: 700 sectors, the reader fetched one piece itself, the longest read under 1 ms |
| Two files read in turn | `two disc images read in turn`: neither reader waits, 1 MiB held |
| Reads all over a file | `reads all over a file` |
| A game beside a scan and a core that loads 3 MiB again and again | `a game beside a scan and a loading core`: all three go on, the game keeps its pace |
| Server away for 2 s with pieces being read ahead | `the server away for two seconds under a game`: no read fails, one stall |
| Server away for longer than a read waits | `the server away for longer than a read waits`: what is in memory reads, one stall of the set time, then errors within a millisecond, then the file reads again 2 s after the server is back with no call from outside |
| File replaced while the server was away | `the file changed while the server was away`: errors, never the new bytes |
| The thread | `the thread that reads ahead starts and ends` |
| Memory | `memory held`: five files read on, four small files and a folder of 5,000 open: 1,456 KiB |
| The PlayStation core's disc code on a `.cue` with one and with three `.bin` | `disc_test`: PCSX-ReARMed's `cdriso.c`, unchanged from the commit in `cores.txt`, reads the same tracks and data from the share as from the local files. Then the server is killed under an open disc: the read of a sector not in memory fails with `EIO`, and the rule of patch 0004 (the patch is applied to a copy of the core's source) says "try again" for the share's path and "disc error" for the local copy, USB, NTFS and internal-disk paths, and for any other error |
| A start with 35 network lists and the server off | in `scripts/playlists-test.sh`: no file call reaches the share and the library never tries to connect; the same start with the list code from before the rule does reach it |

The start-up check runs only when the RetroArch under test has the rule
(`LISTS_C=<fork>/retrorsx/playlists.c scripts/playlists-test.sh`); with the pinned RetroArch it prints `skip`.

## On the PS3 and in RPCS3

A build from the fork's working tree (`scripts/build.sh --retroarch ../RetroArch nes psx`), 26 December 2026.
The PS3 is the test console on **Wi-Fi**; the server ran on a Mac in Docker (`scripts/ps3-test/net-share-server.sh`),
serving a folder of test games. On the console only the NES and PlayStation cores were replaced, and put back.

| Check | RPCS3 | PS3 |
|---|---|---|
| Start-up time: no server set / server on / server off (3 starts each) | 2.0–2.1 s / 1.8–1.9 s / 1.9–2.3 s (`rpcs3-start-time.sh`) | 13.6–13.7 s / 13.5–13.8 s / 13.0–13.9 s, the last with a closed port and with an address nobody has (`ps3-start-time.sh`; webMAN ignored two of twelve starts) |
| Test connection, server on | "connected. Found ROMS and PSXISO." | connected (log) |
| Test connection, server off | at first "the connection was closed": a refused connection came back as connected. Fixed (`getpeername` after the connect); then "nothing listens on this port" | not tried from the menu (the fix was in the build); a server stopped during a game logged "the server does not answer" |
| Browse `/ps3net:/` | folders and files listed; with the server off the folder shows "Directory Not Found" at once, with no message | listed, beside `/ntfs1a:/` of the USB drives' library: both hooks work together with a drive plugged in. A folder of 3,000 files opened in about 2 s |
| NES game from the share | plays, sound present | 60.0 FPS over 60 s, as the same game from the NTFS drive (59.9 and 60.0) |
| PlayStation test disc, `.cue` with one `.bin`, with three, and from `PSXISO` | start, three tracks found | start, 60 FPS |
| A 690 MB PlayStation game with three tracks, five minutes | not run | from the share 41–44 FPS during its opening video and 31–37 in the demo fights after it; from the NTFS drive 60 and 44–53 at the same places |
| Add Games From the PS3 Net Server | 5 lists (one of 3,000 games); a rescan took 3.6 s | the same 5 lists; a rescan took under 26 s |
| Server stopped during a scan | lists kept as they were, a warning per list, menu answers | the same: all five lists kept (3,000 entries still there) |
| Server stopped during a game | the test disc went on (it reads nothing more); loading another game then failed at once | the disc game stood still for about 3 s twice, then ran on without the disc and stayed on one screen, also after the server was back. RetroRSX answered throughout, and loading another game from the share worked |
| Quit, close content, switch core | connection closed on quit (no socket left on the server); core switches reconnect | many core switches between the NES and PlayStation cores, each reconnected |

### Before reading ahead

Cost of reads on the PS3 over Wi-Fi, measured before the library read ahead (logged by the connection test when
the share has a `speed.bin` of 16 MiB or more at its top; that tool is now in test builds only): 16 MiB in 64 KiB reads took 19.1 s (0.88 MB/s); 50 reads of 512 bytes far apart took 3.7 s (73 ms
each, since each fetches a 64 KiB block); 1,000 reads of 2,352 bytes in a row took 2.7 s. A PlayStation game that
streams at double speed reads 150 such sectors a second, which is 0.4 s of waiting per second on this link: that is
the drop from 60 to about 42 FPS. The link has room for the data (353 KB/s of 880); the game waits because reads
happen on its own thread.

### With reading ahead (26 December, evening)

The same console, Wi-Fi link, server and 690 MB game with three tracks; evidence in
`~/.playwright-mcp/output/pr8-ps3net-2026-12-26/phase3/`.

| Check | Before | Now |
|---|---|---|
| The game for five minutes from the share (5 s windows, no input: opening video, then demo fights) | 41–44 FPS in the video, 31–37 in the fights, average 38.8 | 60 in the video, 47–48 in the fights, average 51.9 |
| The same five minutes from the NTFS drive | 60 and 44–53 | 60 and 47–48, average 53.2 |
| 1,000 reads of 2,352 bytes, one every 7 ms (150 a second) | not measured | 6.8 s in all; one read waited (130 ms, the first), no other took 5 ms |
| 1,000 reads of 2,352 bytes without a pause | 2.7 s | 2.1 s |
| 16 MiB in 64 KiB reads | 19.1 s | 19.5 s (the link's speed, 0.86 MB/s) |
| 50 reads of 512 bytes, 256 KiB apart | 3.7 s | 4.2 s (85 ms each: each fetches a piece, as before) |
| Server stopped for 10 s during the game | not tried | the picture stood still for about 7 s, then the game went on at its speed |
| Server stopped for 40 s during the game, core without patch 0004 | (3 s stalls, then one frozen screen for good) | 15 s still, then 60 FPS on an empty screen for good; the library logged "the server answers again", the game never read again |
| The same with patch 0004 | | about 13 s still, then the game ran on what it had in memory; with the server back it read 12.8 MiB in 25 s and showed new scenes |
| Counters at the end of a 9-minute session (log line at close) | | 7,103 short reads from memory, 2,112 pieces read ahead, 92 fetched by the reader itself; 1,024 KiB held |
| Memory held by the library (its own count, in that log line) | by the code: 64 KiB per file | 1,024 KiB with a disc game, 1,058 KiB with a folder list beside it; plus the thread's 128 KiB of stack |
| Start-up time, server on / server stopped (3 starts each) | 13.5–13.8 s / 13.0–13.9 s | 13.1–13.8 s / 13.6–13.9 s |
| NES game from the share, one minute | 60.0 FPS | 60 FPS (59–61 per window after the start) |
| Add Games: 5 lists, one of 3,000 games | under 26 s | 22 s; server stopped during a second scan: all lists kept (3,000 and 3 entries), no `.keep` file left |
| `/ps3net:/` in Load Content with the server stopped | "Directory Not Found" | "PS3 Net Server: <address> does not answer." after 3 s |

In RPCS3 the same build: a PlayStation test disc from the share plays, the thread is created and ends (RPCS3's log
names it), and `/ps3net:/` with no server shows "PS3 Net Server: nothing at 127.0.0.1 on port 38008. Is ps3netsrv
running?", then the folders once the server runs. A picture put in
`thumbnails/Nintendo - Nintendo Entertainment System/Named_Boxarts/` under the game's label shows as the box art
of that game in the "Nintendo Entertainment System (Network)" list (`rpcs3-boxart-network-list.png`). The folder
is the one `thumbnails_directory` names, inside the installed game.

Notes for the next console test:

- `LOAD_CONTENT` splits at spaces: give the share a file name without them.
- RetroRSX starts the core it ran last (`retroarch-salamander.cfg`), so "the menu" may be another core's SELF than
  the one just replaced.
- The log file is written in blocks: a few hundred unknown commands on the command port push it out.
- The console answers on port 38008 itself (webMAN MOD's own server shares its drives): its own address is no
  "nothing listens" test. Neither the Mac with its firewall, the router nor the console on another port refused a
  connection; all three gave "does not answer".

A scan found one bug: a system whose files are not in a folder it shares with another system (Famicom Disk System
in `ROMS/nes`) ended as "failed", and the scan reported a lost connection. Now only the library's error count decides.

Not tested: wired Ethernet (it will not be: the console stays on Wi-Fi); a console without a USB drive plugged
in; webMAN MOD using the same server (the console's webMAN settings were not to be changed); HEN; sound (nobody
listened: the paced read test and the frame rate say the game's thread no longer waits, which is what made sound
break up); the "nothing listens" message on the PS3 (seen in RPCS3 and in the tests; nothing on this network
refuses a connection); name look-up taking longer than the timeout; disc games of other systems, and what their
cores do after a read error; a link slower than 0.9 MB/s; the console's free memory (the numbers are the
library's own count).

## Still to do

1. Commit the fork's changes and pin them; until then `scripts/build.sh` builds the share only with `--retroarch`.
2. The checks listed as not tested above; other disc cores first (Sega CD, PC Engine CD), since only the PlayStation
   core tries again after a read error.
3. Decide whether 15 s is the right wait: RetroArch does not answer during it.
