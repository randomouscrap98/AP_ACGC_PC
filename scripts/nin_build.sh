#!/bin/sh
# Claude's build of the Nintendont fork: build_nintendont.sh inside the exported mingw rootfs (ignore/debroot, Debian,
# glibc) with the pinned devkitPro packages from Dockerfile.nintendont extracted into ignore/out/devkitpro/root.
# Output: ignore/out/ac_nin_out/apps/AnimalCrossingAP (never build/: same rule as chroot_build.sh). Args go to
# build_nintendont.sh (--clean). debroot has no zip and a minimal python, so nin_zip_shim stands in for zip.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/.." && pwd)"
IGN="$REPO/ignore"
DKP="$REPO/ignore/out/devkitpro"
if [ ! -x "$DKP/root/opt/devkitpro/devkitPPC/bin/powerpc-eabi-gcc" ]; then
  # Same URLs and hashes as Dockerfile.nintendont
  mkdir -p "$DKP/pkgs" "$DKP/root"
  cd "$DKP/pkgs"
  A=https://wii.leseratte10.de/devkitPro
  for u in "devkitARM/r53%20%282019-06%29/devkitARM-r53-1-linux.pkg.tar.xz" \
           "devkitPPC/r35/devkitPPC-r35-1-linux.pkg.tar.xz" \
           "devkitPPC/devkitppc-rules/devkitppc-rules-1.0.1-1-any.pkg.tar.xz" \
           "libogc/libogc_1.8.23%20%282019-10-02%29/libogc-1.8.23-1-any.pkg.tar.xz" \
           "other-stuff/gamecube-tools/gamecube-tools-1.0.3-1-linux_x86_64.pkg.tar.xz" \
           "other-stuff/general-tools/general-tools-1.2.0-2-linux_x86_64.pkg.tar.xz"; do
    [ -f "$(basename "$u")" ] || curl -fsSLO "$A/$u"
  done
  grep -o '"[0-9a-f]\{64\}  [a-zA-Z-]*\.pkg\.tar\.xz"' "$REPO/Dockerfile.nintendont" | tr -d '"' | while read -r h n; do
    f=$(ls ${n%%.pkg.tar.xz}-[0-9r]*.pkg.tar.xz | head -1)
    echo "$h  $f"
  done | sha256sum -c -
  for p in *.pkg.tar.xz; do tar -xJf "$p" -C "$DKP/root" opt; done
fi
mkdir -p "$IGN/out/ac_nin_out/bin"
cp "$HERE/nin_zip_shim" "$IGN/out/ac_nin_out/bin/zip"
D=/build/ignore/out/devkitpro/root/opt/devkitpro
CB_OUT="$IGN/out/ac_nin_out" exec "$HERE/chroot_build.sh" /usr/bin/env DEVKITPRO=$D DEVKITPPC=$D/devkitPPC \
  DEVKITARM=$D/devkitARM PATH=/out/bin:$D/tools/bin:/usr/bin:/bin NIN_BUILD_DIR=/out /build/build_nintendont.sh "$@"
