# RetroRSX: notes for agents

RetroRSX is a PS3 release of RetroArch: this repository holds the build scripts, the core patches, the
default settings and the docs. RetroArch with our changes is the `retrorsx` branch of HunterBowTen/RetroArch, pinned
in `versions.env`; to change it, read [Change RetroArch](docs/building.md#change-retroarch).

- Build: `scripts/build.sh` (see `docs/building.md`). Check docs and packages with `scripts/check-docs.py`
  and `scripts/ci/check-packages.py`. After a change to `src/usb-drives/` (NTFS and exFAT drives), run
  `scripts/usb-drives-test.sh`: synthetic drive tests on disk images, in Docker on a Mac. After a change
  to the start-up of the game lists (patches 0013, 0030, 0032) or to the files a scan leaves out of a list
  (RetroArch's `retrorsx/scan_rules.h`), run `scripts/playlists-test.sh`.
  After a change to the import of old saves (RetroArch's `retrorsx/import_saves.c`), run `scripts/import-saves-test.sh`.
  After a change to the reset of the DOS core's old options or to the copy of a core's default controls
  (RetroArch's `retrorsx/dos_options.c`, `retrorsx/default_remap.c`), run `scripts/dos-options-test.sh`.
  After a change to the menu's order of the systems or the names it shows (RetroArch's `retrorsx/system_order.c`), run `scripts/system-order-test.sh`.
  After a change to `src/net-share/` (a PS3 Net Server share), run `scripts/net-share-test.sh`.
  After a change to `src/external-emulators/` (Nintendo 64; GameCube is left for later), run `scripts/external-emulators-test.sh`.
  After a change to the Dreamcast core's flash patches (`patches/cores/NotDC-PS3` 0003 and 0004: region, language and
  TV system for a disc), run `scripts/build.sh dreamcast`, then `scripts/dreamcast-flash-test.sh`: on this computer, no BIOS needed.
  After a change to the PlayStation core's patches for GNU Lightning (`patches/cores/pcsx_rearmed`, the files under
  `deps/lightning`), run `scripts/build.sh psx`, then `scripts/ps1-recompiler-test.sh`: the PowerPC emitter in QEMU, in Docker.
  After a change to the shader sources of the PlayStation core's RSX renderer (`frontend/ps3rsx/shaders` in patch 0020),
  run `scripts/build.sh psx`, then `scripts/ps1-rsx-shaders.sh` (Docker), then build again: the build links the compiled
  programs in `third_party/psxonps3-shaders`.
- **Testing on the PS3 or in RPCS3: read [docs/internal/ps3-testing.md](docs/internal/ps3-testing.md) first.**
  The test PS3 runs a DEX (debug) kernel with webMAN MOD; an agent can start and quit RetroRSX, press buttons,
  move files, read logs, measure FPS and drive the menu over the network with `scripts/ps3-test/ps3.py`.
- The current state and open work: [docs/internal/verification-2026-12-19.md](docs/internal/verification-2026-12-19.md).
- The plan for future releases (PlayStation from PSXonPS3, a faster Nintendo 64 core, Dreamcast, GameCube):
  [docs/internal/plan-future.md](docs/internal/plan-future.md).
- The owner commits, pushes and publishes releases. Leave changes uncommitted and list the files you touched.
