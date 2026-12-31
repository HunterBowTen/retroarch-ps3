#!/usr/bin/env bash
# Puts RetroRSX's landing page into the folder that GitHub Pages serves, beside the files the
# menu downloads (scripts/ci/downloads-site.sh). The page shows the latest release, so it is
# built at every deploy of the site: by the release workflow and by the pages workflow.
#
#   scripts/ci/landing-page.sh SITE
#
# Needs gh (GH_TOKEN) and jq: it reads the latest release and has GitHub render the README and
# the release notes. scripts/site.py writes the page; "python3 -I scripts/site.py" previews it
# without the network.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
[ $# = 1 ] || { sed -n '2,10p' "$0"; exit 2; }
site="$1"
repo="${GITHUB_REPOSITORY:-HunterBowTen/retroarch-ps3}"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

if ! gh api "repos/$repo/releases/latest" > "$work/release.json" 2> "$work/release.err"; then
  grep -q 'HTTP 404' "$work/release.err" || { cat "$work/release.err" >&2; exit 1; }
  echo '{}' > "$work/release.json" # no release yet: the page says so
fi
# The README as the repository's page shows it; the notes as the release's page does.
jq -n --rawfile text README.md '{text: $text, mode: "markdown"}' |
  gh api markdown --input - > "$work/readme.html"
if jq -e '.tag_name' "$work/release.json" > /dev/null; then
  jq --arg context "$repo" '{text: (.body // ""), mode: "gfm", context: $context}' "$work/release.json" |
    gh api markdown --input - > "$work/notes.html"
  # A release is made after its downloads are on the site: a site without them is an old copy.
  tag="$(jq -r '.tag_name' "$work/release.json")"
  if [ -e "$site/versions.txt" ] && ! grep -qxF "${tag#v}" "$site/versions.txt"; then
    echo "$site/versions.txt lacks the latest release, ${tag#v}: $(paste -sd' ' "$site/versions.txt")" >&2
    exit 1
  fi
else
  : > "$work/notes.html"
fi
mkdir -p "$site"
python3 -I scripts/site.py --readme README.md --readme-html "$work/readme.html" \
  --release "$work/release.json" --notes-html "$work/notes.html" --out "$site" --repo "$repo"
