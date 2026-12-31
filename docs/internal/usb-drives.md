# NTFS and exFAT USB drives (21 December 2026)

RetroRSX reads NTFS and exFAT USB drives by itself, **read-only**: each NTFS partition is mounted as
`/ntfs<port><a-z>:/` and an exFAT drive as `/exfat<port>:/`. User docs:
[NTFS and exFAT drives](../usb-drives.md#ntfs-and-exfat-drives). The approach comes from PKG Manager, which
mounts the same drives read-write with libntfs_ext and FatFs. RetroRSX adds a hook into newlib, because
the core opens the game itself.

**Status:** it builds and links into every core, and passes the [synthetic drive tests](#synthetic-drive-tests)
(`scripts/usb-drives-test.sh`: 33 tests on NTFS, exFAT and FAT32 disk images). **NTFS runs on a PS3** (21 December: four
systems at full speed, started from the lists or by command); **exFAT has not run on one yet** (see [Testing on the PS3](#testing-on-the-ps3)). RPCS3 can't emulate a raw USB
drive, so only a PS3 can test it.

## How it works

| Part | Where | What |
|---|---|---|
| Mounting, hooks, sysFs calls | [`src/usb-drives/usb_drives.c`](../../src/usb-drives/usb_drives.c) | scans ports 0 to 7, mounts, serves newlib's file calls and the VFS's sysFs calls for the drives |
| exFAT | [`usb_exfat.c`](../../src/usb-drives/usb_exfat.c), [`diskio.c`](../../src/usb-drives/diskio.c), [`ffconf.h`](../../src/usb-drives/ffconf.h) | FatFs R0.16, read-only, UTF-8 names, one volume per port |
| NTFS | libntfs_ext (ManaGunZ's copy, pinned in `versions.env`) | `ntfsMount` with `NTFS_READ_ONLY \| NTFS_IGNORE_HIBERFILE`, a 128 KiB cache per volume; its `ps3ntfs_*` calls |
| Build | `build_usb_drives` in `scripts/build.sh` | fetches both libraries and compiles everything into `build/out/usb-drives/libps3usbdrives.a` |
| RetroArch | patch [0030](https://github.com/HunterBowTen/RetroArch/commit/db76dbc86b5a70f6c7dbfb13c81e1cd799b83399) | links the library, scans in `get_env`, unmounts in `deinit` and before every exitspawn, lists the drives in *Load Content*, adds their `ROMS` folders to the system playlists |

- **Scan** (`ps3_usb_drives_scan`): a port with a system `/dev_usbNNN` is FAT32 and left to the system.
  For any other port with a device (`PS3_NTFS_IsInserted`), the scan tries NTFS first: GPT partitions (our
  own parser), or MBR ones through `ntfsFindPartitions`. If the drive has no NTFS partition, it tries FatFs,
  and keeps the drive only if it is exFAT. A port is tried once per plug-in. A drive that is gone is
  unmounted, and files still open on it read as `EIO`. The scan runs at start, again after a failed
  exitspawn, and whenever *Load Content* lists the drives. There is no background thread.
  Between scans, a path on a drive that is not mounted (`/ntfs0…`, `/exfat0…`) makes the library look at
  that one port, so a game list pointing at a drive plugged in after the start works without a scan
  (26 December, checked on the PS3 with an NTFS drive the same day; before that the games were listed but
  would not start until a restart). This is off between
  the unmount and the next scan.
- **A drive pulled out and plugged in again** is still mounted, but as the old device: NTFS answers a `stat`
  from its cache and every read fails. So before a file or a folder is opened, and in every scan, one sector
  is read from the drive (`usb_port_alive`); a failed `stat` does the same. A drive that does not answer is
  unmounted and, if it is plugged in, mounted afresh. Files open across the pull stay dead (`EIO`).
  Checked on the PS3 with an NTFS drive on 26 December.
- **Hooks:** `usb_init` saves PSL1GHT's `__syscalls` table and replaces the file entries. A path under a
  mounted root, or a descriptor or directory the library opened (`0x5A00+` and `0x5B00+`), is served by the
  library; everything else goes to the saved entry, unchanged. Writes, `O_CREAT`/`O_TRUNC`/`O_APPEND`,
  `unlink`, `rename`, `mkdir` and the other changing calls fail with `EROFS`. One recursive lwmutex guards
  the library. Limits: 64 open files and 16 open directories on the drives, 16 volumes.
- **The GameCube player** (`src/gamecube-player`) links the same library and scans by itself: it is no core, so RetroArch's
  scan is not in its process.
- **VFS:** RetroArch's `vfs_implementation.c` calls `sysFsStat`, `sysFsOpendir`, `sysFsReaddir` and
  `sysFsClosedir` directly, which skips newlib. Patch 0030 `#define`s those four to the library's
  `ps3_usb_fs_*`, which pass every other path to the real call. File opens in the VFS already go through
  newlib.

## Decisions

- **Read-only** (the owner's choice, 21 December): emulators crash and are force-quit, and libntfs_ext's NTFS
  writing is experimental. Saves, states and screenshots stay on `/dev_hdd0`.
- **Not libntfs_ext's `NTFS_init_system_io`.** It routes *every* path through its own code, `/dev_hdd0`
  included, caps the whole process at 32 open files, and also catches any path starting with `/ext`.
- **ManaGunZ's copy of libntfs_ext** (not Estwald's or PKG Manager's): it builds with PSL1GHT, it is
  NTFS-only, and it fixes a failed `diropen` freeing the volume (the session of 19 December found this).
- **Build flags:** libntfs_ext is compiled at `-O2`, because GCC 13 crashes at `-Os`
  (`rs6000_savres_routine_name`, as in [toc-limit.md](toc-limit.md)). It also needs `-fgnu89-inline`:
  its `extern __inline__` helpers in `mem_allocate.h` would otherwise be defined in every object.
- **Size:** the library adds at most 0.45 MB of code and data to each core's SELF.

## Limits

- **2 TiB (at 512-byte sectors).** libntfs_ext's `sec_t` is 32-bit (`PS3_NTFS_ReadSectors` passes a
  `uint32_t` start sector to `sys_storage_read`), so nothing past sector 2³² can be reached. This explains
  PKG Manager's unexplained "exFAT over 2 TB is read-only": writes past that point would miss, and so would
  reads. A 4Kn drive (4096-byte sectors) reaches 16 TiB.
  - exFAT: `diskio.c` refuses such sectors, so a file stored past that point reads as an error. The
    rest of the drive works.
  - NTFS: libntfs_ext's `gekko_io.c` casts the 64-bit sector to `sec_t`, so a read past that point
    **wraps around** and returns the wrong data instead of failing. `usb_drives.c` therefore leaves out
    any NTFS partition that ends past sector 2³² (it logs `reaches past 2 TiB`). The owner chose this on
    21 December over showing such drives with a warning. The GPT parser also
    skips partitions that start there.
  - PKG Manager mounts NTFS read-write with the same library, so a write there would land near the start
    of the drive. Worth checking in PKG Manager.
  - Whether lv2's `sys_storage_read` would take a 64-bit sector is not known. If it does, a 64-bit
    `sec_t` in libntfs_ext would lift the limit.
- One file system per drive: NTFS partitions, or else exFAT.
- Labels are shown only in the log, because the drive list shows paths.
- A drive plugged in while RetroRSX runs is mounted when one of its paths is first used (a game from a
  list, *Refresh Playlist*), and appears the next time *Load Content* lists the drives. A drive
  pulled out during a game makes the game's reads fail.

## File dates

libntfs_ext's `st_mtime` is the time as it is on the disk: 100 ns units since 1601, little-endian.
`usb_ntfs_time` turns it into seconds since 1970. Without that, `localtime` counts up to a year in the
billions: 16 seconds on a PS3 for every file DOSBox opens.

## Lists follow a moved drive

A list stores full paths, and a drive's path changes with its port and format (`/dev_usb001` as FAT32,
`/ntfs1a:` as NTFS). Patch 0032 checks every list, history and favorites file at start. When the drive in it
is gone, the path is changed to the drive that has more than half of the list's first 8 games. With no such
drive the file stays as it is. It only runs at start: a drive plugged in later needs a restart.
`scripts/playlists-test.sh` tests it in Docker, on folders named like the PS3's drives.

## Synthetic drive tests

`scripts/usb-drives-test.sh [TEST]` runs the library on disk images instead of USB drives, in about 20
seconds. It runs on Linux directly, and on a Mac in Docker (`tests/usb-drives/Dockerfile`, Ubuntu 24.04 with
ntfs-3g, exfatprogs, dosfstools, fdisk and gdisk). The approach is PKG Manager's, from its "Synthetic drive tests
for PS3 homebrew" write-up, and its stand-ins for the PS3's storage calls are reused.

- **What runs:** `src/usb-drives` and libntfs_ext's and FatFs's sources from `build/src`, as the PS3 build
  compiles them (libntfs_ext with [our patches](../../patches/libntfs_ext/)). Only the PS3 is replaced:
  - [`tests/usb-drives/shim/`](../../tests/usb-drives/shim/) holds stand-ins for PSL1GHT's headers;
  - `lv2_host.c` serves the USB storage system calls from image files;
  - `host_syscalls.c` gives newlib's `__syscalls` table and the sysFs calls to the host, as PSL1GHT gives them
    to lv2.
  
  The tests reach the library the way RetroArch does: through that table, the `ps3_usb_fs_*` calls and the
  drive list.
- **Images** ([`make-images.sh`](../../tests/usb-drives/make-images.sh)), made fresh each run without mounting:
  - NTFS on MBR, GPT (one and two partitions), 4096-byte sectors, hibernated, and one claiming 2³² sectors;
  - exFAT on MBR and with no partition table;
  - FAT32, and a drive with FAT32, NTFS and exFAT side by side;
  - NTFS with entries a listing cannot read: names no path can spell (a slash or a NUL in them, half of a
    surrogate pair) and an entry whose file record is not in use; a name with a colon; unusual names that
    must list. `ntfs-put --raw` makes a name from UTF-16 code units.
  
  The files on them: a name in three scripts, a folder eight levels deep, a folder of 150 files, and a 5 GiB
  sparse NTFS file with data past 4 GiB. Two helpers put the files there:
  - `tools/ntfs-put.c` through ntfs-3g's own library, because `ntfscp` can't make folders;
  - `tools/exfat-put.c` through a writable FatFs build, because no Linux tool writes exFAT without mounting.
- **Who judges:**
  - the tests compare every read with the original;
  - before the tests, `ntfsfix -n`, `ntfsls` and `fsck.exfat -n` check the images with code that shares
    nothing with ours;
  - afterwards, every image must be byte for byte as it was made, and the storage stand-in must count zero
    sectors written.
- **The tests** ([`drive_tests.c`](../../tests/usb-drives/drive_tests.c)):
  - mount names and labels;
  - reading, seeking, `fstat` and folder listings on each file system;
  - reads past 4 GiB;
  - every write call refused with `EROFS` (`EBADF` on an open file);
  - other paths passed to the system untouched;
  - a FAT32 drive the system mounted is never read;
  - a drive pulled out mid-read, then plugged back in;
  - a drive plugged in later, used with no scan in between;
  - a drive pulled out and plugged back in with no scan in between, then opened, listed and scanned;
  - a drive failing mid-read;
  - the 64-file limit;
  - a folder with an entry that cannot be read: the rest is listed, and the log names the entry once;
  - a name with a colon lists and opens;
  - unmounting and scanning again.
- **Shown to catch faults:** each of these was broken on purpose once, and its test failed:
  - the write refusal (with it off, the read-only mount still wrote nothing);
  - the GPT parser;
  - the two libntfs_ext patches: without them the folders with an unreadable entry did not open, and the
    one with a colon in a name read as empty;
  - the 2 TiB guard. Without it, libntfs_ext **loops forever** mounting the volume that claims 2³² sectors.
    On a PS3 that would freeze RetroRSX at startup, so the guard is needed for more than wrong data. The
    runner gives the tests 5 minutes so that a hang fails the run.
- **On a Mac**, the runner also runs [`mac-exfat/run.sh`](../../tests/usb-drives/mac-exfat/run.sh). It reads an
  exFAT image made by macOS's own code, independent of both FatFs and exfatprogs.
- **Not covered** (needs the PS3):
  - big-endian: the host is little-endian, and libntfs_ext is built without `-DBIGENDIAN` here;
  - real USB reads, and webMAN alongside;
  - the newlib hook inside a running RetroArch and core;
  - the menu.

## Testing on the PS3

Needs a drive in each format. A Mac can make exFAT (Disk Utility) but not NTFS: make that one on Windows,
or with a Linux tool such as `mkntfs`. RPCS3 can't do it.

1. Turn on `log_to_file` and `log_verbosity`. Plug in an NTFS drive (MBR) with `ROMS/nes/`, start
   RetroRSX, and read the log: `[USB] /ntfs0a:/: NTFS "label" on USB 0, read-only.` (the port may differ).
2. The NES list appears in the menu. Load a game from it, and from *Load Content* → `/ntfs0a:/`.
3. A core switch: load a game for another core from the NTFS drive (exitspawn unmounts, and the next
   SELF mounts again and opens the game).
4. A PS1 game over 4 GiB is rare. Instead, check a large `.chd` or `.bin` (hundreds of MB) for loading time
   compared with FAT32, and FPS in a CD game that streams (PCSX-ReARMed).
5. An exFAT drive and a GPT NTFS drive (two partitions: `/ntfs0a:/` and `/ntfs0b:/`).
6. A FAT32 drive plugged in beside them still shows as `/dev_usbNNN` and works as before.
7. Plug a drive in with the menu open, then start a game on it from a game list: it starts (the log says
   `mounted`). Pull it out, plug it in again and start another game: it starts (the log says
   `was pulled out`, then `mounted`). Open *Load Content*: the drive is listed. Pull it out: the log says
   `was pulled out`.
8. Saving a state or SRAM with content on the NTFS drive goes to `/dev_hdd0` (the default folders).
   Nothing changes on the drive: in Windows, it needs no `chkdsk`.
9. Regression: a full `ps3test.sh` round from the FAT32 SSD. Every file call now goes through the hook.
