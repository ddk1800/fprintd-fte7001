#!/usr/bin/env bash
set -euo pipefail

ROOT=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
BUILD_DIR=${BUILD_DIR:-"$ROOT/build"}
GPIOD_LIB=${GPIOD_LIB:-/usr/local/lib/fte7001/libgpiod.so.3.1.2}
OUT_DIR=${OUT_DIR:-"$ROOT/dist"}
VERSION=${VERSION:-2.3-2}
ARCH=$(dpkg --print-architecture)
MULTIARCH=$(dpkg-architecture -qDEB_HOST_MULTIARCH)

fail() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }
[[ "$ARCH" == amd64 ]] || fail "this package recipe targets Ubuntu amd64; got $ARCH"
[[ "$BUILD_DIR" == /* ]] || BUILD_DIR="$ROOT/$BUILD_DIR"
[[ -f "$GPIOD_LIB" ]] || fail "missing libgpiod runtime: $GPIOD_LIB"

mkdir -p "$OUT_DIR"
STAGE=$(mktemp -d "${TMPDIR:-/tmp}/fte7001-deb.XXXXXX")
trap 'rm -rf "$STAGE"' EXIT
MESON_STAGE="$STAGE/meson-root"
PKGROOT="$STAGE/package"
DESTDIR="$MESON_STAGE" meson install -C "$BUILD_DIR"
LIBFPRINT="$MESON_STAGE/usr/lib/$MULTIARCH/libfprint-2.so.2.0.0"
[[ -f "$LIBFPRINT" ]] || fail "Meson install output missing: $LIBFPRINT"
install -d "$PKGROOT/DEBIAN" \
  "$PKGROOT/usr/lib/fprintd-fte7001" \
  "$PKGROOT/usr/libexec/fte7001" \
  "$PKGROOT/usr/bin" \
  "$PKGROOT/usr/share/fprintd-fte7001" \
  "$PKGROOT/usr/lib/systemd/system/fprintd.service.d" \
  "$PKGROOT/usr/lib/systemd/system" \
  "$PKGROOT/etc/modprobe.d" \
  "$PKGROOT/usr/share/doc/fprintd-fte7001"

install -m 0644 "$LIBFPRINT" "$PKGROOT/usr/lib/fprintd-fte7001/libfprint-2.so.2.0.0"
ln -s libfprint-2.so.2.0.0 "$PKGROOT/usr/lib/fprintd-fte7001/libfprint-2.so.2"
install -m 0644 "$GPIOD_LIB" "$PKGROOT/usr/lib/fprintd-fte7001/libgpiod.so.3.1.2"
ln -s libgpiod.so.3.1.2 "$PKGROOT/usr/lib/fprintd-fte7001/libgpiod.so.3"
install -m 0755 "$ROOT/packaging/deb/bind-spidev" "$PKGROOT/usr/libexec/fte7001/bind-spidev"
install -m 0755 "$ROOT/packaging/deb/unbind-spidev" "$PKGROOT/usr/libexec/fte7001/unbind-spidev"
install -m 0755 "$ROOT/scripts/extract-ft9338-firmware.py" "$PKGROOT/usr/bin/fte7001-extract-firmware"
install -m 0644 "$ROOT/packaging/deb/fte7001-spidev-bind.service" "$PKGROOT/usr/lib/systemd/system/fte7001-spidev-bind.service"
install -m 0644 "$ROOT/packaging/deb/fprintd.service.d/99-fte7001.conf" "$PKGROOT/usr/lib/systemd/system/fprintd.service.d/99-fte7001.conf"
install -m 0644 "$ROOT/packaging/deb/fte7001-spidev.conf" "$PKGROOT/etc/modprobe.d/fte7001-spidev.conf"
install -m 0644 "$ROOT/packaging/deb/copyright" "$PKGROOT/usr/share/doc/fprintd-fte7001/copyright"
install -m 0644 "$ROOT/packaging/deb/copyright.libgpiod" "$PKGROOT/usr/share/doc/fprintd-fte7001/copyright.libgpiod"
install -m 0644 "$ROOT/packaging/README.md" "$PKGROOT/usr/share/doc/fprintd-fte7001/README.md"
install -m 0644 "$ROOT/docs/firmware.md" "$PKGROOT/usr/share/doc/fprintd-fte7001/firmware.md"

python3 - "$ROOT/packaging/deb/control.in" "$PKGROOT/DEBIAN/control" "$VERSION" "$ARCH" <<'PY'
from pathlib import Path
import sys
source, target, version, arch = sys.argv[1:]
text = Path(source).read_text(encoding="utf-8")
Path(target).write_text(text.replace("@VERSION@", version).replace("@ARCH@", arch), encoding="utf-8")
PY
install -m 0755 "$ROOT/packaging/deb/postinst" "$PKGROOT/DEBIAN/postinst"
install -m 0755 "$ROOT/packaging/deb/prerm" "$PKGROOT/DEBIAN/prerm"
install -m 0755 "$ROOT/packaging/deb/postrm" "$PKGROOT/DEBIAN/postrm"
printf '%s\n' '/etc/modprobe.d/fte7001-spidev.conf' > "$PKGROOT/DEBIAN/conffiles"
chmod 0644 "$PKGROOT/DEBIAN/conffiles"

OUT="$OUT_DIR/fprintd-fte7001_${VERSION}_${ARCH}.deb"
dpkg-deb --build --root-owner-group "$PKGROOT" "$OUT"
printf 'Built %s\n' "$OUT"
