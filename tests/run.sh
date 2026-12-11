#!/bin/sh
# Build every test_*.c (mingw gcc) and test_*.cpp (mingw g++, for the apclient DLL's C++) in the chroot, run each
# under headless wine.
# Usage: tests/run.sh [test_name ...]   (default: all)
# Tests include the real source file (#include "../../pc/src/x.c"), so no linking of the game.
# Scratch files go in ignore/out/tests/out/ (wiped each run); wine prefix in ignore/out/tests/.wine.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/.." && pwd)"
IGN="$REPO/ignore"
OUT="$IGN/out/tests/out"
CO=/build/ignore/out/tests/out # $OUT in the chroot

if [ $# -gt 0 ]; then
  names="$*"
else
  names=$(cd "$HERE" && ls test_*.c test_*.cpp | sed 's/\.c$//; s/\.cpp$//' | tr '\n' ' ')
fi

rm -rf "$OUT"; mkdir -p "$OUT"

SDL3_INC=/opt/SDL3-3.4.20/i686-w64-mingw32/include # the build image's
# Game includes and defines (as the port build); optional <test>.flags adds more (extra includes, -Wno-*).
# -fno-ipa-modref: GCC 14 -O1 reused a getter's result across a store to the stub global it reads, with the stub
# and the getter in one file (test_pc_ap_qol: bite window bonus stayed 0 after the setting was set). Repro and
# results: research/gcc14_modref.md
FLAGS="-I/build/pc/include -I/build/include -I/build/src -I/build -I/build/apclient/include \
-I/build/pc/lib/glad/include -I/build/pc/lib/ini -isystem $SDL3_INC -DTARGET_PC -DAP_HOOKS -D_LANGUAGE_C \
-DF3DEX_GBI_2 -DVERSION=0 -Wno-unused-parameter -Wno-sign-compare -Wno-unused-function -Wno-comment \
-Wno-builtin-declaration-mismatch -Dnullptr=NULL -DPC_ENHANCEMENTS -DBUGFIXES -fno-ipa-modref"
# C++ tests include apclient sources (json only); static so wine needs no libstdc++ dll
# (out/ gets the DLL's generated ap_slotdata_upgrades.h, made like the real build: apclient/embed_upgrades.cmake)
CXXFLAGS="-I/build/apclient/include -I/build/apclient/lib/json/include -I$CO -DAP_CLIENT_EXPORTS -static"
# one chroot entry for all builds; a test that doesn't build is listed in out/build_failed, the rest still run
build_cmd="cd /build/tests && cmake -DIN=/build/apworld/animal_crossing/slot_data_upgrades.json \
-DOUT=$CO/ap_slotdata_upgrades.h -P /build/apclient/embed_upgrades.cmake && for n in $names; do
  extra=''; [ -f \$n.flags ] && extra=\$(cat \$n.flags)
  if [ -f \$n.cpp ]; then
    i686-w64-mingw32-g++ -std=c++17 -Wall -Wextra -O1 $CXXFLAGS \$extra -o $CO/\$n.exe \$n.cpp || echo \$n >> $CO/build_failed
  else
    i686-w64-mingw32-gcc -std=gnu99 -Wall -Wextra -O1 $FLAGS \$extra -o $CO/\$n.exe \$n.c || echo \$n >> $CO/build_failed
  fi
done"
"$REPO/scripts/chroot_build.sh" /bin/sh -c "$build_cmd"

export WINEPREFIX="$IGN/out/tests/.wine" WINEDEBUG=-all
export WINEDLLOVERRIDES="mscoree,mshtml=d;winex11.drv=d"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/tmp/claude-$(id -u)/xdg}"
mkdir -p -m700 "$XDG_RUNTIME_DIR"
unset DISPLAY

fails=0
# test_pc_ap_slotdata_parse: its Python half first (gc_client's upgrade + json.dumps into $OUT/sd_py/); the C++
# test reads those and runs both upgrade paths through the shared C parser
case " $names " in *" test_pc_ap_slotdata_parse "*)
  echo "== slot_data fixtures: gc_client's upgrade + dumps (Python half of test_pc_ap_slotdata_parse)"
  bash -c 'source "$1/../scripts/ap_env.sh" && python "$1/gc/slot_data_py.py" "$2" 2> >(grep -vE "Could not load|ModuleNotFound|^\s|Traceback|ImportError|requests|^WARNING:root" >&2)' \
    _ "$HERE" "$OUT" || fails=$((fails + 1));;
esac
for n in $names; do
  echo "== $n"
  if grep -qx "$n" "$OUT/build_failed" 2>/dev/null; then
    echo "  -> FAILED (doesn't build, errors above)"; fails=$((fails + 1)); continue
  fi
  # each test runs with cwd = out/ so relative paths it creates land there
  code=0
  (cd "$OUT" && timeout 120 wine "./$n.exe" > "$n.log" 2>/dev/null) || code=$?
  tr -d '\r' < "$OUT/$n.log"
  [ "$code" = 0 ] || { echo "  -> FAILED (exit $code)"; fails=$((fails + 1)); }
done
# test_pc_gx_tev_source wrote the C const blocks; the build-time Vulkan variants' script must make the same text
case " $names " in *" test_pc_gx_tev_source "*)
  echo "== tev const blocks: C vs gen_tev_variants.py"
  if [ -f "$OUT/tev_consts_c.txt" ] && python3 "$REPO/pc/tools/gen_tev_variants.py" --print-consts 2>/dev/null \
       "$REPO/pc/include/pc_shader_seed.h" | cmp -s - "$OUT/tev_consts_c.txt"; then
    echo "  same"
  else
    echo "  -> FAILED (differ or missing; pc_gx_tev_source.c and gen_tev_variants.py must match)"; fails=$((fails + 1))
  fi;;
esac
case " $names " in *" test_gc_mailbox "*)
  echo "== GC client: mailbox header vs C (gc/check_slotdata.py)"
  bash -c 'source "$1/../scripts/ap_env.sh" && python "$1/gc/check_slotdata.py" "$2" 2> >(grep -vE "Could not load|ModuleNotFound|^\s|Traceback|ImportError|requests|^WARNING:root" >&2)' \
    _ "$HERE" "$OUT" || fails=$((fails + 1))
  echo "== GC client: Wii discovery + card handshake vs a fake Wii (gc/wii_check.py)"
  bash -c 'source "$1/../scripts/ap_env.sh" && python "$1/gc/wii_check.py" 2> >(grep -vE "Could not load|ModuleNotFound|^\s|Traceback|ImportError|requests|^WARNING:root" >&2)' \
    _ "$HERE" || fails=$((fails + 1))
  echo "== GC client: beach hint sync vs a fake mailbox (gc/check_client_hints.py)"
  bash -c 'source "$1/../scripts/ap_env.sh" && python "$1/gc/check_client_hints.py" 2> >(grep -vE "Could not load|ModuleNotFound|^\s|Traceback|ImportError|requests|^WARNING:root" >&2)' \
    _ "$HERE" || fails=$((fails + 1))
  echo "== GC client: DeathLink sync vs a fake mailbox (gc/check_client_death.py)"
  bash -c 'source "$1/../scripts/ap_env.sh" && python "$1/gc/check_client_death.py" 2> >(grep -vE "Could not load|ModuleNotFound|^\s|Traceback|ImportError|requests|^WARNING:root" >&2)' \
    _ "$HERE" || fails=$((fails + 1))
  echo "== GC client: diagnostics log vs packed diag structs (gc/check_diag.py)"
  bash -c 'source "$1/../scripts/ap_env.sh" && python "$1/gc/check_diag.py" 2> >(grep -vE "Could not load|ModuleNotFound|^\s|Traceback|ImportError|requests|^WARNING:root" >&2)' \
    _ "$HERE" || fails=$((fails + 1));;
esac
echo "== check_apworld_sync"
# Archipelago venv: the apworld's feature modules import Archipelago (stderr: other worlds' load noise)
# (bash: ap_env.sh and the stderr filter need it, this script is sh)
bash -c 'source "$1/../scripts/ap_env.sh" && python "$1/check_apworld_sync.py" 2> >(grep -vE "Could not load|ModuleNotFound|^\s|Traceback|ImportError|requests|^WARNING:root" >&2)' \
  _ "$HERE" || fails=$((fails + 1))
# apworld sphere checks (Archipelago venv); only on a full run
if [ $# -eq 0 ]; then
  echo "== apworld spheres"
  bash "$HERE/apworld/run.sh" || fails=$((fails + 1))
fi
echo "== $fails test file(s) failed"
[ "$fails" = 0 ]
