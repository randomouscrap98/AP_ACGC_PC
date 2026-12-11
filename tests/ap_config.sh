#!/usr/bin/env bash
# ap_config.ini handling of the real ap_client.dll (no server; not part of run.sh, needs the DLL build).
# Usage: tests/ap_config.sh     Output: check lines; exit code = failures. Scratch: ignore/out/tests/ap/out_config/
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/.." && pwd)"
IGN="$REPO/ignore"
RUN="$IGN/out/tests/ap/out_config"
rm -rf "$RUN"; mkdir -p "$RUN"

if [ -f "$IGN/out/ac_build32/CMakeCache.txt" ]; then
  dll_cmd='cd /out && cmake --build . --target ap_client -j$(nproc)'
else
  dll_cmd='cd /build && ./build_mingw.sh'
fi
exe_cmd="i686-w64-mingw32-gcc -std=gnu99 -Wall -Wextra -O1 -I/build/apclient/include \
  /build/tests/ap/ap_config_test.c -L/out/apclient -lap_client -o /build/ignore/out/tests/ap/out_config/ap_config_test.exe"
if ! "$REPO/scripts/chroot_build.sh" /bin/sh -c "$dll_cmd && $exe_cmd" > "$RUN/build.log" 2>&1; then
  echo "build failed ($RUN/build.log):"; tail -20 "$RUN/build.log"; exit 1
fi
cp "$IGN/out/ac_build32/bin/ap_client.dll" "$RUN/"

export WINEPREFIX="$IGN/out/tests/.wine" WINEDEBUG=-all
export WINEDLLOVERRIDES="mscoree,mshtml=d;winex11.drv=d"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/tmp/claude-$(id -u)/xdg}"
mkdir -p -m700 "$XDG_RUNTIME_DIR"
unset DISPLAY
code=0
(cd "$RUN" && timeout 120 wine ./ap_config_test.exe 2>/dev/null | tr -d '\r') || code=$?
exit $code
