#!/usr/bin/env python3
"""Draws RetroRSX's art: the XMB icon and background (assets/ICON0.PNG, assets/PIC1.PNG) and the
menu wallpaper (assets/menu-wallpaper.png).

Pixel art drawn in code, with no libraries: run it again after changing the design.
    python3 scripts/art/make-art.py [output-dir]
"""
import math
import os
import struct
import sys
import zlib

# --- PNG -------------------------------------------------------------------------------------------

def write_png(path, w, h, rgba):
    """rgba: bytearray of w*h*4 bytes."""
    raw = bytearray()
    stride = w * 4
    for y in range(h):
        raw.append(0)
        raw += rgba[y * stride:(y + 1) * stride]

    def chunk(tag, data):
        c = tag + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(chunk(b"IEND", b""))


def hexc(s, a=255):
    s = s.lstrip("#")
    return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16), a)


def mix(c1, c2, t):
    return tuple(round(c1[i] + (c2[i] - c1[i]) * t) for i in range(4))

# --- The logo, on a grid of cells ------------------------------------------------------------------

OUTLINE = hexc("0d0a1f")
BODY_TOP = hexc("9d7bff")
BODY_BOTTOM = hexc("4b2fc4")
BODY_SHINE = hexc("c9b8ff")
DARK = hexc("1c1440")
BUTTONS = [hexc("38e1ff"), hexc("ff5fa2"), hexc("5ee07a"), hexc("ffb238")]
WHITE_TOP = hexc("ffffff")
WHITE_BOTTOM = hexc("cfd6ff")
ORANGE_TOP = hexc("ffc35c")
ORANGE_BOTTOM = hexc("ff6a2b")

FONT = {
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "X": ["10001", "10001", "01010", "00100", "01010", "10001", "10001"],
}


def gamepad(cells, ox, oy):
    """A generic pad, 42x18 cells, top-left at (ox, oy)."""
    w, h = 42, 18

    def inside(x, y):
        cx, cy = x + 0.5, y + 0.5
        # The top: a wide rounded bar.
        if 4 <= cx <= 38 and 1 <= cy <= 11:
            r = 4
            nx = min(max(cx, 4 + r), 38 - r)
            ny = min(max(cy, 1 + r), 11 - r)
            if (cx - nx) ** 2 + (cy - ny) ** 2 <= r * r:
                return True
        # The grips.
        for gx in (10, 32):
            if ((cx - gx) / 7.5) ** 2 + ((cy - 10.5) / 7) ** 2 <= 1:
                return True
        return False

    for y in range(h):
        for x in range(w):
            if inside(x, y):
                cells[(ox + x, oy + y)] = mix(BODY_TOP, BODY_BOTTOM, y / (h - 1))
    # A shine along the top edge.
    for x in range(9, 34):
        if (ox + x, oy + 2) in cells and (ox + x, oy + 1) in cells:
            cells[(ox + x, oy + 2)] = BODY_SHINE
    # D-pad.
    for dx, dy in [(0, -3), (0, -2), (0, -1), (0, 0), (0, 1), (0, 2), (-3, 0), (-2, 0), (-1, 0), (1, 0), (2, 0)]:
        cells[(ox + 10 + dx, oy + 7 + dy)] = DARK
        cells[(ox + 11 + dx, oy + 7 + dy)] = DARK
        cells[(ox + 10 + dx, oy + 8 + dy)] = DARK
        cells[(ox + 11 + dx, oy + 8 + dy)] = DARK
    # Four face buttons in a diamond, 2x2 each.
    for (bx, by), col in zip([(31, 3), (34, 6), (31, 9), (28, 6)], BUTTONS):
        for ex in (0, 1):
            for ey in (0, 1):
                cells[(ox + bx + ex, oy + by + ey)] = col
    # Two small middle buttons.
    for bx in (18, 22):
        cells[(ox + bx, oy + 8)] = DARK
        cells[(ox + bx + 1, oy + 8)] = DARK


def text(cells, ox, oy, s, top, bottom):
    x = ox
    for ch in s:
        rows = FONT[ch]
        for ry, row in enumerate(rows):
            for rx, bit in enumerate(row):
                if bit == "1":
                    cells[(x + rx, oy + ry)] = mix(top, bottom, ry / 6)
        x += 6
    return x


def text_width(s):
    return len(s) * 6 - 1


def logo_cells():
    """The pad over the RETRORSX word. Returns (cells, width, height)."""
    cells = {}
    word_w = text_width("RETRORSX")
    pad_w = 42
    w = max(word_w, pad_w)
    gamepad(cells, (w - pad_w) // 2, 0)
    x = text(cells, (w - word_w) // 2, 20, "RETRO", WHITE_TOP, WHITE_BOTTOM)
    text(cells, x, 20, "RSX", ORANGE_TOP, ORANGE_BOTTOM)
    return cells, w, 27


def outlined(cells):
    """Adds a one-cell outline around the art and a shadow below-right."""
    out = {}
    for (x, y) in cells:
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                out[(x + dx, y + dy)] = OUTLINE
    shadow = {}
    for (x, y) in out:
        for d in (1, 2):
            p = (x + d, y + d)
            if p not in out:
                shadow[p] = (0, 0, 0, 110 if d == 1 else 60)
    final = dict(shadow)
    final.update(out)
    final.update(cells)
    return final


def blit_cells(img, w, h, cells, ox, oy, size):
    for (cx, cy), col in cells.items():
        for py in range(size):
            y = oy + cy * size + py
            if not 0 <= y < h:
                continue
            for px in range(size):
                x = ox + cx * size + px
                if 0 <= x < w:
                    blend(img, w, x, y, col)


def blend(img, w, x, y, col):
    i = (y * w + x) * 4
    a = col[3] / 255
    if a >= 1:
        img[i:i + 4] = bytes(col)
        return
    da = img[i + 3] / 255
    oa = a + da * (1 - a)
    if oa == 0:
        return
    for k in range(3):
        img[i + k] = round((col[k] * a + img[i + k] * da * (1 - a)) / oa)
    img[i + 3] = round(oa * 255)

# --- ICON0: the logo on a transparent background ------------------------------------------------------

def icon0(path):
    w, h = 320, 176
    img = bytearray(w * h * 4)
    cells, cw, ch = logo_cells()
    art = outlined(cells)
    size = 5
    # The outline adds a cell on the left and top, the shadow two on the right and bottom.
    aw, ah = (cw + 3) * size, (ch + 3) * size
    ox = (w - aw) // 2 + size
    oy = (h - ah) // 2 + size
    blit_cells(img, w, h, art, ox, oy, size)
    write_png(path, w, h, img)

# --- PIC1: a synthwave grid, a striped sun and the logo -------------------------------------------------

def pic1(path, logo=True, vx=1380, sun_r=230, horizon=700, grid_alpha=1.0, dim=0):
    """The XMB background. The menu wallpaper is the same scene with no logo, a smaller sun,
    a fainter grid and a darker overall tone (dim, 0-255), so menu text stays readable."""
    w, h = 1920, 1080
    img = bytearray(w * h * 4)
    sky_top, sky_mid, sky_low = hexc("07051a"), hexc("1d0f4a"), hexc("5a1e6e")
    floor_far, floor_near = hexc("1a0b3d"), hexc("06040f")
    grid = hexc("b04dff")
    # vx: the vanishing point, under the logo.

    for y in range(h):
        if y < horizon:
            t = y / horizon
            base = mix(sky_top, sky_mid, t / 0.6) if t < 0.6 else mix(sky_mid, sky_low, (t - 0.6) / 0.4)
        else:
            base = mix(floor_far, floor_near, (y - horizon) / (h - horizon))
        row = bytes(base) * w
        img[y * w * 4:(y + 1) * w * 4] = row

    # Stars.
    seed = 12345
    for _ in range(260):
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        x = seed % w
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        y = seed % (horizon - 120)
        b = 90 + seed % 140
        s = 2 if seed % 7 == 0 else 1
        for dy in range(s * 2):
            for dx in range(s * 2):
                if x + dx < w:
                    blend(img, w, x + dx, y + dy, (255, 255, 255, b))

    # The sun, in 6 px blocks, with stripes widening towards the horizon.
    sun_cy = horizon - 20
    sun_top, sun_bottom = hexc("ffd25c"), hexc("ff3d7f")
    block = 6
    for by in range(sun_cy - sun_r, horizon, block):
        t = (by - (sun_cy - sun_r)) / (horizon - (sun_cy - sun_r))
        # Stripes: gaps in the lower half.
        start = sun_cy - sun_r * 0.35
        if by > start:
            k = (by - start) / (horizon - start)
            period = 30
            gap = int(4 + k * 14)
            if (by - start) % period < gap:
                continue
        col = mix(sun_top, sun_bottom, t)
        for bx in range(vx - sun_r, vx + sun_r, block):
            cx, cy = bx + block / 2 - vx, by + block / 2 - sun_cy
            if cx * cx + cy * cy <= sun_r * sun_r:
                for py in range(block):
                    for px in range(block):
                        blend(img, w, bx + px, by + py, col)

    # A glow along the horizon.
    for y in range(horizon - 30, horizon + 30):
        a = int(90 * (1 - abs(y - horizon) / 30))
        for x in range(w):
            blend(img, w, x, y, (255, 80, 180, a))

    # The floor grid: horizontal lines closer together towards the horizon, vertical lines to the vanishing point.
    for i in range(1, 40):
        y = horizon + int(6 * (1.32 ** i))
        if y >= h:
            break
        if int(6 * (1.32 ** i)) - int(6 * (1.32 ** (i - 1))) < 8:
            continue
        a = int(min(255, 60 + i * 12) * grid_alpha)
        for t in (0, 1, 2):
            if y + t < h:
                for x in range(w):
                    blend(img, w, x, y + t, grid[:3] + (a,))
    for k in range(-30, 31):
        x_bottom = vx + k * 140
        for y in range(horizon, h):
            t = (y - horizon) / (h - horizon)
            x = int(vx + (x_bottom - vx) * t)
            a = int((10 + 210 * t) * grid_alpha)
            for dx in (0, 1, 2):
                if 0 <= x + dx < w:
                    blend(img, w, x + dx, y, grid[:3] + (a,))

    # The logo, centred on the sun.
    if logo:
        cells, cw, ch = logo_cells()
        art = outlined(cells)
        size = 12
        aw = (cw + 3) * size
        ox = vx - aw // 2 + size
        oy = 95
        blit_cells(img, w, h, art, ox, oy, size)

    if dim:
        for y in range(h):
            for x in range(w):
                blend(img, w, x, y, (4, 2, 12, dim))

    # Scanlines over everything.
    for y in range(0, h, 4):
        for x in range(w):
            blend(img, w, x, y, (0, 0, 0, 40))

    # No transparency in a background.
    for i in range(3, len(img), 4):
        img[i] = 255
    write_png(path, w, h, img)


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "..", "assets")
    os.makedirs(out, exist_ok=True)
    icon0(os.path.join(out, "ICON0.PNG"))
    pic1(os.path.join(out, "PIC1.PNG"))
    # The menu's wallpaper (RetroArch's XMB menu): the XMB scene without the logo, quieter.
    pic1(os.path.join(out, "menu-wallpaper.png"), logo=False, vx=1560, sun_r=150, horizon=760,
         grid_alpha=0.45, dim=70)
    print("wrote ICON0.PNG, PIC1.PNG and menu-wallpaper.png in", os.path.abspath(out))
