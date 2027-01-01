#!/usr/bin/env bash
# Tests of the GitHub Pages site: the landing page (scripts/site.py) and the copy of the menu's
# downloads that every deploy carries (scripts/ci/downloads-site.sh). No network: a small web
# server on this computer plays the live site.
#
#   scripts/site-test.sh
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

python3 -I tests/site/test_site.py

tmp="$(mktemp -d)"
server=""
trap '[ -z "$server" ] || { kill "$server"; wait "$server"; } 2> /dev/null || true; rm -rf "$tmp"' EXIT
fail() { echo "site-test: $*" >&2; exit 1; }
sums() { if command -v sha256sum > /dev/null; then sha256sum "$@"; else shasum -a 256 "$@"; fi; }
. ./versions.env

# A live site with two older versions.
live="$tmp/live"
for v in 0.0.2 0.0.1; do
  mkdir -p "$live/v$v"
  echo "core of $v" > "$live/v$v/core.zip"
  echo "index of $v" > "$live/v$v/index-extended"
  ( cd "$live/v$v" && sums -- * > ../files.txt && mv ../files.txt . )
  echo "$v" >> "$live/versions.txt"
done
printf '0.0.2\nWhat is new\n' > "$live/latest.txt"
echo "the old page" > "$live/index.html"

port="$(python3 -c 'import socket; s = socket.socket(); s.bind(("127.0.0.1", 0)); print(s.getsockname()[1])')"
python3 -m http.server "$port" --bind 127.0.0.1 -d "$live" > "$tmp/server.log" 2>&1 &
server=$!
export SITE_URL="http://127.0.0.1:$port"
for _ in $(seq 50); do curl -fs "$SITE_URL/versions.txt" > /dev/null && break; sleep 0.1; done

# --mirror: every version and the two lists, nothing else of the old site.
scripts/ci/downloads-site.sh --mirror "$tmp/mirror" > "$tmp/mirror.log"
rm "$live/index.html"
diff -r "$live" "$tmp/mirror" || fail "--mirror did not copy the live site's downloads as they are"
grep -q "0.0.2 0.0.1" "$tmp/mirror.log" || fail "--mirror did not report its versions: $(cat "$tmp/mirror.log")"

# The landing page goes in beside them.
python3 -I scripts/site.py --out "$tmp/mirror" > /dev/null
[ -s "$tmp/mirror/index.html" ] && [ -s "$tmp/mirror/img/ICON0.PNG" ] || fail "no landing page in the site"
rm -r "$tmp/mirror/index.html" "$tmp/mirror/img" "$tmp/mirror/style.css" "$tmp/mirror/lightbox.js" "$tmp/mirror/lang.js" \
  "$tmp/mirror/video.js" "$tmp/mirror/sitemap.xml" "$tmp"/mirror/google*.html "$tmp/mirror/favicon.png" \
  "$tmp/mirror/indexnow-key.txt"
# The page's other languages: every folder that is not a version of the downloads.
for dir in "$tmp/mirror"/*/; do
  case "$(basename "$dir")" in v[0-9]*) ;; *) [ -s "$dir/index.html" ] && rm -r "$dir" ;; esac
done
diff -r "$live" "$tmp/mirror" || fail "the landing page changed the downloads"

# A release: its own files, and the newest KEEP of the live site's.
mkdir "$tmp/files"
echo "index" > "$tmp/files/index-extended"
echo "core" > "$tmp/files/core.zip"
KEEP=1 scripts/ci/downloads-site.sh "$tmp/files" "$tmp/release" > /dev/null
[ "$(paste -sd' ' "$tmp/release/versions.txt")" = "$VERSION 0.0.2" ] || fail "versions.txt: $(cat "$tmp/release/versions.txt")"
[ "$(head -n 1 "$tmp/release/latest.txt")" = "$VERSION" ] || fail "latest.txt: $(cat "$tmp/release/latest.txt")"
( cd "$tmp/release/v$VERSION" && sums -c files.txt > /dev/null ) || fail "v$VERSION/files.txt does not match its files"
diff -r "$live/v0.0.2" "$tmp/release/v0.0.2" || fail "v0.0.2 was not kept as it is"
[ ! -e "$tmp/release/v0.0.1" ] || fail "v0.0.1 was kept with KEEP=1"

# A file that differs from the site's list stops the copy.
echo "broken" > "$live/v0.0.1/core.zip"
if scripts/ci/downloads-site.sh --mirror "$tmp/broken" > /dev/null 2> "$tmp/broken.log"; then
  fail "--mirror took a file that differs from its checksum"
fi
grep -q "v0.0.1: a file differs" "$tmp/broken.log" || fail "the wrong error: $(cat "$tmp/broken.log")"

# Before the first release there is nothing to copy.
rm -r "$live"/v[0-9]* "$live/versions.txt" "$live/latest.txt"
scripts/ci/downloads-site.sh --mirror "$tmp/empty" > /dev/null
[ -z "$(ls -A "$tmp/empty")" ] || fail "--mirror of an empty site left files: $(ls -A "$tmp/empty")"

echo "site-test: OK"
