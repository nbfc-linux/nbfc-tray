#!/bin/bash

set -e

grep -i "arch linux" /etc/os-release || {
  echo "Not on Arch Linux";
  exit 1
}

SCRIPT_DIR="$(realpath "$(dirname "$0")")"

cd /tmp

pacman -Sy

pacman -S --noconfirm --needed \
  git \
  base-devel \
  meson \
  gtk3

rm -rf nbfc-tray

runuser -u nobody -- git clone https://github.com/nbfc-linux/nbfc-tray

cd nbfc-tray/pkgbuilds/nbfc-tray-git

runuser -u nobody -- makepkg -d

PACKAGE=$(ls | grep pkg.tar.zst | grep -v debug)

mkdir -p "$SCRIPT_DIR/nbfc-tray"

cp "$PACKAGE" "$SCRIPT_DIR/nbfc-tray"

pacman -U --noconfirm "$PACKAGE"
