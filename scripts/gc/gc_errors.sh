#!/bin/sh
# GC build: run ninja -k 0, then recompile each failed unit with -maxerrors 30 and print its errors compactly.
# Usage (outer repo): scripts/gc/gc_errors.sh [max_units]  (full log: ignore/out/gc/stage4/ninja.log)
max=${1:-100}
out=ignore/out/gc/stage4
mkdir -p "$out"
ninja -k 0 > "$out/ninja.log" 2>&1
grep '^ninja: job failed: ' "$out/ninja.log" | head -n "$max" | while read -r line; do
    cmd=$(echo "$line" | sed -e 's/^ninja: job failed: //' -e 's/-maxerrors 1/-maxerrors 30/' -e 's/ -MMD//' \
        -e 's/ && .*transform_dep.*//' -e 's/ -o [^ ]*/ -o \/dev\/null/')
    echo "=== $(echo "$line" | grep -o ' -c [^ ]*' | cut -c5-)"
    sh -c "$cmd" 2>&1 | grep -E '(Error|File|Warning|^#\s+[0-9]+:|^#\s+[a-z])' | grep -v '\^\^\^' | head -40
done
grep -c '^ninja: job failed' "$out/ninja.log"
