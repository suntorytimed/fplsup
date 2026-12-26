#!/bin/sh
set -eu
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for test in test test_bayer test_focus; do
    "${CC:-cc}" -std=c11 -Wall -Wextra -Werror ${CFLAGS:--O2} photo.c focus.c still.c "$test.c" ../hdr/fused_bayer.c -lm -o "$work/$test"
    "$work/$test"
done
