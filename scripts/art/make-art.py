#!/usr/bin/env python3
"""Draws RetroRSX's art: the XMB icon and background (assets/ICON0.PNG, assets/PIC1.PNG) and the
menu wallpaper (assets/menu-wallpaper.png), in the silver and grey of the PS3's own XMB icons.

The logo is RetroArch's invader (media/retroarch-vector_invader-only.svg in RetroArch) over the
RETRORSX word in pixel letters. Drawn in code, with no libraries: run it again after changing the
design.
    python3 scripts/art/make-art.py [output-dir]
"""
import math
import os
import re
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

OUTLINE = hexc("0c0c0e")
SILVER = [(0, hexc("ffffff")), (0.45, hexc("e2e2e4")), (1, hexc("949496"))]
EYE, EYE_SHADE = hexc("2c2c2e"), hexc("494949")
WHITE_TOP = hexc("ffffff")
WHITE_BOTTOM = hexc("d5d5d5")
GREY_TOP = hexc("c8c8c8")
GREY_BOTTOM = hexc("8c8c8c")

# RetroArch's invader, in its SVG's units (a 48x48 box). Its eyes are holes in the path.
INVADER = "M15.2214499,30.6589508l1.8361292-2.0981903-2.6117897-.00597c-1.4364796-.0032806-2.6114798-.0085793-2.6111097-.0117493.0002804-.00317.1577702-.6325893.3497696-1.3986893l.3491001-1.3929195h-5.60711l.9638901-3.8554993.9638901-3.8554993h2.0806599l-.5253801,2.0981903c-.2889605,1.1540108-.5256901,2.1008396-.5260696,2.1040707-.0002804.0032196.7925396.0058899,1.7620497.0058899h1.7627401l.0164003-.0646496c.0090303-.0355606.2452698-.9797401.5249901-2.0981903l.5085897-2.0335407,5.0112696-.0235004-1.0804691-1.32827c-.5942593-.7305498-1.1016502-1.3573599-1.1275406-1.3929195l-.0470695-.0646496h2.0714703l1.22439,1.3987999,1.22439,1.3987999h4.5306797l1.22439-1.3987999,1.22439-1.3987999h2.0714703l-.0470695.0646496c-.0258808.0355597-.5332794.6623697-1.1275406,1.3929195l-1.0804691,1.32827,5.0112686.0235004.5085907,2.0335407c.2797203,1.1184502.5159683,2.0626392.5249901,2.0981903l.0163994.0646496h1.7627411c.9695091,0,1.7624283-.0025196,1.7620506-.0058899-.0002785-.0032196-.2371101-.9500599-.5260696-2.1040707l-.5253792-2.0981903h2.0806618l.9638901,3.8554993.9638901,3.8554993h-5.6071091l.3490982,1.3929195c.1920013.7660999.3493996,1.3955193.3497696,1.3986893.0002785.00317-1.1746292.0084705-2.6111107.0117493l-2.6117802.00597,1.8361301,2.0981903,1.8361397,2.0981903-3.185791-.0028-1.7044106-2.1022892-1.7044201-2.1022892h-8.0401287l-1.7044201,2.1022892-1.7044106,2.1022892-3.1857901.0028,1.8361588-2.0981903ZM19.9799404,21.8959103v-1.7514305h-3.5263691l-.0060806,1.7279205c-.0033398.9503593-.0011196,1.7412205.0051899,1.7574596.0089397.0234108.37533.0282898,1.7692699.0235004l1.7579899-.0060291v-1.751421ZM31.5464401,20.1444798l-3.5146198-.0120602v3.5269699l3.5146198-.0120602v-3.5028496Z"
INVADER_EYES = [(16.45, 20.14, 3.53, 3.52), (28.03, 20.14, 3.52, 3.52)]
# Where the invader sits in the logo's cells: its centre (24, 23.6) and cells per SVG unit.
INVADER_AT = (24.4, 8.4, 0.96)

FONT = {
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "X": ["10001", "10001", "01010", "00100", "01010", "10001", "10001"],
}


def path_polygons(d):
    """Polygons of an SVG path (M, L, H, V, C and Z, absolute or relative), curves flattened."""
    tokens = re.findall(r"[A-Za-z]|-?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?", d)
    polys, poly, i = [], [], 0
    x = y = sx = sy = 0.0
    cmd = None
    while i < len(tokens):
        if tokens[i].isalpha():
            cmd = tokens[i]
            i += 1
            if cmd in "Zz":
                if poly:
                    polys.append(poly)
                poly, x, y = [], sx, sy
                continue
        num = lambda k: float(tokens[i + k])
        rel = cmd.islower()
        c = cmd.upper()
        if c == "M":
            if poly:
                polys.append(poly)
            x, y = (x + num(0), y + num(1)) if rel else (num(0), num(1))
            sx, sy, poly, i = x, y, [(x, y)], i + 2
            cmd = "l" if rel else "L"
        elif c == "L":
            x, y = (x + num(0), y + num(1)) if rel else (num(0), num(1))
            poly.append((x, y))
            i += 2
        elif c == "H":
            x = x + num(0) if rel else num(0)
            poly.append((x, y))
            i += 1
        elif c == "V":
            y = y + num(0) if rel else num(0)
            poly.append((x, y))
            i += 1
        elif c == "C":
            p = [num(k) for k in range(6)]
            if rel:
                p = [p[k] + (x if k % 2 == 0 else y) for k in range(6)]
            for n in range(1, 9):
                t = n / 8
                u = 1 - t
                poly.append((u ** 3 * x + 3 * u * u * t * p[0] + 3 * u * t * t * p[2] + t ** 3 * p[4],
                             u ** 3 * y + 3 * u * u * t * p[1] + 3 * u * t * t * p[3] + t ** 3 * p[5]))
            x, y = p[4], p[5]
            i += 6
        else:
            raise ValueError("path command " + cmd)
    if poly:
        polys.append(poly)
    return polys


def coverage(polys, w, h, scale, ox, oy):
    """Even-odd coverage (0-1) of the polygons scaled and moved to pixels, 4 samples a row."""
    cov = [0.0] * (w * h)
    edges = [[(ox + a[0] * scale, oy + a[1] * scale), (ox + b[0] * scale, oy + b[1] * scale)]
             for p in polys for a, b in zip(p, p[1:] + p[:1])]
    for y in range(h):
        for sub in range(4):
            sy = y + (sub + 0.5) / 4
            xs = sorted(x0 + (sy - y0) * (x1 - x0) / (y1 - y0)
                        for (x0, y0), (x1, y1) in edges if (y0 <= sy) != (y1 <= sy))
            for a, b in zip(xs[0::2], xs[1::2]):
                a, b = max(a, 0), min(b, w)
                for x in range(int(a), min(int(b) + 1, w)):
                    part = min(b, x + 1) - max(a, x)
                    if part > 0:
                        cov[y * w + x] += part / 4
    return cov


def dilate(cov, w, h, r):
    """The coverage grown by r pixels (a square brush), for the outline."""
    tmp = [0.0] * (w * h)
    for y in range(h):
        row = cov[y * w:(y + 1) * w]
        for x in range(w):
            tmp[y * w + x] = max(row[max(0, x - r):x + r + 1])
    out = [0.0] * (w * h)
    for x in range(w):
        col = tmp[x::w]
        for y in range(h):
            out[y * w + x] = max(col[max(0, y - r):y + r + 1])
    return out


def gradient(stops, t):
    for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
        if t <= t1:
            return mix(c0, c1, (t - t0) / (t1 - t0))
    return stops[-1][1]


def invader(img, w, h, logo_x, logo_y, size):
    """RetroArch's invader over the word, in silver with the word's outline and shadow."""
    cx, cy, per_unit = INVADER_AT
    scale = per_unit * size
    # A box around the invader, so the coverage passes stay small.
    bx, by = int(logo_x + cx * size - 24 * scale), int(logo_y + cy * size - 18 * scale)
    bw, bh = int(48 * scale), int(36 * scale)
    ox, oy = logo_x + cx * size - 24 * scale - bx, logo_y + cy * size - 23.6 * scale - by
    body = coverage(path_polygons(INVADER), bw, bh, scale, ox, oy)
    eyes = coverage([[(x, y), (x + ew, y), (x + ew, y + eh), (x, y + eh)] for x, y, ew, eh in INVADER_EYES],
                    bw, bh, scale, ox, oy)
    edge = dilate([max(a, b) for a, b in zip(body, eyes)], bw, bh, max(1, round(0.65 * scale)))
    put = lambda x, y, col, a: (0 <= bx + x < w and 0 <= by + y < h and a > 0
                               and blend(img, w, bx + x, by + y, col[:3] + (round(col[3] * min(a, 1)),)))
    for d, alpha in ((2, 60), (1, 110)):
        for y in range(bh):
            for x in range(bw):
                put(x + d * size, y + d * size, (0, 0, 0, alpha), edge[y * bw + x])
    top, bottom = oy + 14.4 * scale, oy + 32.8 * scale
    for y in range(bh):
        t = min(max((y - top) / (bottom - top), 0), 1)
        silver = gradient(SILVER, t)
        eye_col = EYE_SHADE if y >= oy + 22.55 * scale else EYE
        for x in range(bw):
            k = y * bw + x
            put(x, y, OUTLINE, edge[k])
            put(x, y, eye_col, eyes[k])
            put(x, y, silver, body[k])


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
    """The RETRORSX word, in rows 20-26 of the logo; invader() draws the rest. Returns (cells, width, height)."""
    cells = {}
    w = text_width("RETRORSX")
    x = text(cells, 0, 20, "RETRO", WHITE_TOP, WHITE_BOTTOM)
    text(cells, x, 20, "RSX", GREY_TOP, GREY_BOTTOM)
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
    invader(img, w, h, ox, oy, size)
    write_png(path, w, h, img)

# --- PIC1: a grid, a striped sun and the logo, in greys -------------------------------------------------

def pic1(path, logo=True, vx=1380, sun_r=230, horizon=700, grid_alpha=1.0, dim=0):
    """The XMB background. The menu wallpaper is the same scene with no logo, a smaller sun,
    a fainter grid and a darker overall tone (dim, 0-255), so menu text stays readable."""
    w, h = 1920, 1080
    img = bytearray(w * h * 4)
    sky_top, sky_mid, sky_low = hexc("060607"), hexc("17171a"), hexc("34343a")
    floor_far, floor_near = hexc("141416"), hexc("050506")
    grid = hexc("a0a0a8")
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
    sun_top, sun_bottom = hexc("f4f4f6"), hexc("7c7c84")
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
            blend(img, w, x, y, (210, 210, 220, a))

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
        invader(img, w, h, ox, oy, size)

    if dim:
        for y in range(h):
            for x in range(w):
                blend(img, w, x, y, (4, 4, 5, dim))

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
