# System 32 tests on the PS3

Test cases for the `fbneo_segas32` core ([what it is](fbneo-system32.md)). S32-01 and S32-02 have passed; no game has run yet. Read
[the testing guide](ps3-testing.md) first: check `ps3.py status`, take the lock, back up `retroarch.cfg`.

## Games

A search on 24 December 2026 found no System 32 game or test program that is free to share: no homebrew, and
nothing released by Sega. Only S32-01 and S32-02 run without a game. The others need the owner's own ROM sets, in
`ROMS/segas32/` on the drive with the games. Don't put them in `ROMS/arcade`: that folder belongs to MAME
2003-Plus, whose sets differ.

Names and contents must be FinalBurn Neo's. Check them on the Mac before copying:

```sh
python3 scripts/ps3-test/segas32-roms.py check ~/segas32/*.zip
```

| Set | Game | Why this one |
| --- | --- | --- |
| `ga2` | Golden Axe: The Revenge of Death Adder | The game people ask for: many sprites, and the V25 protection processor |
| `spidman` | Spider-Man: The Videogame | Sprite zoom |
| `sonic` | SegaSonic The Hedgehog | Scrolling, trackball input |
| `holo` | Holosseum | The smallest of these; sprites only, no tile ROMs |
| `radm` | Rad Mobile | Driving: heavy sprite scaling, analog input |
| `orunners` | OutRunners | Multi 32: a faster processor and two screens. The likely worst case |

## Set up

`segas32.py` does S32-01 to S32-05. On the Mac, with the PS3 off (your sets stay where they are; copies go to
`build/segas32-test`):

```sh
scripts/ps3-test/segas32.py prepare ~/segas32
```

On the PS3, with RetroRSX closed:

```sh
scripts/ps3-test/ps3.py status
scripts/ps3-test/segas32.py install
scripts/ps3-test/ps3.py launch
scripts/ps3-test/segas32.py no-game
scripts/ps3-test/segas32.py start ga2
scripts/ps3-test/segas32.py play ga2 auto
```

- `install` takes the lock, backs up `retroarch.cfg` and copies only this core, its info file and the games. The games go to
  `retrorsx/segas32test` in the user folder on the internal disk, not into the owner's `ROMS`.
- `no-game` is S32-01 and S32-02, `start` S32-03 and S32-04, `play` S32-05. With `play ga2 me` a person plays, which is the
  better measurement: with `auto` nobody steers. Look at the screenshots it takes.
- `segas32.py set swapchain=3` changes this core only, from the next start of a game: see [Speed](#speed).
- For the cases that name `$ROMS`, use the folder with the games: `ROMS=/dev_hdd0/home/00000001/retrorsx/segas32test`.
  `ps3test.sh` adds `segas32/` to it: put the games there by hand for that.

## Cases

| ID | Test | How | Pass |
| --- | --- | --- | --- |
| S32-01 | The core starts, no game | `segas32-roms.py no-game DIR`, copy that `ga2.zip` to the PS3 as `/dev_hdd0/tmp/ga2.zip`, `ps3.py load fbneo_segas32 /dev_hdd0/tmp/ga2.zip`, `ps3.py wait-playing`, `ps3.py shot s32-01` | FinalBurn Neo's screen listing missing ROMs, and `ROM at index` lines in the log; no crash or black screen |
| S32-02 | Back to the menu | After S32-01: `ps3.py cmd CLOSE_CONTENT`, then start another core. Mr.Boom needs no game file | The menu answers and the other game plays |
| S32-03 | `ga2` starts | `MATRIX=scripts/ps3-test/matrix-segas32.tsv scripts/ps3-test/ps3test.sh s32-ga2` | `PLAYING`, picture right, no `error` in the log |
| S32-04 | Speed, attract mode | The FPS in S32-03's row, then `ps3.py fps 10` three times, a minute apart | See Speed below |
| S32-05 | Speed, in play | Coin (Select), Start, first stage with several enemies on screen: `ps3.py fps 10` three times | See Speed below. This number decides, not S32-04 |
| S32-06 | Headroom | `scripts/ps3-test/ffspeed.sh fbneo_segas32 $ROMS/segas32/ga2.zip 60` | Records the most it can do, in % of full speed |
| S32-07 | Sound | Listen for 2 minutes in play (a person) | Music and effects at the right pitch, no crackle |
| S32-08 | Controls | Each button, two pads if there are two (a person) | Player 1 and 2 respond, no wrong button |
| S32-09 | Save state | In play: `ps3.py cmd SAVE_STATE`, play on 20 s, `ps3.py cmd LOAD_STATE`, `ps3.py shot s32-09` | The game returns to the saved moment and goes on |
| S32-10 | Stability | 30 minutes of attract mode, then S32-04 again and `CLOSE_CONTENT` | No freeze, the same FPS, the menu opens |
| S32-11 | Other games | S32-03 to S32-05 for `holo`, `spidman`, `sonic`, `radm` | As above, one row each |
| S32-12 | Multi 32 | S32-03 to S32-05 for `orunners` | As above; both screens drawn |
| S32-13 | A second game | Load `radm` straight after `ga2`, without closing | Plays: the first game's memory is given back |

`ps3test.sh` stops at the first game that does not start: restart RetroRSX before the next.

## Speed

Compare with the game's own rate, the `FPS` in the log's `Geometry:` line, not with a fixed 60.

| Result in play (S32-05) | Meaning |
| --- | --- |
| At least 97% | Full speed ("Near target" in [cores.md](../cores.md)): enable the core |
| 80 to 97% | Try the settings below, one at a time |
| Under 80% | Too slow. Try the settings once; if they don't fix it, keep the core off and record the FPS |

Settings to try, measuring each, in this order (`segas32.py set ...`, then `start` and `play` again): `swapchain=3` (three
picture buffers), `fm=disabled`, `samplerate=44100`, `clock=90%`, and last `frameskip=Auto`. Each `set` replaces the one
before; name several to combine them, none for the defaults. FPS counts emulated frames, so with frameskip 60 FPS no longer means a smooth picture:
write down which was used.

## Results

| Date | ID | Set | FPS / target | Fast-forward | Settings | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| 24 Dec 2026 | S32-01 | none | — | — | defaults | Passed on the PS3 and in RPCS3: the missing files screen, 19 `ROM at index` lines. Any button on that screen closes the core: FinalBurn Neo does that on purpose |
| 24 Dec 2026 | S32-02 | none | — | — | defaults | Passed on the PS3 and in RPCS3: back to the menu, then Mr.Boom plays |

## Clean up

`ps3.py quit`, wait 10 seconds, `segas32.py clean`: it deletes what `install` copied, puts `retroarch.cfg` back and releases the lock. If the core stays off, delete its
SELF and info file too: the launcher picks up leftover cores (`clean` does).
