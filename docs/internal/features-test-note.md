# New RetroArch features: test note (2026-12-19)

User-facing text: `docs/online.md` (Menu language, Rewind, Run-Ahead, Cloud Sync, Menu sounds).
All of it is off by default. Nothing here has run on a PS3.

## What changed

- `scripts/build.sh`: `RA_FEATURES` gains `-DHAVE_LANGEXTRA -DHAVE_RUNAHEAD -DHAVE_CLOUDSYNC
  -DHAVE_AUDIOMIXER -DHAVE_RVORBIS -DHAVE_RWAV`; `fetch_assets` also fetches `sounds`.
- `scripts/xmb-assets.py`: copies the menu sounds (without `bgm.ogg`) to `USRDIR/assets/sounds`.
- No RetroArch patch. Rewind was already in the build.
- Test helpers: `scripts/ps3-test/rpcs3-rewindtest.sh`, `scripts/ps3-test/webdav-server.py`.

## Size (the RetroArch-only SELF of the portable package)

| Build | SELF | Per core |
|---|---|---|
| Before | 4.08 MB | |
| Run-ahead, cloud sync, mixer, database | 4.49 MB | +0.41 MB |
| The same plus menu languages | 6.67 MB | +2.59 MB |

Every core SELF carries RetroArch, so compiled-in languages would add about 95 MB to the full package
(43 cores) and 2.2 MB to each running core's memory. The owner chose downloadable packs instead (below);
the portable SELF with packs is 4.40 MB.

## Language packs (patch 0025, 19 December)

Only English is compiled in (`-DPS3_LANG_PACKS`). The build writes 36 packs, 6.9 MB together, to
`dist/updater/lang-<RETRO_LANGUAGE number>.pack` (`scripts/lang-packs.py`; Ukrainian is `lang-26.pack`,
0.36 MB); the release workflow uploads them next to the cores. **Settings → User Interface → Language**
fetches the pack from `network_buildbot_url` into `USRDIR/lang/` and switches the menu when it arrives.

RPCS3, FCEUmm build, packs served from the Mac (`core_updater_buildbot_cores_url` pointed at it):

| Case | Result |
| --- | --- |
| Pick Ukrainian, no pack | downloaded, menu in Ukrainian after a few seconds |
| Pick German, then Ukrainian again | German downloaded; Ukrainian switched with no download |
| Server off, pick French | no file, menu stays English, no crash |
| Pack with another `MSG_LAST` in place | ignored; picking the language downloads a fresh one over it |
| Back to English | English |
| Restart with `user_language = 26` and the pack | starts in Ukrainian |

Not tested: a PS3; the real GitHub release URL (redirects, HTTPS); a pack cut off mid-download (the
size check should reject it, and picking the language again replaces it). One test artefact: with
`USRDIR/lang` owned by root in the container (not writable) RPCS3 reported an access violation when the
download started; a writable folder is what a PS3 has. A package update leaves old packs in place: they
load only if `MSG_LAST` still matches.

## RPCS3 results (720p, build of 19 December with all flags)

| Feature | Result |
|---|---|
| Menu language | `user_language = 26`: the whole menu in Ukrainian, Cyrillic drawn by the shipped font |
| Bezels | Snes9x shows the SNES bezel; at 720p with Integer Scale the game fits the window |
| Rewind | FCEUmm: the rewind indicator shows while `REWIND` is held over the network; the game goes on |
| Cloud Sync | WebDAV to `webdav-server.py` on the Mac: 32 files uploaded in 6 s. Download and conflicts not tested |
| Run-Ahead | Nestopia runs with `run_ahead_enabled`; RPCS3 gave 30 FPS with and without, so no effect was measured |
| Menu sounds | Every sound on, menu driven for a minute: stable, no log errors. Not heard (no audio capture) |
| Game database | Works (`Spacegulls` matched by CRC) but left out of the build: see below |

## Game database: why it is left out

`-DHAVE_LIBRETRODB` compiled and scanned. A scan of `ROMS/nes` rewrote the seeded NES playlist: it kept
only the game the database knows, dropped `240p Test Suite.nes`, and cleared `scan_file_exts` and
`scan_db_usage`, which Refresh Playlist relies on. The `.rdb` files for our 35 systems are 55 MB
(Amiga 12, ZX Spectrum 15, PlayStation 8, NES 6). Without them the Scan entries find nothing.

## To test on a PS3

1. Speed of each core with nothing turned on: the SELFs are 2.6 MB larger.
2. Rewind on NES, Game Boy, SNES and Genesis: FPS with it on, and a hotkey that suits a DualShock.
3. Run-Ahead on Nestopia and Gambatte: FPS.
4. Menu sounds: do they play, and does the menu keep 60 FPS.
5. Cloud Sync against a real WebDAV server, both directions.
6. Menu FPS in Ukrainian (longer strings, more glyphs).

## On the PS3, 19 December (FCEUmm + Spacegulls, the language-pack build)

Uploaded over FTP: the launcher, FCEUmm, the NES bezel, the menu sounds. Three runs, each closed with
webMAN's exit without a freeze. Afterwards the previous launcher, FCEUmm, `retroarch.cfg` and
`retroarch-salamander.cfg` were put back and compared; the bezel, sound and `lang/lang-26.pack` files
stayed on the console (unused by the old build).

| Feature | Result |
| --- | --- |
| Language pack | picked Ukrainian in the menu: `lang-26.pack` (355837 bytes) fetched from the Mac, log lines in Ukrainian afterwards, language kept after a restart |
| Bezel on (`input_overlay_enable`) | 60.0 and 59.9 FPS. **Not seen**: RetroArch's screenshot holds the game picture only, so someone has to look at the TV |
| Rewind on | 59.8 FPS playing; 4 s of `REWIND` over the network, no hang, 59.9 FPS after; 20 MB buffer |
| Run-Ahead, 1 frame | 60.0 and 59.9 FPS |
| Menu sounds on | menu driven, stable; not heard |

The launcher starts the menu in the core named in `retroarch-salamander.cfg` (mGBA on this console), so
a test of a new build must first `LOAD_CORE` a core from that build. Not tested on the PS3: heavier cores
with rewind or run-ahead, Cloud Sync, the GitHub release URL for packs.

## Netplay, 19 December (PS3 hosts FCEUmm + Spacegulls, RPCS3 joins)

| Builds | Result |
| --- | --- |
| PS3 on the earlier build, RPCS3 on the language-pack build | joined as player 2, dropped at once, twice, no error line: builds must match |
| The same FCEUmm SELF on both | joined (ping 56 to 65 ms), "Loaded the host's state", still connected after a minute, host at 59.8 to 60.0 FPS |

Not shown: buttons crossing the link (a Start press from the client, who is player 2, did not leave the
title screen, and nothing was pressed on the host). Public room list (**Refresh Netplay Host List**) in
RPCS3: 26 rooms. Not tested: the list on the PS3, joining a public room, a PC, two PS3s. The console's
previous FCEUmm is back and compared.

## Netplay, 21 December (PS3 and RPCS3, both ways)

The same SELFs on both sides (MD5 compared), the same Spacegulls file, the PS3 on Wi-Fi, UPnP off for the test.
Buttons were sent with `SET_INPUT`, and both screens were captured at about the same time.

| Test | Result |
| --- | --- |
| FCEUmm + Spacegulls, PS3 hosts | RPCS3 joined as player 2 (ping about 117 ms). Presses crossed both ways, both birds moved the same on both screens. 59.9 FPS on the PS3 during 30 s of presses from both sides; no resync logged in about 4 minutes |
| FCEUmm + Spacegulls, RPCS3 hosts, PS3 joins | Joined as player 2 (ping about 250 ms, through a TCP relay on the computer, because the container's port isn't published). Presses crossed both ways, 59.9 FPS |
| Mr.Boom, PS3 hosts | Joined (ping about 45 ms), presses crossed both ways, 59.9 FPS. **Then the two games drifted apart** (different names on the join screen). RPCS3 logged "CRCs differ from the host's right after its state was loaded; desync checks are off for this core" |

- **Mr.Boom, not solved:** its saved state doesn't give the same checksum on both sides, though its info file says
  `deterministic`, so RetroArch uses rollback and then can't notice the drift. Next to try:
  `netplay_lockstep = "true"` in its core override, as Genesis Plus GX and PCSX-ReARMed have.
- **Start Core again:** a core without a game file restarts into the menu when it hosts or joins; the session begins after
  **Start Core**. With a game file nothing more is needed.
- A guest must have the game running before **Connect to Netplay Host**, or the menu says "Content must be loaded
  before starting netplay".
- Not tested: two PS3s, the internet, the relay servers, other cores.

## Crossplay PS3 ↔ Mac, 19 December (PS3 hosts FCEUmm + Spacegulls, earlier build on the console)

RetroArch for macOS from libretro's buildbot, with its nightly FCEUmm core; the same ROM file.

| Mac side | Result |
| --- | --- |
| Stable 1.22.2 (November 2025) | refused on both sides: "peer is running an old version of RetroArch" (our pin speaks netplay protocol 8) |
| Nightly of 19 December, first join | joined as player 2 (ping 101 to 116 ms), loaded the host's state, no disconnect logged for about a minute |
| Same, second join | joined with ping 1014 ms, disconnected after the second state load (webMAN pad presses and FTP screenshots were running on the PS3) |
| Same, third join, PS3 left alone | connected, disconnected before joining |

So a current PC nightly can connect, but the session did not stay up in two of three tries, and no
input crossed the link. Not a working feature yet. The PS3 kept 60 FPS; webMAN stopped answering for
about a minute after each quit and came back.

## Quick feature check on the PS3, 19 December (the console's installed build)

`rewind_enable` on in `retroarch.cfg`, each game loaded over the network, 20 s to settle, FPS over 10 s,
then `REWIND` sent twice 3 s apart and FPS again. `retroarch.cfg` and `retroarch-salamander.cfg` put back
and compared afterwards.

| Core, game | FPS, rewind on | After `REWIND` | Resume |
| --- | --- | --- | --- |
| Snes9x, 240p Test Suite | 59.9 | 59.9, 20 MB buffer | loaded at start; `.state.auto` rewritten on Close Content |
| Genesis Plus GX, 240p Test Suite | 59.9 | 59.9 | loaded at start |
| Gambatte, Tobu Tobu Girl | 59.9 | 59.9 | loaded at start |

Systems in the menu: **Playlists** lists 24 systems. The other 11 shipped lists are missing because their
`ROMS` folders (7800, Lynx, 32X, SuperGrafx, Neo Geo CD, Amiga, C64, ZX Spectrum, ...) are empty: patch
0013 seeds a list only for a folder with something in it, as designed. `docs/online.md` now says so.
Not seen: the rewind picture going backwards, the system icons.

## Resume and remaps on the PS3, 19 December (installed build)

`scripts/ps3-test/resume-test.sh` (new): loads each matrix game, checks the log for the auto load, closes
it and checks for the auto save. Every game already had a `.state.auto` from earlier runs, so each first
load tested the auto load.

| Core | Auto load | FPS | Auto save on Close Content |
| --- | --- | --- | --- |
| FCEUmm (by hand) | yes | | yes |
| Snes9x 2010 | yes | 60.1 | yes |
| Gearboy | yes | 59.9 | yes |
| gpSP | yes | 60.0 | yes |
| PicoDrive | yes | 60.0 | yes |
| Beetle PCE Fast | yes | 60.0 | yes |
| Beetle SuperGrafx | yes | 59.8 | yes |
| Beetle NeoPop | yes | 59.8 | yes |
| Beetle WonderSwan | yes | 60.0 | yes |
| Stella 2014 | yes | 60.5 | yes |
| VecX | yes | 50.0 (the Vectrex's rate) | yes |

With Nestopia, Snes9x, Genesis Plus GX and Gambatte that is 15 of the 18 resume cores on the PS3. Not
done: mGBA (state loading hangs, see `verification-2026-12-19.md`), ProSystem and Handy (the console's
`ROMS/atari7800` and `ROMS/atarilynx` are empty).

Button remap, FCEUmm + Spacegulls, driven with `MENU`: Port 1 Button 0 changed from B to A, **Save Game
Remap File** wrote `remaps/FCEUmm/Spacegulls (v1.1).rmp` in the user folder; after Close Content and a
new load the log said "Game-specific remap found" and the menu showed A again. The effect on a button
press was not checked. The test remap file was deleted afterwards (its empty `remaps/FCEUmm/` folder is
left); `retroarch.cfg` and `retroarch-salamander.cfg` were unchanged.
