#!/bin/bash

set -e

osr=/etc/os-release; [ -r "$osr" ] || osr=/usr/lib/os-release
[ -r "$osr" ] || { echo "Unsupported OS"; exit 1; }
. "$osr"
case " ${ID:-} ${ID_LIKE:-} " in
  *arch*) ;;
  *) echo "Not on arch"; exit 1 ;;
esac

# makepkg runs as nobody; git refuses an inaccessible cwd, so build in /tmp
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

PKG=$(ls | grep pkg.tar.zst | grep -v debug)

OUT_DIR="/root/$(basename "$0" .sh)/packages"

rm -rf "$OUT_DIR"

mkdir -p "$OUT_DIR"

cp "$PKG" "$OUT_DIR"

pacman -U --noconfirm "$OUT_DIR/$PKG"