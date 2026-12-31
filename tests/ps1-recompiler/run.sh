#!/bin/sh
# Inside the container (see scripts/ps1-recompiler-test.sh): /core is PCSX-ReARMed's source with RetroRSX's
# patches, /src this repository. Builds GNU Lightning for big-endian 64-bit PowerPC and runs, in QEMU,
# our emitter tests and Lightning's own test programs.
set -eu
CC=powerpc64-linux-gnu-gcc
L=/core/deps/lightning
OUT=/tmp/ps1-recompiler
LIB="$L/lib/lightning.c $L/lib/jit_disasm.c $L/lib/jit_memory.c $L/lib/jit_names.c $L/lib/jit_note.c
     $L/lib/jit_print.c $L/lib/jit_size.c"
FLAGS="-O1 -D_GNU_SOURCE -DHAVE_MMAP=1 -I$L/include -I/core/include/lightning -w"
fail=0
mkdir -p "$OUT"
ulimit -c 0

# As on the PS3: the PS3's compiler defines __lv2ppu__, which the patches test; LIGHTNING_CELL is its
# stand-in here. NDEBUG as in the release build, where nothing checks a branch's distance.
$CC $FLAGS -DNDEBUG -DLIGHTNING_CELL -DCELL_CHECK -static -o "$OUT/emitter-cell" /src/tests/ps1-recompiler/emitter_test.c $LIB -lm
$CC $FLAGS -DNDEBUG -static -o "$OUT/emitter-plain" /src/tests/ps1-recompiler/emitter_test.c $LIB -lm
for t in emitter-cell emitter-plain; do
    echo "== $t"
    # a branch that goes to a wrong place can run for ever
    # (KILL: QEMU can ignore TERM after the program it runs has crashed)
    timeout -s KILL 120 qemu-ppc64 "$OUT/$t" || { [ $? != 137 ] || echo "FAIL  $t hung (120 s) or was killed"; fail=1; }
done

# Lightning's own programs, with its checks on, as the PS3 build emits code. Its driver finds the C
# functions that a program calls by name, so it is linked to the shared C library.
$CC $FLAGS -DLIGHTNING_CELL -rdynamic -o "$OUT/lightning" "$L/check/lightning.c" $LIB -lm -ldl
passed=0 failed=""
for tst in "$L"/check/*.tst; do
    name="$(basename "$tst" .tst)"
    [ -f "$L/check/$name.ok" ] || continue
    if (cd "$L/check" && timeout -s KILL 300 qemu-ppc64 -L /usr/powerpc64-linux-gnu "$OUT/lightning" "$name.tst" 2>&1 | tr -d '\r') > "$OUT/$name.out" &&
       cmp -s "$OUT/$name.out" "$L/check/$name.ok"; then
        passed=$((passed + 1))
    else
        failed="$failed $name"
    fi
done
echo "== Lightning's own tests: $passed passed${failed:+, failed:$failed}"
[ -z "$failed" ] || fail=1

[ $fail = 0 ] && echo "PASS" || echo "FAIL"
exit $fail
