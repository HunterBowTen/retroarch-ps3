#!/usr/bin/env bash
# rpcs3-up.sh: creates and sets up the RPCS3 container rpcs3.sh drives (retroarch-ps3-rpcs3), if it is
# missing, and starts it. Idempotent: run it before a test round.
#   scripts/ps3-test/rpcs3-up.sh [ROMS]
# - Image: pkgm-ps3dk-rpcs3:latest (linuxserver/rpcs3 with a pinned RPCS3 AppImage), shared with PKG
#   Manager's tooling; this script only runs it. Web desktop on https://localhost:3331.
# - Volume retroarch-ps3-rpcs3-config holds RPCS3's settings, the firmware and the game folder.
# - The firmware (dev_flash) is copied from the native RPCS3 on the Mac
#   (~/Library/Application Support/rpcs3, override with RPCS3_NATIVE).
# - RPCS3's settings for RetroRSX: Vulkan, 60 FPS frame limit, Write Color Buffers (RetroArch's GPU
#   screenshots, patch 0022), one LLVM thread (memory), the keyboard pad rpcs3.sh's keys use.
# - ROMS (default ~/.cache/retrorsx-test-roms, from fetch-test-roms.py) becomes /dev_usb000/ROMS.
# Install a build afterwards with rpcs3.sh install build/stage.
set -euo pipefail
C=${RPCS3_CONTAINER:-retroarch-ps3-rpcs3}
VOL=retroarch-ps3-rpcs3-config
IMAGE=${RPCS3_IMAGE:-pkgm-ps3dk-rpcs3:latest}
NATIVE="${RPCS3_NATIVE:-$HOME/Library/Application Support/rpcs3}"
ROMS="${1:-$HOME/.cache/retrorsx-test-roms}"
G=/config/.config/rpcs3
XAUTH=/config/.XDG/Xauthority
HERE="$(cd "$(dirname "$0")" && pwd)"

say() { printf '%s %s\n' "$(date +%H:%M:%S)" "$*" >&2; }
dx() { docker exec "$C" "$@"; }

if [ -z "$(docker ps -aq -f name="^$C\$")" ]; then
  say "creating $C from $IMAGE"
  docker run -d --name "$C" \
    -e PUID=1000 -e PGID=1000 -e TZ=Etc/UTC -e PIXELFLUX_WAYLAND=false \
    -e SELKIES_MANUAL_WIDTH=1280 -e SELKIES_MANUAL_HEIGHT=720 -e LP_NUM_THREADS=2 \
    -v "$VOL:/config" -p 127.0.0.1:3330:3000 -p 127.0.0.1:3331:3001 \
    --shm-size 1g --cpus 6 --memory 7500m --memory-swap 7500m "$IMAGE" > /dev/null
elif [ "$(docker inspect -f '{{.State.Running}}' "$C")" != true ]; then
  say "starting $C"
  docker start "$C" > /dev/null
fi

for _ in $(seq 1 90); do
  dx sh -c "XAUTHORITY=$XAUTH DISPLAY=:1 xdpyinfo >/dev/null 2>&1" 2>/dev/null && break
  sleep 2
done
dx sh -c "XAUTHORITY=$XAUTH DISPLAY=:1 xdpyinfo >/dev/null 2>&1" || { say "no X display in $C"; exit 1; }

# no RPCS3 window of the desktop's own at login: rpcs3.sh starts it
dx sh -c 'mkdir -p /config/.config/openbox && printf "#!/bin/sh\n" > /config/.config/openbox/autostart'
dx sh -c 'for p in $(pgrep -x AppRun.wrapped); do tr "\0" " " < /proc/$p/cmdline | grep -q -- --no-gui || kill -9 $p; done; true'
dx mkdir -p "$G/dev_flash" "$G/dev_hdd0/game" "$G/dev_usb000" "$G/input_configs/global" "$G/GuiConfigs" /usr/local/bin

if ! dx test -f "$G/dev_flash/vsh/module/vsh.self"; then
  [ -f "$NATIVE/dev_flash/vsh/module/vsh.self" ] || { say "no PS3 firmware in $NATIVE/dev_flash"; exit 1; }
  say "copying the firmware from the native RPCS3"
  docker cp -q "$NATIVE/dev_flash/." "$C:$G/dev_flash/"
fi

cat > /tmp/rrsx-rpcs3-config.$$ <<'EOF'
Core:
  Max LLVM Compile Threads: 1
Video:
  Renderer: Vulkan
  Frame limit: 60
  Write Color Buffers: true
  Shader Mode: Legacy Recompiler (single-threaded)
  Shader Compiler Threads: 1
Audio:
  Renderer: Cubeb
Net:
  Internet enabled: Connected
  IP address: 0.0.0.0
  Bind address: 0.0.0.0
  DNS address: 8.8.8.8
Miscellaneous:
  Exit RPCS3 when process finishes: true
  Start games in fullscreen mode: true
  Show trophy popups: false
EOF
docker cp -q /tmp/rrsx-rpcs3-config.$$ "$C:$G/config.yml"
rm -f /tmp/rrsx-rpcs3-config.$$
cat > /tmp/rrsx-rpcs3-pad.$$ <<'EOF'
Player 1 Input:
  Handler: Keyboard
  Device: Keyboard
  Config:
    Start: Return
    Select: Space
    PS Button: Backspace
    Square: PgUp
    Cross: Home
    Circle: End
    Triangle: PgDown
    Left: Left
    Down: Down
    Right: Right
    Up: Up
    R1: E
    L1: Q
    R2: R
    L2: W
    R3: F
    L3: V
EOF
docker cp -q /tmp/rrsx-rpcs3-pad.$$ "$C:$G/input_configs/global/Default.yml"
rm -f /tmp/rrsx-rpcs3-pad.$$
dx sh -c "printf 'Active Configurations:\n  global: Default\n' > '$G/input_configs/active_input_configurations.yml'"
dx sh -c "f='$G/GuiConfigs/CurrentSettings.ini'; touch \"\$f\"; grep -q '^infoBoxEnabledWelcome=' \"\$f\" ||
  printf '\n[Meta]\ninfoBoxEnabledWelcome=false\n' >> \"\$f\""
[ -f "$HERE/xwd2png.py" ] && docker cp -q "$HERE/xwd2png.py" "$C:/usr/local/bin/xwd2png.py"

if [ -d "$ROMS" ]; then
  say "copying the test games from $ROMS"
  dx rm -rf "$G/dev_usb000/ROMS"
  docker cp -q "$ROMS/." "$C:$G/dev_usb000/ROMS/"
fi
dx chown -R abc:abc /config/.config
say "up: $C (web desktop https://localhost:3331)"
