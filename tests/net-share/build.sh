#!/bin/sh
# Builds the network share's tests on Linux (scripts/net-share-test.sh runs it, in Docker on a Mac):
# src/net-share as the PS3 gets it, with newlib's table of file calls and PSL1GHT's headers stood in for by
# tests/usb-drives/shim, and with the address and undefined behaviour sanitizers.
# Output: $NS_TESTS_BUILD (default /tmp/net-share-test).
set -eu
cd "$(dirname "$0")/../.."
out="${NS_TESTS_BUILD:-/tmp/net-share-test}"
shim=tests/usb-drives/shim
rm -rf "$out" && mkdir -p "$out/obj"
san="-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
flags="-std=gnu17 -O1 -g -Wall -Wextra -Wno-unused-parameter -Werror $san -include $shim/host_compat.h -I$shim \
  -Isrc/net-share -Itests/net-share"
for f in netiso ns_port net_share net_hook; do gcc $flags -c -o "$out/obj/$f.o" "src/net-share/$f.c"; done
gcc $flags -c -o "$out/obj/host_syscalls.o" $shim/host_syscalls.c
# the host's own <dirent.h> for this one
gcc -std=gnu17 -O1 -g -Wall -Werror $san -c -o "$out/obj/host_dir.o" $shim/host_dir.c
for f in host_calls other_hook ns_tests; do gcc $flags -c -o "$out/obj/$f.o" "tests/net-share/$f.c"; done
gcc $san -o "$out/ns_tests" "$out"/obj/*.o -lpthread

# The same tests once more with the thread sanitizer, which cannot be combined with the address sanitizer
tsan="-fsanitize=thread -fno-omit-frame-pointer"
tflags="-std=gnu17 -O1 -g -Wall -Wextra -Wno-unused-parameter -Werror $tsan -include $shim/host_compat.h -I$shim \
  -Isrc/net-share -Itests/net-share"
mkdir -p "$out/tobj"
for f in netiso ns_port net_share net_hook; do gcc $tflags -c -o "$out/tobj/$f.o" "src/net-share/$f.c"; done
gcc $tflags -c -o "$out/tobj/host_syscalls.o" $shim/host_syscalls.c
gcc -std=gnu17 -O1 -g -Wall -Werror $tsan -c -o "$out/tobj/host_dir.o" $shim/host_dir.c
for f in host_calls other_hook ns_tests; do gcc $tflags -c -o "$out/tobj/$f.o" "tests/net-share/$f.c"; done
gcc $tsan -o "$out/ns_tests_tsan" "$out"/tobj/*.o -lpthread

# The PlayStation core's disc image code, from the commit of cores.txt, unchanged: stdio as in its PS3 build
# (no libretro VFS there), with its fopen sent through newlib's table.
pcsx="${NS_PCSX:-/opt/pcsx_rearmed}"
gcc -std=gnu17 -O1 -g -w $san -include tests/net-share/disc_fopen.h -I"$pcsx/include" -I"$pcsx/libpcsxcore" \
    -c -o "$out/cdriso.o" "$pcsx/libpcsxcore/cdriso.c"
# Our patch of the core's drive code, applied to a copy: the test asks its rule which failed reads are tried again
mkdir -p "$out/pcsx" && cp -r "$pcsx/libpcsxcore" "$out/pcsx/"
(cd "$out/pcsx" && git apply --whitespace=nowarn "$OLDPWD/patches/cores/pcsx_rearmed/0004-cdrom-retry-io-error.patch")
gcc $flags -Wno-unused-parameter -I"$out/pcsx/libpcsxcore" -c -o "$out/disc_test.o" tests/net-share/disc_test.c
lib=""
for f in netiso ns_port net_share net_hook host_syscalls host_dir host_calls; do lib="$lib $out/obj/$f.o"; done
gcc $san -o "$out/disc_test" "$out/disc_test.o" "$out/cdriso.o" $lib -lz -lpthread
# The names of the share's folders and the joining of two game lists: RetroArch's retrorsx/net_share_names.h, when
# the RetroArch at hand has it (NS_NAMES_H)
if [ -n "${NS_NAMES_H:-}" ]; then
    gcc $flags -Wno-unused-parameter -DNS_NAMES_H="\"$NS_NAMES_H\"" -c -o "$out/names_test.o" tests/net-share/names_test.c
    gcc $san -o "$out/names_test" "$out/names_test.o" $lib -lpthread
fi
# A Nintendo 64 game read by its core's own lines (src/n64-core/game_file.h); with the thread sanitizer too, for
# the engine's reader thread beside the share's own
gcc $flags -c -o "$out/n64_test.o" tests/net-share/n64_test.c
gcc $san -o "$out/n64_test" "$out/n64_test.o" $lib -lpthread
tlib=""
for f in netiso ns_port net_share net_hook host_syscalls host_dir host_calls; do tlib="$tlib $out/tobj/$f.o"; done
gcc $tflags -c -o "$out/tobj/n64_test.o" tests/net-share/n64_test.c
gcc $tsan -o "$out/n64_test_tsan" "$out/tobj/n64_test.o" $tlib -lpthread
echo "share tests: built $out/ns_tests and $out/disc_test"
