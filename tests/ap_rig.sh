#!/usr/bin/env bash
# apclient test rig (not part of run.sh; slow, needs the AP venv).
# Builds ap_client.dll + ap/ap_rig.exe, hosts a fixed seed (ap/players/RigSlot.yaml) on port 38283
# without a save file, runs the exe under headless wine and answers its requests (see ap_rig.c).
# Usage: tests/ap_rig.sh       Output: the exe's check lines; exit code = failures.
# Logs: ignore/out/tests/ap/out/ (build.log, gen.log, server.log, rig*.log, dll_rig*.log).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/.." && pwd)"
IGN="$REPO/ignore"
RIG="$HERE/ap"
OUT="$IGN/out/tests/ap/out"
RUN="$OUT/run"
PORT=38283 # not the user's 38281 or Claude's manual 38282
rm -rf "$OUT"; mkdir -p "$RUN"

# --- build (incremental if the build dir is configured) ---
echo "== build"
if [ -f "$IGN/out/ac_build32/CMakeCache.txt" ]; then
  dll_cmd='cd /out && cmake --build . --target ap_client -j$(nproc)'
else
  dll_cmd='cd /build && ./build_mingw.sh'
fi
exe_cmd="i686-w64-mingw32-gcc -std=gnu99 -Wall -Wextra -O1 -I/build/apclient/include \
  /build/tests/ap/ap_rig.c -L/out/apclient -lap_client -o /build/ignore/out/tests/ap/out/run/ap_rig.exe"
if ! "$REPO/scripts/chroot_build.sh" /bin/sh -c "$dll_cmd && $exe_cmd" > "$OUT/build.log" 2>&1; then
  echo "build failed ($OUT/build.log):"; tail -20 "$OUT/build.log"; exit 1
fi
grep -i "warning" "$OUT/build.log" | head -5 || true
cp "$IGN/out/ac_build32/bin/ap_client.dll" "$RUN/"

# --- seed (regenerated only when the yaml or the apworld changed) ---
source "$REPO/scripts/ap_env.sh" # cd into ignore/Archipelago, venv, $outdir
seeddir="$outdir/rig"
hash=$(cat "$RIG/players/"*.yaml "$REPO/apworld/animal_crossing/"*.py | sha1sum | cut -d' ' -f1)
if ! ls "$seeddir"/1/AP_*.zip "$seeddir"/2/AP_*.zip > /dev/null 2>&1 || [ "$(cat "$seeddir/hash" 2>/dev/null)" != "$hash" ]; then
  echo "== generate"
  rm -rf "$seeddir"; mkdir -p "$seeddir"
  # Two seeds of the same yaml: phase 3 restarts the server on the other one (same slot name)
  for n in 1 2; do
    mkdir -p "$seeddir/$n"
    if ! python Generate.py --player_files_path "$RIG/players" --outputpath "$seeddir/$n" --seed "$n" \
        >> "$OUT/gen.log" 2>&1; then
      echo "generate failed ($OUT/gen.log):"; tail -20 "$OUT/gen.log"; exit 1
    fi
  done
  echo "$hash" > "$seeddir/hash"
fi
zip=$(ls "$seeddir"/1/AP_*.zip)
zip2=$(ls "$seeddir"/2/AP_*.zip)

# --- server, console fed through a fifo (kept open on fd 3 so it never sees EOF) ---
mkfifo "$OUT/server.in"
exec 3<>"$OUT/server.in"
SERVER=
EXE=
port_open() { (echo > "/dev/tcp/127.0.0.1/$PORT") 2>/dev/null; }
start_server() {
  python MultiServer.py --port "$PORT" --disable_save "$zip" < "$OUT/server.in" >> "$OUT/server.log" 2>&1 &
  SERVER=$!
  for _ in $(seq 150); do port_open && return 0; sleep 0.2; done
  echo "server didn't start ($OUT/server.log):"; tail -20 "$OUT/server.log"; exit 1
}
stop_server() {
  [ -n "$SERVER" ] && kill "$SERVER" 2>/dev/null && wait "$SERVER" 2>/dev/null || true
  SERVER=
}
cleanup() {
  [ -n "$EXE" ] && kill "$EXE" 2>/dev/null || true
  stop_server
}
trap cleanup EXIT
echo "== server ($(basename "$zip"), port $PORT)"
start_server

# --- exe under headless wine ---
printf 'host=ws://localhost:%s\nslotname=RigSlot\n' "$PORT" > "$RUN/ap_config.ini"
export WINEPREFIX="$IGN/out/tests/.wine" WINEDEBUG=-all
export WINEDLLOVERRIDES="mscoree,mshtml=d;winex11.drv=d"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/tmp/claude-$(id -u)/xdg}"
mkdir -p -m700 "$XDG_RUNTIME_DIR"
unset DISPLAY

# expect <pattern> <n> [current]: wait (5s max) until server.log has n matching lines, then make
# sure no extra ones follow. "current": only lines of the running server (the log spans restarts).
# Writes "ok" or "fail ..." for the exe.
count_lines() {
  local from=1
  [ "$2" = current ] && from=$(grep -n "Hosting game" "$OUT/server.log" | tail -n1 | cut -d: -f1)
  tail -n +"$from" "$OUT/server.log" | grep -c -- "$1" || true
}
expect() {
  local got=0
  for _ in $(seq 50); do
    got=$(count_lines "$1" "$3")
    [ "$got" -ge "$2" ] && break
    sleep 0.1
  done
  sleep 1
  got=$(count_lines "$1" "$3")
  if [ "$got" = "$2" ]; then echo ok; else echo "fail: $got lines, want $2"; fi
}

# run_exe <log name> [args]: run the exe, answer its requests until it exits, print its output.
# Returns its exit code (= its failures).
run_exe() {
local log="$1"; shift
(cd "$RUN" && timeout 240 wine ./ap_rig.exe "$@" > "$OUT/$log.log" 2> "$OUT/dll_$log.log") &
EXE=$!
while kill -0 "$EXE" 2>/dev/null; do
  for req in "$RUN"/req_*; do
    [ -e "$req" ] || continue
    name="${req##*/req_}"
    rm -f "$req"
    result=
    case "$name" in
      send) echo "/send RigSlot Small Bell Credit" >&3 ;;
      restart) stop_server; start_server ;;
      server_down) stop_server ;;
      server_up_seed2) zip="$zip2"; start_server ;;
      expect_loc_*) result=$(expect "sent .* to RigSlot (Starting Loan 1)" "${name##*_}") ;;
      expect_goal_*) result=$(expect "RigSlot (Team #1) has completed their goal" "${name##*_}") ;;
      expect_favor3_*) result=$(expect "sent .* to RigSlot (Favor 3)" "${name##*_}") ;;
      expect_favor4_*) result=$(expect "sent .* to RigSlot (Favor 4)" "${name##*_}" current) ;;
      *) echo "unknown request $name" ;;
    esac
    [ -n "$result" ] && [ "$result" != ok ] && echo "  ($name: $result)"
    printf '%s' "$result" > "$RUN/ack_$name"
  done
  sleep 0.1
done
local code=0
wait "$EXE" || code=$?
EXE=
tr -d '\r' < "$OUT/$log.log"
[ "$code" = 124 ] && echo "   ($log timed out)"
return "$code"
}

code=0
run_exe rig || code=$((code + $?))
# Fresh process, same server: checks what the DLL learns from the server's checked list
run_exe rig2 phase2 || code=$((code + $?))
# Fresh process, then the server comes back on another seed: refused, nothing queued reaches it
run_exe rig3 phase3 || code=$((code + $?))
if [ "$code" != 0 ]; then
  echo "== FAILED ($code); logs in ignore/out/tests/ap/out/ (dll_rig*.log, server.log)"
fi
exit "$code"
