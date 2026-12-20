#!/bin/bash

set -e

cd "$(dirname "$0")"

osr=/etc/os-release; [ -r "$osr" ] || osr=/usr/lib/os-release
[ -r "$osr" ] || { echo "Unsupported OS"; exit 1; }
. "$osr"
case " ${ID:-} ${ID_LIKE:-} " in
  *opensuse*) ;;
  *) echo "Not on opensuse"; exit 1 ;;
esac

zypper -n --gpg-auto-import-keys refresh

zypper -n --gpg-auto-import-keys install --no-recommends man \
  git \
  gcc \
  meson \
  gtk3-devel \
  rpm-build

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

RPM_TOPDIR=/tmp/nbfc-tray.rpm

rm -rf "$RPM_TOPDIR"

mkdir -p "$RPM_TOPDIR/SOURCES" "$RPM_TOPDIR/SPECS"

git archive --format=tar.gz --prefix="nbfc-tray-$VERSION/" -o "$RPM_TOPDIR/SOURCES/nbfc-tray-$VERSION.tar.gz" HEAD

cat > "$RPM_TOPDIR/SPECS/nbfc-tray.spec" <<'EOF'
Name:           nbfc-tray
Version:        @VERSION@
Release:        1
%define _build_id_links none
Summary:        Generic System Tray Applet for NBFC-Linux
License:        GPL-3.0-or-later
URL:            https://github.com/nbfc-linux/nbfc-tray
Packager:       Benjamin Abendroth <braph93@gmx.de>
# fix: runtime dependency parity with the Fedora spec -- the tray binary links
# against GTK 3, so the package must require it.
Requires:       gtk3

Source0:        nbfc-tray-@VERSION@.tar.gz

%description
Generic System Tray Applet for NBFC-Linux

%prep
%setup -q

%build
meson setup build --prefix=/usr -Db_pie=true
meson compile -C build

%install
DESTDIR=%{buildroot} meson install -C build
install -Dm644 %{_builddir}/nbfc-tray-%{version}/doc/nbfc-tray.1 %{buildroot}%{_mandir}/man1/nbfc-tray.1
find %{buildroot} -path '*/share/man/*' -type f ! -name '*.gz' -exec gzip -9 -f {} +


%files
# fix: rpmlint W: non-conffile-in-etc -- mark the autostart desktop file as a
# conffile so rpm tracks it under /etc (noreplace keeps user edits on upgrade).
%config(noreplace) /etc/xdg/autostart/nbfc-tray.desktop
/usr/bin/nbfc-tray
/usr/share/nbfc-tray/tray.png
%{_mandir}/man1/nbfc-tray.1*
EOF

sed -i \
  -e "s|@VERSION@|$VERSION|g" \
  "$RPM_TOPDIR/SPECS/nbfc-tray.spec"

cat >> "$RPM_TOPDIR/SPECS/nbfc-tray.spec" <<EOF
%changelog
* $(LC_ALL=C date '+%a %b %d %Y') Benjamin Abendroth <braph93@gmx.de> - $VERSION-1
- Update to $VERSION
EOF

rpmbuild -bb \
  --define "_topdir $RPM_TOPDIR" \
  "$RPM_TOPDIR/SPECS/nbfc-tray.spec"

OUT_DIR="/root/$(basename "$0" .sh)/packages"

rm -rf "$OUT_DIR"

mkdir -p "$OUT_DIR"

PKG=$(find "$RPM_TOPDIR/RPMS" -name "nbfc-tray-${VERSION}-1.*.rpm" | grep -v debug)

cp "$PKG" "$OUT_DIR"

# Tumbleweed image excludes docs by default; override so man pages install.
mkdir -p /etc/zypp/zypp.conf.d
printf '[main]\nrpm.install.excludedocs = false\n' > /etc/zypp/zypp.conf.d/99-nbfc-docs.conf
zypper -n install --allow-unsigned-rpm "$OUT_DIR/$(basename "$PKG")"

man -w nbfc-tray >/dev/null 2>&1 || { echo "nbfc-tray.1 man page not available after install"; exit 1; }
