# Measuring live sound and video

Screenshots and `ps3.py fps` miss what a player hears and sees: gaps in the sound, frames that come late, one
broken picture between two good ones. A debug build of RetroRSX sends what it plays and draws to a computer
on the network, which records and measures it.

```sh
AVTAP=1 scripts/build.sh --retroarch ../RetroArch nes      # packages in build/avtap/, never in dist/
scripts/ps3-test/avtap.py record OUT --secs 60 --live      # --live: hear and see it on the computer
scripts/ps3-test/avtap.py report OUT
```

`OUT` is a folder outside the repository. It gets `capture.rtap` (everything as it came), `report.json`,
`sound.wav`, `video.mp4` (sound and picture together, in the console's own time) and `flagged/` (pictures
that look broken, with the ones before and after).

**Never ship an `AVTAP=1` build:** anyone on the network can listen in. A normal build has none of the code.

## What it measures

| Part | From | Report |
|---|---|---|
| Sound | every block of 256 samples given to the PS3's audio port | gaps (the port got silence because the game was late), possible clicks, clipping, level, late wake-ups of the audio thread |
| Motion | the time of every flip, from the flip interrupt | flips per second, the worst second, how many refreshes each frame stayed, the longest frame, new pictures per second from the core |
| Picture | the finished screen, shrunk by the RSX into main memory just before its flip | black pictures, one-picture flashes, stretches without change, a video to look at |

Sound and motion are complete: every block and flip has a number, so a loss on the network is counted apart
from a fault of the game. The picture is a sample: 256×144, each sixth one by default, about 6 Mbit/s. Pictures go out one
packet each 1.5 ms: the PS3's Wi-Fi dropped half of them, with no error, when four went out together. A few
are still lost on Wi-Fi; the report counts them as incomplete.

- `--every 1 --size 128x96`: each picture, small.
- `--burst 32 --size 320x192`: 32 pictures in a row held in memory and sent afterwards (about 5 s: record 8 s or more). This and `--every 1` are
  the ones that can find one-picture flashes.
- `--size 0x0`: sound and motion only, the least load. Use it for numbers to compare, and pictures to see why.
- A picture's width is a multiple of 32. The memory for pictures (`--pool`, 4 MB) is set by the first recording
  after a start.

## Limits

- It sees what RetroRSX hands to the console, not what leaves the HDMI port. For the TV's side use an HDMI
  capture device on the computer.
- "Possible clicks" is a guess: a sharp drum can count. Listen to `sound.wav` at that time.
- Late frames say the game was late, not why.
- The first second is left out: setting up the picture memory made one frame 57 ms long in RPCS3 (not seen on the PS3).
- RetroRSX and its cores only. The separate Salsa64 app is a program of its own and has no tap.
- The DEX kernel's debug link (DECI3) gives text output, crashes and threads, not sound or picture, and has not
  come up on the test console.

## Checked

- `avtap.py selftest`: a pretend console with known faults (gaps, a click, clipping, lost packets, late frames,
  a flash, a freeze); the report finds each one.
- RPCS3, 25 December 2026, Nestopia: no block or flip lost; the recorded sound equals RPCS3's own output
  (correlation 1.0000 over 5 s); a pause during a recording showed up as sound that stopped.
- The PS3, 25 December 2026, Nestopia with Spacegulls, 1080p with the CRT filter, over Wi-Fi:

  | Recording | Sound | Frames | Lost on the network |
  |---|---|---|---|
  | none | | 60.0 FPS (`ps3.py fps`) | |
  | `--size 0x0`, 40 s | no gaps | 2324 of 2324 on time | nothing |
  | `--burst 32 --size 320x192` | no gaps | all on time | 3 of 32 pictures |
  | live, 256×144 each sixth, 25 s | no gaps | 1418 of 1418 on time | 22 sound blocks of 4500, 6 of 238 pictures |

  The experimental N64 core (built after an `AVTAP=1` build, so `scripts/n64-core.sh` links the tap in), Super Mario 64
  (Europe) from the NTFS drive, intro and play outside the castle, 84 s with pictures: no gaps in the sound, 49.92 of 50
  pictures a second, none longer than 33 ms, no flashes in the pictures sampled. But the screen ran at 59.94 Hz, so each
  fifth picture (20%) stayed two refreshes: an even judder that an FPS count of 50 hides. A 50 Hz output for European
  games, or the American version, would remove it.

  So the tap costs this game nothing that shows. A heavy core has less to spare: measure it there with
  `--size 0x0` first.

In RPCS3 the container has no open UDP port, so record inside it: copy `avtap.py` in, `record --host 127.0.0.1`,
copy the folder out and run `report` on the Mac.

The console's side is `retrorsx/avtap.c` in RetroArch: UDP port 55356, RSX label 197, a sender thread below the
game's priority. The recording computer asks again every second; 5 s without that and it stops.

To put one debug core on the console: back up its SELF (`ps3.py get`), `ps3.py put` the one from
`build/avtap/stage/USRDIR/cores/`, and put the backup or a normal build back afterwards
(`scripts/ps3-test/sync-build.py` copies a whole staged build).
