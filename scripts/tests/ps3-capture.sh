#!/usr/bin/env bash
# Exercise the screenshot path offline. No network or console is needed.
set -e
cd "$(dirname "$0")/../.."
export O
O=$(mktemp -d)
trap 'rm -rf "$O"' EXIT
export MATRIX=/dev/null PS3_IP=192.0.2.10
source scripts/ps3-test/ps3test.sh
sleep() { :; }
q() { touch "$O/after"; }
curl() {
  case "$*" in
    *DELE*) touch "$O/deleted"; return 99 ;;
    *-l*)
      printf 'prior.png\r\n'
      if [[ -e "$O/after" && "$mode" != stale ]]; then
        printf 'new 1.png\r\n'
        if [[ "$mode" == ambiguous ]]; then echo other.png; fi
      fi ;;
    *new%201.png*)
      if [[ "$mode" == fail ]]; then return 1; fi
      if [[ "$mode" == invalid ]]; then
        echo error > "${!#}"
      else
        cp docs/screenshots/mrboom.png "${!#}"
      fi ;;
    *) return 1 ;;
  esac
}
for mode in good stale ambiguous fail invalid; do
  rm -f "$O/after"
  if capture "$mode"; then
    [[ "$mode" == good ]]
    cmp docs/screenshots/mrboom.png "$O/cores/good.png"
  else
    [[ "$mode" != good && ! -e "$O/cores/$mode.png" ]]
  fi
  [[ ! -e "$O/deleted" ]]
  echo "pass $mode"
done
