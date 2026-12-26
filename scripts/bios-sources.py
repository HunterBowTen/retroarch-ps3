#!/usr/bin/env python3
"""Write bios-sources.txt: where the BIOS Downloader (patch 0024) gets each file.

For every firmware path in the core info of the cores in cores.txt, looks the file up
in a clone or download of https://github.com/Abdess/retrobios (its
platforms/retroarch.yml for the hashes, its database.json for the path in the
repository) and writes one line: path below system/, path in the repository, size, MD5.

  scripts/bios-sources.py <core-info dir> <retroarch.yml> <database.json>
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADER = """\
# BIOS files the BIOS Downloader offers when missing (patch 0024), from
# https://github.com/Abdess/retrobios. Written by scripts/bios-sources.py: do not edit.
# Tab-separated: path below USRDIR/system, path in the repository, size in bytes, MD5.
"""


# Paths that retrobios lists under another name
ALIASES = {"Machines/COL - ColecoVision/coleco.rom": "coleco.rom"}


def cores():
    for line in (ROOT / "cores.txt").read_text().splitlines():
        fields = line.split()
        if len(fields) > 2 and not line.startswith("#"):
            yield fields[2]


def firmware(info_dir):
    """Firmware paths of the packaged cores, in order, without duplicates."""
    seen = {}
    for core in cores():
        info = info_dir / f"{core}_libretro.info"
        if not info.is_file():
            continue
        for key, value in re.findall(r'^(\w+)\s*=\s*"(.*)"\s*$', info.read_text(errors="replace"), re.M):
            if re.fullmatch(r"firmware\d+_path", key):
                seen.setdefault(value, None)
    return list(seen)


def platform_files(path):
    """destination -> {sha1, md5, size} from retrobios' platforms/retroarch.yml."""
    files, entry = {}, None
    for line in path.read_text().splitlines():
        match = re.match(r"\s+(- )?(\w+): (.*)$", line)
        if not match:
            continue
        dash, key, value = match.groups()
        if dash:
            entry = {}
        if entry is None:
            continue
        entry[key] = value.strip().strip('"')
        if key == "destination":
            files.setdefault(entry["destination"], entry)
    return files


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    info_dir, platform, database = (Path(arg) for arg in sys.argv[1:])
    wanted = platform_files(platform)
    stored = json.loads(database.read_text())["files"]
    lines, missing = [], []
    for dest in firmware(info_dir):
        entry = wanted.get(ALIASES.get(dest, dest))
        source = stored.get(entry.get("sha1", "")) if entry else None
        if not source or "\t" in dest or "\t" in source["path"]:
            missing.append(dest)
            continue
        lines.append(f"{dest}\t{source['path']}\t{source['size']}\t{source['md5']}")
    (ROOT / "bios-sources.txt").write_text(HEADER + "\n".join(lines) + "\n")
    print(f"{len(lines)} files in bios-sources.txt; not in retrobios: {len(missing)}")
    for dest in missing:
        print(f"  {dest}")


if __name__ == "__main__":
    main()
