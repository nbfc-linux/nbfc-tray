#!/bin/bash

DEST_DIR=/tmp/nbfc-tray.build

set -e

cd "$(dirname "$0")"

cat /etc/fedora-release || {
  echo "Not on fedora";
  exit 1
}

dnf install -y \
  git \
  gcc \
  ruby \
  rpmbuild

dnf install -y --setopt=install_weak_deps=False \
  meson \
  gtk3-devel

export PATH="$HOME/.local/share/gem/ruby/bin/:$PATH"

type fpm || {
  gem install --user-install fpm
}

rm -rf nbfc-tray

git clone https://github.com/nbfc-linux/nbfc-tray

cd nbfc-tray

VERSION=$(./get_version.sh)

meson setup build --prefix=/usr
meson compile -C build
DESTDIR="$DEST_DIR" meson install -C build

fpm -s dir -t rpm \
  -n nbfc-tray \
  -v "$VERSION" \
  --license "GPLv3" \
  --maintainer "Benjamin Abendroth (braph93@gmx.de)" \
  --description "Generic system tray applet for Linux" \
  --url "https://github.com/nbfc-linux/nbfc-tray" \
  --rpm-autoreq \
  --prefix / \
  -C "$DEST_DIR" \
  usr etc

dnf install -y ./nbfc-tray-*.rpm
