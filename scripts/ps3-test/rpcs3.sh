#!/usr/bin/env bash
# rpcs3.sh: drive RetroRSX in RPCS3 running in a Docker container (default retroarch-ps3-rpcs3).
# The container is local test equipment, not part of the build: see docs/internal/ps3-testing.md.
# Pad keys follow the container's RPCS3 keyboard pad: cross=Home circle=End square=Prior
# triangle=Next start=Return select=space; RetroArch's confirm is Circle there.
set -uo pipefail
C=${RPCS3_CONTAINER:-retroarch-ps3-rpcs3}
XAUTH=/config/.XDG/Xauthority
TITLE=${PS3_TITLE:-RRSX00001}
G=/config/.config/rpcs3/dev_hdd0/game/$TITLE
U=/config/.config/rpcs3/dev_hdd0/home/00000001/retrorsx
RLOG=/config/.cache/rpcs3/RPCS3.log
OUT=${OUT:-$HOME/.playwright-mcp/output/retrorsx-rpcs3-$(date +%Y-%m-%d)}

ux() { docker exec -u abc -e HOME=/config -e DISPLAY=:1 -e XAUTHORITY="$XAUTH" "$C" "$@"; }

keysym() {
  case "$(echo "$1" | tr '[:upper:]' '[:lower:]')" in
    cross|x) echo Home ;; circle|o) echo End ;; square) echo Prior ;; triangle) echo Next ;;
    start) echo Return ;; select) echo space ;; ps) echo BackSpace ;;
    l1) echo q ;; r1) echo e ;; l2) echo w ;; r2) echo r ;;
    up) echo Up ;; down) echo Down ;; left) echo Left ;; right) echo Right ;;
    *) echo "$1" ;;
  esac
}

stop() { docker exec "$C" sh -c 'pkill -f AppRun; sleep 1; true'; }

start() {
  stop
  ux sh -c 'for w in $(xdotool search --name "^Welcome to RPCS3" 2>/dev/null); do xdotool windowclose $w; done; true'
  docker exec "$C" rm -f "$RLOG"
  # XDG_RUNTIME_DIR: without it RPCS3 finds no PulseAudio socket and opens no audio backend.
  docker exec -d -u abc -e HOME=/config -e DISPLAY=:1 -e XAUTHORITY="$XAUTH" -e XDG_RUNTIME_DIR=/config/.XDG "$C" \
    sh -c 'cd /config && exec /opt/rpcs3/AppRun --no-gui "$@" > /config/retrorsx-stdout.log 2>&1' rpcs3 "$@"
}

shot() {
  mkdir -p "$(dirname "$1")"
  ux sh -c 'xwd -root -silent | /lsiopy/bin/python3 /usr/local/bin/xwd2png.py /tmp/ra-shot.png' &&
    docker cp -q "$C:/tmp/ra-shot.png" "$1" && echo "$1"
}

case "${1:-}" in
  install)
    stage="$2"
    docker exec "$C" sh -c "rm -rf '$G' && mkdir -p '$G'"
    docker cp -q "$stage/." "$C:$G/"
    docker exec "$C" chown -R abc:abc "$G"
    docker exec "$C" sh -c "ls '$G/USRDIR/cores' | wc -l | sed 's/^/cores installed: /'" ;;
  boot) start "$G/USRDIR/EBOOT.BIN"; echo booted ;;
  core)
    core="$2"; name="$3"; content="${4:-}"; wait="${5:-60}"
    args=("$G/USRDIR/cores/${core}_libretro_psl1ght.SELF"); [ -n "$content" ] && args+=("$content")
    start "${args[@]}"; sleep "$wait"
    r=$(docker exec "$C" sh -c 'pgrep -f AppRun >/dev/null && echo running || echo exited')
    shot "$OUT/$name.png" >/dev/null
    f=$(docker exec "$C" sh -c "grep -a -E '·F |Failed to boot|crashed' '$RLOG' | head -2 | cut -c1-200")
    echo "$name: $r, $OUT/$name.png${f:+ | $f}" ;;
  multiman)
    # multiman STUB CORE CONTENT [WAIT]: installs STUB (scripts/ps3-test/multiman-stub) as multiMAN's
    # RELOAD.SELF and starts it; it starts CORE with CONTENT as its only argument, as multiMAN does.
    # Quit the core afterwards (cmd QUIT) and read the stub's log with multiman-log.
    stub="$2"; core="$3"; content="$4"; wait="${5:-60}"
    mm=/config/.config/rpcs3/dev_hdd0/game/BLES80608/USRDIR
    docker exec "$C" sh -c "mkdir -p '$mm' && rm -f '$mm/multiman-stub.log'"
    docker cp -q "$stub" "$C:$mm/RELOAD.SELF"
    printf '%s\n%s\n' "/dev_hdd0/game/$TITLE/USRDIR/cores/${core}_libretro_psl1ght.SELF" "$content" |
      docker exec -i "$C" sh -c "cat > '$mm/multiman-stub-launch.txt'"
    docker exec "$C" chown -R abc:abc "$mm"
    start "$mm/RELOAD.SELF"; sleep "$wait"
    shot "$OUT/multiman-$core.png" ;;
  multiman-log) docker exec "$C" sh -c 'cat /config/.config/rpcs3/dev_hdd0/game/BLES80608/USRDIR/multiman-stub.log' ;;
  multiman-remove) docker exec "$C" sh -c 'rm -rf /config/.config/rpcs3/dev_hdd0/game/BLES80608' ;;
  stop) stop ;;
  running) docker exec "$C" sh -c 'pgrep -f AppRun >/dev/null && echo yes || echo no' ;;
  shot) shot "${2:-$OUT/shot-$(date +%H%M%S).png}" ;;
  rec)
    # rec FILE SECS: records the screen in the background (needs ffmpeg in the container:
    # apt-get install ffmpeg). No sound. Fetch the file with rec-get after SECS.
    docker exec -d -u abc -e DISPLAY=:1 -e XAUTHORITY="$XAUTH" "$C" ffmpeg -y -loglevel error \
      -f x11grab -framerate 60 -video_size 1280x720 -i :1 -t "$3" -c:v libx264 -preset ultrafast \
      -crf 14 -pix_fmt yuv420p "/tmp/$(basename "$2")"
    echo "recording $3 s" ;;
  audio)
    # audio [SECS]: records what RPCS3 plays (the PulseAudio sink's monitor) and prints its level:
    # peak and RMS of the 16-bit samples. Silence is a peak near 0.
    secs="${2:-3}"
    ux sh -c 'export XDG_RUNTIME_DIR=/config/.XDG; m=$(pactl get-default-sink).monitor
      timeout '"$secs"' parec -d "$m" --format=s16le --channels=2 --rate=48000 --raw > /tmp/ra-audio.raw 2>/dev/null; true'
    docker exec "$C" python3 -c '
import array, math
a = array.array("h", open("/tmp/ra-audio.raw", "rb").read())
n = len(a) or 1
print(f"audio: {len(a) // 2 / 48000:.1f} s, peak {max(map(abs, a), default=0)}, rms {math.sqrt(sum(x * x for x in a) / n):.0f}")' ;;
  rec-get) mkdir -p "$(dirname "$2")"; docker cp -q "$C:/tmp/$(basename "$2")" "$2" && echo "$2" ;;
  hold)
    # hold SECS BUTTON [TAP...]: holds BUTTON for SECS while tapping the others in turn.
    secs="$2"; held=$(keysym "$3"); shift 3; taps=(); for k in "$@"; do taps+=("$(keysym "$k")"); done
    ux sh -c '
      win=$(xdotool search --name "'"$TITLE"'|^FPS:" 2>/dev/null | head -1); xdotool windowactivate --sync "$win" >/dev/null 2>&1
      held=$1; secs=$2; shift 2; end=$(( $(date +%s) + secs )); xdotool keydown "$held"
      while [ "$(date +%s)" -lt "$end" ]; do
        for k in "$@"; do xdotool keydown "$k"; sleep 0.25; xdotool keyup "$k"; sleep 0.5; done
        [ $# -eq 0 ] && sleep 0.5
      done; xdotool keyup "$held"' hold "$held" "$secs" ${taps[@]+"${taps[@]}"} ;;
  keys)
    shift; list=()
    for k in "$@"; do
      n=1; if [[ "$k" == *"*"* ]]; then n="${k##*\*}"; k="${k%\**}"; fi
      for ((i = 0; i < n; i++)); do list+=("$(keysym "$k")"); done
    done
    ux sh -c '
      win=$(xdotool search --name "'"$TITLE"'|^FPS:" 2>/dev/null | head -1)
      [ -n "$win" ] || { echo "no game window" >&2; exit 1; }
      xdotool windowactivate --sync "$win" >/dev/null 2>&1 || xdotool windowfocus --sync "$win"
      for k in "$@"; do xdotool keydown "$k"; sleep 0.12; xdotool keyup "$k"; sleep 0.35; done' keys "${list[@]}" ;;
  cmd)
    shift
    docker exec "$C" python3 -c '
import socket, sys
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.settimeout(3)
for c in sys.argv[1:]:
    s.sendto(c.encode(), ("127.0.0.1", 55355))
    try: print(c, "->", s.recv(65535).decode(errors="replace").strip())
    except OSError: print(c, "-> (no answer)")' "$@" ;;
  cfg) shift; for kv in "$@"; do k=${kv%%=*}; v=${kv#*=}
         docker exec "$C" sh -c "grep -q '^$k = ' '$U/retroarch.cfg' && sed -i 's|^$k = .*|$k = \"$v\"|' '$U/retroarch.cfg' || echo '$k = \"$v\"' >> '$U/retroarch.cfg'"
       done; echo "set $*" ;;
  log) docker exec "$C" sh -c "tail -n ${2:-40} '$RLOG'" ;;
  ralog) docker exec "$C" sh -c "tail -n ${2:-40} '$U/retroarch-log.txt'" ;;
  grep) docker exec "$C" sh -c "grep -a -E '$2' '$RLOG' | tail -n ${3:-20}" ;;
  *) cat >&2 <<EOF
usage: rpcs3.sh install STAGE | boot | core CORE NAME [CONTENT] [WAIT] | stop | running | shot [FILE]
                multiman STUB CORE CONTENT [WAIT] | multiman-log | multiman-remove
                keys BUTTON[*N]... | cmd TEXT... | cfg KEY=VALUE... | log [N] | ralog [N] | grep RE [N] | audio [SECS]
EOF
     exit 2 ;;
esac
