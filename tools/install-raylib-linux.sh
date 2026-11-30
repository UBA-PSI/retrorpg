#!/usr/bin/env bash
# Baut und installiert raylib aus den Quellen (Linux, z.B. Kurs-Container / Codespace).
#
#   tools/install-raylib-linux.sh [VERSION]     (Standard: 6.2)
#
# Hintergrund: In Ubuntu 26.04 gibt es kein Paket libraylib-dev. Das Skript baut raylib als
# statische Bibliothek nach /usr/local (Header, libraylib.a, raylib.pc fuer pkg-config), danach
# funktioniert `make raylib` in full-fancy/ unveraendert.
#
# Stolperstein: Bei einer restriktiven umask (z.B. 077) legt `sudo make install` die Dateien
# nur fuer root lesbar an. Deshalb setzt das Skript vor der Installation umask 022.
# Im Container gibt es danach ein Fenster ueber noVNC, aber KEINEN Ton (noVNC uebertraegt kein
# Audio). Fuer Ton: `make web && make serve` und den weitergeleiteten Port im Browser oeffnen.
set -euo pipefail

VERSION="${1:-6.2}"
SUDO=""; [ "$(id -u)" != 0 ] && SUDO="sudo"
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/raylib-build.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT

echo "== Abhaengigkeiten (Compiler, X11, OpenGL) =="
if command -v apt-get >/dev/null; then
  $SUDO apt-get update -qq
  $SUDO apt-get install -y --no-install-recommends \
    build-essential git ca-certificates pkg-config \
    libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libasound2-dev
fi

echo "== raylib $VERSION holen und bauen =="
git clone --depth 1 --branch "$VERSION" https://github.com/raysan5/raylib "$BUILD/raylib"
make -C "$BUILD/raylib/src" PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC -j"$(nproc)"

echo "== Installieren nach /usr/local =="
umask 022
$SUDO make -C "$BUILD/raylib/src" install PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC \
  RAYLIB_INSTALL_PATH=/usr/local/lib RAYLIB_H_INSTALL_PATH=/usr/local/include
# raylib.pc fuer pkg-config (das Makefile von raylib legt keine an)
$SUDO mkdir -p /usr/local/lib/pkgconfig
$SUDO tee /usr/local/lib/pkgconfig/raylib.pc >/dev/null <<EOF
prefix=/usr/local
libdir=\${prefix}/lib
includedir=\${prefix}/include

Name: raylib
Description: simple and easy-to-use library to learn videogames programming
Version: $VERSION
Libs: -L\${libdir} -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
Cflags: -I\${includedir}
EOF
$SUDO ldconfig 2>/dev/null || true

echo
echo "Fertig. Test:  pkg-config --modversion raylib   ->  $(pkg-config --modversion raylib 2>/dev/null || echo '(pkg-config nicht gefunden)')"
echo "Dann:          cd full-fancy && make raylib && ./game_fancy"
