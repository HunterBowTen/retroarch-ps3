#!/usr/bin/env bash
# Puts the files RetroRSX downloads from its menu (cores, languages, XMB icons, bezels, name
# lists) into the folder that GitHub Pages serves, so that a release holds only its packages.
#
#   scripts/ci/downloads-site.sh FILES SITE      a release: FILES goes to SITE/v<VERSION>/
#   scripts/ci/downloads-site.sh --mirror SITE   no release: every version the live site has
#
# Each version of RetroRSX reads its own folder, and publishing replaces the whole site, so the
# newest KEEP other versions are copied over from the live site first. --mirror copies them all,
# for a deploy that changes only the landing page (scripts/ci/landing-page.sh puts it in SITE).
# GitHub allows 1 GB for a site; a version takes about 250 MB.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
[ $# = 2 ] || { sed -n '2,12p' "$0"; exit 2; }
files="$1" site="$2" keep="${KEEP:-2}"
want="${VERSION:-}"; . ./versions.env; VERSION="${want:-$VERSION}"
base="${SITE_URL:-$DOWNLOADS_SITE}"
sums() { if command -v sha256sum > /dev/null; then sha256sum "$@"; else shasum -a 256 "$@"; fi; }
# The site's cache keeps a file for 10 minutes: a new address each time reads what was deployed last.
fresh="?fresh=$(date +%s)-$$"

# Copies one version from the live site and checks every file against the site's own list.
copy_version() {
  local old="$1"
  [[ "$old" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "bad version in versions.txt: $old" >&2; exit 1; }
  mkdir "$site/v$old"
  curl -fsSL --retry 3 -o "$site/v$old/files.txt" "$base/v$old/files.txt$fresh"
  awk '{print $2}' "$site/v$old/files.txt" |
    xargs -P 4 -I{} curl -fsSL --retry 3 -o "$site/v$old/{}" "$base/v$old/{}"
  ( cd "$site/v$old" && sums -c files.txt > /dev/null ) || { echo "v$old: a file differs from its checksum" >&2; exit 1; }
  echo "$old" >> "$site/versions.txt"
}

# The live site's versions.txt, newest first, into SITE/old.txt; empty before the first release.
live_versions() {
  local code
  code="$(curl -sL --retry 3 -o "$site/old.txt" -w '%{http_code}' "$base/versions.txt$fresh")"
  case "$code" in
    200) ;;
    404) : > "$site/old.txt" ;;
    *) echo "cannot read $base/versions.txt (HTTP $code)" >&2; exit 1 ;;
  esac
}

report() {
  echo "Downloads site: $(paste -sd' ' "$site/versions.txt"), $(du -sm "$site" | cut -f1) MB"
  [ "$(du -sm "$site" | cut -f1)" -lt 1000 ] || { echo "over GitHub Pages' 1 GB: lower KEEP" >&2; exit 1; }
}

# SITE is emptied first: never the folder that holds the page's template.
[ ! -e "$site/style.css" ] || { echo "$site holds the landing page's template: name another folder" >&2; exit 1; }

if [ "$files" = --mirror ]; then
  rm -rf "$site" && mkdir -p "$site"
  live_versions
  : > "$site/versions.txt"
  while read -r old; do copy_version "$old"; done < "$site/old.txt"
  rm "$site/old.txt"
  if [ -s "$site/versions.txt" ]; then
    curl -fsSL --retry 3 -o "$site/latest.txt" "$base/latest.txt$fresh"
    report
  else
    rm "$site/versions.txt"
    echo "Downloads site: no version yet"
  fi
  exit 0
fi

[ -s "$files/index-extended" ] || { echo "no index-extended in $files" >&2; exit 1; }

rm -rf "$site" && mkdir -p "$site/v$VERSION"
cp "$files"/* "$site/v$VERSION/"
( cd "$site/v$VERSION" && sums -- * ) > "$site.sums"
mv "$site.sums" "$site/v$VERSION/files.txt"
printf '%s\n' "$VERSION" > "$site/versions.txt"
# What the menu tells players of older versions (patch 0041): the version, then the changelog's
# first line as plain text.
news="$(head -n 1 "changelog/$VERSION.md" | tr -d '*`')"
[ -n "$news" ] && [ "${#news}" -le 600 ] || { echo "changelog/$VERSION.md: the first line must say what is new, in 600 characters at most" >&2; exit 1; }
printf '%s\n%s\n' "$VERSION" "$news" > "$site/latest.txt"

live_versions
# versions.txt lists the newest first.
{ grep -vxF "$VERSION" "$site/old.txt" || true; } | head -n "$keep" > "$site/keep.txt"
while read -r old; do copy_version "$old"; done < "$site/keep.txt"
rm "$site/old.txt" "$site/keep.txt"
report
