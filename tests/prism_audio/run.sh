#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
python3 "$root/switch2/audio/generate_prism_score.py" --out "$tmp/prism_score.inc"
cmp "$root/switch2/prism_score.inc" "$tmp/prism_score.inc"
"${CC:-cc}" -std=c99 -O2 -Wall -Wextra -Werror -I"$root/tests/prism_audio/stub" \
    "$root/tests/prism_audio/prism_audio_host.c" "$root/switch2/prism_audio_mix.c" \
    "$root/switch2/prism_audio.c" -o "$tmp/prism_audio_host"
"$tmp/prism_audio_host" "$@"
