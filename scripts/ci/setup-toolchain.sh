#!/usr/bin/env bash
# Installs the pinned ps3toolchain release with PSL1GHT built into it, from versions.env.
#   scripts/ci/setup-toolchain.sh DIR
# DIR must not exist yet. The toolchain ends up in DIR/ps3dev: use it as PS3DEV.
# Hosts: Linux x86-64 (GitHub's runners) and macOS arm64.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
. "$ROOT/versions.env"

[ $# -eq 1 ] || { echo "usage: $0 DIR" >&2; exit 2; }
T="$1"
[ ! -e "$T" ] || { echo "$T exists already" >&2; exit 1; }

case "$(uname -s)-$(uname -m)" in
  Linux-x86_64) file=ps3dev-linux-X64.tar.gz; sha="$PS3TOOLCHAIN_SHA256_LINUX_X64"; make=make ;;
  Darwin-arm64) file=ps3dev-macos-ARM64.tar.gz; sha="$PS3TOOLCHAIN_SHA256"; make=gmake ;;
  *) echo "no pinned toolchain for $(uname -s) $(uname -m)" >&2; exit 1 ;;
esac

mkdir -p "$T"
cd "$T"
curl -fsSL --retry 3 "https://github.com/ps3dev/ps3toolchain/releases/download/$PS3TOOLCHAIN_RELEASE/$file" -o "$file"
printf '%s  %s\n' "$sha" "$file" | shasum -a 256 -c -
tar -xzf "$file"
rm "$file"

git clone -q "$PSL1GHT_REPO" PSL1GHT
git -C PSL1GHT -c advice.detachedHead=false checkout -q --detach "$PSL1GHT_COMMIT"
for pick in ${PSL1GHT_PICKS:-}; do
  git -C PSL1GHT cherry-pick -n "$pick" > /dev/null ||
    { echo "PSL1GHT commit $pick does not apply on $PSL1GHT_COMMIT" >&2; exit 1; }
done
export PS3DEV="$T/ps3dev" PSL1GHT="$T/ps3dev"
export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin:$PATH"
jobs="$(nproc 2>/dev/null || sysctl -n hw.ncpu)"
( cd PSL1GHT && $make install-ctrl && $make -j"$jobs" && $make install ) > psl1ght-build.log 2>&1 ||
  { tail -n 40 psl1ght-build.log >&2; echo "PSL1GHT failed to build" >&2; exit 1; }
rm -rf PSL1GHT

ppu-gcc --version | head -n 1
for tool in pkg sfo make_self_npdrm; do
  command -v "$tool" > /dev/null || { echo "no $tool in $PS3DEV/bin" >&2; exit 1; }
done
echo "PS3DEV=$PS3DEV"
