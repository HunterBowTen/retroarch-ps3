#!/usr/bin/env python3
"""Makes a Nintendo 64 test program of any size for the experimental N64 core (docs/internal/n64-core-memory.md).

n64-core-testrom.py OUT.z64 [--mb 48] [--pal] [--format z64|v64|n64]

It copies the whole cartridge to memory, 64 KB at a time, and checks every word: first from start to end (the cells
on screen turn blue), then in jumps (they turn green), for ever. Each time it also reads one word directly. After a
wrong word every new cell is red. --pal makes it a European, 50 Hz program.
"""
import argparse
import array
import struct
import sys

FIRST, CHUNK, MULTIPLIER = 2 << 20, 64 << 10, 0x9E3779B1
SCREEN, BUFFER = 0xA0100000, 0xA0200000
R = {n: i for i, n in enumerate("zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7".split())}


def assemble(source):
    """The few instructions the program needs. Every branch gets a nop after it."""
    code, labels, fixes = [], {}, []
    itype = {"addiu": 9, "andi": 12, "ori": 13, "lui": 15, "lw": 35, "sw": 43}
    rtype = {"addu": 33, "subu": 35, "sltu": 43}
    for line in source.split("\n"):
        op, *a = line.split("#")[0].replace(",", " ").split() or [""]
        if op.endswith(":"):
            labels[op[:-1]] = len(code)
        elif op == "li":
            v = int(a[1], 0)
            code += [15 << 26 | R[a[0]] << 16 | v >> 16, 13 << 26 | R[a[0]] << 21 | R[a[0]] << 16 | v & 0xFFFF]
        elif op in rtype:
            code.append(R[a[1]] << 21 | R[a[2]] << 16 | R[a[0]] << 11 | rtype[op])
        elif op == "multlo":  # multu, mflo and the two free places the processor asks for
            code += [R[a[1]] << 21 | R[a[2]] << 16 | 25, R[a[0]] << 11 | 18, 0, 0]
        elif op in ("lw", "sw"):
            code.append(itype[op] << 26 | R[a[2]] << 21 | R[a[0]] << 16 | int(a[1], 0) & 0xFFFF)
        elif op in itype:
            code.append(itype[op] << 26 | R[a[1]] << 21 | R[a[0]] << 16 | int(a[2], 0) & 0xFFFF)
        elif op in ("beq", "bne"):
            fixes.append((len(code), a[2]))
            code += [(4 if op == "beq" else 5) << 26 | R[a[0]] << 21 | R[a[1]] << 16, 0]
        elif op:
            raise ValueError(line)
    for at, label in fixes:
        code[at] |= labels[label] - at - 1 & 0xFFFF
    return struct.pack(f">{len(code)}I", *code)


def program(chunks, pal):
    vi = ([0x3202, SCREEN & 0xFFFFFF, 320, 2, 0, 0x0404233A, 0x271, 0x150C69, 0x0C6F0C6E, 0x800300, 0x5F0239, 0x9026B] if pal else
          [0x3202, SCREEN & 0xFFFFFF, 320, 2, 0, 0x03E52239, 0x20D, 0xC15, 0x0C150C15, 0x6C02EC, 0x2501FF, 0xE0204]) + [0x200, 0x400]
    cell = 320 * 240 * 2 // chunks & ~3
    step = next(s for s in range(chunks * 5 // 13, chunks) if gcd(s, chunks) == 1)
    lines = [f"li t0 {SCREEN:#x}", f"li t1 {SCREEN + 320 * 240 * 2:#x}", "clear:", "sw zero 0 t0", "addiu t0 t0 4", "bne t0 t1 clear",
             "li t0 0xA4400000"]
    for i, v in enumerate(vi):
        lines += [f"li t1 {v:#x}", f"sw t1 {4 * i} t0"]
    return assemble("\n".join(lines) + f"""
        li s0 0xA4600000        # the cartridge's copier
        li s1 {MULTIPLIER:#x}
        li s2 1                 # step
        li s3 0                 # chunk
        li s4 {chunks}          # chunks left in this pass
        li s5 0x003F003F        # colour: blue
        li s7 0xF801F801        # red
    next:
        li t0 {CHUNK}
        multlo s6 s3 t0
        li t0 {FIRST}
        addu s6 s6 t0           # place in the cartridge
        li t0 {BUFFER & 0xFFFFFF:#x}
        sw t0 0 s0
        li t0 0x10000000
        addu t0 t0 s6
        sw t0 4 s0
        li t0 {CHUNK - 1}
        sw t0 12 s0
    wait:
        lw t0 16 s0
        andi t0 t0 3
        bne t0 zero wait
        multlo t2 s6 s1         # the word to expect, and what the next one has more
        li t0 4
        multlo t3 t0 s1
        li t0 0xB0000000
        addu t0 t0 s6
        lw t1 0 t0
        beq t1 t2 direct
        addu s5 s7 zero
    direct:
        li t0 {BUFFER:#x}
        li t4 {BUFFER + CHUNK:#x}
    check:
        lw t1 0 t0
        beq t1 t2 same
        addu s5 s7 zero
    same:
        addu t2 t2 t3
        addiu t0 t0 4
        bne t0 t4 check
        li t0 {cell}
        multlo t1 s3 t0
        li t2 {SCREEN:#x}
        addu t1 t1 t2
        addu t2 t1 t0
    paint:
        sw s5 0 t1
        addiu t1 t1 4
        bne t1 t2 paint
        addu s3 s3 s2
        li t1 {chunks}
        sltu t0 s3 t1
        bne t0 zero inside
        subu s3 s3 t1
    inside:
        addiu s4 s4 -1
        bne s4 zero next
        li s4 {chunks}
        li s2 {step}
        beq s5 s7 next
        li s5 0x07C107C1        # green
        beq zero zero next
    """)


def gcd(a, b):
    while b:
        a, b = b, a % b
    return a


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out")
    ap.add_argument("--mb", type=int, default=48)
    ap.add_argument("--pal", action="store_true")
    ap.add_argument("--format", choices=("z64", "v64", "n64"), default="z64")
    o = ap.parse_args()
    if not 3 <= o.mb <= 252:
        ap.error("--mb: 3 to 252")
    size = o.mb << 20
    head = struct.pack(">4I", 0x80371240, 0xF, 0x80000400, 0) + bytes(16)
    head += f"BIG CARTRIDGE {o.mb:3} MB".encode().ljust(20)[:20] + bytes(7) + b"NZZ" + (b"P" if o.pal else b"E") + b"\0"
    code = program((size - FIRST) // CHUNK, o.pal)
    start = (head.ljust(0x1000, b"\0") + code).ljust(FIRST, b"\0")
    data = array.array("I", (at * MULTIPLIER & 0xFFFFFFFF for at in range(FIRST, size, 4)))
    if sys.byteorder == "little":
        data.byteswap()
    rom = start + data.tobytes()
    if o.format != "z64":
        swapped = array.array("H" if o.format == "v64" else "I", rom)
        swapped.byteswap()
        rom = swapped.tobytes()
    with open(o.out, "wb") as f:
        f.write(rom)


if __name__ == "__main__":
    main()
