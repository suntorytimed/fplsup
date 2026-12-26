#!/bin/sh
set -eu
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
printf 'version,scenario,frames,track,reversals,searches,first_track_ms\n'
for version in b15b705 current; do
    if [ "$version" = current ]; then
        cp photo.h "$work/"
        cp focus.c "$work/photo.c"
    else
        for f in photo.c photo.h; do git show "$version:photography/$f" > "$work/$f"; done
    fi
    cp replay.c "$work/"
    "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror "$work/photo.c" "$work/replay.c" -lm -o "$work/run"
    for scenario in jitter weak motion reversal drift; do
        printf '%s,%s,' "$version" "$scenario"
        awk -v s="$scenario" 'BEGIN {
            for(i=0;i<30;i++){
                e=2; c=.9
                if(s=="jitter"){ e=i%2?2:-2; c=.6 }
                if(s=="weak") c=.48
                if(s=="reversal" && i>=15) e=-2
                if(s=="drift"){ e=i?1.6:0; c=.6 }
                print "33," e "," c
            }
        }' | "$work/run"
    done
done
