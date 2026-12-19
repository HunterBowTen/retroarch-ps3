#!/usr/bin/env python3
"""Menu language packs for the Core Downloader's release folder (patch 0025).

    scripts/lang-packs.py targets <RetroArch dir>          prints the make targets, one per language
    scripts/lang-packs.py pack <RetroArch dir> <out dir>   cuts lang-<number>.pack out of each object

The objects (lang-obj/<code>.o, built by Makefile.psl1ght with the build's own flags) hold one
language's ids and strings. A pack is "RLP1", MSG_LAST, the row count and the blob size as 32-bit
big-endian numbers, then the ids and the blob, as RetroRSX reads them (msg_hash.c). The number in
the name is the language's RETRO_LANGUAGE value. Needs ppu-objdump and ppu-objcopy on PATH.
"""
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path


def languages(ra):
    """{RETRO_LANGUAGE number: intl header code}, from RetroArch's own tables."""
    source = (ra / "msg_hash.c").read_text(encoding="utf-8", errors="replace")
    header = dict(re.findall(r"msg_hash_strtab_(\w+) =\s*\{ msg_hash_(\w+)_ids", source))
    numbers = dict(re.findall(r"(RETRO_LANGUAGE_\w+)\s*=\s*(\d+)",
                              (ra / "libretro-common/include/libretro.h").read_text()))
    found = {}
    for cases, table in re.findall(r"((?:case RETRO_LANGUAGE_\w+:\s*)+)return &msg_hash_strtab_(\w+);", source):
        for name in re.findall(r"RETRO_LANGUAGE_\w+", cases):
            found[int(numbers[name])] = header[table]
    if len(found) < 20:
        sys.exit(f"lang-packs: only {len(found)} languages found in msg_hash.c")
    return found


def symbols(obj):
    """{name: (section, offset, size)} of an object's data symbols."""
    out = subprocess.run(["ppu-objdump", "-t", str(obj)], check=True, capture_output=True, text=True).stdout
    table = {}
    for line in out.splitlines():
        m = re.match(r"([0-9a-f]+) .{7} (\S+)\s+([0-9a-f]+) (?:0x\S+ )?(\S+)$", line)
        if m:
            table[m.group(4)] = (m.group(2), int(m.group(1), 16), int(m.group(3), 16))
    return table


def section(obj, name, cache):
    if name not in cache:
        with tempfile.NamedTemporaryFile() as tmp:
            subprocess.run(["ppu-objcopy", "-O", "binary", f"--only-section={name}", str(obj), tmp.name], check=True)
            cache[name] = Path(tmp.name).read_bytes()
    return cache[name]


def cut(obj, code):
    table, cache = symbols(obj), {}

    def data(symbol):
        if symbol not in table:
            sys.exit(f"lang-packs: no {symbol} in {obj}")
        sec, offset, size = table[symbol]
        piece = section(obj, sec, cache)[offset:offset + size]
        if len(piece) != size or size == 0:
            sys.exit(f"lang-packs: {symbol} in {obj} is cut short")
        return piece

    ids, blob = data(f"msg_hash_{code}_ids"), data(f"msg_hash_{code}_blob")
    last = struct.unpack(">I", data("ps3_lang_pack_last"))[0]
    rows = len(ids) // 2
    if blob.count(b"\0") < rows:
        sys.exit(f"lang-packs: {code} has fewer strings than ids")
    return b"RLP1" + struct.pack(">III", last, rows, len(blob)) + ids + blob


def main():
    if len(sys.argv) < 3 or sys.argv[1] not in ("targets", "pack"):
        sys.exit(__doc__)
    ra = Path(sys.argv[2])
    found = languages(ra)
    if sys.argv[1] == "targets":
        print(" ".join(f"lang-obj/{code}.o" for code in sorted(set(found.values()))))
        return
    out = Path(sys.argv[3])
    out.mkdir(parents=True, exist_ok=True)
    total = 0
    for number, code in sorted(found.items()):
        pack = cut(ra / "lang-obj" / f"{code}.o", code)
        (out / f"lang-{number}.pack").write_bytes(pack)
        total += len(pack)
    print(f"language packs: {len(found)} in {out} ({total / 1e6:.1f} MB)", file=sys.stderr)


if __name__ == "__main__":
    main()
