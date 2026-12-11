#!/usr/bin/env bash
# The game's shaders (pc/shaders) must compile as GL GLSL 3.30 and as Vulkan SPIR-V (glslang -V defines VULKAN:
# the LOC / SAMPLER slot macros). glslang comes from Alpine's package, unpacked once into ignore/out/tests/shaders/glslang/.
# Usage: tests/shaders/check.sh     exit code = failures
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
IGN="$REPO/ignore"
SHADERS="$REPO/pc/shaders"
G="$IGN/out/tests/shaders/glslang"
if command -v glslang >/dev/null; then
  gl() { glslang "$@"; } # Arch sandbox / host: system package
else
  if [ ! -x "$G/usr/bin/glslang" ]; then # old Alpine sandbox
    mkdir -p "$G" && (cd "$G" && apk fetch -q glslang glslang-libs && for f in *.apk; do tar xzf "$f" 2>/dev/null; done)
  fi
  gl() { LD_LIBRARY_PATH="$G/usr/lib" "$G/usr/bin/glslang" "$@"; }
fi
out="$(mktemp -d)"
fails=0
check() { # name, then the command; prints ok / FAIL with its output
  local name="$1"; shift
  if log="$("$@" 2>&1)"; then echo "ok   $name"; else echo "FAIL $name"; echo "$log" | grep -v '^default\.' | sed 's/^/     /'; fails=$((fails + 1)); fi
}
check "GL GLSL 3.30" gl "$SHADERS/default.vert" "$SHADERS/default.frag"
for s in vert frag; do
  check "Vulkan SPIR-V $s" gl -V --amb --target-env vulkan1.0 -o "$out/$s.spv" "$SHADERS/default.$s"
  check "spirv-val $s" spirv-val --target-env vulkan1.0 "$out/$s.spv"
done
check "Vulkan link vert+frag" gl -V --amb --target-env vulkan1.0 -l -o "$out/linked.spv" "$SHADERS/default.vert" "$SHADERS/default.frag"
# copy.*: Vulkan only (EFB copies)
for s in vert frag; do
  check "Vulkan SPIR-V copy.$s" gl -V --target-env vulkan1.0 -o "$out/copy_$s.spv" "$SHADERS/copy.$s"
  check "spirv-val copy.$s" spirv-val --target-env vulkan1.0 "$out/copy_$s.spv"
done
rm -rf "$out"
exit $fails
