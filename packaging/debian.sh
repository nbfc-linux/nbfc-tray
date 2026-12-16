#!/bin/bash

DEST_DIR=/tmp/nbfc-tray.build

set -e

cd "$(dirname "$0")"

cat /etc/debian_version || {
  echo "Not on debian";
  exit 1
}

apt update

apt install -y \
  git \
  gcc \
  meson \
  libgtk-3-dev \
  ruby

export PATH="$HOME/.local/share/gem/ruby/3.3.0/bin/:$PATH" # debian trixie
export PATH="$HOME/.local/share/gem/ruby/3.2.0/bin/:$PATH" # ubuntu noble
export PATH="$HOME/.local/share/gem/ruby/3.1.0/bin/:$PATH" # debian bookworm
export PATH="$HOME/.local/share/gem/ruby/3.0.0/bin/:$PATH" # ubuntu jammy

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

fpm -s dir -t deb \
  -n nbfc-tray \
  -v "$VERSION" \
  --license "GPLv3" \
  --maintainer "Benjamin Abendroth (braph93@gmx.de)" \
  --description "Generic system tray applet for Linux" \
  --url "https://github.com/nbfc-linux/nbfc-tray" \
  --depends "libgtk-3-0 | libgtk-3-0t64" \
  --prefix / \
  -C "$DEST_DIR" \
  usr etc

apt install -y ./nbfc-tray_*.deb
