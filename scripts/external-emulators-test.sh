#!/usr/bin/env bash
# Tests what the external emulators' launchers write for each emulator (src/external-emulators).
# Runs on the computer, in a temporary folder. A second.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$ROOT/src/external-emulators"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/ps3"
"${CC:-cc}" -std=gnu99 -Wall -Wextra -Werror -g -fsanitize=address,undefined -I"$SRC" \
  "$ROOT/tests/external-emulators/test.c" "$SRC/emulators.c" -o "$tmp/test"
"$tmp/test" "$tmp/ps3"
# Every emulator has its list and its info file, and the reverse. Those left for later have neither
# in the package: their info files are in later/, their lists in LATER
python3 -I -B - "$ROOT" <<'PY'
import re, sys
from pathlib import Path
root = Path(sys.argv[1])
sys.path.insert(0, str(root / "scripts"))
from playlists import EXTERNAL, LATER
src = root / "src/external-emulators"
table = set(re.findall(r'^   \{ "(\w+)"', (src / "emulators.c").read_text(), re.M))
def infos(folder):
    return {p.name[len("external_"):-len("_libretro.info")] for p in (src / folder).glob("*.info")}
shipped, later = {e[2] for e in EXTERNAL}, {e[2] for e in LATER}
if infos("info") != shipped or infos("later") != later or table != shipped | later:
    sys.exit(f"emulators.c {table}, info files {infos('info')}, later {infos('later')} and playlists.py {shipped}, {later} differ")
print(f"ok    {len(shipped)} emulators with info files and lists, {len(later)} left for later")
PY
