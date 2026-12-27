#!/usr/bin/env bash
# net-share-server.sh start FOLDER [PORT] | stop | log: a ps3netsrv for tests of the PS3 Net Server share,
# in Docker (the image of scripts/net-share-test.sh, which builds the real server), reachable from the LAN
# on PORT (default 38008). The protocol has no password: give it a folder made for the test, never a home
# or project folder, and stop it when the test is over. FOLDER is mounted read-only.
# Every client reaches the server from Docker's own address, so it serves one PS3 at a time.
set -euo pipefail
NAME=retrorsx-net-share-server
IMAGE=retrorsx-net-share-test
case "${1:-}" in
  start)
    folder="$(cd "${2:?FOLDER}" && pwd)"; port="${3:-38008}"
    case "$folder" in "$HOME"|"$HOME"/git*|/|/Users) echo "not $folder: a test folder only" >&2; exit 1 ;; esac
    docker image inspect "$IMAGE" > /dev/null 2>&1 || { echo "run scripts/net-share-test.sh once: it builds $IMAGE" >&2; exit 1; }
    docker rm -f "$NAME" > /dev/null 2>&1 || true
    docker run -d --name "$NAME" -p "$port:38008" -v "$folder:/share:ro" "$IMAGE" \
      sh -c 'exec /opt/ps3netsrv/ps3netsrv /share 38008 < /dev/zero' > /dev/null
    echo "serving $folder on port $port" ;;
  stop) docker rm -f "$NAME" > /dev/null 2>&1 && echo stopped || echo "not running" ;;
  log) docker logs --tail "${2:-40}" "$NAME" ;;
  *) echo "usage: net-share-server.sh start FOLDER [PORT] | stop | log [LINES]" >&2; exit 2 ;;
esac
