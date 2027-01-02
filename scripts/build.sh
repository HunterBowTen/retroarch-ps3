#!/usr/bin/env bash
# Builds RetroArch for the PS3 with PSL1GHT from the pins in versions.env and cores.txt.
set -uo pipefail

usage() {
  cat >&2 <<'EOF'
usage: scripts/build.sh [--all] [--portable] [--retroarch DIR] [SYSTEM...]

Builds RetroArch and the cores of each SYSTEM in cores.txt (default: smoke-test),
then packs them into a PKG in dist/, and each core into its own zip in
dist/cores/. --all builds every system but smoke-test.

--portable also packs a PKG with no cores: RetroArch on its own, which starts
in the menu; cores are added later from the per-core zips, or from the menu
(Online Updater > Core Downloader) out of the dist/updater files.

--retroarch builds RetroArch from a local clone instead of the pinned commit, with
its uncommitted changes and new files. The clone itself is not touched. For testing
only: the packages are named -local, and the release workflow refuses it.

A system's cores are tried in order of preference: the first core that builds
becomes its default, the next one its alternate. A core that fails is logged
and the next one is tried.

Environment:
  AVTAP   1 for a debug build whose sound and video can be measured over the network
          (docs/internal/live-av.md). Needs --retroarch. Packages go to build/avtap,
          never to dist/: anyone on the network could listen in
  PS3DEV  the ps3toolchain install with PSL1GHT (required),
          e.g. ~/.ps3toolchain/nightly-2026-10-11/ps3dev
  JOBS    parallel jobs (default: half the CPUs)
  PREBUILT  a folder of per-core zips from earlier builds (the release workflow's
          parallel jobs): cores are taken from it instead of being built, and a
          core with no zip there counts as failed
  USE_CCACHE  0 not to compile RetroArch through ccache, which is used whenever it
          is installed (the release workflow keeps its cache between runs).
          Builds made from the cache show the build date of the first compile
          in the menu.
  GRIFFIN_PARTS  how many objects RetroArch's griffin.c is cut into, compiled
          side by side (default 8; 1 builds it whole)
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
ASSETS_SRC="$SRC/retroarch-assets"
BEZELS_SRC="$SRC/overlay-borders"
LIBNTFS_SRC="$SRC/libntfs_ext"
FATFS_SRC="$SRC/fatfs"
# The NTFS and exFAT library RetroArch links (build_usb_drives).
USB_DRIVES="$OUT/usb-drives"

say() { printf '%s %s\n' "$(date +%H:%M:%S)" "$*" >&2; }
die() { say "error: $*"; exit 1; }

# The last lines of a failed step's log, so the reason shows without opening it.
show_tail() { say "log: $1"; tail -n 15 "$1" | sed 's/^/    /' >&2; }

# A short hash of the patches in a folder; empty when it has none.
patch_id() { [ -n "$1" ] && cat "$1"/*.patch 2>/dev/null | shasum -a 256 | cut -c1-16; }

# Puts one commit of a repository into dir with the patches of pdir applied, or keeps dir
# if it already holds that commit with those patches (pdir may be empty). An optional fifth argument names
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
  for p in ${pdir:+"$pdir"/*.patch}; do
    [ -e "$p" ] || continue
    echo "applying $(basename "$p")"
    git -C "$dir" apply --whitespace=nowarn "$p" || { echo "$(basename "$p") does not apply"; return 1; }
  done
  printf '%s\n' "$stamp" > "$dir/.retroarch-ps3-stamp"
}

# RetroArch into dir: the pinned commit of our branch, which holds RetroRSX's changes, or
# with --retroarch the local clone's files. An unchanged clone is not copied again.
prepare_retroarch() {
  local dir="$1" from="$RETROARCH_DIR" head state stamp
  if [ -z "$from" ]; then
    prepare "$RETROARCH_REPO" "$RETROARCH_COMMIT" "$dir" "" "$RA_IDENTITY"
    return
  fi
  case "$dir" in "$SRC"/*) ;; *) die "refusing to copy outside $SRC: $dir" ;; esac
  head="$(git -C "$from" rev-parse HEAD)" || return 1
  state="$( { git -C "$from" diff --binary HEAD
    git -C "$from" ls-files -z -o --exclude-standard | ( cd "$from" && xargs -0 shasum ); } |
    shasum -a 256 | cut -c1-16)"
  stamp="local $head $state $TOOLCHAIN_ID $RA_IDENTITY"
  [ "$(cat "$dir/.retroarch-ps3-stamp" 2>/dev/null)" = "$stamp" ] && return 0
  rm -rf "$dir" && mkdir -p "$dir" &&
    git -C "$dir" init -q &&
    git -C "$dir" fetch -q --depth 1 "$from" "$head" &&
    git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD || return 1
  if ! git -C "$from" diff --quiet HEAD; then
    git -C "$from" diff --binary HEAD | git -C "$dir" apply --whitespace=nowarn || return 1
  fi
  if [ -n "$(git -C "$from" ls-files -o --exclude-standard | head -n 1)" ]; then
    ( cd "$from" && git ls-files -z -o --exclude-standard | tar -c --null -T - -f - ) | tar -x -C "$dir" -f - || return 1
  fi
  printf '%s\n' "$stamp" > "$dir/.retroarch-ps3-stamp"
}

# Fetches only the Ozone menu, the XMB Monochrome theme, RGUI's fonts and the menu sounds of retroarch-assets (the whole repository is large).
fetch_assets() {
  local dir="$ASSETS_SRC" stamp="$ASSETS_COMMIT ozone xmb/monochrome rgui/font sounds"
  case "$dir" in "$SRC"/*) ;; *) die "refusing to fetch outside $SRC: $dir" ;; esac
  [ "$(cat "$dir/.retroarch-ps3-stamp" 2>/dev/null)" = "$stamp" ] && return 0
  rm -rf "$dir" && mkdir -p "$dir" &&
    git -C "$dir" init -q &&
    git -C "$dir" sparse-checkout set ozone xmb/monochrome rgui/font sounds &&
    git -C "$dir" fetch -q --depth 1 --filter=blob:none "$ASSETS_REPO" "$ASSETS_COMMIT" &&
    git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD || return 1
  printf '%s\n' "$stamp" > "$dir/.retroarch-ps3-stamp"
}

# Fetches one bezel set of overlay-borders (the whole repository is 265 MB).
fetch_bezels() {
  local dir="$BEZELS_SRC" stamp="$BEZELS_COMMIT NyNy77 1080 Bezel"
  case "$dir" in "$SRC"/*) ;; *) die "refusing to fetch outside $SRC: $dir" ;; esac
  [ "$(cat "$dir/.retroarch-ps3-stamp" 2>/dev/null)" = "$stamp" ] && return 0
  rm -rf "$dir" && mkdir -p "$dir" &&
    git -C "$dir" init -q &&
    git -C "$dir" sparse-checkout set "16x9 Collections/NyNy77 1080 Bezel" &&
    git -C "$dir" fetch -q --depth 1 --filter=blob:none "$BEZELS_REPO" "$BEZELS_COMMIT" &&
    git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD || return 1
  printf '%s\n' "$stamp" > "$dir/.retroarch-ps3-stamp"
}

# Builds the NTFS and exFAT library (src/usb-drives with libntfs_ext and FatFs) into
# $USB_DRIVES: libps3usbdrives.a and include/ps3_usb_drives.h, once per pin and source.
build_usb_drives() {
  local obj="$BUILD/usb-drives-obj" log="$LOGS/usb-drives.log" key f n ntfs="$LIBNTFS_SRC/MGZ/lib/libntfs_ext"
  # libntfs_ext with its own Makefile's options (warnings off: it is not ours), but -O2:
  # GCC 13 crashes at -Os (rs6000_savres_routine_name, as in docs/internal/toc-limit.md);
  # and -fgnu89-inline: its "extern __inline__" helpers would otherwise be defined in
  # every object. The rest with ours.
  local ntfs_cflags="-O2 -mcpu=cell -fno-builtin -fno-exceptions -DBIGENDIAN -DPS3_GEKKO -DHAVE_CONFIG_H -ffreestanding --std=gnu99 -fgnu89-inline -w -I$ntfs/include -I$ntfs/source -I$PS3DEV/ppu/include"
  local own_cflags="-O2 -mcpu=cell -Wall -std=gnu99 -I$obj/fatfs -I$obj/inc -I$ROOT/src/usb-drives -I$PS3DEV/ppu/include"
  key="$LIBNTFS_COMMIT $(patch_id "$ROOT/patches/libntfs_ext") $FATFS_SHA256 $(cat "$ROOT"/src/usb-drives/* | shasum -a 256 | cut -c1-16) no-ps3_io $ntfs_cflags $own_cflags $TOOLCHAIN_ID"
  if [ -f "$USB_DRIVES/libps3usbdrives.a" ] && [ "$(cat "$USB_DRIVES/key" 2>/dev/null)" = "$key" ]; then
    return 0
  fi
  say "NTFS and exFAT drives: building"
  "$ROOT/scripts/fetch-usb-drives.sh" "$SRC" > "$log" 2>&1 < /dev/null ||
    { show_tail "$log"; return 1; }
  rm -rf "$obj" "$USB_DRIVES" && mkdir -p "$obj/fatfs" "$obj/inc" "$USB_DRIVES/include" || return 1
  # FatFs beside our ffconf.h, so ff.h finds ours; libntfs_ext's two headers we use, apart
  # from its sources' other headers.
  for f in ff.c ff.h ffunicode.c ffsystem.c diskio.h; do
    cp "$FATFS_SRC/source/$f" "$obj/fatfs/" || return 1
  done
  cp "$ROOT/src/usb-drives/ffconf.h" "$obj/fatfs/" &&
    cp "$ntfs/include/ntfs.h" "$ntfs/source/storage.h" "$obj/inc/" || return 1
  # Compiled by a makefile, so make runs them side by side.
  {
    printf 'NTFS_CFLAGS := %s\nOWN_CFLAGS := %s\n' "$ntfs_cflags" "$own_cflags"
    n=""
    # ps3_io.c is left out: ntfsinternal.c includes it.
    for f in "$ntfs"/source/*.c; do
      [ "$(basename "$f")" = ps3_io.c ] && continue
      printf 'ntfs-%s.o: %s\n\tppu-gcc $(NTFS_CFLAGS) -c $< -o $@\n' "$(basename "$f" .c)" "$f"
      n="$n ntfs-$(basename "$f" .c).o"
    done
    for f in "$obj"/fatfs/*.c "$ROOT"/src/usb-drives/*.c; do
      printf 'own-%s.o: %s\n\tppu-gcc $(OWN_CFLAGS) -c $< -o $@\n' "$(basename "$f" .c)" "$f"
      n="$n own-$(basename "$f" .c).o"
    done
    printf 'libps3usbdrives.a:%s\n\tppu-ar rcs $@ $^\n' "$n"
  } > "$obj/Makefile"
  ( cd "$obj" && $MAKE -j"$JOBS" libps3usbdrives.a ) >> "$log" 2>&1 < /dev/null ||
    { show_tail "$log"; return 1; }
  cp "$obj/libps3usbdrives.a" "$USB_DRIVES/" &&
    cp "$ROOT/src/usb-drives/ps3_usb_drives.h" "$USB_DRIVES/include/" &&
    printf '%s\n' "$key" > "$USB_DRIVES/key"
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
  # NotDC's libretro side is ours, and it draws through RetroArch's RSX interface.
  if [ "$core" = notdc ]; then
    key="$key $(cat "$ROOT"/src/dreamcast-core/* "$RA/libretro-common/include/libretro_rsx.h" | shasum -a 256 | cut -c1-16)"
  fi
  # So is Salsa64's (Nintendo 64), with the compiled shaders of its graphics library.
  if [ "$core" = salsa64 ]; then
    key="$key $(cat "$ROOT"/src/n64-core/* "$ROOT"/third_party/rsxkit-shaders/* "$RA/libretro-common/include/libretro_rsx.h" | shasum -a 256 | cut -c1-16)"
  fi
  if [ -f "$OUT/$core.a" ] && [ "$(cat "$OUT/$core.a.key" 2>/dev/null)" = "$key" ] &&
     { [ "$core" != salsa64 ] || [ -f "$OUT/$core.ld" ]; }; then
    # The library may come from another run's cache, without its source, which holds the
    # system files that ship_system_files copies.
    if grep -v '^#' "$ROOT/system-files.txt" | cut -f1 | grep -qxF "$core"; then
      prepare "$url" "$commit" "$tree" "$pdir" > "$log" 2>&1 < /dev/null ||
        { echo "fetch or patch failed" > "$RUN/$core"; show_tail "$log"; return 1; }
    fi
    say "core $core: built before, unchanged"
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
  # RETRORSX and RETROARCH: for a core whose libretro side is in src/ (NotDC).
  ( cd "$tree/$dir" && RETRORSX="$ROOT" RETROARCH="$RA" $MAKE -f "$mk" platform=psl1ght $args -j"$JOBS" ) >> "$log" 2>&1 < /dev/null ||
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
  # Salsa64's linker script for its code cache goes with the library: link_core needs it, and a
  # library from another run's cache comes without its source.
  if [ "$core" = salsa64 ]; then
    cp "$tree/mk/rec-cache.ld" "$OUT/$core.ld" || { echo "no mk/rec-cache.ld" > "$RUN/$core"; return 1; }
  fi
  cp "$lib" "$OUT/$core.a" && printf '%s\n' "$key" > "$OUT/$core.a.key"
}

# RetroArch's objects for make (OBJ=...), from the tree $1 and its extra make arguments:
# griffin.o, all of RetroArch in one compile on one CPU core, cut into $GRIFFIN_PARTS
# objects that make compiles side by side (scripts/split-griffin.py).
ra_obj() {
  local dir="$1" parts objs cmd
  shift
  objs="$(cd "$dir" && CFLAGS="$RA_CFLAGS" $MAKE -s -f Makefile.psl1ght info "$MACHDEP" "$@" | sed -n 's/^OBJ: //p')" &&
    [ -n "$objs" ] || return 1
  if [ "$GRIFFIN_PARTS" -gt 1 ]; then
    # griffin.c through the preprocessor with the build's own command: the code each line
    # gives the compiler, which the parts are balanced by
    cmd="$(cd "$dir" && CFLAGS="$RA_CFLAGS" $MAKE -n -B V=1 -f Makefile.psl1ght griffin/griffin.o "$MACHDEP" "$@" |
      grep -- '-c griffin/griffin.c')" && [ -n "$cmd" ] || return 1
    cmd="${cmd/-c griffin\/griffin.c/-E griffin/griffin.c}"
    ( cd "$dir" && eval "${cmd/-o griffin\/griffin.o/-o griffin/griffin.i}" ) || return 1
    parts="$(python3 -I "$ROOT/scripts/split-griffin.py" "$dir/griffin/griffin.c" "$GRIFFIN_PARTS" "$dir/griffin/griffin.i")" || return 1
    objs="${objs/griffin\/griffin.o/$parts}"
  fi
  printf 'OBJ=%s\n' "$objs"
}

# The external emulators' launchers: src/external-emulators, one small SELF per info file
# there, into $EXTERNAL_OUT. They sit among the cores, so the RetroArch tree $1 must know
# not to start with one (retrorsx/external.h); an older pin gets none.
EXTERNAL_OUT="$BUILD/external-emulators"
build_external() {
  local src="$ROOT/src/external-emulators" log="$LOGS/external-emulators.log" info id cflags key
  if [ ! -f "$1/retrorsx/external.h" ]; then
    say "external emulators: left out, this RetroArch has no retrorsx/external.h"
    rm -rf "$EXTERNAL_OUT" && mkdir -p "$EXTERNAL_OUT"
    return
  fi
  cflags="-O2 -mcpu=cell -Wall -std=gnu99 -I$PS3DEV/ppu/include -DRETRORSX_ID=\"$TITLE_ID\""
  key="$(cat "$src"/*.[ch] "$src"/info/* 2>/dev/null | shasum -a 256 | cut -c1-16) $cflags $TOOLCHAIN_ID"
  [ "$(cat "$EXTERNAL_OUT/key" 2>/dev/null)" = "$key" ] && return 0
  say "external emulators: building the launchers"
  rm -rf "$EXTERNAL_OUT" && mkdir -p "$EXTERNAL_OUT/obj" && : > "$log" || return 1
  for info in "$src"/info/external_*_libretro.info; do
    [ -f "$info" ] || continue  # none in this release: the Nintendo 64 is a core
    id="$(basename "$info" _libretro.info)"
    # shellcheck disable=SC2086
    ppu-gcc $cflags -DEMULATOR="\"${id#external_}\"" "$src"/*.c -L"$PS3DEV/ppu/lib" \
        -lrsx -lgcm_sys -lnp -lsysutil -lsysmodule -lio -llv2 -lrt -lm -o "$EXTERNAL_OUT/obj/$id.elf" >> "$log" 2>&1 &&
      ppu-strip "$EXTERNAL_OUT/obj/$id.elf" >> "$log" 2>&1 &&
      sprxlinker "$EXTERNAL_OUT/obj/$id.elf" >> "$log" 2>&1 &&
      make_self "$EXTERNAL_OUT/obj/$id.elf" "$EXTERNAL_OUT/${id}_libretro_psl1ght.SELF" >> "$log" 2>&1 ||
      { show_tail "$log"; return 1; }
  done
  printf '%s\n' "$key" > "$EXTERNAL_OUT/key"
}

# A core's info file: our own for a core whose libretro side is in src/, else libretro's.
core_info() {
  local own
  own="$(ls "$ROOT"/src/*/"$1"_libretro.info 2>/dev/null | head -n 1)"
  if [ -n "$own" ]; then printf '%s\n' "$own"; else printf '%s\n' "$INFO_SRC/$1_libretro.info"; fi
}

# Links RetroArch with a core into $OUT/<core>_libretro_psl1ght.SELF.
link_core() {
  local core="$1" ld
  local log="$LOGS/link-$core.log"
  local extra=()
  say "core $core: linking RetroArch"
  cp "$OUT/$core.a" "$RA/libretro_psl1ght.a"
  # The ELF depends only on RetroArch's objects, so a new core would not relink it.
  rm -f "$RA/retroarch_psl1ght.elf" "$RA/retroarch_psl1ght.self"
  if [ "$core" = salsa64 ]; then
    # The recompiler's code cache for HEN: 32 MB at the end of the text segment, the one place where HEN lets a
    # program write code. Salsa64's linker script puts it there (docs/internal/n64-core-memory.md).
    ld="$(cd "$RA" && $MAKE -s -f Makefile.psl1ght info "$MACHDEP" | sed -n 's/^LDFLAGS: //p')" && [ -n "$ld" ] ||
      { echo "link failed" > "$RUN/$core"; return 1; }
    extra=("LDFLAGS=$ld -T $OUT/$core.ld -T lv2.ld")
  fi
  ( cd "$RA" && CFLAGS="$RA_CFLAGS" $MAKE -f Makefile.psl1ght -j"$JOBS" "$MACHDEP" "$RA_OBJ" "${RA_IDS[@]}" ${RA_CC[@]+"${RA_CC[@]}"} ${extra[@]+"${extra[@]}"} ) > "$log" 2>&1 < /dev/null &&
    [ -f "$RA/retroarch_psl1ght.self" ] ||
    { echo "link failed" > "$RUN/$core"; show_tail "$log"; return 1; }
  cp "$RA/retroarch_psl1ght.self" "$OUT/${core}_libretro_psl1ght.SELF"
}

# Writes the downloads that are not in the packages to dist/updater: the bezels
# (bezels.zip, patch 0027) and the libretro-thumbnails name lists that patch 0015 matches
# box art against, as names-<system, "_" for " ">.txt, which RetroRSX fetches the first
# time it looks for a system's box art.
updater_extras() {
  local f name
  mkdir -p "$DIST/updater" && cp "$BUILD/bezels.zip" "$DIST/updater/bezels.zip" || return 1
  for f in "$ROOT"/assets/thumbnail-names/*.txt; do
    name="$(basename "$f" .txt)"
    cp "$f" "$DIST/updater/names-${name// /_}.txt" || return 1
  done
}

# Writes the menu's language packs (patch 0025) to dist/updater, from the RetroArch tree $1:
# its makefile compiles one object per language with the build's own flags.
langs_done=0
lang_packs() {
  local dir="$1" targets
  [ $langs_done -eq 0 ] || return 0
  targets="$(python3 -I "$ROOT/scripts/lang-packs.py" targets "$dir")" || return 1
  # shellcheck disable=SC2086
  ( cd "$dir" && CFLAGS="$RA_CFLAGS" $MAKE -f Makefile.psl1ght -j"$JOBS" $targets "$MACHDEP" "${RA_IDS[@]}" ${RA_CC[@]+"${RA_CC[@]}"} ) > "$LOGS/lang-packs.log" 2>&1 < /dev/null ||
    { show_tail "$LOGS/lang-packs.log"; return 1; }
  mkdir -p "$DIST/updater" && python3 -I "$ROOT/scripts/lang-packs.py" pack "$dir" "$DIST/updater" >&2 || return 1
  langs_done=1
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
RETROARCH_DIR=""
while [ $# -gt 0 ]; do
  case "$1" in
    -h|--help) usage; exit 0 ;;
    --portable) portable=1 ;;
    --retroarch)
      [ $# -ge 2 ] || { usage; exit 2; }
      RETROARCH_DIR="$2"
      shift ;;
    --all)
      systems="$(grep -v '^#' "$ROOT/cores.txt" | awk '$1 != "smoke-test" && !seen[$1]++ {print $1}')"
      label=full ;;
    -*) usage; exit 2 ;;
    *) systems="$systems $1" ;;
  esac
  shift
done
[ -n "$systems" ] || [ $portable -eq 1 ] || systems=smoke-test
STAGE="$BUILD/stage"
if [ "${AVTAP:-0}" = 1 ]; then
  [ -n "$RETROARCH_DIR" ] || die "AVTAP=1 is for local tests: it needs --retroarch"
  DIST="$BUILD/avtap"
  STAGE="$BUILD/avtap/stage"
fi
for s in $systems; do
  [ -n "$(system_lines "$s")" ] || die "no system '$s' in cores.txt"
done
if [ -z "$label" ] && [ -n "$systems" ]; then
  set -- $systems
  if [ $# -eq 1 ]; then label="$1"; else label=custom; fi
fi
command -v zip > /dev/null || die "zip is needed for the per-core zips"
command -v unzip > /dev/null || die "unzip is needed (FatFs's release, PREBUILT)"
if [ -n "${PREBUILT:-}" ]; then
  PREBUILT="$(cd "$PREBUILT" && pwd)" || die "no PREBUILT folder"
fi

# Pins and toolchain.
. "$ROOT/versions.env"
if [ -n "$RETROARCH_DIR" ]; then
  [ -z "${GITHUB_ACTIONS:-}" ] || die "--retroarch is for local tests: a release builds the pinned commit"
  RETROARCH_DIR="$(git -C "$RETROARCH_DIR" rev-parse --show-toplevel 2>/dev/null)" ||
    die "--retroarch needs a git clone of RetroArch"
  # build/src is replaced by the copy, so the source cannot be in there.
  case "$RETROARCH_DIR/" in "$BUILD"/*) die "--retroarch needs your own clone, not a folder in build/" ;; esac
  [ -f "$RETROARCH_DIR/Makefile.psl1ght" ] || die "no RetroArch in $RETROARCH_DIR"
  git -C "$RETROARCH_DIR" merge-base --is-ancestor "$RETROARCH_COMMIT" HEAD 2>/dev/null ||
    die "$RETROARCH_DIR is not on a branch with RetroRSX's changes (${RETROARCH_COMMIT:0:7}): switch it to retrorsx"
fi
[ -n "${PS3DEV:-}" ] || die "set PS3DEV to the ps3toolchain install, e.g. ~/.ps3toolchain/nightly-2026-10-11/ps3dev"
[ -x "$PS3DEV/ppu/bin/ppu-gcc" ] || die "no ppu-gcc in $PS3DEV/ppu/bin"
[ -f "$PS3DEV/ppu_rules" ] || die "no PSL1GHT in $PS3DEV (ppu_rules is missing)"
export PSL1GHT="$PS3DEV"
export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin:$PATH"
# Part of every cache key: objects from another compiler or PSL1GHT build are never reused.
psl1ght_id="$(find "$PS3DEV/ppu/lib" "$PS3DEV/ppu/include" -type f \( -name '*.a' -o -name '*.h' \) |
  LC_ALL=C sort | xargs shasum | shasum | cut -c1-16)"
TOOLCHAIN_ID="$(ppu-gcc --version | head -n 1) $PS3DEV $psl1ght_id"
# RetroArch's make arguments for its compilers: ccache wrappers when ccache is installed
# (USE_CCACHE=0 turns it off), else none. With griffin in parts, a change to one file
# recompiles only its part: the others come out of the cache.
RA_CC=()
if [ -z "${USE_CCACHE:-}" ]; then
  if command -v ccache > /dev/null; then USE_CCACHE=1; else USE_CCACHE=0; fi
fi
if [ "$USE_CCACHE" = 1 ]; then
  # Given to make as CC and CXX: PSL1GHT's rules put the toolchain first on PATH, so a
  # wrapper on PATH would never run. Only RetroArch, a few long compiles, uses it.
  command -v ccache > /dev/null || die "USE_CCACHE=1 needs ccache"
  wrap="$BUILD/ccache-bin"
  mkdir -p "$wrap"
  for tool in ppu-gcc ppu-g++; do
    printf '#!/bin/sh\nexec ccache "%s" "$@"\n' "$PS3DEV/ppu/bin/$tool" > "$wrap/$tool"
    chmod +x "$wrap/$tool"
  done
  RA_CC=("CC=$wrap/ppu-gcc" "CXX=$wrap/ppu-g++")
  # RetroArch puts __DATE__ in its menu: without this, ccache never caches those files.
  export CCACHE_SLOPPINESS="${CCACHE_SLOPPINESS:-time_macros}"
  export CCACHE_BASEDIR="${CCACHE_BASEDIR:-$ROOT}"
  say "compiling through ccache ($(ccache --version | head -n 1))"
fi
if command -v gmake > /dev/null; then MAKE="gmake"; else MAKE="make"; fi
case "$($MAKE --version 2>/dev/null)" in
  "GNU Make "[4-9]*) ;;
  *) die "GNU Make 4 or newer is needed (gmake or make)" ;;
esac
# Half the CPU cores by default, so a build leaves the Mac usable; JOBS=N to change it.
JOBS="${JOBS:-$(( ($(sysctl -n hw.ncpu 2>/dev/null || nproc) + 1) / 2 ))}"
# griffin.c in 8 parts: about 2 minutes instead of 6 on the test Mac with 4 jobs, and a
# change to one file recompiles one part, most in under a minute. GRIFFIN_PARTS=1 builds
# it whole.
GRIFFIN_PARTS="${GRIFFIN_PARTS:-8}"
# griffin.o holds all of RetroArch, and one object's TOC may not pass 64 KiB.
# ps3toolchain's GCC adds -fdata-sections to every compile, so each variable and
# string takes its own TOC entry; -fno-data-sections -fno-merge-constants let them
# share (patch 0018 keeps sinc_resampler.c's pragma from undoing the second).
# Together with -mno-sum-in-toc that takes griffin.o from 96% of the TOC to about
# a quarter. See docs/internal/toc-limit.md.
MACHDEP="MACHDEP=-D__PSL1GHT__ -D__PS3__ -mcpu=cell -mno-sum-in-toc -fno-data-sections -fno-merge-constants"
# The release's identity (versions.env): the frontend's install and user folders through
# CFLAGS, which RetroArch's makefiles only add to, and the launcher's IDs through make.
# Network commands (UDP 55355) for testing on a PS3; off until network_cmd_enable is set.
RA_FEATURES="-DHAVE_COMMAND -DHAVE_NETWORK_CMD"
# Features RetroArch has but its PS3 makefile leaves out. Menu languages would add 2.2 MB to
# every core's SELF, so they are packs (below); run-ahead, cloud sync of saves (WebDAV) and menu sounds (the mixer with the Vorbis
# and WAV decoders) add 0.4 MB together. Not -DHAVE_LIBRETRODB: a database scan rewrites the
# seeded system playlists (patch 0013) and drops games the database lacks.
RA_FEATURES="$RA_FEATURES -DHAVE_LANGEXTRA -DHAVE_RUNAHEAD -DHAVE_CLOUDSYNC"
RA_FEATURES="$RA_FEATURES -DHAVE_AUDIOMIXER -DHAVE_RVORBIS -DHAVE_RWAV"
# Only English is in the binary; the other languages are packs a user downloads (patch 0025).
RA_FEATURES="$RA_FEATURES -DPS3_LANG_PACKS"
if [ "${AVTAP:-0}" = 1 ]; then RA_FEATURES="$RA_FEATURES -DHAVE_AVTAP"; fi
# The Core Downloader's list: this version's folder on the downloads site (patch 0012).
UPDATER_URL="$DOWNLOADS_SITE/v$VERSION/"
UPDATER_INDEX=index-extended
RA_IDENTITY="$NAME $TITLE_ID $CONTENT_ID $USER_DIR $RA_FEATURES $UPDATER_URL $UPDATER_INDEX"
RA_CFLAGS="-DEMULATOR_CONTENT_DIR=\\\"$TITLE_ID\\\" -DPS3_USER_DIR_NAME=\\\"$USER_DIR\\\" $RA_FEATURES"
RA_CFLAGS="$RA_CFLAGS -DPS3_BUILDBOT_URL=\\\"$UPDATER_URL\\\" -DPS3_BUILDBOT_INDEX=\\\"$UPDATER_INDEX\\\""
# The BIOS Downloader's source (patch 0024): bios-sources.txt holds each file's path below it.
BIOS_URL=https://raw.githubusercontent.com/Abdess/retrobios/main
RA_IDENTITY="$RA_IDENTITY $BIOS_URL"
RA_CFLAGS="$RA_CFLAGS -DPS3_BIOS_URL=\\\"$BIOS_URL\\\""
RA_IDS=("APPID=$TITLE_ID" "CONTENTID=$CONTENT_ID" "TITLE=$NAME")
# PARAM.SFO's APP_VER (XX.YY) from VERSION: MAJOR and MINOR, then PATCH: 0.1.83 is 01.83, 1.2.3 is 12.03.
IFS=. read -r v_major v_minor v_patch v_rest <<< "$VERSION"
case "$v_major $v_minor $v_patch ${v_rest:-}" in
  [0-9]" "[0-9]" "[0-9]" " | [0-9]" "[0-9]" "[1-9][0-9]" ") APP_VER="$(printf '%d%d.%02d' "$v_major" "$v_minor" "$v_patch")" ;;
  *) die "VERSION must be MAJOR.MINOR.PATCH with MAJOR and MINOR below 10 and PATCH below 100, not $VERSION" ;;
esac
PKG_BASE="$DIST/$(printf '%s' "$NAME" | tr '[:upper:]' '[:lower:]')-$VERSION${RETROARCH_DIR:+-local}"

mkdir -p "$SRC/cores" "$LOGS" "$OUT" "$DIST"
rm -rf "$RUN" && mkdir -p "$RUN"
say "PS3DEV $PS3DEV: $(ppu-gcc --version | head -n 1)"

# RetroArch with RetroRSX's changes. Kept between runs while its source stays the same.
if [ -n "$RETROARCH_DIR" ]; then
  say "RetroArch from $RETROARCH_DIR: $(git -C "$RETROARCH_DIR" rev-parse --abbrev-ref HEAD), $(git -C "$RETROARCH_DIR" rev-list --count "$RETROARCH_COMMIT..HEAD") commits after the pin, $(git -C "$RETROARCH_DIR" status --porcelain | wc -l | tr -d ' ') uncommitted files"
else
  say "RetroArch ${RETROARCH_COMMIT:0:7}: preparing"
fi
prepare_retroarch "$RA" > "$LOGS/retroarch-fetch.log" 2>&1 < /dev/null ||
  { show_tail "$LOGS/retroarch-fetch.log"; die "could not fetch RetroArch"; }

prepare "$CORE_INFO_REPO" "$CORE_INFO_COMMIT" "$INFO_SRC" "$ROOT/patches/core-info" > "$LOGS/core-info-fetch.log" 2>&1 < /dev/null ||
  { show_tail "$LOGS/core-info-fetch.log"; die "could not fetch libretro-core-info"; }

fetch_assets > "$LOGS/assets-fetch.log" 2>&1 < /dev/null ||
  { show_tail "$LOGS/assets-fetch.log"; die "could not fetch retroarch-assets"; }
fetch_bezels > "$LOGS/bezels-fetch.log" 2>&1 < /dev/null ||
  { show_tail "$LOGS/bezels-fetch.log"; die "could not fetch overlay-borders"; }

# NTFS and exFAT USB drives: RetroArch's makefile links the library when PS3_USB_DRIVES
# names it (patch 0030).
build_usb_drives || die "could not build the NTFS and exFAT library"
export PS3_USB_DRIVES="$USB_DRIVES"

# A PS3 Net Server share: RetroArch's makefile links the library when PS3_NET_SHARE names it.
# Only a RetroArch that knows the share (retrorsx/net_share.c) gets it.
if [ -f "$RA/retrorsx/net_share.c" ]; then
  say "PS3 Net Server share: building"
  "$ROOT/scripts/build-net-share.sh" "$OUT/net-share" > "$LOGS/net-share.log" 2>&1 < /dev/null ||
    { show_tail "$LOGS/net-share.log"; die "could not build the PS3 Net Server library"; }
  export PS3_NET_SHARE="$OUT/net-share"
fi

build_external "$RA" || die "could not build the external emulators' launchers"

RA_OBJ="$(ra_obj "$RA")" || die "could not list RetroArch's objects"

say "salamander (EBOOT.BIN): building"
( cd "$RA" && CFLAGS="$RA_CFLAGS" $MAKE -f Makefile.psl1ght.salamander -j"$JOBS" "${RA_IDS[@]}" ${RA_CC[@]+"${RA_CC[@]}"} ) > "$LOGS/salamander.log" 2>&1 < /dev/null &&
  [ -f "$RA/pkg/psl1ght/pkg/USRDIR/EBOOT.BIN" ] ||
  { show_tail "$LOGS/salamander.log"; die "the salamander build failed"; }

# A fresh stage: RetroArch's committed PKG template and the launcher (salamander).
# The other arguments are the cores the package will hold (none for the portable one).
new_stage() {
  local stage="$1" core info
  shift
  rm -rf "$stage" "$BUILD/template" && mkdir -p "$BUILD/template"
  git -C "$RA" archive HEAD pkg/psl1ght/pkg | tar -x -C "$BUILD/template" || die "could not copy the PKG template"
  mv "$BUILD/template/pkg/psl1ght/pkg" "$stage"
  mkdir -p "$stage/USRDIR/cores" "$stage/USRDIR/info"
  cp "$RA/pkg/psl1ght/pkg/USRDIR/EBOOT.BIN" "$stage/USRDIR/EBOOT.BIN"
  # Per-core overrides RetroArch copies to a user's config folder on first use.
  cp -R "$ROOT/defaults" "$stage/USRDIR/defaults"
  # Bezels for the black bars beside a game, off until the user turns Display Overlay on.
  python3 -I "$ROOT/scripts/bezels.py" "$BEZELS_SRC" "$ROOT/bezels.txt" "$TITLE_ID" "$stage/USRDIR" >&2 ||
    die "could not copy the bezels"
  # The bezels themselves are a download (patch 0027): the package keeps only each core's
  # setting that names its bezel, and bezels.zip goes to dist/updater (updater_extras).
  rm -f "$BUILD/bezels.zip" &&
    ( cd "$stage/USRDIR/overlays" && zip -q -r -X "$BUILD/bezels.zip" bezels ) &&
    rm -rf "$stage/USRDIR/overlays/bezels" || die "could not zip the bezels"
  # Where the BIOS Downloader finds each missing file (patch 0024).
  cp "$ROOT/bios-sources.txt" "$stage/USRDIR/bios-sources.txt"
  # The external emulators' launchers and their info files.
  for info in "$EXTERNAL_OUT"/external_*.SELF; do
    [ -f "$info" ] || continue
    core="$(basename "$info" _libretro_psl1ght.SELF)"
    cp "$info" "$stage/USRDIR/cores/" &&
      cp "$ROOT/src/external-emulators/info/${core}_libretro.info" "$stage/USRDIR/info/" ||
      die "could not copy the external emulators' launchers"
  done
  # Empty system playlists, seeded for each ROMS folder found on a drive (patch 0013).
  python3 -I "$ROOT/scripts/playlists.py" "$INFO_SRC" "$ROOT/cores.txt" "$TITLE_ID" \
    "$stage/USRDIR/defaults/playlists" "$@" >&2 || die "could not write the system playlists"
  # The portable package: every core's info file, so cores the Core Downloader
  # installs have names. The full package gets its cores' own below.
  if [ $# -eq 0 ]; then
    for core in $(grep -v '^#' "$ROOT/cores.txt" | awk '{print $3}' | sort -u); do
      info="$(core_info "$core")"
      if [ -f "$info" ]; then cp "$info" "$stage/USRDIR/info/"; fi
    done
  fi
  # RetroRSX's own XMB icon and background (scripts/art/make-art.py draws them).
  cp "$ROOT/assets/ICON0.PNG" "$ROOT/assets/PIC1.PNG" "$stage/"
  # The menu's icons and font (XMB, the PS3's default menu since patch 0010).
  python3 -I "$ROOT/scripts/xmb-assets.py" "$ASSETS_SRC" "$INFO_SRC" "$ROOT/cores.txt" "$stage/USRDIR/assets" >&2 ||
    die "could not copy the XMB assets"
  # Without the Chinese and Korean characters, which go to assets/pkg: 6 MB less memory in every game
  python3 -I "$ROOT/scripts/menu-fonts.py" "$stage/USRDIR/assets" >&2 || die "could not split the menu's fonts"
  # RetroRSX's own wallpaper, to pick in the menu; not the default, as any menu image
  # halves the menu's frame rate on a PS3.
  mkdir -p "$stage/USRDIR/assets/wallpapers" &&
    cp "$ROOT/assets/menu-wallpaper.png" "$stage/USRDIR/assets/wallpapers/retrorsx.png" ||
    die "could not copy the wallpaper"
  # The XMB's title, ID and version: RetroArch's PARAM.SFO with only those changed. The category
  # is HG (HDD game), as in RetroArch: the icon is in the XMB's Game column. CB, used up to
  # 0.1.84, puts it under Network, where people did not find it (issue 7).
  sfo --toxml "$stage/PARAM.SFO" "$BUILD/template/param.xml" > /dev/null &&
    sed -i.bak -e "s|\(name=\"APP_VER\" type=\"string\">\)[^<]*<|\1$APP_VER<|" \
      -e "s|\(name=\"CATEGORY\" type=\"string\">\)[^<]*<|\1HG<|" "$BUILD/template/param.xml" &&
    grep -q ">$APP_VER<" "$BUILD/template/param.xml" &&
    grep -q ">HG<" "$BUILD/template/param.xml" &&
    sfo --fromxml --title="$NAME" --appid="$TITLE_ID" "$BUILD/template/param.xml" "$stage/PARAM.SFO" > /dev/null ||
    die "could not write PARAM.SFO"
}

pack() {
  local stage="$1" pkg_file="$2"
  python3 -I "$ROOT/scripts/pack.py" "$stage" "$pkg_file" "$CONTENT_ID" "$PSL1GHT_COMMIT" > "$LOGS/pkg.log" 2>&1 ||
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
  stage="$STAGE"
  new_stage "$stage" $ship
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
    if [ -f "$(core_info "$core")" ]; then
      cp "$(core_info "$core")" "$stage/USRDIR/info/"
      cp "$(core_info "$core")" "$zipdir/info/"
    else
      say "warning: no ${core}_libretro.info in libretro-core-info"
    fi
    ship_system_files "$core" "$stage/USRDIR"
    ship_system_files "$core" "$zipdir"
    ( cd "$zipdir" && zip -q -r "$DIST/cores/${core}_libretro_psl1ght.zip" . ) ||
      die "zipping $core failed"
  done
  if [ "$label" = full ]; then
    say "GameCube: building the standalone HarissaCube player"
    bash "$ROOT/scripts/gamecube-player.sh" "$stage/USRDIR" > "$LOGS/gamecube.log" 2>&1 ||
      { show_tail "$LOGS/gamecube.log"; die "could not package the GameCube player"; }
  fi
  pack "$stage" "$PKG_BASE-$label.pkg"
  # The Core Downloader's files: each core's SELF alone in a zip, and the list of them
  # with each SELF's CRC (what the updater compares with an installed core).
  rm -rf "$DIST/updater" && mkdir -p "$DIST/updater"
  python3 -I "$ROOT/scripts/updater-files.py" "$stage/USRDIR/cores" "$DIST/updater" $ship ||
    die "could not write the Core Downloader files"
  lang_packs "$RA" || die "could not write the language packs"
  updater_extras || die "could not write the bezels and the thumbnail name lists"
  say "results: $results"
fi

if [ $portable -eq 1 ]; then
  # RetroArch with no core, built in a tree of its own: HAVE_STATIC_DUMMY changes griffin.o.
  say "RetroArch with no core: preparing"
  prepare_retroarch "$RA_DUMMY" > "$LOGS/retroarch-dummy-fetch.log" 2>&1 < /dev/null ||
    { show_tail "$LOGS/retroarch-dummy-fetch.log"; die "could not fetch RetroArch"; }
  say "RetroArch with no core: building"
  dummy_obj="$(ra_obj "$RA_DUMMY" HAVE_STATIC_DUMMY=1)" || die "could not list RetroArch's objects"
  # The ELF depends only on RetroArch's objects: a new NTFS and exFAT library would not relink it.
  rm -f "$RA_DUMMY/retroarch_psl1ght.elf" "$RA_DUMMY/retroarch_psl1ght.self"
  ( cd "$RA_DUMMY" && CFLAGS="$RA_CFLAGS" $MAKE -f Makefile.psl1ght -j"$JOBS" HAVE_STATIC_DUMMY=1 "$MACHDEP" "$dummy_obj" "${RA_IDS[@]}" ${RA_CC[@]+"${RA_CC[@]}"} ) > "$LOGS/retroarch-dummy.log" 2>&1 < /dev/null &&
    [ -f "$RA_DUMMY/retroarch_psl1ght.self" ] ||
    { show_tail "$LOGS/retroarch-dummy.log"; die "the build of RetroArch with no core failed"; }
  # Salamander starts the first executable in USRDIR/cores; this one opens the menu.
  stage="$STAGE-portable"
  new_stage "$stage"
  cp "$RA_DUMMY/retroarch_psl1ght.self" "$stage/USRDIR/cores/retroarch_libretro_psl1ght.SELF"
  lang_packs "$RA_DUMMY" || die "could not write the language packs"
  updater_extras || die "could not write the bezels and the thumbnail name lists"
  # XMB's font and menu icons: a download (patch 0026), as Ozone is the default menu
  python3 -I "$ROOT/scripts/xmb-assets.py" split "$stage/USRDIR/assets" "$DIST/updater/xmb-assets.zip" >&2 ||
    die "could not split off the XMB assets"
  pack "$stage" "$PKG_BASE-portable.pkg"
fi
