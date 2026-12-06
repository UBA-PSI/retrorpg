#!/usr/bin/env bash
# Baut und installiert raylib aus den Quellen (Linux: Ubuntu, Debian, Linux Mint, WSL, Fedora,
# Kurs-Container / Codespace). Installiert vorher Compiler (clang) und Entwicklungspakete.
#
#   tools/install-raylib-linux.sh [VERSION]     (Standard: 6.2)
#
# Hintergrund: In Ubuntu 26.04 gibt es kein Paket libraylib-dev. Das Skript baut raylib als
# statische Bibliothek nach /usr/local (Header, libraylib.a, raylib.pc fuer pkg-config), danach
# funktioniert `make raylib` in full-fancy/ unveraendert.
#
# Stolperstein: Bei einer restriktiven umask (z.B. 077, so im Kurs-Container) waeren Build-Ordner und
# installierte Dateien nur fuer ihren Besitzer lesbar (raylib.h: Permission denied). Deshalb setzt das
# Skript gleich am Anfang umask 022 (gilt nur fuer das Skript selbst).
# Im Container gibt es danach ein Fenster ueber noVNC, aber KEINEN Ton (noVNC uebertraegt kein
# Audio). Fuer Ton: `make web && make serve` und den weitergeleiteten Port im Browser oeffnen.
set -euo pipefail
umask 022

VERSION="${1:-6.2}"
SUDO=""; [ "$(id -u)" != 0 ] && SUDO="sudo"
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/raylib-build.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT

echo "== Abhaengigkeiten (Compiler, X11, OpenGL, Ton) =="
if command -v apt-get >/dev/null; then          # Ubuntu, Debian, Linux Mint, Pop!_OS, WSL
  $SUDO apt-get update -qq
  $SUDO apt-get install -y --no-install-recommends \
    build-essential clang git ca-certificates pkg-config \
    libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libasound2-dev
  # Laufzeitbibliothek für "make debug" (AddressSanitizer mit clang). Ubuntu 24.04 und Debian 13 liefern sie
  # nicht mit clang aus; ältere Versionen kennen das Paket nicht (dort steckt sie schon in clang), daher || true.
  $SUDO apt-get install -y --no-install-recommends libclang-rt-dev 2>/dev/null || true
  # llvm-symbolizer: ohne ihn nennt der AddressSanitizer nur Adressen statt Datei und Zeile.
  $SUDO apt-get install -y --no-install-recommends llvm
elif command -v dnf >/dev/null; then            # Fedora
  $SUDO dnf install -y \
    make gcc clang llvm git pkgconf-pkg-config \
    mesa-libGL-devel libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel alsa-lib-devel
else
  echo "Unbekannte Paketverwaltung: Bitte Compiler (clang), git, pkg-config sowie die Entwicklungspakete"
  echo "fuer OpenGL, X11 (Xrandr, Xinerama, Xcursor, Xi) und ALSA selbst installieren. Weiter in 5 Sekunden."
  sleep 5
fi

echo "== raylib $VERSION holen und bauen =="
git clone --depth 1 --branch "$VERSION" https://github.com/raysan5/raylib "$BUILD/raylib"
make -C "$BUILD/raylib/src" PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC -j"$(nproc)"

echo "== Installieren nach /usr/local =="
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
# Manche Distributionen (z.B. Fedora) suchen pkg-config-Dateien nicht unter /usr/local.
if ! pkg-config --exists raylib 2>/dev/null; then
  for d in /usr/lib64/pkgconfig /usr/lib/pkgconfig /usr/share/pkgconfig; do
    if [ -d "$d" ]; then $SUDO ln -sf /usr/local/lib/pkgconfig/raylib.pc "$d/raylib.pc"; break; fi
  done
fi

echo
echo "Fertig. Test:  pkg-config --modversion raylib   ->  $(pkg-config --modversion raylib 2>/dev/null || echo '(pkg-config nicht gefunden)')"
echo "Dann:          cd full-fancy && make raylib && ./game_fancy"
