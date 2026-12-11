#!/bin/sh
# Build nes_harness.exe (port's fixNES glue + vendored fixNES, same flags as pc/CMakeLists.txt) with the chroot's
# mingw, then run it under headless wine with the given arguments (paths relative to the repo root are fine).
#   tests/nes/run.sh ignore/out/tools/nes_dump/roms/18_smario_0.nes [movie.fm2] --watch 0770,075f,075c
# ROMs come from tools/ap/nes_dump/nes_dump.py; movies go in ignore/out/tests/nes/movies/.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
IGN="$REPO/ignore"
OUT="$IGN/out/tests/nes/out"
mkdir -p "$OUT"
if [ ! -f "$OUT/nes_harness.exe" ] || [ -n "$REBUILD" ]; then
  "$REPO/scripts/chroot_build.sh" /bin/sh -c '
    cd /build/ignore/out/tests/nes/out && rm -f *.o && FX=/build/pc/lib/fixnes &&
    # input.c: harness copy that allows Left+Right / Up+Down like FCEUX (TAS movies use it); the game keeps the original
    sed "s/if((inPos == BUTTON_DOWN && inValReads\[BUTTON_UP\]) || (inPos == BUTTON_RIGHT && inValReads\[BUTTON_LEFT\]))/if(0)/" \
      $FX/input.c > input_fceux.c && grep -q "if(0)" input_fceux.c &&
    for f in $FX/*.c $FX/mapper/*.c input_fceux.c; do
      [ "$f" = "$FX/input.c" ] && continue
      i686-w64-mingw32-gcc -std=gnu99 -w -O2 -DCOL_TEX_BSWAP -DCOL_GL_BSWAP -DDO_INLINE_ATTRIBS=1 -I$FX \
        -c $f -o fx_$(basename $f .c).o || exit 1
    done &&
    # SDL3 headers only (pc_nes_fixnes.c includes them; no SDL calls are linked); pc_gpu calls are stubbed in the harness
    i686-w64-mingw32-gcc -std=gnu99 -Wall -Wextra -Wno-unused-parameter -O2 -DSDL_MAIN_HANDLED -I$FX -I/build/pc/include \
      -I/opt/SDL3-3.4.20/i686-w64-mingw32/include \
      -o nes_harness.exe /build/tests/nes/nes_harness.c fx_*.o'
fi
export WINEPREFIX="$IGN/out/tests/.wine" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml=d;winex11.drv=d"
unset DISPLAY
# wine sees the repo through Z:, so absolute paths work
args=""
for a in "$@"; do
  case "$a" in
    *.nes|*.fm2) args="$args $(readlink -f "$a")" ;;
    *) args="$args $a" ;;
  esac
done
cd "$OUT" && wine ./nes_harness.exe $args 2>/dev/null | tr -d '\r'
