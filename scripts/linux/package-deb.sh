#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#
# sillage - builds a Debian package (.deb) of the application and the command line.
#
# Produces dist/sillage-<version>-linux-<arch>.deb, installable with
#   sudo apt install ./sillage-<version>-linux-<arch>.deb
# The programs are linked to the system Qt: the package DECLARES its dependencies so that apt installs them.
# The architecture is the one of the machine that built the binaries (amd64 on a PC, arm64 on a Raspberry Pi or on
# the ARM runner of the CI): there is no cross build.
#
# Build first:  cmake --preset linux-app && cmake --build --preset linux-app
# Usage: scripts/linux/package-deb.sh [--build <folder>] [--maintainer "Name <email>"]
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

CMD="sillage"
BUILD_DIR="$ROOT/build-app"
MAINTAINER="${DEB_MAINTAINER:-morfredus <morfredus@users.noreply.github.com>}"

die() { printf 'Error: %s\n' "$1" >&2; exit 1; }

while [ $# -gt 0 ]; do
    case "$1" in
        --build)      BUILD_DIR="${2:-}"; shift ;;
        --maintainer) MAINTAINER="${2:-}"; shift ;;
        -h|--help)    sed -n '2,13p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) die "unknown option: $1 (see --help)" ;;
    esac
    shift
done

[ "$(uname -s)" = "Linux" ] || die "this script must be run on Linux."
command -v dpkg-deb >/dev/null 2>&1 || die "dpkg-deb not found (package 'dpkg')."
command -v objdump >/dev/null 2>&1 || die "objdump not found (package 'binutils')."
[ -f "$BUILD_DIR/CMakeCache.txt" ] || die "CMake build folder not found: $BUILD_DIR (build first)."
APP="$BUILD_DIR/app/$CMD"
CLI="$BUILD_DIR/cli/sillage-cli"
[ -x "$APP" ] && [ -x "$CLI" ] || die "binaries not found in $BUILD_DIR (build first)."

VERSION="$(head -n1 "$ROOT/VERSION" | tr -d '[:space:]')"
[ -n "$VERSION" ] || die "VERSION file empty or missing."
# Debian writes a pre-release suffix with ~ (1.0.0~rc.1 sorts before 1.0.0); the '-' would be the package revision.
DEB_VERSION="${VERSION/-/\~}"
ARCH="$(dpkg --print-architecture)"

# Dependencies: only the libraries the binaries ask for DIRECTLY (NEEDED), resolved on this system with ldconfig.
detect_depends() {
    local binary soname path
    for binary in "$APP" "$CLI"; do
        objdump -p "$binary" 2>/dev/null | awk '$1=="NEEDED"{print $2}'
    done | sort -u | while read -r soname; do
        path="$(ldconfig -p 2>/dev/null | awk -v s="$soname" '$1==s{print $NF; exit}')"
        [ -n "$path" ] || continue
        dpkg -S "$(readlink -f "$path")" 2>/dev/null | cut -d: -f1 | cut -d, -f1
    done | sort -u | sed 's/:[a-z0-9]*$//' | paste -sd, - | sed 's/,/, /g'
}
DEPENDS="$(detect_depends || true)"
[ -n "$DEPENDS" ] || DEPENDS="libc6, libstdc++6, libqt6core6, libqt6gui6, libqt6widgets6, libqt6network6"
# Ubuntu 24.04 names the package libqt6gui6t64 but the binary asks for libQt6Gui.so.6t64: declare both names.
DEPENDS="$(printf '%s' "$DEPENDS" | sed -E 's/([A-Za-z0-9.+-]+)t64\b/\1t64 | \1/g')"
# The xcb platform plugin (loaded with dlopen, so invisible above) needs libxcb-cursor0 since Qt 6.5.
case ", $DEPENDS," in *", libxcb-cursor0,"*) : ;; *) DEPENDS="$DEPENDS, libxcb-cursor0" ;; esac

# The tree is prepared on the NATIVE file system, never on /mnt/c: DrvFs forces mode 777 and dpkg-deb refuses it.
STAGE_ROOT="$(mktemp -d)"
trap 'rm -rf "$STAGE_ROOT"' EXIT
PKGDIR="$STAGE_ROOT/${CMD}_${DEB_VERSION}_${ARCH}"
DESTDIR="$PKGDIR" cmake --install "$BUILD_DIR" --prefix /usr

# Qt's own texts (file dialogs, Yes, No, Cancel...) in each language of the program: copied from the Qt of this machine
# next to the program's data, where it looks for them, so the package does not depend on Qt's separate translation
# package. A missing file only leaves those texts in English.
QT_TRANSLATIONS="$( (qtpaths6 --query QT_INSTALL_TRANSLATIONS || qmake6 -query QT_INSTALL_TRANSLATIONS || qmake -query QT_INSTALL_TRANSLATIONS) 2>/dev/null | head -n1 || true)"
[ -d "$QT_TRANSLATIONS" ] || QT_TRANSLATIONS=/usr/share/qt6/translations
for ts in "$ROOT"/app/i18n/sillage_*.ts; do
    code="$(basename "$ts" .ts)"; code="${code#sillage_}"
    if [ -f "$QT_TRANSLATIONS/qtbase_$code.qm" ]; then
        install -Dm644 "$QT_TRANSLATIONS/qtbase_$code.qm" "$PKGDIR/usr/share/sillage/translations/qtbase_$code.qm"
    else
        echo "Warning: no qtbase_$code.qm in $QT_TRANSLATIONS: the texts of Qt itself stay in English." >&2
    fi
done

install -d "$PKGDIR/usr/share/doc/$CMD"
cat > "$PKGDIR/usr/share/doc/$CMD/copyright" <<EOF
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: Sillage
Source: https://github.com/morfredus/sillage

Files: *
Copyright: 2026 morfredus
License: GPL-3
 Sillage is dual licensed: GPL-3.0-only, or a commercial license for products that
 are sold (see LICENSING.md in the source). This package is distributed under
 the GPL-3.0-only option.
 .
 This program is free software: you can redistribute it and/or modify it under
 the terms of the GNU General Public License, version 3 only, as published by
 the Free Software Foundation.
 .
 On Debian systems, the full text is in /usr/share/common-licenses/GPL-3.
EOF
printf '%s (%s) unstable; urgency=low\n\n  * Sillage %s.\n\n -- %s  %s\n' "$CMD" "$DEB_VERSION" "$VERSION" "$MAINTAINER" "$(date -R)" \
    | gzip -9n > "$PKGDIR/usr/share/doc/$CMD/changelog.Debian.gz"

INSTALLED_KB="$(du -sk "$PKGDIR" | cut -f1)"
install -d "$PKGDIR/DEBIAN"
cat > "$PKGDIR/DEBIAN/control" <<EOF
Package: $CMD
Version: $DEB_VERSION
Architecture: $ARCH
Maintainer: $MAINTAINER
Installed-Size: $INSTALLED_KB
Depends: $DEPENDS
Recommends: libimage-exiftool-perl, qt6-wayland
Section: graphics
Priority: optional
Homepage: https://github.com/morfredus/sillage
Description: Analysis of a photographic practice
 Sillage reads a photo library and shows how it was shot and developed: gear,
 focal lengths, settings, years, ratings, edits, and how complete the metadata
 is. It reads the sidecars of darktable, DxO PhotoLab, Lightcraft, RawTherapee
 and of any software that writes XMP. The photos and their sidecars are only
 read, never changed. No telemetry, no cloud.
 .
 The package holds the application (command: sillage) and the command line (sillage-cli).
 Indexing needs ExifTool (libimage-exiftool-perl, recommended).
EOF

OUT="$ROOT/dist/sillage-${VERSION}-linux-${ARCH}.deb"
install -d "$ROOT/dist"
if dpkg-deb --help 2>&1 | grep -q -- '--root-owner-group'; then
    dpkg-deb --build --root-owner-group "$PKGDIR" "$OUT"
else
    dpkg-deb --build "$PKGDIR" "$OUT"
fi

echo "OK - $OUT ($(du -h "$OUT" | cut -f1), $ARCH)"
echo "Dependencies: $DEPENDS"
echo "Install:  sudo apt install \"$OUT\""
