#!/usr/bin/env bash
# Builds the PS3 Net Server share library (src/net-share) for the PS3: OUT/libps3netshare.a and
# OUT/include/ps3_net_share.h. RetroArch's makefile links it when PS3_NET_SHARE names OUT.
#   PS3DEV=... scripts/build-net-share.sh OUT
# Needs ppu-gcc of the ps3toolchain install with PSL1GHT in PS3DEV. The tests of the same sources on a
# computer are scripts/net-share-test.sh.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
out="${1:?usage: PS3DEV=... scripts/build-net-share.sh OUT}"
[ -n "${PS3DEV:-}" ] || { echo "set PS3DEV to the ps3toolchain install" >&2; exit 1; }
PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
src="$ROOT/src/net-share"
cflags="-O2 -mcpu=cell -Wall -std=gnu99 -D__PSL1GHT__ -I$src -I$PS3DEV/ppu/include"
key="$(cat "$src"/* | shasum -a 256 | cut -c1-16) $cflags $(ppu-gcc --version | head -n 1)"
if [ -f "$out/libps3netshare.a" ] && [ "$(cat "$out/key" 2>/dev/null)" = "$key" ]; then
  exit 0
fi
rm -rf "$out" && mkdir -p "$out/obj" "$out/include"
objs=()
for f in "$src"/*.c; do
  o="$out/obj/$(basename "$f" .c).o"
  ppu-gcc $cflags -c "$f" -o "$o"
  objs+=("$o")
done
ppu-ar rcs "$out/libps3netshare.a" "${objs[@]}"
cp "$src/ps3_net_share.h" "$out/include/"
printf '%s\n' "$key" > "$out/key"
