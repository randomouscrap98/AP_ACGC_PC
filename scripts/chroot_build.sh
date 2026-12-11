#!/bin/sh
# Enter the exported build image (ignore/debroot) via a user namespace + chroot.
# No root needed. Usage: chroot_build.sh [command...]
# Default command builds the project: cd /build && ./build_mingw.sh
# HOST_DIR is passed like build_podman.sh does, so build_mingw.sh rewrites /build paths in
# compile_commands.json (and refreshes .clangd) instead of leaving the LSP with a broken database.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$(dirname "$HERE")" && pwd)"
IGN="$REPO/ignore"
export CB_ROOT="${CB_ROOT:-$IGN/debroot}"
export CB_REPO="${CB_REPO:-$REPO}" # another source tree: CB_REPO=dir (e.g. a reference copy)
# Build output lives in ignore/out (outside the container overlay; survives resets), not build/windows32: relinking rewrites the exe/dll in
# place, which crashes the user's running game. Mounted at /out inside the chroot.
export CB_OUT="${CB_OUT:-$IGN/out/ac_build32}"
mkdir -p "$CB_OUT" "$CB_ROOT/out"

[ -x "$CB_ROOT/bin/sh" ] || { echo "No rootfs at $CB_ROOT; run export_rootfs.sh on the host first" >&2; exit 1; }

if [ $# -eq 0 ]; then
  set -- /bin/sh -c 'cd /build && ./build_mingw.sh'
fi

exec unshare -Urm --propagation private sh -c '
  # --rbind fallback: under bwrap the repo has read-only sub-mounts (.git), and a plain bind of a tree with
  # locked sub-mounts fails with EINVAL in a user namespace
  mount --bind "$CB_REPO" "$CB_ROOT/build" 2>/dev/null || mount --rbind "$CB_REPO" "$CB_ROOT/build"
  mount --bind "$CB_OUT" "$CB_ROOT/out" 2>/dev/null || mount --rbind "$CB_OUT" "$CB_ROOT/out"
  mount -t proc proc "$CB_ROOT/proc" 2>/dev/null || mount --rbind /proc "$CB_ROOT/proc"
  mount --rbind /dev "$CB_ROOT/dev"
  mount --rbind /sys "$CB_ROOT/sys"
  [ -e /etc/resolv.conf ] && mount --bind /etc/resolv.conf "$CB_ROOT/etc/resolv.conf" 2>/dev/null || true
  exec chroot "$CB_ROOT" /usr/bin/env -i HOME=/root TERM="${TERM:-dumb}" \
    PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin \
    SDL3_DIR="${SDL3_DIR:-}" OPENSSL_DIR="${OPENSSL_DIR:-}" HOST_DIR="$CB_REPO" BUILD_DIR="${BUILD_DIR:-/out}" "$@"
' sh "$@"
