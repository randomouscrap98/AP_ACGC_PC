#!/bin/sh
# Claude's GC build, outside the user's tree (like chroot_build.sh's ignore/out/ac_build32): copies the sources to $GC_TREE
# (default ignore/out/ac_gc_build: the container overlay made a cold build ~8 min) and runs configure.py --non-matching + ninja there. The user's build/, build.ninja and
# .ninja_log stay untouched (sharing them made each side's ninja throw away the other's log: full rebuilds).
# Output: $GC_TREE/build/GAFE01_00 (static.dol, foresta/foresta.rel.szs, .plf, static.elf); the gc harnesses read it.
# Extra args go to ninja (e.g. a single object).
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
GC_TREE=${GC_TREE:-$REPO/ignore/out/ac_gc_build}
mkdir -p "$GC_TREE/build"
# Sources only; mtimes kept, so ninja rebuilds just what changed. (Files deleted in the repo stay in the copy:
# harmless, configure.py lists every unit.)
cd "$REPO"
tar -cf - --exclude=./build --exclude=./ignore --exclude=./release --exclude=./.git --exclude=./build.ninja \
    --exclude=./objdiff.json --exclude=./compile_commands.json --exclude=./.ninja_log --exclude=./.ninja_deps --exclude="./.venv*" . |
    (cd "$GC_TREE" && tar -xf -)
# Compilers / binutils / wibo: copied once from the repo's build dir (no download)
for d in compilers binutils tools; do
    [ -e "$GC_TREE/build/$d" ] || cp -a "$REPO/build/$d" "$GC_TREE/build/$d"
done
cd "$GC_TREE"
python3 configure.py --non-matching > /dev/null
ninja "$@"
