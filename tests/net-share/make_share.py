#!/usr/bin/env python3
"""The test share for scripts/net-share-test.sh: make_share.py DIR.

Every 8 bytes of a file hold the hash of the file's share path and the number of those 8 bytes (as
fake_server.py's pattern), so data from the wrong file or the wrong offset shows. Sparse where it can be.
"""
import os
import struct
import sys

root = sys.argv[1]


def fnv(path):
    h = 0x811C9DC5
    for b in path.encode():
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


def blob(path, size, at=0):
    """Writes size bytes of the file's pattern at offset at (a multiple of 8)."""
    full = root + path
    os.makedirs(os.path.dirname(full), exist_ok=True)
    seed = fnv(path) << 32
    with open(full, "ab"):
        pass
    with open(full, "r+b") as f:
        f.seek(at)
        f.write(b"".join(struct.pack(">Q", seed | ((at + i) // 8 & 0xFFFFFFFF)) for i in range(0, size, 8))[:size])


# Two files to read in turn, a small one, and one of an odd length
blob("/two/a.bin", 3 << 20)
blob("/two/b.bin", 3 << 20)
blob("/two/small.cue", 4096)
blob("/two/odd.bin", (1 << 20) + 5)
open(root + "/two/empty.bin", "wb").close()
# 22 games in a tree, as a scan finds them: 10 at the top, 4 in each of three folders
for i in range(10):
    blob(f"/ROMS/snes/game{i}.sfc", 64)
for d in "ABC":
    for i in range(4):
        blob(f"/ROMS/snes/{d}/{d}{i}.sfc", 64)
blob("/ROMS/nes/one.nes", 64)
# A share laid out for webMAN MOD beside ours: its names for the systems, in capitals and in mixed case, a system
# with two folders, a folder in a folder, and a folder that is no system's. On Linux "snes" and "SNES" are two folders.
blob("/ROMS/SNES/upper.smc", 64)
blob("/ROMS/Gba/mixed.gba", 64)
blob("/ROMS/megadrive/ours.md", 64)
blob("/ROMS/GENESIS/theirs.md", 64)
blob("/ROMS/Ports/Doom/doom.wad", 64)
blob("/ROMS/DOOM/other.wad", 64)
blob("/ROMS/JUNK/readme.txt", 64)
blob("/ROMS/snes.txt", 64)
blob("/PSXISO/disc.bin", 1 << 20)
os.makedirs(root + "/roms-other", exist_ok=True)
# Folders at and around the server's limit of 4,096 entries in one reply
for n in (4095, 4096, 5000):
    os.makedirs(f"{root}/many/{n}")
    for i in range(n):
        open(f"{root}/many/{n}/f{i:05d}.bin", "wb").close()
# A link to nothing: the server cannot stat it
os.symlink("/nowhere/at/all", f"{root}/many/4095/broken")
os.makedirs(root + "/links")
blob("/links/real.bin", 4096)
os.symlink("/nowhere/at/all", root + "/links/broken")
blob("/links/zlast.bin", 4096)
# 5 GiB, sparse: data around 2 GiB and 4 GiB and at the very end
big = "/big/five.bin"
blob(big, 1 << 16)
for at in (0x7FFF0000, 0xFFFF0000, 0x100000000, 0x13FFF0000):
    blob(big, 1 << 16, at)
assert os.path.getsize(root + big) == 5 << 30
# A name in three scripts, and a deep folder
blob("/names/Ünïcødé 日本 Привіт.bin", 4096)
blob("/deep/1/2/3/4/5/6/7/8/file.bin", 4096)
# Two disc images as a PlayStation core opens them: one .cue with one .bin, and one with three, two of them music
SECTOR = 2352
blob("/disc/one.bin", 600 * SECTOR)
with open(root + "/disc/one.cue", "w") as f:
    f.write('FILE "one.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
blob("/disc/three (Track 1).bin", 600 * SECTOR)
blob("/disc/three (Track 2).bin", 450 * SECTOR)
blob("/disc/three (Track 3).bin", 450 * SECTOR)
with open(root + "/disc/three.cue", "w") as f:
    f.write('FILE "three (Track 1).bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
    for n in (2, 3):
        f.write(f'FILE "three (Track {n}).bin" BINARY\n  TRACK {n:02d} AUDIO\n    INDEX 00 00:00:00\n    INDEX 01 00:02:00\n')
