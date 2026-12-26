#!/usr/bin/env python3
"""Splits the menus' fonts, so that RetroRSX keeps 1 MB of them in memory while a game runs, not 7 MB.

    scripts/menu-fonts.py ASSETS

RetroArch holds every font file it uses whole in memory. Three quarters of a menu font are Chinese characters
and Korean syllables. In ASSETS (a package's USRDIR/assets) the menu fonts are cut down to the rest: Latin, Greek,
Cyrillic, kana, symbols. The two parts go to ASSETS/pkg under the names that RetroArch's gfx/font_driver.c knows; it
reads one the first time a character needs it, or as the menu's font when the user's language is Chinese or Korean:
so each has the Latin characters too.

Glyph numbers stay as they are; a dropped glyph is empty and has no entry in the character map. Tables that
RetroArch's reader (libretro-common/gfx/font/rtt.c) does not use are left out.
"""
import struct
import sys
from pathlib import Path

HAN = [(0x2E80, 0x2FDF), (0x3400, 0x9FFF), (0xF900, 0xFAFF), (0x20000, 0x3FFFF)]
HANGUL = [(0x1100, 0x11FF), (0x3130, 0x318F), (0xA960, 0xA97F), (0xAC00, 0xD7FF)]
MENU = ["ozone/regular.ttf", "ozone/bold.ttf", "xmb/monochrome/font.ttf"]
PARTS = {"chinese-fallback-font.ttf": HANGUL, "korean-fallback-font.ttf": HAN}  # name: what it goes without
TABLES = ("OS/2", "cmap", "cvt ", "fpgm", "glyf", "head", "hhea", "hmtx", "kern", "loca", "maxp", "name", "prep",
          "vhea", "vmtx")


def tables(data):
    found = {}
    for i in range(struct.unpack(">H", data[4:6])[0]):
        tag, _, offset, length = struct.unpack(">4sIII", data[12 + 16 * i:28 + 16 * i])
        found[tag.decode()] = data[offset:offset + length]
    return found


def characters(cmap):
    """The character map as {character: glyph}, from its format 12 table."""
    for i in range(struct.unpack(">H", cmap[2:4])[0]):
        at = struct.unpack(">I", cmap[8 + 8 * i:12 + 8 * i])[0]
        if struct.unpack(">H", cmap[at:at + 2])[0] == 12:
            groups = struct.unpack(">I", cmap[at + 12:at + 16])[0]
            chars = {}
            for start, end, glyph in struct.iter_unpack(">III", cmap[at + 16:at + 16 + 12 * groups]):
                chars.update(zip(range(start, end + 1), range(glyph, glyph + end - start + 1)))
            return chars
    sys.exit("no format 12 character map")


def character_map(chars):
    groups = []
    for char, glyph in sorted(chars.items()):
        if groups and groups[-1][1] + 1 == char and groups[-1][2] + char - groups[-1][0] == glyph:
            groups[-1][1] = char
        else:
            groups.append([char, char, glyph])
    body = b"".join(struct.pack(">III", *g) for g in groups)
    table = struct.pack(">HHIII", 12, 0, 16 + len(body), 0, len(groups)) + body
    return struct.pack(">HH", 0, 1) + struct.pack(">HHI", 3, 10, 12) + table


def components(glyph):
    """The glyphs that a composite glyph is made of."""
    if len(glyph) < 10 or struct.unpack(">h", glyph[:2])[0] >= 0:
        return
    at, more = 10, True
    while more:
        flags, part = struct.unpack(">HH", glyph[at:at + 4])
        yield part
        at += 4 + (4 if flags & 1 else 2) + (2 if flags & 8 else 4 if flags & 0x40 else 8 if flags & 0x80 else 0)
        more = flags & 0x20


def without(data, ranges):
    t = tables(data)
    count = struct.unpack(">H", t["maxp"][4:6])[0]
    long = struct.unpack(">h", t["head"][50:52])[0]
    loca = struct.unpack(f">{count + 1}{'I' if long else 'H'}", t["loca"][:(count + 1) * (4 if long else 2)])
    offsets = [o if long else 2 * o for o in loca]
    chars = {c: g for c, g in characters(t["cmap"]).items() if not any(a <= c <= b for a, b in ranges)}
    keep, todo = {0}, list(chars.values())
    while todo:
        glyph = todo.pop()
        if glyph not in keep:
            keep.add(glyph)
            todo.extend(components(t["glyf"][offsets[glyph]:offsets[glyph + 1]]))
    glyf, new = bytearray(), []
    for glyph in range(count):
        new.append(len(glyf))
        if glyph in keep:
            glyf += t["glyf"][offsets[glyph]:offsets[glyph + 1]]
            glyf += bytes(-len(glyf) % 4)
    new.append(len(glyf))
    t["glyf"], t["loca"] = bytes(glyf), struct.pack(f">{count + 1}I", *new)
    t["head"] = t["head"][:50] + struct.pack(">h", 1) + t["head"][52:]
    t["cmap"] = character_map(chars)
    return build({tag: t[tag] for tag in TABLES if tag in t})


def checksum(data):
    data += bytes(-len(data) % 4)
    return sum(struct.unpack(f">{len(data) // 4}I", data)) & 0xFFFFFFFF


def build(t):
    t["head"] = t["head"][:8] + bytes(4) + t["head"][12:]
    power = len(t).bit_length() - 1
    head = struct.pack(">IHHHH", 0x10000, len(t), 16 << power, power, 16 * len(t) - (16 << power))
    at, body = 12 + 16 * len(t), b""
    for tag, data in sorted(t.items()):
        head += struct.pack(">4sIII", tag.encode(), checksum(data), at + len(body), len(data))
        body += data + bytes(-len(data) % 4)
    font = bytearray(head + body)
    where = at + sum(len(d) + -len(d) % 4 for tag, d in t.items() if tag < "head")
    font[where + 8:where + 12] = struct.pack(">I", (0xB1B0AFBA - checksum(bytes(font))) & 0xFFFFFFFF)
    return bytes(font)


if __name__ == "__main__":
    assets = Path(sys.argv[1])
    if (assets / "pkg" / "chinese-fallback-font.ttf").exists():
        sys.exit("the fonts are split already")
    whole = {name: (assets / name).read_bytes() for name in MENU}
    (assets / "pkg").mkdir(exist_ok=True)
    for name, ranges in PARTS.items():
        (assets / "pkg" / name).write_bytes(without(whole[MENU[0]], ranges))
    for name, data in whole.items():
        (assets / name).write_bytes(without(data, HAN + HANGUL))
    print("fonts:", *(f"{n} {(assets / n).stat().st_size // 1024} KB (was {len(d) // 1024})," for n, d in whole.items()),
          *(f"pkg/{n} {(assets / 'pkg' / n).stat().st_size // 1024} KB" for n in PARTS))
