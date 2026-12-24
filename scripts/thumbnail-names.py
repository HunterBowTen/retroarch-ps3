#!/usr/bin/env python3
"""Writes the libretro-thumbnails name lists that patch 0015 matches box art against.

    scripts/thumbnail-names.py [DEST]     (default: assets/thumbnail-names)

For each console and handheld system of scripts/playlists.py, lists the images in its
libretro-thumbnails repository (a clone without file contents) and writes DEST/<system>.txt:
one line per image name, sorted, a digit of the folders that hold it (1 Named_Snaps,
2 Named_Titles, 4 Named_Boxarts) and then the name without ".png". The build copies each
to thumbnails/<system>/names.txt. Computers and arcade sets are left out: their names
follow other conventions, and the lists would be large (Commodore 64 alone is 55 000 names).
Run it again to pick up new images, and commit the result.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
from playlists import EXTERNAL, PLAYLISTS  # noqa: E402

SKIP = {
    "MAME 2003-Plus", "SNK - Neo Geo", "Capcom - CPS-1 and CPS-2", "Commodore - Amiga",
    "Commodore - 64", "Sinclair - ZX Spectrum", "Amstrad - CPC", "Microsoft - MSX",
    "Atari - 8-bit Family",
}
FOLDERS = {"Named_Snaps": 1, "Named_Titles": 2, "Named_Boxarts": 4}


def names(system, work):
    repo = work / system.replace(" ", "_")
    url = f"https://github.com/libretro-thumbnails/{system.replace(' ', '_')}.git"
    subprocess.run(["git", "clone", "-q", "--depth", "1", "--filter=blob:none", "--no-checkout",
                    url, str(repo)], check=True)
    out = subprocess.run(["git", "-c", "core.quotepath=off", "-C", str(repo), "ls-tree", "-r", "--name-only", "HEAD"],
                         check=True, capture_output=True, text=True).stdout
    found = {}
    for path in out.splitlines():
        folder, _, name = path.partition("/")
        if folder in FOLDERS and name.endswith(".png") and "/" not in name:
            found[name[:-4]] = found.get(name[:-4], 0) | FOLDERS[folder]
    return found


def main():
    dest = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "assets" / "thumbnail-names"
    dest.mkdir(parents=True, exist_ok=True)
    systems = sorted({p[0] for p in PLAYLISTS + EXTERNAL} - SKIP)
    with tempfile.TemporaryDirectory() as tmp:
        for system in systems:
            found = names(system, Path(tmp))
            lines = "".join(f"{bits}{name}\n" for name, bits in sorted(found.items()))
            (dest / f"{system}.txt").write_text(lines, encoding="utf-8")
            print(f"{system}: {len(found)} names")


if __name__ == "__main__":
    main()
