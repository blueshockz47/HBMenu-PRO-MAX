#!/usr/bin/env bash
# SPDX-License-Identifier: ISC
# Pure host regressions. Use no console, no SD card, and no external services.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
export ASAN_OPTIONS=detect_leaks=0
strict=(-std=c11 -O1 -g -Wall -Wextra -Werror -fno-pie -no-pie -fsanitize=address,undefined)
run() { local name=$1; shift; cc "${strict[@]}" "$@" -o "$tmp/$name"; "$tmp/$name"; }
run library tests/prism_library_test.c
run profile -pedantic tests/prism_profile_test.c switch2/prism_profile.c
run control -pedantic tests/prism_control_test.c switch2/prism_control.c
run geometry tests/prism_layout_test.c
run async -pthread tests/menu_refresh_test.c
cc -std=gnu11 -O2 -Wall -Wextra -Werror tests/glass_grid_test.c -o "$tmp/grid"
"$tmp/grid"
cc -std=gnu11 -O2 tests/glass_render_test.c switch2/liquid_glass.c -lm -o "$tmp/glass"
"$tmp/glass" "$tmp/glass.ppm" "$tmp/oled.ppm" "$tmp/start.ppm"
cc -std=gnu11 -O2 -Wall -Wextra -Wno-unused-variable tests/org_test.c switch2/org_store.c -o "$tmp/org"
mkdir "$tmp/organization"
"$tmp/org" "$tmp/organization"
bash tests/prism_audio/run.sh
python3 tests/ftp_shortcut_test.py
python3 tests/prism_controls_test.py
python3 tests/prism_chrome_test.py
python3 tests/transfer_chrome_test.py
python3 tests/prism_settings_test.py
