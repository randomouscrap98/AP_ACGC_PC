#!/bin/sh
# Builds ap_ui_shot.exe (mingw, with the real ap_ui.cpp / ap_messages.cpp / ImGui and pc/src/pc_ap_ui_gl.c) and runs
# it under Xvfb + Wine. Screenshots (PNG) and the log land in ignore/out/tests/ui_shot/out/. Needs a game build first
# (ignore/out/ac_build32: the generated ap_ui_font.h and SDL3.dll).
#   run.sh --ref [rev]: the old API instead (ap_ui.h / ap_ui.cpp from git rev, default HEAD, with ImGui's GL
#   backend from that rev), into out_ref/, to compare against: compare.py out_ref out
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
IGN="$REPO/ignore"
O="$IGN/out/tests/ui_shot" # out/, out_ref/, ref_src/
CO=/build/ignore/out/tests/ui_shot # $O in the chroot
OUT=out
PRE=
SDL=/opt/SDL3-3.4.20/i686-w64-mingw32 # the build image's
if [ "$1" = "--ref" ]; then
  OUT=out_ref
  REV="${2:-HEAD}"
  rm -rf "$O/ref_src"; mkdir -p "$O/ref_src/backends"
  for f in include/ap_ui.h src/ap_ui.cpp lib/imgui/backends/imgui_impl_opengl3.cpp lib/imgui/backends/imgui_impl_opengl3.h \
           lib/imgui/backends/imgui_impl_opengl3_loader.h; do
    case "$f" in lib/imgui/backends/*) dst="$O/ref_src/backends/$(basename "$f")" ;; *) dst="$O/ref_src/$(basename "$f")" ;; esac
    git -C "$REPO" show "$REV:apclient/$f" > "$dst"
  done
  SRCS="$CO/ref_src/ap_ui.cpp $CO/ref_src/backends/imgui_impl_opengl3.cpp"
  FLAGS="-I$CO/ref_src -DAP_UI_OLD_API"
else
  # The C files as C first
  PRE="i686-w64-mingw32-gcc -O1 -Wall -Wextra -Iinclude -I/build/pc/include -I/build/pc/lib/glad/include -I$SDL/include -c \
    /build/pc/src/pc_ap_ui_gl.c -o /tmp/pc_ap_ui_gl.o && i686-w64-mingw32-gcc -O1 -I/build/pc/lib/glad/include -c \
    /build/pc/lib/glad/src/gl.c -o /tmp/glad.o &&"
  SRCS="src/ap_ui.cpp /tmp/pc_ap_ui_gl.o /tmp/glad.o"
  FLAGS="-I/build/pc/include -I/build/pc/lib/glad/include"
fi
rm -rf "$O/$OUT"; mkdir -p "$O/$OUT"
"$REPO/scripts/chroot_build.sh" /bin/sh -c "cd /build/apclient && $PRE i686-w64-mingw32-g++ -std=c++17 -O1 -Wall -Wextra -Wno-sign-compare \
  $FLAGS -Iinclude -Isrc -Ilib/imgui -Ilib/ini -I/out/apclient/generated -I$SDL/include \
  '-DIMGUI_USER_CONFIG=\"ap_imconfig.h\"' -DINI_IMPLEMENTATION \
  /build/tests/ui_shot/ap_ui_shot.cpp $SRCS src/ap_ui_log.cpp src/ap_ui_cmdline.cpp src/ap_ui_lists.cpp src/ap_messages.cpp lib/imgui/imgui.cpp \
  lib/imgui/imgui_draw.cpp lib/imgui/imgui_tables.cpp lib/imgui/imgui_widgets.cpp \
  $SDL/lib/libSDL3.dll.a -static \
  -o $CO/$OUT/ap_ui_shot.exe"
cp "$IGN/out/ac_build32/bin/SDL3.dll" "$O/$OUT/"
export WINEPREFIX="$IGN/out/tests/.wine" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml=d"
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/tmp/claude-$(id -u)/xdg}"
mkdir -p -m700 "$XDG_RUNTIME_DIR"
code=0
(cd "$O/$OUT" && timeout 120 xvfb-run -a -s "-screen 0 1280x720x24" wine ./ap_ui_shot.exe > run.log 2>&1) || code=$?
tr -d '\r' < "$O/$OUT/run.log" | grep -vE "fixme|err:|ALSA|libEGL|vulkan|winebth" || true
python3 - "$O/$OUT" <<'PY'
import os, sys, zlib, struct
d = sys.argv[1]
for name in sorted(os.listdir(d)):
    if not name.endswith(".ppm"): continue
    data = open(os.path.join(d, name), "rb").read()
    parts = data.split(b"\n", 3)
    w, h = map(int, parts[1].split()); px = parts[3]
    raw = b"".join(b"\0" + px[y*w*3:(y+1)*w*3] for y in range(h))
    chunk = lambda t, b: struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b) & 0xffffffff)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b"")
    open(os.path.join(d, name[:-4] + ".png"), "wb").write(png)
PY
echo "exit $code"
[ "$code" = 0 ]
