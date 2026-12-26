#!/usr/bin/env python3
"""Makes a GameCube disc image with our own test program (src/gamecube-core/testdisc), no game data.

    PS3DEV=... scripts/gamecube-core-testdisc.py OUT.iso
"""
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent / "src/gamecube-core/testdisc"
TOOLS = Path(os.environ["PS3DEV"]) / "ppu/bin"


def program(name, at, first, *more):
    """The program as bytes, for the GameCube's 32-bit processor, to be loaded at an address."""
    with tempfile.TemporaryDirectory() as tmp:
        def run(tool, *args):
            subprocess.run([TOOLS / f"ppu-{tool}", *args], check=True, cwd=tmp)
        run("gcc", "-m32", "-mcpu=750", "-mno-altivec", "-msdata=none", "-fno-pic", "-ffreestanding", "-fno-builtin", "-O2",
            "-fno-asynchronous-unwind-tables", "-Wall", *more, "-c", HERE / name, "-o", "a.o")
        Path(tmp, "a.ld").write_text("SECTIONS { . = %#x; .all : { *(.text.first) *(.text*) *(.rodata*) *(.data*) *(.bss*)"
                                     " *(COMMON) } /DISCARD/ : { *(*) } }" % at)
        run("ld", "-m", "elf32ppc", "-T", "a.ld", "-e", first, "a.o", "-o", "a.elf")
        run("objcopy", "-O", "binary", "--set-section-flags", ".all=alloc,load,contents", "a.elf", "a.bin")
        data = Path(tmp, "a.bin").read_bytes()
        return data + bytes(-len(data) % 32)


main = program("program.c", 0x80103100, "_start")
loader = program("loader.c", 0x81200000, "entry", f"-DPROGRAM_SIZE={len(main)}")
disc = bytearray(2 << 20)
disc[0:6] = b"GRTE00"
disc[0x1C:0x20] = struct.pack(">I", 0xC2339F3D)
disc[0x20:0x20 + 18] = b"RetroRSX test disc"
disc[0x2440:0x2460] = struct.pack(">16sIII4x", b"2026/12/24", 0x81200000, len(loader), 0)
disc[0x2460:0x2460 + len(loader)] = loader
disc[0x10000:0x10000 + len(main)] = main
Path(sys.argv[1]).write_bytes(disc)
print(f"{sys.argv[1]}: program {len(main)} bytes, loader {len(loader)}")
