#!/bin/sh

set -e

PROJECT=nbfc-tray
FAMILY=opensuse
REPO=https://github.com/nbfc-linux/nbfc-tray

die() {
  echo "$0: $1" >&2
  exit 1
}

usage() {
  cat <<EOF
Usage: $0 [OPTION]...

Builds the $PROJECT package for the $FAMILY family.

Options:
  --source <DIR>       Build the source tree in <DIR> instead of cloning
                       $REPO. The tree is copied into the build directory;
                       the original is never modified.
  --package-dir <DIR>  Copy the built package to <DIR>
                       (default: current working directory).
  --no-os-check        Build even when the OS is not of the $FAMILY family.
  --install            Install the built package after building.
  --test               Test the installed package (requires --install).
  --help               Show this help and exit.
EOF
}

SOURCE=
PACKAGE_DIR=$(pwd)
OS_CHECK=yes
INSTALL=
TEST=

while [ $# -gt 0 ]; do
  case "$1" in
    --help)
      usage
      exit 0
      ;;
    --source=*)
      SOURCE=${1#--source=}
      ;;
    --source)
      [ $# -ge 2 ] || die "--source needs a value"
      SOURCE=$2
      shift
      ;;
    --package-dir=*)
      PACKAGE_DIR=${1#--package-dir=}
      ;;
    --package-dir)
      [ $# -ge 2 ] || die "--package-dir needs a value"
      PACKAGE_DIR=$2
      shift
      ;;
    --no-os-check)
      OS_CHECK=no
      ;;
    --install)
      INSTALL=yes
      ;;
    --test)
      TEST=yes
      ;;
    *)
      die "unknown option: $1 (see --help)"
      ;;
  esac
  shift
done

if [ -n "$TEST" ] && [ -z "$INSTALL" ]; then
  die "--test requires --install"
fi

# A relative --package-dir must resolve against the caller's cwd; the script
# cd's into the build directory before delivering, so normalize here.
case "$PACKAGE_DIR" in
  /*) ;;
  *) PACKAGE_DIR="$(pwd)/$PACKAGE_DIR" ;;
esac

if [ "$(id -u)" -ne 0 ]; then
  die "must run as root"
fi

if [ "$OS_CHECK" = yes ]; then
  osr=/etc/os-release
  [ -r "$osr" ] || osr=/usr/lib/os-release
  [ -r "$osr" ] || die "cannot read os-release; use --no-os-check"
  . "$osr"
  case " ${ID:-} ${ID_LIKE:-} " in
    *opensuse*) ;;
    *) die "not an opensuse-family system; use --no-os-check" ;;
  esac
fi

BUILD_DIR="${TMPDIR:-/tmp}/${PROJECT}.${FAMILY}.build"
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR"

SRC="$BUILD_DIR/src"



zypper -n --gpg-auto-import-keys refresh

zypper -n --gpg-auto-import-keys install --no-recommends man \
  git \
  gcc \
  meson \
  gtk3-devel \
  rpm-build

# Source tree: --source copies it into the build directory (the original is
# never modified); without --source the project is cloned from GitHub.
if [ -n "$SOURCE" ]; then
  [ -d "$SOURCE" ] || die "not a directory: $SOURCE"
  cp -a "$SOURCE" "$SRC"
else
  git clone "$REPO" "$SRC"
fi

cd "$SRC"

VERSION=$(./get_version.sh)

RPM_TOPDIR="$BUILD_DIR/nbfc-tray.rpm"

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



mkdir -p "$PACKAGE_DIR"
rm -f "$PACKAGE_DIR"/nbfc-tray-*.rpm

PKG=$(find "$RPM_TOPDIR/RPMS" -name "nbfc-tray-${VERSION}-1.*.rpm" | grep -v debug)

cp "$PKG" "$PACKAGE_DIR"

# Tumbleweed image excludes docs by default; override so man pages install.
mkdir -p /etc/zypp/zypp.conf.d
printf '[main]\nrpm.install.excludedocs = false\n' > /etc/zypp/zypp.conf.d/99-nbfc-docs.conf
if [ -n "$INSTALL" ]; then
  zypper -n install --allow-unsigned-rpm "$PACKAGE_DIR/$(basename "$PKG")"
fi
if [ -n "$TEST" ]; then
  man -w nbfc-tray >/dev/null 2>&1 || { echo "nbfc-tray.1 man page not available after install"; exit 1; }
fi
