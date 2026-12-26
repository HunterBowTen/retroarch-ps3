#!/usr/bin/env python3
"""Draws the PS3 controller's button glyphs the menus show for a button: in Ozone's footer
(OK, Back, Search...) and beside the binds in Settings > Input.

    scripts/button-glyphs.py [DEST]        # default: assets/button-glyphs

Writes DEST/ozone/*.png at 46x46 and DEST/xmb/*.png at 256x256, the sizes of the two icon
sets (on the PS3 both menus read the 256x256 set), under the names RetroArch loads (input_BTN-D.png is the bottom face button, Cross).
scripts/xmb-assets.py puts them over the generic icons of retroarch-assets. The glyphs are
white with an alpha channel, as the menus tint their icons with the theme's colour. The
committed PNGs are this script's output: run it again after changing a shape.
Needs only Python's standard library.
"""
import math
import struct
import sys
import zlib
from pathlib import Path

# Shapes are in a unit square, y down. Each returns a signed distance: negative inside.


def seg(ax, ay, bx, by, width):
    def d(x, y):
        px, py, vx, vy = x - ax, y - ay, bx - ax, by - ay
        t = max(0.0, min(1.0, (px * vx + py * vy) / (vx * vx + vy * vy)))
        return math.hypot(px - vx * t, py - vy * t) - width / 2
    return d


def lines(points, width, closed=False):
    pts = points + points[:1] if closed else points
    return union(*(seg(*a, *b, width) for a, b in zip(pts, pts[1:])))


def ring(cx, cy, r, width):
    return lambda x, y: abs(math.hypot(x - cx, y - cy) - r) - width / 2


def box(cx, cy, w, h, radius):
    def d(x, y):
        qx, qy = abs(x - cx) - w / 2 + radius, abs(y - cy) - h / 2 + radius
        return math.hypot(max(qx, 0.0), max(qy, 0.0)) + min(max(qx, qy), 0.0) - radius
    return d


def outline(shape, width):
    return lambda x, y: abs(shape(x, y) + width / 2) - width / 2


def union(*shapes):
    return lambda x, y: min(s(x, y) for s in shapes)


def triangle(a, b, c):
    """A filled triangle with sharp corners (points given clockwise on screen)."""
    def d(x, y):
        worst = -1.0
        for (px, py), (qx, qy) in ((a, b), (b, c), (c, a)):
            ex, ey = qx - px, qy - py
            worst = max(worst, ((x - px) * -ey + (y - py) * ex) / math.hypot(ex, ey) * -1)
        return worst
    return d


DISC = ring(0.5, 0.5, 0.4, 0.055)
INK = 0.085

# Letters and digits for the shoulder buttons, in a box 1 wide and 1 tall.
STROKES = {
    "L": [[(0.1, 0), (0.1, 1), (0.9, 1)]],
    "R": [[(0.1, 1), (0.1, 0), (0.6, 0), (0.85, 0.12), (0.85, 0.4), (0.6, 0.52), (0.1, 0.52)],
          [(0.5, 0.52), (0.9, 1)]],
    "1": [[(0.2, 0.25), (0.55, 0), (0.55, 1)]],
    "2": [[(0.12, 0.22), (0.3, 0.03), (0.68, 0.03), (0.86, 0.22), (0.86, 0.4), (0.12, 1), (0.9, 1)]],
}


def text(word, cx, cy, height, width):
    advance, glyph_w = height * 0.72, height * 0.52
    x0 = cx - (advance * (len(word) - 1) + glyph_w) / 2
    parts = []
    for i, ch in enumerate(word):
        for stroke in STROKES[ch]:
            parts.append(lines([(x0 + i * advance + px * glyph_w, cy - height / 2 + py * height)
                                for px, py in stroke], width))
    return union(*parts)


def shoulder(word):
    return [(union(outline(box(0.5, 0.5, 0.84, 0.58, 0.15), 0.055), text(word, 0.5, 0.5, 0.3, 0.07)), 1.0)]


def dpad(lit):
    arm, reach = 0.24, 0.4
    plus = union(box(0.5, 0.5, arm, reach * 2, 0.04), box(0.5, 0.5, reach * 2, arm, 0.04))
    dx, dy = {"U": (0, -1), "D": (0, 1), "L": (-1, 0), "R": (1, 0)}[lit]
    half = (reach - arm / 2) / 2
    cx, cy = 0.5 + dx * (arm / 2 + half), 0.5 + dy * (arm / 2 + half)
    w, h = (arm, half * 2) if dx == 0 else (half * 2, arm)
    return [(plus, 0.4), (box(cx, cy, w, h, 0.04), 1.0)]


PILL = outline(box(0.5, 0.5, 0.84, 0.48, 0.24), 0.055)

# name: layers of (shape, opacity); a later layer covers an earlier one
GLYPHS = {
    "BTN-D": [(union(DISC, seg(0.36, 0.36, 0.64, 0.64, INK), seg(0.36, 0.64, 0.64, 0.36, INK)), 1.0)],
    "BTN-R": [(union(DISC, ring(0.5, 0.5, 0.185, INK)), 1.0)],
    "BTN-L": [(union(DISC, outline(box(0.5, 0.5, 0.36, 0.36, 0.03), INK)), 1.0)],
    "BTN-U": [(union(DISC, lines([(0.5, 0.3), (0.69, 0.62), (0.31, 0.62)], INK, closed=True)), 1.0)],
    # As on the controller: Select is a small bar, Start a small arrow
    "SELECT": [(union(PILL, box(0.5, 0.5, 0.34, 0.16, 0.03)), 1.0)],
    "START": [(union(PILL, triangle((0.37, 0.37), (0.66, 0.5), (0.37, 0.63))), 1.0)],
    "LB": shoulder("L1"), "RB": shoulder("R1"), "LT": shoulder("L2"), "RT": shoulder("R2"),
    "DPAD-U": dpad("U"), "DPAD-D": dpad("D"), "DPAD-L": dpad("L"), "DPAD-R": dpad("R"),
}


def render(layers, size):
    rows = []
    for py in range(size):
        row = bytearray([0])
        for px in range(size):
            x, y = (px + 0.5) / size, (py + 0.5) / size
            alpha = 0.0
            for shape, opacity in layers:
                cover = max(0.0, min(1.0, 0.5 - shape(x, y) * size))
                alpha = alpha * (1 - cover) + opacity * cover
            row += bytes((255, 255, 255, round(alpha * 255)))
        rows.append(bytes(row))
    return b"".join(rows)


def png(path, size, raw):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


dest = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent / "assets/button-glyphs"
for menu, size in (("ozone", 46), ("xmb", 256)):
    (dest / menu).mkdir(parents=True, exist_ok=True)
    for name, layers in GLYPHS.items():
        png(dest / menu / f"input_{name}.png", size, render(layers, size))
print(f"{len(GLYPHS)} glyphs in {dest}/ozone (46x46) and {dest}/xmb (256x256)")
