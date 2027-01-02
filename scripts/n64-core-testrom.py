#!/usr/bin/env python3
"""Makes a Nintendo 64 test program of any size for the experimental N64 core (docs/internal/n64-core-memory.md).

n64-core-testrom.py OUT.z64 [--mb 48] [--pal] [--format z64|v64|n64]
n64-core-testrom.py OUT.z64 --pads

It copies the whole cartridge to memory, 64 KB at a time, and checks every word: first from start to end (the cells
on screen turn blue), then in jumps (they turn green), for ever. Each time it also reads one word directly. After a
wrong word every new cell is red. --pal makes it a European, 50 Hz program.

--pads makes another program, which shows in hexadecimal what a game sees of the controllers, of what is plugged into
them and of the cartridge's clock. Two lines for each controller:
  FFFF0103 00050001  the length of the answer (83: no controller), then 0500 and 01: an accessory, 02: none
  21028001 80808080  a read at 8000, after writing 80 there as games do: 80 is a Rumble Pak, 00 a Controller Pak
  FF010401 BBBBXXYY  buttons and stick
  210205XX NNNNNNNN  a word of the Controller Pak; each start of the program adds 1 to controller 1's
Then the number of the round (all motors run in every second 64 rounds), and the clock: its info, its control register,
and its time (second, minute, hour + 80, day, weekday, month, year, century, status). Start on controller 1 sets the
clock to 31 December 1999, 23:59:30.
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
    rtype = {"addu": 33, "subu": 35, "and": 36, "sltu": 43}
    shift = {"sll": 0, "srl": 2}
    for line in source.split("\n"):
        op, *a = line.split("#")[0].replace(",", " ").split() or [""]
        if op.endswith(":"):
            labels[op[:-1]] = len(code)
        elif op == "li":
            v = int(a[1], 0)
            code += [15 << 26 | R[a[0]] << 16 | v >> 16, 13 << 26 | R[a[0]] << 21 | R[a[0]] << 16 | v & 0xFFFF]
        elif op in rtype:
            code.append(R[a[1]] << 21 | R[a[2]] << 16 | R[a[0]] << 11 | rtype[op])
        elif op in shift:
            code.append(R[a[1]] << 16 | R[a[0]] << 11 | int(a[2]) << 6 | shift[op])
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


def screen_on(pal):
    vi = ([0x3202, SCREEN & 0xFFFFFF, 320, 2, 0, 0x0404233A, 0x271, 0x150C69, 0x0C6F0C6E, 0x800300, 0x5F0239, 0x9026B] if pal else
          [0x3202, SCREEN & 0xFFFFFF, 320, 2, 0, 0x03E52239, 0x20D, 0xC15, 0x0C150C15, 0x6C02EC, 0x2501FF, 0xE0204]) + [0x200, 0x400]
    lines = [f"li t0 {SCREEN:#x}", f"li t1 {SCREEN + 320 * 240 * 2:#x}", "clear:", "sw zero 0 t0", "addiu t0 t0 4", "bne t0 t1 clear",
             "li t0 0xA4400000"]
    for i, v in enumerate(vi):
        lines += [f"li t1 {v:#x}", f"sw t1 {4 * i} t0"]
    return "\n".join(lines)


def program(chunks, pal):
    cell = 320 * 240 * 2 // chunks & ~3
    step = next(s for s in range(chunks * 5 // 13, chunks) if gcd(s, chunks) == 1)
    return assemble(screen_on(pal) + f"""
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


def pak_address(at):
    """An accessory's address with its 5 check bits."""
    check = 0
    for i, v in enumerate((0x01, 0x1A, 0x0D, 0x1C, 0x0E, 0x07, 0x19, 0x16, 0x0B, 0x1F, 0x15)):
        check ^= v if at & 0x8000 >> i else 0
    return struct.pack(">H", at | check)


def pads_program():
    blocks, answers, round_number = 0xA0000C00, 0xA0300000, 0xA02FFFF0
    data, used = bytearray(), []

    def block(channel, at, tx, answer):
        """64 bytes for the PIF with one exchange, its first byte at `at`: that puts the words to show in line."""
        b = bytes(channel).ljust(at, b"\xFF") + bytes([len(tx), answer]) + tx + b"\xFF" * answer + b"\xFE"
        data.extend(b.ljust(63, b"\0") + b"\1")
        return blocks + len(data) - 64

    def exchange(to, sent, row=0, x=0, words=0, source=None, mask=0):
        """Into the list `to`: the block, where its answer goes, and the words to show. Gives the answer's place."""
        answer = answers + 64 * len(used)
        used.append(answer)
        to.append((sent & 0xFFFFFF, answer & 0xFFFFFF, source or answer + 4, words, SCREEN + (20 + 16 * row) * 640 + 32 + 16 * x, mask))
        return answer

    def read(port, at):
        return block(port, 3, b"\2" + pak_address(at), 33)

    def write(port, at, value):
        return block(port, 3, b"\3" + pak_address(at) + bytes([value]) * 32, 1)

    first, second, set_clock, always, buttons = [], [], [], [], []
    old = exchange(first, read(0, 0x500))
    new = write(0, 0x500, 0)
    exchange(second, new)
    for port in range(4):
        exchange(always, block(port, 6, b"\0", 3), 2 * port, 0, 2)
        exchange(always, write(port, 0x8000, 0x80))
        exchange(always, read(port, 0x8000), 2 * port, 18, 2)
        buttons.append(exchange(always, block(port, 5, b"\1", 4), 2 * port + 1, 0, 2))
        exchange(always, read(port, 0x500), 2 * port + 1, 18, 2)
        motor = write(port, 0xC000, 0)
        write(port, 0xC000, 1)  # 64 bytes on: the mask picks one of the two
        exchange(always, motor, 9, 0, int(port == 0), round_number, 64)
    exchange(always, block(4, 6, b"\6", 3), 10, 0, 2)
    exchange(always, block(4, 4, b"\7\0", 9), 11, 0, 4)
    exchange(always, block(4, 4, b"\7\2", 9), 12, 0, 4)
    for tx in ("0800 0004000000000000", "0802 3059233105129900", "0800 0300000000000000"):
        exchange(set_clock, block(4, 4, bytes.fromhex(tx), 1))
    lists = []
    end = [(0,) * 6]
    for entries in (first + end, second + end, set_clock, always + end):
        lists.append(blocks + len(data))
        for e in entries:
            data.extend(struct.pack(">6I", *e))
    font = blocks + len(data)  # 3 x 5 points for each digit
    for g in "75557 26227 71747 71717 55711 74717 74757 71111 75757 75717 75755 65656 34443 65556 74647 74644".split():
        data.extend(struct.pack(">I", sum(int(row) << 29 - 4 * i for i, row in enumerate(g))))
    code = assemble(screen_on(False) + f"""
        li s0 0xA4800000        # the way to the PIF
        li s7 0                 # round
        li a3 0                 # 0 while the first list runs
        li a0 {lists[0]:#x}
    run:
        lw t0 0 a0
        beq t0 zero done
        lw t1 20 a0
        and t1 t1 s7
        addu t0 t0 t1
        sw t0 0 s0
        li t2 0x1FC007C0
        sw t2 16 s0
    sent:
        lw t1 24 s0
        andi t1 t1 3
        bne t1 zero sent
        lw t0 4 a0
        sw t0 0 s0
        sw t2 4 s0
    answered:
        lw t1 24 s0
        andi t1 t1 3
        bne t1 zero answered
        lw s1 8 a0
        lw s2 12 a0
        lw s3 16 a0
        addiu a0 a0 24
        beq s2 zero run
    word:
        lw s4 0 s1
        addiu s1 s1 4
        li s5 8
    digit:
        srl t0 s4 28
        sll s4 s4 4
        sll t0 t0 2
        li t1 {font:#x}
        addu t1 t1 t0
        lw t1 0 t1
        addu t2 s3 zero
        li t3 5
    row:
        li t4 4
    point:
        li t5 0x00010001
        srl t6 t1 31
        beq t6 zero dark
        li t5 0xFFFFFFFF
    dark:
        sw t5 0 t2
        sw t5 640 t2
        sll t1 t1 1
        addiu t2 t2 4
        addiu t4 t4 -1
        bne t4 zero point
        addiu t2 t2 1264
        addiu t3 t3 -1
        bne t3 zero row
        addiu s3 s3 16
        addiu s5 s5 -1
        bne s5 zero digit
        addiu s2 s2 -1
        bne s2 zero word
        beq zero zero run
    done:
        bne a3 zero again
        li a3 1                 # the Controller Pak's block is read: write it back, its first word 1 higher
        li t0 {old + 8:#x}
        li t1 {new + 8:#x}
        li t2 8
        li t3 1
    copy:
        lw t4 0 t0
        addu t4 t4 t3
        li t3 0
        sw t4 0 t1
        addiu t0 t0 4
        addiu t1 t1 4
        addiu t2 t2 -1
        bne t2 zero copy
        li a0 {lists[1]:#x}
        beq zero zero run
    again:
        addiu s7 s7 1
        li t0 {round_number:#x}
        sw s7 0 t0
        li t0 {buttons[0] + 8:#x}
        lw t0 0 t0
        srl t0 t0 28
        andi t0 t0 1            # Start
        li a0 {lists[3]:#x}
        beq t0 zero run
        li a0 {lists[2]:#x}     # goes on into the list that always runs
        beq zero zero run
    """)
    return code.ljust(blocks - 0xA0000400, b"\0") + bytes(data)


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
    ap.add_argument("--pads", action="store_true")
    o = ap.parse_args()
    if o.pads:
        head = struct.pack(">4I", 0x80371240, 0xF, 0x80000400, 0) + bytes(16) + b"CONTROLLERS".ljust(20) + bytes(7) + b"NZYE\0"
        with open(o.out, "wb") as f:
            f.write((head.ljust(0x1000, b"\0") + pads_program()).ljust(2 << 20, b"\0"))
        return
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
