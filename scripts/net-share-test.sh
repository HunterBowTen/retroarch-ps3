#!/usr/bin/env bash
# Tests of games from a PS3 Net Server (tests/net-share): src/net-share as built for the PS3, run on Linux
# against the real ps3netsrv and against a fake one that is slow, broken or hostile on purpose. In Docker.
#   scripts/net-share-test.sh [TEST-NAME]
set -euo pipefail
cd "$(dirname "$0")/.."

if [ "${NS_TESTS_INSIDE:-}" != 1 ]; then
    command -v docker >/dev/null && docker info >/dev/null 2>&1 ||
        { echo "share tests: need Docker" >&2; exit 3; }
    image=retrorsx-net-share-test
    pcsx="$(awk '$3 == "pcsx_rearmed" { print $6 }' cores.txt)"
    docker build -q -t "$image" --build-arg "PCSX_COMMIT=$pcsx" tests/net-share >/dev/null
    # The sources are read only: everything is built and made inside the container
    # seccomp=unconfined: the thread sanitizer starts itself again with address randomisation off
    # RetroArch's own part (the names of the share's folders, the joining of lists): from NS_RA, the build's
    # RetroArch or a RetroArch beside this repository, whichever has it
    ra=()
    for d in ${NS_RA:+"$NS_RA"} build/src/RetroArch ../RetroArch; do
        if [ -f "$d/retrorsx/net_share_names.h" ]; then
            ra=(-v "$(cd "$d/retrorsx" && pwd)/net_share_names.h:/ra/net_share_names.h:ro" -e NS_NAMES_H=/ra/net_share_names.h)
            break
        fi
    done
    exec docker run --rm --security-opt seccomp=unconfined -e NS_TESTS_INSIDE=1 ${NS_VERBOSE:+-e NS_VERBOSE=1} \
        ${ra[@]+"${ra[@]}"} -v "$PWD:/src:ro" -w /src "$image" \
        scripts/net-share-test.sh "$@"
fi

export NS_TESTS_BUILD=/tmp/net-share-test
sh tests/net-share/build.sh
export NS_SRV=/opt/ps3netsrv/ps3netsrv NS_FAKE=tests/net-share/fake_server.py NS_SHARE=/tmp/share
export ASAN_OPTIONS=detect_leaks=1:abort_on_error=0 UBSAN_OPTIONS=print_stacktrace=1
python3 -I tests/net-share/make_share.py "$NS_SHARE"
fail=0
run() {  # run LIMIT COMMAND...: a hang fails the run instead of stalling it
    local rc=0
    timeout "$1" "${@:2}" || rc=$?
    [ $rc -eq 0 ] || fail=1
    [ $rc -ne 124 ] || echo "FAIL  the tests hung ($1 s)"
}
# Twice: the share's hook into the file calls put in before another library's, and after it
run 600 "$NS_TESTS_BUILD/ns_tests" --order net-first ${1:+"$1"}
NS_PORT_BASE=21500 run 600 "$NS_TESTS_BUILD/ns_tests" --order other-first ${1:+"$1"}
# And with the thread sanitizer: the game's thread, a scan and the thread that reads ahead share the library
TSAN_OPTIONS=halt_on_error=0:exitcode=66 NS_PORT_BASE=21700 run 900 "$NS_TESTS_BUILD/ns_tests_tsan" --order net-first \
    ${1:+"$1"}
if [ -z "${1:-}" ]; then
    # The PlayStation core's own disc image code, reading from the real server
    "$NS_SRV" "$NS_SHARE" 21990 >/tmp/ps3netsrv-disc.log 2>&1 < /dev/zero &
    srv=$!
    disown "$srv"   # the test kills it: no "Killed" line from the shell
    for _ in $(seq 100); do (exec 3<>/dev/tcp/127.0.0.1/21990) 2>/dev/null && break; sleep 0.1; done
    if [ -x "$NS_TESTS_BUILD/names_test" ]; then
        run 120 "$NS_TESTS_BUILD/names_test" 21990
    else
        echo "skip  the names of the share's folders: no retrorsx/net_share_names.h in the RetroArch at hand"
    fi
    # A Nintendo 64 game as its core reads it: whole, and in pages from a thread (before the disc test, which
    # ends the server)
    run 300 "$NS_TESTS_BUILD/n64_test" "$NS_SHARE" 21990
    TSAN_OPTIONS=halt_on_error=0:exitcode=66 run 300 "$NS_TESTS_BUILD/n64_test_tsan" "$NS_SHARE" 21990
    run 120 "$NS_TESTS_BUILD/disc_test" "$NS_SHARE" 21990 "$srv"
    kill "$srv" 2>/dev/null || true
fi
exit $fail
