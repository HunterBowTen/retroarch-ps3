#!/usr/bin/env python3
"""Cuts the compiled shaders of Salsa64's graphics library (lib/rsxkit, MIT) out of its released program,
for third_party/rsxkit-shaders: PSL1GHT's cgcomp needs Nvidia's Cg toolkit, which build machines lack.

  n64-core-shaders.py EBOOT.elf OUTDIR

EBOOT.elf is Salsa64's EBOOT.BIN unpacked with RPCS3's --decrypt option.
"""
import os
import struct
import sys

# In the order the linker put them: rsxkit's makefile sorts by name, vertex programs first. They
# follow the programs of Salsa64's own menus, so they are the last ones in the file.
NAMES = ["blit.vpo", "lincomb.vpo", "lincomb_lerp.vpo", "post.vpo", "blit.fpo", "lincomb0.fpo", "lincomb1.fpo",
         "lincomb2.fpo", "post_reduce.fpo", "post_reduce_h.fpo", "post_reduce_v.fpo", "post_zero.fpo"]


def shaders(data):
    table, count = struct.unpack(">Q", data[0x20:0x28])[0], struct.unpack(">H", data[56:58])[0]
    for i in range(count):
        kind, _, offset, address, _, size = struct.unpack(">IIQQQQ", data[table + i * 56:table + i * 56 + 40])
        if kind != 1:
            continue
        for at in range(offset + (-address % 64), offset + size, 64):
            if data[at:at + 4] in (b"VP\0\0", b"FP\0\0"):
                instructions = struct.unpack(">H", data[at + 10:at + 12])[0]
                code = struct.unpack(">I", data[at + 20:at + 24])[0]
                yield data[at:at + code + 16 * instructions]


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    with open(sys.argv[1], "rb") as file:
        found = list(shaders(file.read()))[-len(NAMES):]
    kinds = [("vpo" if blob[:1] == b"V" else "fpo") for blob in found]
    if kinds != [name[-3:] for name in NAMES]:
        sys.exit(f"not the expected shaders: {kinds}")
    os.makedirs(sys.argv[2], exist_ok=True)
    for name, blob in zip(NAMES, found):
        with open(os.path.join(sys.argv[2], "rsxkit_" + name), "wb") as file:
            file.write(blob)
        print(f"rsxkit_{name}: {len(blob)} bytes")


if __name__ == "__main__":
    main()
