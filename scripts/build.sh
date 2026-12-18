#!/usr/bin/env bash
# Builds RetroArch for the PS3 with PSL1GHT from the pins in versions.env and cores.txt.
set -uo pipefail

usage() {
  cat >&2 <<'EOF'
usage: scripts/build.sh [--all] [--portable] [SYSTEM...]

Builds RetroArch and the cores of each SYSTEM in cores.txt (default: smoke-test),
then packs them into a PKG in dist/, and each core into its own zip in
dist/cores/. --all builds every system but smoke-test.

--portable also packs a PKG with no cores: RetroArch on its own, which starts
in the menu; cores are added later from the per-core zips.

A system's cores are tried in order of preference: the first core that builds
becomes its default, the next one its alternate. A core that fails is logged
and the next one is tried.

Environment:
  PS3DEV  the ps3toolchain install with PSL1GHT (required),
          e.g. ~/.ps3toolchain/nightly-2026-10-11/ps3dev
  JOBS    parallel jobs (default: all CPUs)
  PREBUILT  a folder of per-core zips from earlier builds (the release workflow's
          parallel jobs): cores are taken from it instead of being built, and a
          core with no zip there counts as failed
EOF
}

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build"
SRC="$BUILD/src"
LOGS="$BUILD/logs"
OUT="$BUILD/out"
RUN="$BUILD/run"
DIST="$ROOT/dist"
RA="$SRC/RetroArch"
# RetroArch built with no core, for the portable PKG.
RA_DUMMY="$SRC/RetroArch-dummy"
INFO_SRC="$SRC/libretro-core-info"

say() { printf '%s %s\n' "$(date +%H:%M:%S)" "$*" >&2; }
die() { say "error: $*"; exit 1; }

# The last lines of a failed step's log, so the reason shows without opening it.
show_tail() { say "log: $1"; tail -n 15 "$1" | sed 's/^/    /' >&2; }

# A short hash of the patches in a folder; empty when it has none.
patch_id() { cat "$1"/*.patch 2>/dev/null | shasum -a 256 | cut -c1-16; }

# Puts one commit of a repository into dir with the patches of pdir applied, or keeps dir
# if it already holds that commit with those patches. An optional fifth argument names
# other inputs built into the tree: a change in it also starts the tree afresh.
prepare() {
  local url="$1" commit="$2" dir="$3" pdir="$4" extra="${5:-}" stamp p
  case "$dir" in "$SRC"/*) ;; *) die "refusing to fetch outside $SRC: $dir" ;; esac
  stamp="$commit $(patch_id "$pdir") $TOOLCHAIN_ID $extra"
  [ "$(cat "$dir/.retroarch-ps3-stamp" 2>/dev/null)" = "$stamp" ] && return 0
  rm -rf "$dir" && mkdir -p "$dir" &&
    git -C "$dir" init -q &&
    git -C "$dir" fetch -q --depth 1 "$url" "$commit" &&
    git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD || return 1
  if [ -f "$dir/.gitmodules" ]; then
    git -C "$dir" submodule update -q --init --recursive --depth 1 || return 1
  fi
  for p in "$pdir"/*.patch; do
    [ -e "$p" ] || continue
    echo "applying $(basename "$p")"
    git -C "$dir" apply --whitespace=nowarn "$p" || { echo "$(basename "$p") does not apply"; return 1; }
  done
  printf '%s\n' "$stamp" > "$dir/.retroarch-ps3-stamp"
}

# Copies a core's free system files (system-files.txt) below dir/system.
ship_system_files() {
  local core="$1" dir="$2" c from to
  while IFS=$'\t' read -r c from to; do
    [ "$c" = "$core" ] || continue
    [ -e "$SRC/cores/$core/$from" ] || die "$core: no $from in its source"
    mkdir -p "$dir/system/$(dirname "$to")"
    cp -R "$SRC/cores/$core/$from" "$dir/system/$to"
  done < <(grep -v '^#' "$ROOT/system-files.txt")
}

# Core lines of cores.txt for one system, in order of preference.
system_lines() { grep -v '^#' "$ROOT/cores.txt" | awk -v s="$1" '$1 == s' | sort -k2,2n; }

# Builds a core's static library into $OUT/<core>.a, once per pin and arguments.
build_core() {
  local core="$1" url="$2" commit="$3" mk="$4" dir="$5" args="$6"
  # Patches go by repository, so the VICE cores share theirs.
  local pdir tree="$SRC/cores/$core" log="$LOGS/core-$core.log" lib key foreign
  pdir="$ROOT/patches/cores/$(basename "$url" .git)"
  key="$commit $args $(patch_id "$pdir") $TOOLCHAIN_ID"
  if [ -f "$OUT/$core.a" ] && [ "$(cat "$OUT/$core.a.key" 2>/dev/null)" = "$key" ]; then
    return 0
  fi
  rm -f "$OUT/$core.a" "$OUT/$core.a.key"
  say "core $core: fetching"
  prepare "$url" "$commit" "$tree" "$pdir" > "$log" 2>&1 < /dev/null ||
    { echo "fetch or patch failed" > "$RUN/$core"; show_tail "$log"; return 1; }
  say "core $core: building"
  touch "$RUN/$core.start"
  [ "$args" = "-" ] && args=""
  # $args is unquoted on purpose: it holds whole make arguments, split on spaces.
  ( cd "$tree/$dir" && $MAKE -f "$mk" platform=psl1ght $args -j"$JOBS" ) >> "$log" 2>&1 < /dev/null ||
    { echo "build failed" > "$RUN/$core"; show_tail "$log"; return 1; }
  lib="$(find "$tree" -name "${core}_libretro_psl1ght.a" -newer "$RUN/$core.start" | head -n 1)"
  [ -n "$lib" ] || lib="$(find "$tree" -name '*_libretro_psl1ght.a' -newer "$RUN/$core.start" | head -n 1)"
  # make had nothing to do: the tree is this core's own, at the same commit.
  [ -n "$lib" ] || lib="$(find "$tree" -name "${core}_libretro_psl1ght.a" | head -n 1)"
  [ -n "$lib" ] || { echo "no *_libretro_psl1ght.a produced" > "$RUN/$core"; show_tail "$log"; return 1; }
  # A Makefile that leaves CC unset compiles part of the core for the host.
  foreign="$(ppu-objdump -a "$lib" 2>&1 | grep -o 'file format [^ ]*' | grep -vc 'elf64-powerpc' || true)"
  if [ "${foreign:-0}" != 0 ]; then
    echo "host objects in the library ($foreign)" > "$RUN/$core"
    say "core $core: $foreign objects in $lib are not PowerPC"
    return 1
  fi
  cp "$lib" "$OUT/$core.a" && printf '%s\n' "$key" > "$OUT/$core.a.key"
}

# Links RetroArch with a core into $OUT/<core>_libretro_psl1ght.SELF.
link_core() {
  local core="$1"
  local log="$LOGS/link-$core.log"
  say "core $core: linking RetroArch"
  cp "$OUT/$core.a" "$RA/libretro_psl1ght.a"
  # The ELF depends only on RetroArch's objects, so a new core would not relink it.
  rm -f "$RA/retroarch_psl1ght.elf" "$RA/retroarch_psl1ght.self"
  ( cd "$RA" && CFLAGS="$RA_CFLAGS" $MAKE -f Makefile.psl1ght -j"$JOBS" "$MACHDEP" "${RA_IDS[@]}" ) > "$log" 2>&1 < /dev/null &&
    [ -f "$RA/retroarch_psl1ght.self" ] ||
    { echo "link failed" > "$RUN/$core"; show_tail "$log"; return 1; }
  cp "$RA/retroarch_psl1ght.self" "$OUT/${core}_libretro_psl1ght.SELF"
}

# Builds and links a core, at most once per run. Its result is kept in $RUN/<core>.
try_core() {
  local core="$1"
  if [ -f "$RUN/$core" ]; then
    [ "$(cat "$RUN/$core")" = ok ]
    return
  fi
  if [ -n "${PREBUILT:-}" ]; then
    if [ -f "$PREBUILT/${core}_libretro_psl1ght.zip" ]; then
      echo ok > "$RUN/$core"
      return 0
    fi
    echo "no zip in PREBUILT" > "$RUN/$core"
    return 1
  fi
  build_core "$@" && link_core "$core" || return 1
  echo ok > "$RUN/$core"
}

# Arguments.
systems=""
label=""
portable=0
while [ $# -gt 0 ]; do
  case "$1" in
    -h|--help) usage; exit 0 ;;
    --portable) portable=1 ;;
    --all)
      systems="$(grep -v '^#' "$ROOT/cores.txt" | awk '$1 != "smoke-test" && !seen[$1]++ {print $1}')"
      label=full ;;
    -*) usage; exit 2 ;;
    *) systems="$systems $1" ;;
  esac
  shift
done
[ -n "$systems" ] || [ $portable -eq 1 ] || systems=smoke-test
for s in $systems; do
  [ -n "$(system_lines "$s")" ] || die "no system '$s' in cores.txt"
done
if [ -z "$label" ] && [ -n "$systems" ]; then
  set -- $systems
  if [ $# -eq 1 ]; then label="$1"; else label=custom; fi
fi
command -v zip > /dev/null || die "zip is needed for the per-core zips"
if [ -n "${PREBUILT:-}" ]; then
  PREBUILT="$(cd "$PREBUILT" && pwd)" || die "no PREBUILT folder"
  command -v unzip > /dev/null || die "unzip is needed with PREBUILT"
fi

# Pins and toolchain.
. "$ROOT/versions.env"
[ -n "${PS3DEV:-}" ] || die "set PS3DEV to the ps3toolchain install, e.g. ~/.ps3toolchain/nightly-2026-10-11/ps3dev"
[ -x "$PS3DEV/ppu/bin/ppu-gcc" ] || die "no ppu-gcc in $PS3DEV/ppu/bin"
[ -f "$PS3DEV/ppu_rules" ] || die "no PSL1GHT in $PS3DEV (ppu_rules is missing)"
export PSL1GHT="$PS3DEV"
export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin:$PATH"
# Part of every cache key: objects from another compiler or PSL1GHT build are never reused.
psl1ght_id="$(find "$PS3DEV/ppu/lib" "$PS3DEV/ppu/include" -type f \( -name '*.a' -o -name '*.h' \) |
  LC_ALL=C sort | xargs shasum | shasum | cut -c1-16)"
TOOLCHAIN_ID="$(ppu-gcc --version | head -n 1) $PS3DEV $psl1ght_id"
if command -v gmake > /dev/null; then MAKE="gmake"; else MAKE="make"; fi
case "$($MAKE --version 2>/dev/null)" in
  "GNU Make "[4-9]*) ;;
  *) die "GNU Make 4 or newer is needed (gmake or make)" ;;
esac
JOBS="${JOBS:-$(sysctl -n hw.ncpu 2>/dev/null || nproc)}"
# With GCC 13, griffin.o's TOC is 328 bytes over the 64 KiB one object may have;
# -mno-sum-in-toc brings it to 91%.
MACHDEP="MACHDEP=-D__PSL1GHT__ -D__PS3__ -mcpu=cell -mno-sum-in-toc"
# The release's identity (versions.env): the frontend's install and user folders through
# CFLAGS, which RetroArch's makefiles only add to, and the launcher's IDs through make.
# Network commands (UDP 55355) for testing on a PS3; off until network_cmd_enable is set.
RA_FEATURES="-DHAVE_COMMAND -DHAVE_NETWORK_CMD"
RA_IDENTITY="$NAME $TITLE_ID $CONTENT_ID $USER_DIR $RA_FEATURES"
RA_CFLAGS="-DEMULATOR_CONTENT_DIR=\\\"$TITLE_ID\\\" -DPS3_USER_DIR_NAME=\\\"$USER_DIR\\\" $RA_FEATURES"
RA_IDS=("APPID=$TITLE_ID" "CONTENTID=$CONTENT_ID" "TITLE=$NAME")
# PARAM.SFO's APP_VER (XX.YY) from VERSION: 0.1.0 is 00.10, 1.2.3 is 01.23.
IFS=. read -r v_major v_minor v_patch v_rest <<< "$VERSION"
case "$v_major $v_minor $v_patch ${v_rest:-}" in
  [0-9]*" "[0-9]" "[0-9]" ") APP_VER="$(printf '%02d.%d%d' "$((10#$v_major))" "$v_minor" "$v_patch")" ;;
  *) die "VERSION must be MAJOR.MINOR.PATCH with MINOR and PATCH below 10, not $VERSION" ;;
esac
PKG_BASE="$DIST/$(printf '%s' "$NAME" | tr '[:upper:]' '[:lower:]')-$VERSION"

mkdir -p "$SRC/cores" "$LOGS" "$OUT" "$DIST"
rm -rf "$RUN" && mkdir -p "$RUN"
say "PS3DEV $PS3DEV: $(ppu-gcc --version | head -n 1)"

# RetroArch at the pin, with patches/retroarch applied. Kept between runs while the pin and patches stay the same.
say "RetroArch ${RETROARCH_COMMIT:0:7}: preparing"
prepare "$RETROARCH_REPO" "$RETROARCH_COMMIT" "$RA" "$ROOT/patches/retroarch" "$RA_IDENTITY" > "$LOGS/retroarch-fetch.log" 2>&1 < /dev/null ||
  { show_tail "$LOGS/retroarch-fetch.log"; die "could not fetch or patch RetroArch"; }

prepare "$CORE_INFO_REPO" "$CORE_INFO_COMMIT" "$INFO_SRC" "$ROOT/patches/core-info" > "$LOGS/core-info-fetch.log" 2>&1 < /dev/null ||
  { show_tail "$LOGS/core-info-fetch.log"; die "could not fetch libretro-core-info"; }

say "salamander (EBOOT.BIN): building"
( cd "$RA" && CFLAGS="$RA_CFLAGS" $MAKE -f Makefile.psl1ght.salamander -j"$JOBS" "${RA_IDS[@]}" ) > "$LOGS/salamander.log" 2>&1 < /dev/null &&
  [ -f "$RA/pkg/psl1ght/pkg/USRDIR/EBOOT.BIN" ] ||
  { show_tail "$LOGS/salamander.log"; die "the salamander build failed"; }

# A fresh stage: RetroArch's committed PKG template and the launcher (salamander).
new_stage() {
  local stage="$1"
  rm -rf "$stage" "$BUILD/template" && mkdir -p "$BUILD/template"
  git -C "$RA" archive HEAD pkg/psl1ght/pkg | tar -x -C "$BUILD/template" || die "could not copy the PKG template"
  mv "$BUILD/template/pkg/psl1ght/pkg" "$stage"
  mkdir -p "$stage/USRDIR/cores" "$stage/USRDIR/info"
  cp "$RA/pkg/psl1ght/pkg/USRDIR/EBOOT.BIN" "$stage/USRDIR/EBOOT.BIN"
  # Per-core overrides RetroArch copies to a user's config folder on first use.
  cp -R "$ROOT/defaults" "$stage/USRDIR/defaults"
  # RetroRSX's own XMB icon and background (scripts/art/make-art.py draws them).
  cp "$ROOT/assets/ICON0.PNG" "$ROOT/assets/PIC1.PNG" "$stage/"
  # The XMB's title and ID: RetroArch's PARAM.SFO with only those two changed.
  sfo --toxml "$stage/PARAM.SFO" "$BUILD/template/param.xml" > /dev/null &&
    sed -i.bak "s|\(name=\"APP_VER\" type=\"string\">\)[^<]*<|\1$APP_VER<|" "$BUILD/template/param.xml" &&
    grep -q ">$APP_VER<" "$BUILD/template/param.xml" &&
    sfo --fromxml --title="$NAME" --appid="$TITLE_ID" "$BUILD/template/param.xml" "$stage/PARAM.SFO" > /dev/null ||
    die "could not write PARAM.SFO"
}

pack() {
  local stage="$1" pkg_file="$2"
  rm -f "$pkg_file"
  pkg --contentid "$CONTENT_ID" "$stage/" "$pkg_file" > "$LOGS/pkg.log" 2>&1 ||
    { show_tail "$LOGS/pkg.log"; die "packing $(basename "$pkg_file") failed"; }
  say "done: $pkg_file ($(du -h "$pkg_file" | cut -f1 | tr -d ' '))"
}

if [ -n "$systems" ]; then
  # Each system: the first core that builds is the default, the next the alternate.
  results="$DIST/results.tsv"
  printf 'system\trank\tcore\tresult\trole\n' > "$results"
  ship=""
  for s in $systems; do
    found=0
    while read -r system rank core url _branch commit mk dir args; do
      if [ $found -ge 2 ]; then
        printf '%s\t%s\t%s\tnot tried\t-\n' "$system" "$rank" "$core" >> "$results"
        continue
      fi
      if try_core "$core" "$url" "$commit" "$mk" "$dir" "$args"; then
        found=$((found + 1))
        if [ $found -eq 1 ]; then role=default; else role=alternate; fi
        printf '%s\t%s\t%s\tok\t%s\n' "$system" "$rank" "$core" "$role" >> "$results"
        case " $ship " in *" $core "*) ;; *) ship="$ship $core" ;; esac
        say "$system: $core is the $role"
      else
        printf '%s\t%s\t%s\t%s\t-\n' "$system" "$rank" "$core" "$(cat "$RUN/$core")" >> "$results"
        say "$system: $core failed ($(cat "$RUN/$core"))"
      fi
    done < <(system_lines "$s")
    [ $found -gt 0 ] || say "$s: no core built, left out"
  done
  [ -n "$ship" ] || die "no core built; nothing to package (see $results)"

  # The PKG with the cores, and each core as a zip laid out like USRDIR.
  stage="$BUILD/stage"
  new_stage "$stage"
  rm -rf "$DIST/cores" && mkdir -p "$DIST/cores"
  for core in $ship; do
    if [ -n "${PREBUILT:-}" ]; then
      # A zip is laid out like USRDIR: the core, its info file and its system files.
      cp "$PREBUILT/${core}_libretro_psl1ght.zip" "$DIST/cores/" &&
        unzip -q -o "$DIST/cores/${core}_libretro_psl1ght.zip" -d "$stage/USRDIR" ||
        die "unpacking $core's zip failed"
      continue
    fi
    zipdir="$BUILD/zip/$core"
    rm -rf "$zipdir" && mkdir -p "$zipdir/cores" "$zipdir/info"
    cp "$OUT/${core}_libretro_psl1ght.SELF" "$stage/USRDIR/cores/"
    cp "$OUT/${core}_libretro_psl1ght.SELF" "$zipdir/cores/"
    if [ -f "$INFO_SRC/${core}_libretro.info" ]; then
      cp "$INFO_SRC/${core}_libretro.info" "$stage/USRDIR/info/"
      cp "$INFO_SRC/${core}_libretro.info" "$zipdir/info/"
    else
      say "warning: no ${core}_libretro.info in libretro-core-info"
    fi
    ship_system_files "$core" "$stage/USRDIR"
    ship_system_files "$core" "$zipdir"
    ( cd "$zipdir" && zip -q -r "$DIST/cores/${core}_libretro_psl1ght.zip" . ) ||
      die "zipping $core failed"
  done
  pack "$stage" "$PKG_BASE-$label.pkg"
  say "results: $results"
fi

if [ $portable -eq 1 ]; then
  # RetroArch with no core, built in a tree of its own: HAVE_STATIC_DUMMY changes griffin.o.
  say "RetroArch with no core: preparing"
  prepare "$RETROARCH_REPO" "$RETROARCH_COMMIT" "$RA_DUMMY" "$ROOT/patches/retroarch" "$RA_IDENTITY" > "$LOGS/retroarch-dummy-fetch.log" 2>&1 < /dev/null ||
    { show_tail "$LOGS/retroarch-dummy-fetch.log"; die "could not fetch or patch RetroArch"; }
  say "RetroArch with no core: building"
  ( cd "$RA_DUMMY" && CFLAGS="$RA_CFLAGS" $MAKE -f Makefile.psl1ght -j"$JOBS" HAVE_STATIC_DUMMY=1 "$MACHDEP" "${RA_IDS[@]}" ) > "$LOGS/retroarch-dummy.log" 2>&1 < /dev/null &&
    [ -f "$RA_DUMMY/retroarch_psl1ght.self" ] ||
    { show_tail "$LOGS/retroarch-dummy.log"; die "the build of RetroArch with no core failed"; }
  # Salamander starts the first executable in USRDIR/cores; this one opens the menu.
  stage="$BUILD/stage-portable"
  new_stage "$stage"
  cp "$RA_DUMMY/retroarch_psl1ght.self" "$stage/USRDIR/cores/retroarch_libretro_psl1ght.SELF"
  pack "$stage" "$PKG_BASE-portable.pkg"
fi
