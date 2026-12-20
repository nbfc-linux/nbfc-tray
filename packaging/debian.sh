#!/bin/bash

set -e
export DEBIAN_FRONTEND=noninteractive

cd "$(dirname "$0")"

osr=/etc/os-release; [ -r "$osr" ] || osr=/usr/lib/os-release
[ -r "$osr" ] || { echo "Unsupported OS"; exit 1; }
. "$osr"
case " ${ID:-} ${ID_LIKE:-} " in
  *debian*|*ubuntu*) ;;  # Mint 21: ID_LIKE=ubuntu without debian
  *) echo "Not on debian"; exit 1 ;;
esac

apt update

apt install -y --no-install-recommends man-db \
  ca-certificates \
  git \
  gcc \
  meson \
  libgtk-3-dev

# With an argument, build that source tree instead of cloning from GitHub.
if [ $# -ge 1 ]; then
  [ -d "$1" ] || { echo "Not a directory: $1"; exit 1; }
  SRC="$1"
else
  rm -rf nbfc-tray
  git clone https://github.com/nbfc-linux/nbfc-tray
  SRC=nbfc-tray
fi

cd "$SRC"

VERSION=$(./get_version.sh)

meson setup build --prefix=/usr -Db_pie=true
meson compile -C build

DEST_DIR=/tmp/nbfc-tray.build

rm -rf "$DEST_DIR"

mkdir -p "$DEST_DIR/DEBIAN"

DESTDIR="$DEST_DIR" meson install -C build

install -Dm644 doc/nbfc-tray.1 "$DEST_DIR/usr/share/man/man1/nbfc-tray.1"

find "$DEST_DIR" -path '*/share/man/*' -type f ! -name '*.gz' -exec gzip -9 -n -f {} +

# fix: lintian E: unstripped-binary-or-object -- strip ELF binaries; strip refuses non-ELF files on its own.
find "$DEST_DIR" -type f -exec strip --strip-unneeded {} + 2>/dev/null || true

# fpm parity: Installed-Size = int(bytes/1024)
INSTALLED_SIZE=$(find "$DEST_DIR" -type f -not -path "$DEST_DIR/DEBIAN/*" -printf '%s\n' | awk '{s+=$1} END {printf "%d\n", s/1024}')

ARCH=$(dpkg --print-architecture)

# fix: lintian E: extended-description-is-empty -- the Description field had
# only a one-line synopsis; Debian policy requires an extended description.
cat > "$DEST_DIR/DEBIAN/control" <<'EOF'
Package: nbfc-tray
Version: @VERSION@
Architecture: @ARCH@
Maintainer: Benjamin Abendroth <braph93@gmx.de>
Installed-Size: @INSTALLED_SIZE@
Depends: libc6, libgtk-3-0 | libgtk-3-0t64
Section: x11
Priority: optional
Homepage: https://github.com/nbfc-linux/nbfc-tray
Description: Generic System Tray Applet for NBFC-Linux
 nbfc-tray is a system tray applet for controlling notebook fans on Linux.
 It shows one slider per fan plus an Auto toggle and reads the fan state
 from the nbfc-linux daemon, so it works in any desktop that provides a
 system tray.
EOF

sed -i \
  -e "s|@VERSION@|$VERSION|g" \
  -e "s|@ARCH@|$ARCH|g" \
  -e "s|@INSTALLED_SIZE@|$INSTALLED_SIZE|g" \
  "$DEST_DIR/DEBIAN/control"

mkdir -p "$DEST_DIR/usr/share/doc/nbfc-tray"
cat > "$DEST_DIR/usr/share/doc/nbfc-tray/copyright" <<'EOF'
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: nbfc-tray
Source: https://github.com/nbfc-linux/nbfc-tray

Files: *
Copyright: 2026 Benjamin Abendroth
License: GPL-3+
EOF

BUILD_DATE=$(date +%F)
cat > "$DEST_DIR/usr/share/doc/nbfc-tray/changelog" <<EOF
nbfc-tray ($VERSION) stable; urgency=medium

  * Package built on $BUILD_DATE.

 -- Benjamin Abendroth <braph93@gmx.de>  $(date -R)
EOF
gzip -9 -n -f "$DEST_DIR/usr/share/doc/nbfc-tray/changelog"

# md5sums sorted bytewise (LC_ALL=C) like fpm/Ruby.
(cd "$DEST_DIR" && find . -type f -not -path './DEBIAN/*' -printf '%P\n' | LC_ALL=C sort | while IFS= read -r f; do md5sum "$f"; done) > "$DEST_DIR/DEBIAN/md5sums"

# fpm wrote conffiles for /etc files; dpkg-deb does not
(cd "$DEST_DIR" && find etc -type f | sed 's|^|/|' | sort > DEBIAN/conffiles)

OUT_DIR="/root/$(basename "$0" .sh)/packages"

rm -rf "$OUT_DIR"

mkdir -p "$OUT_DIR"

PKG="$OUT_DIR/nbfc-tray_${VERSION}_${ARCH}.deb"

dpkg-deb --build --root-owner-group -Zgzip "$DEST_DIR" "$PKG"

apt install -y "$PKG"

man -w nbfc-tray >/dev/null 2>&1 || { echo "nbfc-tray.1 man page not available after install"; exit 1; }
