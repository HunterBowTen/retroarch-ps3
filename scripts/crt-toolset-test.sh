#!/usr/bin/env bash
# Run the local app's offline startup cases against the generated entry point.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
out="$root/build/crt-toolset"
src="$1/app/source"
test -f "$out/main.c"
sed -e '/^#include "..\/app\/source\/main.c"/c\
static int returned;\
static void return_to_retrorsx(void) { ++returned; }\
#include "main.c"
' -e '/int rc=ps3_app_main();/a\
 if(scenario==0 || scenario==2) assert(returned==1);\
 if(quit_sent || rc || flow.pending) assert(returned==0);
' "$1/tests/test_startup.c" > "$out/test_startup.c"
grep -q 'assert(returned==1)' "$out/test_startup.c"
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -Wno-misleading-indentation \
   -DSYSMGR_SYNTHETIC_TEST=1 -I"$src" -I"$1/tests" "$out/test_startup.c" \
   "$src"/{lv1_patch,sysmgr,switch_flow,ui_layout,sd_default,plugin_lifecycle,gamma,gamma_ipc}.c \
   -lm -o "$out/test_startup"
for ((i=0; i<=20; ++i)); do "$out/test_startup" "$i"; done
