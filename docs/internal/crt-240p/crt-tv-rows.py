#!/usr/bin/env python3
"""crt-tv-rows.py SHOT.png...: does each game line fill exactly two rows, from an even one?

For the CRT TV Picture (patch 0043). Takes whole-screen screenshots of a 480 or 576 row output
(video_gpu_screenshot on) and prints the picture's box and how many even/odd row pairs differ:
the rows the TV's two fields get at the same place. 0 differing pairs is a steady picture."""
import struct
import sys
import zlib


def png_rows(path):
    """Width and rows of an 8-bit RGB or RGBA PNG, as RGB bytes."""
    data = open(path, "rb").read()
    pos, idat = 8, b""
    while pos < len(data):
        size, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + size]
        if kind == b"IHDR":
            w, h, depth, color, _, _, lace = struct.unpack(">IIBBBBB", body)
            if depth != 8 or color not in (2, 6) or lace:
                sys.exit(f"{path}: not a plain 8-bit RGB PNG")
        elif kind == b"IDAT":
            idat += body
        pos += size + 12
    n = 3 if color == 2 else 4
    raw, stride, prev, rows = zlib.decompress(idat), w * n, bytearray(w * n), []
    for y in range(h):
        start = y * (stride + 1)
        kind, row = raw[start], bytearray(raw[start + 1:start + 1 + stride])
        for i in range(stride if kind else 0):
            a = row[i - n] if i >= n else 0
            b, c = prev[i], prev[i - n] if i >= n else 0
            if kind == 1:
                p = a
            elif kind == 2:
                p = b
            elif kind == 3:
                p = (a + b) // 2
            else:
                p = min((a, b, c), key=lambda v: abs(a + b - c - v))
            row[i] = (row[i] + p) & 255
        rows.append(bytes(row) if n == 3 else bytes(v for i, v in enumerate(row) if i % 4 != 3))
        prev = row
    return w, rows


for path in sys.argv[1:]:
    w, rows = png_rows(path)
    h = len(rows)
    lit = [y for y in range(h) if any(rows[y])]
    cols = [x for x in range(w) if any(any(rows[y][x * 3:x * 3 + 3]) for y in lit)]
    box = f"{cols[-1] - cols[0] + 1}x{lit[-1] - lit[0] + 1} at {cols[0]},{lit[0]}" if lit else "black"
    bad = [y for y in range(0, h - 1, 2) if rows[y] != rows[y + 1]]
    print(f"{path.rsplit('/', 1)[-1]}: {w}x{h}, picture {box}, "
          f"{len(bad)} of {h // 2} row pairs differ{f', first at row {bad[0]}' if bad else ''}")
