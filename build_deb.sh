#!/usr/bin/env bash
set -euo pipefail

PKG="genius-ssd-lab"
VER="1.0.0"
ARCH="amd64"
ROOT="build_pkg/${PKG}_${VER}_${ARCH}"

rm -rf build_pkg
mkdir -p "$ROOT/DEBIAN"
mkdir -p "$ROOT/usr/bin"
mkdir -p "$ROOT/usr/share/${PKG}/scripts"
mkdir -p "$ROOT/usr/share/applications"
mkdir -p "$ROOT/usr/share/icons/hicolor/scalable/apps"
mkdir -p "$ROOT/usr/share/polkit-1/actions"

echo "[1/3] Compiling C core + GTK3 GUI..."
gcc -O2 -Wall core/genius_core.c gui/linux_gtk.c \
  $(pkg-config --cflags --libs gtk+-3.0) -lpthread \
  -o "$ROOT/usr/bin/${PKG}"

echo "[2/3] Copying 54 repair scripts, logo & desktop entry..."
cp scripts/*.sh "$ROOT/usr/share/${PKG}/scripts/"
chmod +x "$ROOT/usr/share/${PKG}/scripts/"*.sh
cp assets/genius.svg "$ROOT/usr/share/icons/hicolor/scalable/apps/${PKG}.svg"
cp packaging/linux/genius-ssd-lab.desktop "$ROOT/usr/share/applications/"
cp packaging/linux/com.genius.ssdlab.policy "$ROOT/usr/share/polkit-1/actions/"
cp packaging/linux/DEBIAN/control "$ROOT/DEBIAN/control"
cp packaging/linux/DEBIAN/postinst "$ROOT/DEBIAN/postinst"
chmod 755 "$ROOT/DEBIAN/postinst"

echo "[3/3] Building .deb package..."
dpkg-deb --build "$ROOT" "${PKG}_${VER}_${ARCH}.deb"
echo "DONE: ${PKG}_${VER}_${ARCH}.deb"
