# Testing RetroRSX on the PS3 and in RPCS3

Read this before any test on the console or in RPCS3. It lists what an agent can reach on the test PS3,
the tools in `scripts/ps3-test/`, how to run the common checks, and the rules that keep the console and
the owner's settings safe. The approach follows PKG Manager's console tooling, which drives the same PS3.

## The test console

| What | Value |
|---|---|
| Firmware | 4.93 PEX: a DEX (debug) kernel, console type 2, with Cobra 8.5 |
| webMAN MOD | 1.47.50h (NTFS, Full): web server on port 80, anonymous FTP on port 21 |
| Network | Wi-Fi on the LAN. The address is in `PS3_IP` or in `~/.config/ps3-run/hosts` (`PS3_HOST=...`) |
| RetroRSX | title `RRSX00001`, user folder `/dev_hdd0/home/00000001/retrorsx` |
| Games | the SSD at `/dev_usb001/ROMS` (`/dev_usb000` when it is the only drive). On 24 December 2026 it was NTFS: `/ntfs1a:/ROMS` in RetroRSX, `/dev_ntfs0:/ROMS` over FTP. Over FTP webMAN only reads NTFS: uploads and new folders are refused |

The owner turns the console on and off. When it does not answer, say so and test in RPCS3; don't wait.

**One console, several sessions.** Before driving it, check `ps3.py status`: if RetroRSX or a game is
running, someone may be playing, so don't quit it. Then take the lock: `mkdir ~/.config/ps3-run/ps3.lock`
(it fails if another session holds it: read `owner` in it and wait), write who, what and since when into
`ps3.lock/owner`, and `rm -rf` the folder when done, with the console back on the XMB and settings put back.

## What an agent can reach

| Channel | Port | What it gives | Needs |
|---|---|---|---|
| webMAN web commands | HTTP 80 | start and quit titles, a virtual pad, notifications, temperatures, reboot, XMB screenshots | nothing |
| webMAN FTP | 21 | read and write files: settings, logs, saves, screenshots, games, new SELFs | nothing |
| RetroArch network commands | UDP 55355 | status, FPS, menu control with replies, load content, states, screenshots (see Screenshots) | `network_cmd_enable = "true"` (off in a fresh install) |
| RetroArch log file | FTP | `retroarch-log.txt` in the user folder; each start overwrites it | `log_to_file = "true"`, `log_verbosity = "true"` |
| DEX debug agent (DECI3) | TCP 1000 | lv2 TTY: every program's stdout and stderr | a wired debug link, which has never come up on this console (closed) |
| RetroArch UDP logger | UDP 3490 | RetroArch's log, live | a build with `HAVE_LOGGER=1` and the Mac's address (`PC_DEVELOPMENT_IP_ADDRESS` in `Makefile.psl1ght`); not used yet |

### webMAN web commands

| Command | Effect |
|---|---|
| `/play.ps3?RRSX00001` | start RetroRSX. webMAN sometimes ignores it: if nothing starts in 45 s, send it once more |
| `/xmb.ps3$exit` | quit the running title to the XMB. This is how to close RetroRSX: RetroArch's `QUIT` needs to be sent twice (quit confirmation) |
| `/pad.ps3?BUTTON` | a virtual pad: `cross`, `circle`, `square`, `triangle`, `up`, `down`, `left`, `right`, `start`, `select`, `l1`, `r1`, `l3`, `psbtn`, `accept`, `cancel`, `hold`, `off`. It adds a controller of its own, so RetroArch may see it as player 2 (not yet checked in RetroRSX) |
| `/popup.ps3?TEXT` | a notification on the TV, useful to tell the owner a test is running |
| `/xmb.ps3$screenshot` | a 1920×1080 BMP of the screen in `/dev_hdd0/screenshot_*.bmp`. **Works only on the XMB**: with RetroRSX running it answers "ERROR: Not in XMB!" |
| `/cpursx.ps3` | CPU and RSX temperatures, fan |
| `/restart.ps3` | reboot. Only when the console is hung and FTP still answers; it takes up to 4 minutes |

webMAN's FTP takes about two transfers at a time (`421` beyond that), and a dropped transfer holds its place
for a while: move files over one connection. A crash leaves `ps3core-*.log` (the reason) and `ps3core-*.elf`
(300 MB and more) in `/dev_hdd0/packages`, not in `crash_report`; not every hang leaves one.

### RetroArch network commands

Send one command per UDP packet to port 55355; commands that report something reply to the sender.

| Command | Use |
|---|---|
| `GET_STATUS` | `CONTENTLESS`, or `PLAYING core,game,crc` |
| `GET_OPTION frame_count` | two reads 10 s apart give the FPS (`ps3.py fps`) |
| `MENU show` | the menu's current list as text |
| `MENU a N`, `MENU b`, `MENU up`/`down`/`left`/`right`, `MENU select N`, `MENU type TEXT` | drive the menu and get the new list back; `type` submits text in a keyboard prompt |
| `LOAD_CONTENT core_path\|content_path` | start a game with a core: the SELF restarts with the content |
| `LOAD_CORE path`, `START_CORE` | start a core without a game (Mr.Boom, 2048) |
| `CLOSE_CONTENT`, `SAVE_STATE`, `LOAD_STATE`, `MENU_TOGGLE` | as named |
| `NETPLAY_HOST_TOGGLE` | host netplay with the running game |
| `LIST_PLAYLISTS`, `GET_PLAYLIST name` | read the playlists |
| `SCREENSHOT` | a PNG in `screenshots/`: the whole screen with GPU Screenshot on, else the **core's frame** only (see Screenshots) |

Not available at our pin: `GET_LOG` (needs `HAVE_MCP`), and most keys of `GET_CONFIG_PARAM`.

## Tools in this repository

| Tool | What it does |
|---|---|
| `scripts/ps3-test/ps3.py` | the console: `status`, `launch`, `quit`, `cmd`, `menu`, `fps`, `wait-playing`, `load`, `press`, `popup`, `xmb-shot`, `shot`, `get`, `put`, `ls`, `rm`, `log`, `cfg-get`, `cfg-set`. Run it without arguments for help |
| `scripts/ps3-test/avtap.py` | records and measures the live sound, frame times and picture of a debug build: [live sound and video](live-av.md) |
| `scripts/ps3-test/sync-build.py` | installs a staged build (`build/stage`) over FTP: programs and changed files; lists, and with `--prune` deletes, cores and lists the build no longer has |
| `scripts/ps3-test/crashes.py` | lists the debug kernel's crash reports (`ps3core-*.log`), saves them, and names the functions of a backtrace with `--elf` |
| `scripts/ps3-test/n64.py` | the [test of the experimental Nintendo 64 core](n64-core-ps3-test.md): `files`, `install`, `cpu`, `run`, `report`, `stage` and `update` (a whole build over FTP), `clean` |
| `scripts/ps3-test/dreamcast.py` | the same for the [Dreamcast core](dreamcast-core-next.md): `install`, `core`, `opt`, `run`, `report`, `update`, `clean` |
| `scripts/ps3-test/gamecube.py` | the same for the private [GameCube core](gamecube-core-next.md#built-so-far), without `stage` and `update` |
| `scripts/ps3-test/segas32.py` | the [first tests of the Sega System 32 core](fbneo-system32-tests.md): `prepare`, `install`, `no-game`, `start`, `play`, `set`, `clean` |
| `scripts/ps3-test/menu-play.py` | starts a game from its system's list, as a person does: `menu-play.py "Nintendo - Nintendo 64" Styx` |
| `scripts/ps3-test/ps3test.sh` | runs rows of `matrix.tsv` (one game per core) through network commands and records FPS, screenshots and log errors |
| `scripts/ps3-test/ffspeed.sh` | fast-forward speed per core |
| `scripts/ps3-test/resume-test.sh` | Resume per core (rows of `matrix.tsv`): auto load at start, FPS, auto save on Close Content |
| `scripts/ps3-test/rpcs3.sh` | RetroRSX in the RPCS3 container: `install`, `boot`, `core`, `shot`, `keys`, `cmd`, `cfg`, `log`, `ralog`, `audio` (the level of what RPCS3 plays: silence is peak 0), `rec` (video, after `apt-get install ffmpeg` in the container), and `multiman` (a core started the way multiMAN starts one, with the stand-in in `scripts/ps3-test/multiman-stub/`) |
| `scripts/ps3-test/rpcs3-up.sh` | creates and sets up that container if it is missing: firmware from the Mac's RPCS3, settings, pad, the test games |
| `scripts/ps3-test/fetch-test-roms.py` | copies `matrix.tsv`'s games from the PS3's SSD to `~/.cache/retrorsx-test-roms`, for RPCS3 |
| `scripts/ps3-test/rpcs3-matrix.sh` | `matrix.tsv` in RPCS3: plays, FPS, sound level, screenshot, log errors per row |
| `scripts/ps3-test/menu-tour.py` | opens every Settings page two deep over `MENU` commands and flags pages that fail or come up empty; changes nothing |
| `scripts/ps3-test/crt-tv-rows.py` | counts the row pairs that differ between a CRT TV's two fields, in a whole-screen screenshot of a 480 or 576 row output |
| `scripts/ps3-test/dos-keys.py` | types keys in a DOS game through the DOS core's on-screen keyboard (Select) with `SET_INPUT`: `dos-keys.py --fresh n enter` |
| `scripts/ps3-test/net-share-server.sh` | a ps3netsrv in Docker for tests of the [PS3 Net Server share](net-share.md), reachable from the LAN: `start FOLDER`, `stop`, `log`. No password: a test folder only, and stop it afterwards |
| `scripts/ps3-test/fps-trace.py` | FPS of the running game in short windows over minutes; a low window is a moment the game stood still |
| `scripts/ps3-test/ps3-start-time.sh`, `rpcs3-start-time.sh` | seconds from starting RetroRSX to its first answer on the command port, several times |
| `scripts/ps3-test/doc-menu-paths.py` | walks every **A → B → C** menu path in the docs (`--quick` for Quick Menu paths, with a game running) |

Outputs go to `~/.playwright-mcp/output/<topic>-<date>/`, never into the repository.

## Screenshots

| Where | How | Shows |
|---|---|---|
| RPCS3 | `rpcs3.sh shot` (an X screenshot of the window) | everything: menu, CRT filter, overlays |
| PS3, XMB | `ps3.py xmb-shot NAME` | the XMB only |
| PS3, RetroRSX running | `ps3.py shot NAME` (RetroArch `SCREENSHOT`) | with `video_gpu_screenshot = "true"`: the whole 1920×1080 screen, menu, CRT filter and overlays included; without it, the core's raw frame only |

Patch 0022 gives the RSX driver a `read_viewport`: it reads the image last flipped to the screen back from
video memory, the whole screen, not only the game's viewport. A capture right after RetroRSX starts can
read an empty buffer, so `ps3.py shot` decodes each PNG and takes it again (up to 4 times) while it is all
black. The same capture works with no game loaded, so the menu itself can be checked on the console.

## Recipes

**Before anything that changes the console:** back up what you will change (`ps3.py get` into the output
folder), and put it back at the end. Tell the owner what you left changed.

**Turn on remote control for a test:**

```sh
scripts/ps3-test/ps3.py quit          # RetroRSX saves retroarch.cfg when it exits: change it only after
scripts/ps3-test/ps3.py cfg-set network_cmd_enable=true log_to_file=true log_verbosity=true
scripts/ps3-test/ps3.py launch
scripts/ps3-test/ps3.py menu b         # a fresh install shows "download missing files": Cancel closes it
```

Afterwards: `quit`, wait 10 s, then put the backed-up `retroarch.cfg` back.

**FPS of a game:** `ps3.py load snes9x "/dev_usb001/ROMS/snes/Game.sfc"`, `ps3.py wait-playing`, wait
20 s for it to settle, `ps3.py fps`.

**A setting for one core only:** write it into the core override,
`/dev_hdd0/home/00000001/retrorsx/config/<Core name>/<Core name>.cfg` (keep the shipped lines), then load the
game. This is how the CRT filter (`video_rsx_crt` 0, 1, 2) was measured per core.

**Install a new build without a package:** copy the SELFs over FTP to `/dev_hdd0/game/RRSX00001/USRDIR/`
(`EBOOT.BIN`) and `USRDIR/cores/`. Delete SELFs the build no longer has: the launcher picks old ones up.

**Netplay:** the PS3 hosts (`NETPLAY_HOST_TOGGLE` with a game running) and RPCS3 joins through its menu
(`rpcs3.sh cmd "MENU ..."` with `type` for the address), with the same game already running. Press buttons
with `SET_INPUT 1 a 1` and `RELEASE_INPUT 1`: they count as that machine's own player and cross the link.
webMAN's pad is a second controller, which netplay doesn't send. RPCS3's command line refuses extra arguments such
as `-C`, so a join can't be started from there.

**A wider check:** `PS3_IP=... scripts/ps3-test/ps3test.sh` runs the matrix; compare its FPS with
`historical.tsv`.

## The DOS core's pad as a keyboard

RetroRSX ships a remap for the DOS core (`defaults/remaps/DOSBox-SVN/DOSBox-SVN.rmp`): port 1 is "Keyboard +
Mouse" and RetroArch's key mapper turns its buttons into keys. Found on the console on 26 December 2026:

- **`SET_INPUT` does not go through the key mapper.** The mapper reads the real pad; `SET_INPUT` answers the
  core's own pad reads. So `SET_INPUT` drives the on-screen keyboard and the right stick's mouse, and no key.
- **webMAN's virtual pad (`ps3.py press`) is player 2**, and each press lasts long enough for DOS to repeat the
  key four or five times. To test the keys with it, give player 2 the keys in a copy of the remap for the test
  only, and take it out again.
- **Never leave two players with the same key.** The mapper keeps one key state for all players: the idle
  player lets the key go on every poll, the game sees it flicker, and a menu's selection jumps.
- **RetroArch writes the active remap file when content closes** (`remap_save_on_exit`), and on the PS3 that
  can be at the next load. Replace a remap file only with RetroRSX quit.
- With every port a gamepad (RetroArch's default), the core gives DOS two joysticks; a game that looks for
  one may ask to calibrate it at start. The shipped remap makes port 2 a keyboard with no keys.
- A game's own frame rate is not the core's: the core's log line says how fast the emulated PC runs. For a
  game with a benchmark, let it write its result to a file in its folder and fetch that.

## The DOS core in RPCS3

The DOS core (ps3-dosbox) tests its recompiler at start by writing code into the program's text segment. RPCS3
keeps that memory read-only: "Access violation writing location 0x690f80 (read-only memory)", and the emulation
stops. The core leaves `/dev_hdd0/tmp/dosbox-jit-probe-running` behind and would use its interpreter the next
time, but RPCS3 empties `/dev_hdd0/tmp` at each start, so every start fails the same way.

To run it in RPCS3 anyway, with the interpreter: add to the container's `config.yml`

```yaml
VFS:
  Empty /dev_hdd0/tmp/: false
```

and start the core once (it stops), or create the marker file by hand. The next start logs
`[dosbox] recompiler: NOT available: an earlier test ended the app` and the game runs. The recompiler itself can
only be tested on a console. Tried on 26 December 2026; the container's `config.yml` was put back afterwards, so
`rpcs3-matrix.sh dos-dosbox` fails until someone does this again.

On the PS3, `SCREENSHOT` writes no file while a DOS game's picture stands still: the core hands RetroArch no
new frame then. Take it while something moves (`ps3test.sh` reports `shot:none` otherwise).

## Rules

- Never poll webMAN's `/home.ps3mapi` (the process list) while a title is starting: it froze the console
  four times. `GET_STATUS` over UDP is safe.
- Never send webMAN's `/videorec.ps3` (video recording). On the XMB it answered nothing and wrote no file;
  with a game running in RetroRSX it froze the console (ping only, 19 December 2026). For a video, use an
  HDMI capture card, the [live tap](live-av.md) or RPCS3.
- Don't fetch webMAN's `/index.ps3` or `/setup.ps3`: the console stopped answering right after both were
  requested (19 December 2026, cause not confirmed).
- Never write over FTP to a path containing `/res/`.
- webMAN's FTP listing can leave out a file that a download returns. To check for a new file, download it.
  `ps3.py shot` can therefore return the screenshot before the one it just took: look at the clock in the picture, or take two.
- A title started by webMAN gets `argv[0] = /app_home/PS3_GAME/USRDIR/EBOOT.BIN`, not its `/dev_hdd0` path.
- Never type the owner's passwords or account details (RetroAchievements, PSN). The owner logs in.
- Leave the owner's games, saves and settings as they were. Keep backups of anything you replace under the
  output folder, and name what you changed in the report.
- When the console is off or hung, don't power-cycle it by any trick: say so. `/restart.ps3` only for a hang
  with FTP still up.
- Report what was checked on the PS3, what only in RPCS3, and what was not seen (picture, sound).
