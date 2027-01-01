#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST_DIR="$ROOT_DIR/dist"
PKG_NAME="kvel"
ARCH="amd64"
GNOME_EXT_UUID="kvel@ilyemir.github.io"

VERSION="$(grep -E '^[[:space:]]*version:[[:space:]]*"' "$ROOT_DIR/package.blood" | head -n1 | sed -E 's/.*"([^"]+)".*/\1/')"
if [ -z "$VERSION" ]; then
    echo "Error: could not read version from package.blood" >&2
    exit 1
fi

BIN_PATH="$ROOT_DIR/kvel"
if [ ! -x "$BIN_PATH" ]; then
    export PATH="$HOME/.blood/bin:$PATH"
    if ! command -v blood >/dev/null 2>&1; then
        echo "Error: kvel binary missing and blood compiler not found" >&2
        exit 1
    fi
    (cd "$ROOT_DIR" && blood build -o kvel)
fi

"$BIN_PATH" --smoke-test >/dev/null

STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT

mkdir -p \
    "$STAGE/DEBIAN" \
    "$STAGE/usr/bin" \
    "$STAGE/usr/share/kvel/assets/scenes" \
    "$STAGE/usr/share/kvel/assets/audio" \
    "$STAGE/usr/share/kvel/waybar" \
    "$STAGE/usr/share/kvel/hyprland" \
    "$STAGE/usr/share/kvel/gnome-extension/$GNOME_EXT_UUID" \
    "$STAGE/usr/share/gnome-shell/extensions/$GNOME_EXT_UUID" \
    "$STAGE/usr/share/applications" \
    "$STAGE/usr/share/icons/hicolor/256x256/apps" \
    "$STAGE/usr/share/icons/hicolor/scalable/apps" \
    "$STAGE/usr/share/doc/kvel"

install -m 755 "$BIN_PATH" "$STAGE/usr/bin/kvel"
install -m 644 "$ROOT_DIR/assets/scenes/"*.rgb "$STAGE/usr/share/kvel/assets/scenes/"
install -m 644 "$ROOT_DIR/assets/audio/"*.pcm "$STAGE/usr/share/kvel/assets/audio/"
install -m 644 "$ROOT_DIR/assets/logo.png" "$STAGE/usr/share/kvel/assets/logo.png"
install -m 644 "$ROOT_DIR/assets/logo.svg" "$STAGE/usr/share/kvel/assets/logo.svg"
install -m 644 "$ROOT_DIR/assets/logo.png" "$STAGE/usr/share/icons/hicolor/256x256/apps/kvel.png"
install -m 644 "$ROOT_DIR/assets/logo.svg" "$STAGE/usr/share/icons/hicolor/scalable/apps/kvel.svg"
install -m 644 "$ROOT_DIR/extras/waybar/"* "$STAGE/usr/share/kvel/waybar/"
install -m 644 "$ROOT_DIR/extras/hyprland/"* "$STAGE/usr/share/kvel/hyprland/"
install -m 644 "$ROOT_DIR/extras/gnome-extension/$GNOME_EXT_UUID/"* "$STAGE/usr/share/kvel/gnome-extension/$GNOME_EXT_UUID/"
install -m 644 "$ROOT_DIR/extras/gnome-extension/$GNOME_EXT_UUID/"* "$STAGE/usr/share/gnome-shell/extensions/$GNOME_EXT_UUID/"
install -m 644 "$ROOT_DIR/LICENSE" "$STAGE/usr/share/doc/kvel/copyright"

cat > "$STAGE/usr/share/applications/kvel.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=KVEL
Comment=Minimalist pixel-art study timer
Exec=/usr/bin/kvel
Icon=kvel
Terminal=false
Categories=Education;Utility;
StartupWMClass=KVEL
EOF
chmod 644 "$STAGE/usr/share/applications/kvel.desktop"

INSTALLED_KB="$(du -sk "$STAGE/usr" | awk '{print $1}')"

cat > "$STAGE/DEBIAN/control" <<EOF
Package: $PKG_NAME
Version: $VERSION
Section: utils
Priority: optional
Architecture: $ARCH
Installed-Size: $INSTALLED_KB
Depends: libx11-6, libpulse0
Recommends: libxss1, libnotify-bin
Maintainer: ilyemir <https://github.com/ilyemir/kvel>
Homepage: https://github.com/ilyemir/kvel
Description: Minimalist pixel-art study timer written in Blood
 KVEL is a lightweight native desktop focus timer with seven looping
 640x360 pixel-art worlds, 4-channel ambient audio mixing, Flowmodoro
 and Pomodoro modes, a study journal, Auto-DND, and AFK protection.
EOF

cat > "$STAGE/DEBIAN/postinst" <<'EOF'
#!/bin/sh
set -e
if [ "$1" = "configure" ]; then
    if command -v gtk-update-icon-cache >/dev/null 2>&1; then
        gtk-update-icon-cache -f -t /usr/share/icons/hicolor >/dev/null 2>&1 || true
    fi
    if command -v update-desktop-database >/dev/null 2>&1; then
        update-desktop-database /usr/share/applications >/dev/null 2>&1 || true
    fi
fi
exit 0
EOF
chmod 755 "$STAGE/DEBIAN/postinst"

cat > "$STAGE/DEBIAN/prerm" <<'EOF'
#!/bin/sh
set -e
exit 0
EOF
chmod 755 "$STAGE/DEBIAN/prerm"

if [ -n "${SOURCE_DATE_EPOCH:-}" ]; then
    find "$STAGE" -exec touch -h -d "@$SOURCE_DATE_EPOCH" {} +
fi

mkdir -p "$DIST_DIR"
OUT_DEB="$DIST_DIR/${PKG_NAME}_${VERSION}_${ARCH}.deb"
dpkg-deb --root-owner-group --build "$STAGE" "$OUT_DEB"
echo "Built $OUT_DEB"
