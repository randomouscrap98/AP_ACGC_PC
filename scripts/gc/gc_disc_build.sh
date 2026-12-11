#!/bin/sh
# Make a bootable extracted disc of the GC build (0.7.0): ignore/out/gc/disc_build/{sys,files}.
# Vanilla files are symlinks into ignore/out/gc/disc_vanilla (dolphin-tool extract of the user's CISO, made once);
# main.dol + foresta.rel.szs come from $GC_TREE/build/GAFE01_00 (gc_build.sh). Dolphin boots it via disc_build/sys/main.dol (no fst.bin:
# Dolphin builds the file table from files/). Usage: gc_disc_build.sh
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
OUT=$REPO/ignore/out/gc
GC_TREE=${GC_TREE:-$(cd "$(dirname "$0")/../.." && pwd)/ignore/out/ac_gc_build}  # Claude's GC build (gc_build.sh)
VAN=$OUT/disc_vanilla
DST=$OUT/disc_build
if [ ! -f "$VAN/sys/main.dol" ]; then
  mkdir -p "$VAN"
  dolphin-tool extract -q -i "$REPO/build/windows32/bin/rom/Animal Crossing (USA, Canada).ciso" -o "$VAN"
fi
rm -rf "$DST"
mkdir -p "$DST/sys" "$DST/files"
for f in "$VAN"/sys/* "$VAN"/files/*; do
  ln -s "$f" "$DST/${f#$VAN/}"
done
rm "$DST/sys/fst.bin" "$DST/sys/main.dol" "$DST/files/foresta.rel.szs"
cp "$GC_TREE/build/GAFE01_00/static.dol" "$DST/sys/main.dol"
cp "$GC_TREE/build/GAFE01_00/foresta/foresta.rel.szs" "$DST/files/foresta.rel.szs"
echo "$DST/sys/main.dol"
