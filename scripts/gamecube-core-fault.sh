#!/usr/bin/env bash
# Builds tests/gamecube-core/fault-ps3.cpp: can a program on the PS3 catch its own page faults?
#   PS3DEV=... scripts/gamecube-core-fault.sh     Result: build/gamecube-core/fault_libretro_psl1ght.SELF (and .fake.self)
# Install it as a core and load it with any file; it writes fault-test.txt into RetroRSX's user folder and leaves.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
: "${PS3DEV:?set PS3DEV to the PSL1GHT toolchain}"
export PS3DEV PSL1GHT="${PSL1GHT:-$PS3DEV}" PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
O="$ROOT/build/gamecube-core/fault"; mkdir -p "$O"
ppu-g++ -O2 -mcpu=cell -maltivec -fno-strict-aliasing -fno-exceptions -fno-rtti -Wall -I"$PSL1GHT/ppu/include" \
  "$ROOT/tests/gamecube-core/fault-ps3.cpp" -o "$O/full.elf" -L"$PSL1GHT/ppu/lib" -lrt -llv2 -lm
ppu-strip "$O/full.elf" -o "$O/fault.elf"
sprxlinker "$O/fault.elf"
make_self "$O/fault.elf" "$ROOT/build/gamecube-core/fault_libretro_psl1ght.SELF" > "$O/self.log"
fself "$O/fault.elf" "$O/fault.fake.self" >> "$O/self.log"
ls -l "$ROOT/build/gamecube-core/fault_libretro_psl1ght.SELF"
