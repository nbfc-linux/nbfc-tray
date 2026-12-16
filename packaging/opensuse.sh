#!/bin/bash

FPM=fpm.ruby4.0
DEST_DIR=/tmp/nbfc-tray.build

set -e

cd "$(dirname "$0")"

grep -i suse /etc/os-release || {
  echo "Not on Open Suse";
  exit 1
}

zypper -n --gpg-auto-import-keys refresh

zypper -n --gpg-auto-import-keys dup

zypper -n --gpg-auto-import-keys install --no-recommends \
  git \
  gcc \
  meson \
  gtk3-devel \
  ruby \
  rpm-build

export PATH="$HOME/.local/share/gem/ruby/4.0.0/bin/:$PATH"

type $FPM || {
  gem install --user-install fpm
}

rm -rf nbfc-tray

git clone https://github.com/nbfc-linux/nbfc-tray

cd nbfc-tray

VERSION=$(./get_version.sh)

meson setup build --prefix=/usr
meson compile -C build
DESTDIR="$DEST_DIR" meson install -C build

$FPM -s dir -t rpm \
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

zypper -n install --allow-unsigned-rpm ./nbfc-tray-*.rpm
