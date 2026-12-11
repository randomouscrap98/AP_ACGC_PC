#!/usr/bin/env bash
# Local-server check of ap_hint_location (port 38285, not the user's 38281 or Claude's 38282/38283): the DLL sends a
# LocationScouts create_as_hint=2 and the hint shows up in ap_hint_get. Needs a chroot build (ignore/out/ac_build32).
# Seed: players/beach10.yaml, generated once into ignore/out/tests/ap_hint_rig/seed. (pi, beach hints 2026-11-23)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
IGN="$REPO/ignore"
OUT="$IGN/out/tests/ap_hint_rig"
RUN="$OUT/run"
PORT=38285
rm -rf "$RUN"; mkdir -p "$RUN"
if ! ls "$OUT/seed/"*.zip >/dev/null 2>&1; then
  echo "== generate"
  (cd "$IGN/Archipelago" && SKIP_REQUIREMENTS_UPDATE=1 ../out/claude_venv/sandbox/bin/python Generate.py \
    --player_files_path "$HERE/players" --outputpath "$OUT/seed" > "$OUT/generate.log" 2>&1)
fi
ZIP=$(ls "$OUT/seed/"*.zip | head -n1)
echo "== build"
"$REPO/scripts/chroot_build.sh" /bin/sh -c "i686-w64-mingw32-gcc -std=gnu99 -Wall -Wextra -O1 -I/build/apclient/include \
  /build/tests/ap_hint_rig/ap_hint_rig.c -L/out/apclient -lap_client \
  -o /build/ignore/out/tests/ap_hint_rig/run/ap_hint_rig.exe"
cp "$IGN/out/ac_build32/bin/ap_client.dll" "$RUN/"
printf 'host=ws://localhost:%s\nslotname=Beach10\n' "$PORT" > "$RUN/ap_config.ini"
echo "== server ($(basename "$ZIP"), port $PORT)"
bash -c 'source "$1/scripts/ap_env.sh" >/dev/null 2>&1 && exec python MultiServer.py --port "$2" --disable_save "$3"' \
  _ "$REPO" "$PORT" "$ZIP" < /dev/null > "$OUT/server.log" 2>&1 &
SERVER=$!
trap 'kill "$SERVER" 2>/dev/null || true' EXIT
for _ in $(seq 150); do (echo > "/dev/tcp/127.0.0.1/$PORT") 2>/dev/null && break; sleep 0.2; done
(echo > "/dev/tcp/127.0.0.1/$PORT") 2>/dev/null || { echo "server didn't start"; tail -20 "$OUT/server.log"; exit 1; }
echo "== exe"
export WINEPREFIX="$IGN/out/tests/.wine" WINEDEBUG=-all
export WINEDLLOVERRIDES="mscoree,mshtml=d;winex11.drv=d"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/tmp/claude-$(id -u)/xdg}"
mkdir -p -m700 "$XDG_RUNTIME_DIR"
unset DISPLAY
code=0
(cd "$RUN" && timeout 120 wine ./ap_hint_rig.exe > "$OUT/rig.log" 2> "$OUT/dll.log") || code=$?
tr -d '\r' < "$OUT/rig.log"
echo "== server log (hint lines)"
grep -E "Hint|hint|LocationScouts|connected|Connected" "$OUT/server.log" | tail -20 || true
exit "$code"
