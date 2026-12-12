#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#
# sillage - builds a self-contained AppImage (x86_64).
#
# Produces dist/sillage-<version>-x86_64.AppImage: a single portable file that bundles Qt. It is made executable and
# run, with no build and no Qt installation. It holds the application and the command line (sillage-cli, reached by
# running the AppImage with --appimage-extract-and-run or after extracting it).
#
# Requirements: the program built (cmake --preset linux-app && cmake --build --preset linux-app) and, on the first run,
# an internet connection (linuxdeploy and its Qt plugin: pinned versions, checked by SHA-256, cached in
# .cache/appimage-tools).
#
# Build it on the OLDEST system that must run it: an AppImage uses the glibc of the machine that runs it, so the CI
# builds it on Ubuntu 22.04 (glibc 2.35) with Qt installed from the official installer.
#
# Usage: scripts/linux/package-appimage.sh [--build <folder>]
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

CMD="sillage"
ARCH="x86_64"
DESKTOP_ID="fr.morfredus.sillage"
BUILD_DIR="$ROOT/build-app"

die() { printf 'Error: %s\n' "$1" >&2; exit 1; }

while [ $# -gt 0 ]; do
    case "$1" in
        --build) BUILD_DIR="${2:-}"; shift ;;
        -h|--help) sed -n '2,16p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) die "unknown option: $1 (see --help)" ;;
    esac
    shift
done

[ "$(uname -s)" = "Linux" ] || die "this script must be run on Linux."
[ "$(uname -m)" = "x86_64" ] || die "the AppImage is only built on x86_64 (host: $(uname -m))."
[ -f "$BUILD_DIR/CMakeCache.txt" ] || die "CMake build folder not found: $BUILD_DIR (build first)."
[ -x "$BUILD_DIR/app/$CMD" ] || die "binary not found: $BUILD_DIR/app/$CMD (build first)."

VERSION="$(head -n1 "$ROOT/VERSION" | tr -d '[:space:]')"
[ -n "$VERSION" ] || die "VERSION file empty or missing."

TOOLS_DIR="$ROOT/.cache/appimage-tools"
mkdir -p "$TOOLS_DIR"
LINUXDEPLOY="$TOOLS_DIR/linuxdeploy-$ARCH.AppImage"
PLUGIN_QT="$TOOLS_DIR/linuxdeploy-plugin-qt-$ARCH.AppImage"

# Pinned tools: an exact version and its SHA-256 (the "continuous" channel changes without notice and cannot be
# checked). To change a version: update the tag, download the file, then recompute with sha256sum.
LD_TAG="1-alpha-20251107-1"
LD_SHA256="c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d"
QT_TAG="1-alpha-20250213-1"
QT_SHA256="15106be885c1c48a021198e7e1e9a48ce9d02a86dd0a1848f00bdbf3c1c92724"
BASE_URL="https://github.com/linuxdeploy/linuxdeploy/releases/download/$LD_TAG"
QT_URL="https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/$QT_TAG"

# A tool is only used if its checksum is exactly the expected one (a truncated or modified download is refused).
sha_ok() { [ -s "$1" ] && [ "$(sha256sum "$1" | cut -d' ' -f1)" = "$2" ]; }

fetch() {
    local url="$1" dst="$2" sha="$3"
    [ -f "$dst" ] && sha_ok "$dst" "$sha" && return 0
    rm -f "$dst"
    echo "Downloading: $(basename "$dst")"
    if command -v wget >/dev/null 2>&1; then
        wget -q -O "$dst" "$url" || die "download failed: $url"
    elif command -v curl >/dev/null 2>&1; then
        curl -fsSL -o "$dst" "$url" || die "download failed: $url"
    else
        die "neither wget nor curl is available."
    fi
    sha_ok "$dst" "$sha" || {
        rm -f "$dst"
        die "unexpected SHA-256 for $(basename "$dst") (corrupted download or modified file)."
    }
    chmod +x "$dst"
}

fetch "$BASE_URL/linuxdeploy-$ARCH.AppImage" "$LINUXDEPLOY" "$LD_SHA256"
fetch "$QT_URL/linuxdeploy-plugin-qt-$ARCH.AppImage" "$PLUGIN_QT" "$QT_SHA256"

# Staging happens on the native file system: under WSL, /mnt/c (DrvFs) ignores permissions.
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
APPDIR="$WORK/AppDir"

DESTDIR="$APPDIR" cmake --install "$BUILD_DIR" --prefix /usr

# Qt's own texts (file dialogs, Yes, No, Cancel...) in each language of the program: copied from the Qt of this machine
# next to the program's data, where it looks for them, so the package does not depend on Qt's separate translation
# package. A missing file only leaves those texts in English.
QT_TRANSLATIONS="$( (qtpaths6 --query QT_INSTALL_TRANSLATIONS || qmake6 -query QT_INSTALL_TRANSLATIONS || qmake -query QT_INSTALL_TRANSLATIONS) 2>/dev/null | head -n1 || true)"
[ -d "$QT_TRANSLATIONS" ] || QT_TRANSLATIONS=/usr/share/qt6/translations
for ts in "$ROOT"/app/i18n/sillage_*.ts; do
    code="$(basename "$ts" .ts)"; code="${code#sillage_}"
    if [ -f "$QT_TRANSLATIONS/qtbase_$code.qm" ]; then
        install -Dm644 "$QT_TRANSLATIONS/qtbase_$code.qm" "$APPDIR/usr/share/sillage/translations/qtbase_$code.qm"
    else
        echo "Warning: no qtbase_$code.qm in $QT_TRANSLATIONS: the texts of Qt itself stay in English." >&2
    fi
done
install -Dm644 "$ROOT/LICENSE" "$APPDIR/usr/share/doc/$CMD/copyright"

DESKTOP="$APPDIR/usr/share/applications/$DESKTOP_ID.desktop"
ICON_MAIN="$APPDIR/usr/share/icons/hicolor/256x256/apps/$DESKTOP_ID.png"
BINARY="$APPDIR/usr/bin/$CMD"
[ -x "$BINARY" ] || die "CMake did not install the executable: $BINARY"
[ -f "$DESKTOP" ] || die "CMake did not install the desktop file: $DESKTOP"
[ -f "$ICON_MAIN" ] || die "CMake did not install the application icon: $ICON_MAIN"
sed -i 's/\r$//' "$DESKTOP"

export APPIMAGE_EXTRACT_AND_RUN=1   # no FUSE needed (WSL, containers, CI)
export VERSION
if command -v qmake6 >/dev/null 2>&1; then export QMAKE="$(command -v qmake6)"
elif command -v qmake >/dev/null 2>&1; then export QMAKE="$(command -v qmake)"; fi

# Update information (AppImageUpdate): embedded in the AppImage, plus a .zsync file to publish next to it in the
# release. Needs zsyncmake (apt: zsync). The output name is forced so the .zsync matches the final file name.
export LDAI_UPDATE_INFORMATION="gh-releases-zsync|morfredus|sillage|latest|sillage-*-${ARCH}.AppImage.zsync"
export LDAI_OUTPUT="sillage-${VERSION}-${ARCH}.AppImage"
command -v zsyncmake >/dev/null 2>&1 || echo "WARNING: zsyncmake not found, no .zsync file will be produced."

echo "Building the AppImage (Qt bundled)..."
(
    cd "$WORK"
    "$LINUXDEPLOY" \
        --appdir "$APPDIR" \
        --executable "$BINARY" \
        --desktop-file "$DESKTOP" \
        --icon-file "$ICON_MAIN" \
        --plugin qt \
        --output appimage
)

RESULT="$(ls -t "$WORK"/*.AppImage 2>/dev/null | head -n1)"
[ -n "$RESULT" ] || die "AppImage not produced."
install -d "$ROOT/dist"
FINAL="$ROOT/dist/sillage-${VERSION}-${ARCH}.AppImage"
cp -f "$RESULT" "$FINAL"
chmod +x "$FINAL"
[ -f "$WORK/$LDAI_OUTPUT.zsync" ] && cp -f "$WORK/$LDAI_OUTPUT.zsync" "$FINAL.zsync"

echo "OK - $FINAL ($(du -h "$FINAL" | cut -f1))"
