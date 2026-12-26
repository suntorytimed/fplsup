#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
clang -std=c11 -O2 -Wall -Wextra -Werror meter.c focus.c -lm -o "$work/meter"
devices=$(ffmpeg -hide_banner -f avfoundation -list_devices true -i '' 2>&1 || :)
name=$(printf '%s\n' "$devices" | sed '/AVFoundation audio devices/,$d' | sed -nE 's/^.*\[[0-9]+\] (SIGMA fp L[^[]*) \[uid:.*/\1/p')
name=${name% }
if [[ -z "$name" || "$name" == *$'\n'* ]]; then
    echo "Expected exactly one SIGMA fp L UVC device" >&2
    exit 1
fi
ffmpeg -nostdin -loglevel error -f avfoundation -pixel_format uyvy422 -framerate "${FPS:-29.97}" -i "$name:none" \
    -fps_mode passthrough -frames:v "${FRAMES:-90}" -vf 'crop=128:128,format=gray' -f rawvideo - | "$work/meter"
