#!/usr/bin/env python3
"""Writes the files RetroArch's Core Downloader reads from the downloads site.

    scripts/updater-files.py CORES_DIR DEST CORE...

For each CORE, DEST/<core>_libretro_psl1ght.SELF.zip holds CORES_DIR's SELF at the zip's
root: the updater unpacks a zip into the cores folder and keeps the name without ".zip".
DEST/index-extended lists them as the libretro buildbot's .index-extended does, one
"<date> <CRC32 of the SELF> <zip name>" line per core; the updater compares that CRC with
an installed core's to offer updates. The date is SOURCE_DATE_EPOCH's, else today's (UTC).
"""
import os
import sys
import time
import zipfile
import zlib
from pathlib import Path


def main():
    cores_dir, dest = Path(sys.argv[1]), Path(sys.argv[2])
    stamp = float(os.environ.get("SOURCE_DATE_EPOCH", time.time()))
    date = time.strftime("%Y-%m-%d", time.gmtime(stamp))
    dest.mkdir(parents=True, exist_ok=True)
    lines = []
    for core in sorted(set(sys.argv[3:])):
        name = f"{core}_libretro_psl1ght.SELF"
        data = (cores_dir / name).read_bytes()
        with zipfile.ZipFile(dest / f"{name}.zip", "w", zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
            info = zipfile.ZipInfo(name, date_time=time.gmtime(stamp)[:6])
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            archive.writestr(info, data)
        lines.append(f"{date} {zlib.crc32(data):08x} {name}.zip\n")
    (dest / "index-extended").write_text("".join(lines))
    print(f"Core Downloader: {len(lines)} cores in {dest}")


if __name__ == "__main__":
    main()
