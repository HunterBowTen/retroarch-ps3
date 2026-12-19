# BIOS Downloader: test note (2026-12-19)

Patch `0024-ps3-bios-downloader.patch`. User-facing text: `docs/bios.md`, "Download missing files from the menu".

## What it does

**Main Menu → Online Updater → Core System Files Downloader** lists every file from `USRDIR/bios-sources.txt`
that is absent from the system directory. The first entry, **Download All Missing Files**, fetches them one
after another; any other entry fetches that one file. The source is
`https://raw.githubusercontent.com/Abdess/retrobios/main/<third column of bios-sources.txt>`.
Nothing is unpacked: arcade BIOS zips stay zips.

## Already checked (RPCS3 only)

- The list showed "Download All Missing Files" plus 88 files on an install with an empty `system/`.
- One file (`scph5501.bin`) arrived with the right MD5 and left the list.
- "Download All Missing Files" fetched the rest in about a minute, including subfolders (`fbneo/`, `neocd/`,
  `fuse/`, `vice/`, `Machines/Shared Roms/`) and names with spaces. All 88 MD5s matched `bios-sources.txt`,
  with no empty or temporary files left.

## Not checked yet

1. **Real PS3**: the list, one file, then all files. The console needs internet access.
   The full package already ships some system files, so the list will be shorter than 88.
2. **Nothing missing**: the list should show "All BIOS files are already installed." (added after the
   first PS3 test, which showed "No Entries to Display"; not built or run yet).
3. **A failed download** (network off, or a file gone from the collection): the menu should stay usable, the
   existing file should stay untouched, and "Download All" should go on to the next file.
4. Leaving the list while "Download All" runs.

## How to verify the files

Compare each file in the system directory with columns 3 (size) and 4 (MD5) of `bios-sources.txt`.
Column 1 is the path below the system directory.

## Known limits

- The address points at the `main` branch, not a pinned commit: a file renamed there fails to download.
- `nes.pal` is not in the collection, so it is not in the list.
- `docs/bios.md` and `changelog/0.1.0.md` state "88 files, 22 MB"; regenerate with `scripts/bios-sources.py`
  and update both when `cores.txt` changes.
