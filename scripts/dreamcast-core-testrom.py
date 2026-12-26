#!/usr/bin/env python3
"""Writes a Dreamcast test program (.elf) of our own: a turning triangle and a moving square, drawn by the
PVR, and a 441 Hz tone from the sound chip. The square's colour is the state of the first controller: cyan at rest, white
with R1 (red = right trigger, green and blue = buttons, a pressed one clears its bit).

dreamcast-core-testrom.py OUT.elf [BIOS.bin]

The program is a loop that carries out lists of memory writes, one list per picture. It uses nothing of the BIOS, but
NotDC wants a dc_boot.bin to be there: with BIOS.bin, an empty 2 MB file is written that is enough for this program
(and for no game).
"""
import math
import struct
import sys

BASE, FRAMES = 0x8C010000, 64


def assemble():
    """SH-4. r4 walks the lists: (address, value) pairs; an address with bit 0 means 'send the store queue at
    value', with bit 1 'copy from the address in value'; address 0 ends a list. After the setup list, one list per vertical blank."""
    code, labels, fixups, pool = [], {}, [], []

    def op(word):
        code.append(word)

    def literal(reg, value):
        fixups.append((len(code), "pool", len(pool)))
        pool.append(value)
        op(0xD000 | reg << 8)

    def branch(base, label):
        fixups.append((len(code), "bra" if base == 0xA000 else "bt", label))
        op(base)

    def mark(label):
        labels[label] = len(code)

    literal(4, "setup")
    literal(5, "frames")
    literal(6, 0xA05F810C)          # SPG_STATUS
    literal(7, 0x2000)              # its vsync bit
    op(0xE300)                      # mov #0,r3: 0 = the setup list runs
    mark("write")
    op(0x6146)                      # mov.l @r4+,r1
    op(0x6246)                      # mov.l @r4+,r2
    op(0x2118)                      # tst r1,r1
    branch(0x8900, "end")           # bt end
    op(0x6013)                      # mov r1,r0
    op(0xC801)                      # tst #1,r0
    branch(0x8B00, "queue")         # bf queue
    op(0xC802)                      # tst #2,r0
    branch(0x8900, "store")         # bt store
    op(0x71FE)                      # add #-2,r1
    op(0x6222)                      # mov.l @r2,r2
    mark("store")
    op(0x2122)                      # mov.l r2,@r1
    branch(0xA000, "write")
    op(0x0009)
    mark("queue")
    op(0x0283)                      # pref @r2
    branch(0xA000, "write")
    op(0x0009)
    mark("end")
    op(0x6042)                      # mov.l @r4,r0: 0 after the last list
    op(0x2008)                      # tst r0,r0
    branch(0x8B00, "wait")
    op(0x6453)                      # mov r5,r4: from the first picture again
    mark("wait")                    # until the blank ends, then until it starts
    op(0x6062)                      # mov.l @r6,r0
    op(0x2078)                      # tst r7,r0
    branch(0x8B00, "wait")          # bf wait
    mark("wait2")
    op(0x6062)
    op(0x2078)
    branch(0x8900, "wait2")
    branch(0xA000, "write")
    op(0x0009)
    if len(code) & 1:
        op(0x0009)
    pool_at = len(code)
    for at, kind, to in fixups:
        if kind == "pool":
            code[at] |= (pool_at * 2 + to * 4 - ((at * 2 + 4) & ~3)) // 4
        elif kind == "bra":
            code[at] |= (labels[to] - at - 2) & 0xFFF
        else:
            code[at] |= (labels[to] - at - 2) & 0xFF
    return code, pool


def bits(f):
    return struct.unpack("<I", struct.pack("<f", f))[0]


PVR = 0xA05F8000
AICA, SOUND_RAM = 0xA0700000, 0xA0800000
MAPLE, MAPLE_ASK, MAPLE_ANSWER = 0xA05F6C00, 0xAC300000, 0xAC300100   # in main memory, not cached
PARAM, FB = 0x000000, 0x200000


def setup():
    regs = {0x08: 0, 0x44: 0x00800005, 0x48: 1, 0x4C: 160, 0x50: FB, 0x54: FB, 0x5C: 1 << 20 | 479 << 10 | 319,
            0x60: FB, 0x64: FB, 0x68: 639 << 16, 0x6C: 479 << 16, 0x74: 0, 0x78: bits(1.0), 0x7C: 0x0027DF77,
            0x80: 7, 0x88: bits(0.0001), 0x98: 0x00800408, 0xCC: 0x02000028, 0xD0: 0x100, 0xD4: 0x007E0345,
            0xD8: 0x020C0359, 0xDC: 0x00280208, 0xE0: 0x03F1933F, 0xE8: 0x00160000, 0xEC: 0xA8, 0xF0: 0x00280028,
            0xF4: 0x400, 0x110: 0x00093F39, 0x118: 0x8040}
    out = [(PVR + k, v) for k, v in regs.items()]
    # Sound: 100 samples of a sine, over and over, on channel 0
    wave = [round(12000 * math.sin(2 * math.pi * i / 100)) & 0xFFFF for i in range(100)]
    out += [(SOUND_RAM + 0x10000 + 2 * i, wave[i] | wave[i + 1] << 16) for i in range(0, 100, 2)]
    out += [(AICA + 0x2800, 0xF)] + [(AICA + a, v) for a, v in (
        (0x04, 0), (0x08, 0), (0x0C, 100), (0x10, 0x1F), (0x14, 0x1F), (0x18, 0), (0x1C, 0), (0x20, 0), (0x24, 0xF00),
        (0x28, 0x24), (0x2C, 0x1FF8), (0x30, 0x1FF8), (0x34, 0x1FF8), (0x38, 0x1FF8), (0x3C, 0x1FF8), (0x40, 0), (0x44, 0),
        (0x00, 0xC201))]                                   # key on, looped, 16 bits, from 0x10000
    # Controller: 'get condition' to port A
    out += [(MAPLE_ASK, 0x80000001), (MAPLE_ASK + 4, MAPLE_ANSWER & 0x1FFFFFFF), (MAPLE_ASK + 8, 0x01002009),
            (MAPLE_ASK + 12, 0x01000000), (MAPLE + 0x80, 0xC3500000), (MAPLE + 0x8C, 0x6155404F), (MAPLE + 0x10, 0),
            (MAPLE + 0x14, 1)]
    out += [(0xFF000038, 0x10), (0xFF00003C, 0x10)]        # QACR: the store queues go to the TA
    return out


def packet(*words):
    words = list(words) + [0] * (8 - len(words))
    return [(0xE0000000 + 4 * i, w) for i, w in enumerate(words)] + [(1, 0xE0000000)]


def strip(points, colour_from=None):
    out = packet(0x80840002, 0xE0000000, 0x20800000, 0)    # opaque, Gouraud, always passes, not culled
    for i, (x, y, z, colour) in enumerate(points):
        vertex = packet(0xF0000000 if i == len(points) - 1 else 0xE0000000, bits(x), bits(y), bits(z), 0, 0, colour)
        if colour_from:
            vertex[6] = (vertex[6][0] | 2, colour_from)
        out += vertex
    return out


def picture(n):
    out = [(PVR + 0x124, 0x100000), (PVR + 0x128, PARAM), (PVR + 0x12C, 0x180000), (PVR + 0x130, 0x0F0000),
           (PVR + 0x13C, 14 << 16 | 19), (PVR + 0x164, 0x100000), (PVR + 0x140, 2), (PVR + 0x144, 0x80000000)]
    back = [(0, 0, 0xFF101830), (640, 0, 0xFF101830), (0, 480, 0xFF305070), (640, 480, 0xFF305070)]
    out += strip([(x, y, 0.01, c) for x, y, c in back])
    turn = 2 * math.pi * n / FRAMES
    corners = [(320 + 180 * math.cos(turn + k * 2 * math.pi / 3), 240 + 180 * math.sin(turn + k * 2 * math.pi / 3)) for k in range(3)]
    out += strip([(x, y, 0.5, c) for (x, y), c in zip(corners, (0xFFFF0000, 0xFF00FF00, 0xFF0000FF))])
    x = 20 + 560 * (0.5 - 0.5 * math.cos(turn))
    out += strip([(x + a, 420 + b, 0.7, 0xFFFFFF00) for a, b in ((0, 0), (40, 0), (0, 40), (40, 40))], MAPLE_ANSWER + 8)
    out += packet(0)                                       # end of the list
    out += [(PVR + 0x20, PARAM), (PVR + 0x2C, 0x1F0000), (PVR + 0x8C, 0x01000000), (PVR + 0x14, 0xFFFFFFFF)]
    return out + [(MAPLE + 0x04, MAPLE_ASK & 0x1FFFFFFF), (MAPLE + 0x18, 1)]   # ask the controller for the next one


def program():
    code, pool = assemble()
    lists_at = BASE + len(code) * 2 + len(pool) * 4
    data, frames_at = b"", 0
    for writes in [setup()] + [picture(n) for n in range(FRAMES)]:
        data += b"".join(struct.pack("<II", a, v) for a, v in writes) + bytes(8)
        frames_at = frames_at or lists_at + len(data)
    where = {"setup": lists_at, "frames": frames_at}
    return b"".join(struct.pack("<H", w) for w in code) + b"".join(struct.pack("<I", where.get(v, v)) for v in pool) + data + bytes(8)


def elf(body):
    names = b"\0.text\0.shstrtab\0"
    off = 0x1000
    sh = off + len(body) + len(names)
    sh += -sh % 4
    head = b"\x7fELF\1\1\1" + bytes(9) + struct.pack("<HHIIIIIHHHHHH", 2, 42, 1, BASE, 52, sh, 9, 52, 32, 1, 40, 3, 2)
    head += struct.pack("<8I", 1, off, BASE, BASE, len(body), len(body), 7, 32)
    out = head.ljust(off, b"\0") + body + names
    out = out.ljust(sh, b"\0") + bytes(40)
    out += struct.pack("<10I", 1, 1, 6, BASE, off, len(body), 0, 0, 32, 0)
    return out + struct.pack("<10I", 7, 3, 0, 0, off + len(body), len(names), 0, 0, 1, 0)


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    with open(sys.argv[1], "wb") as f:
        f.write(elf(program()))
    if len(sys.argv) == 3:
        with open(sys.argv[2], "wb") as f:
            f.write(bytes(2 << 20))
