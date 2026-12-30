#!/usr/bin/env bash
set -euo pipefail

APP_NAME="vigil"
BIN_DIR="$HOME/.local/bin"
SHARE_DIR="$HOME/.local/share/$APP_NAME"
APPS_DIR="$HOME/.local/share/applications"
ICON_PNG_DIR="$HOME/.local/share/icons/hicolor/256x256/apps"
ICON_SVG_DIR="$HOME/.local/share/icons/hicolor/scalable/apps"
DESKTOP_DIR="$(xdg-user-dir DESKTOP 2>/dev/null || echo "$HOME/Desktop")"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

DESKTOP_MODE="ask"
UNINSTALL=0

for arg in "$@"; do
    case "$arg" in
        --desktop)    DESKTOP_MODE="yes" ;;
        --no-desktop) DESKTOP_MODE="no" ;;
        --uninstall)  UNINSTALL=1 ;;
        -h|--help)
            cat <<EOF
Usage: ./install.sh [--desktop | --no-desktop | --uninstall]

Installs VIGIL (Blood) to ~/.local/bin, assets to ~/.local/share/vigil,
icons to ~/.local/share/icons/hicolor, and an app launcher to
~/.local/share/applications/vigil.desktop.
Prompts whether to add a Desktop shortcut unless --desktop or --no-desktop is passed.
EOF
            exit 0
            ;;
        *)
            echo "Unknown option: $arg" >&2
            exit 1
            ;;
    esac
done

if [ "$UNINSTALL" -eq 1 ]; then
    rm -f "$BIN_DIR/$APP_NAME"
    rm -rf "$SHARE_DIR"
    rm -f "$APPS_DIR/$APP_NAME.desktop"
    rm -f "$DESKTOP_DIR/$APP_NAME.desktop"
    rm -f "$ICON_PNG_DIR/$APP_NAME.png"
    rm -f "$ICON_SVG_DIR/$APP_NAME.svg"
    gtk-update-icon-cache -f -t "$HOME/.local/share/icons/hicolor" 2>/dev/null || true
    update-desktop-database "$APPS_DIR" 2>/dev/null || true
    echo "Removed VIGIL from $HOME/.local and Desktop."
    exit 0
fi

# Ensure binary exists (build with Blood if not prebuilt)
BIN_SRC="$SCRIPT_DIR/$APP_NAME"
if [ ! -f "$BIN_SRC" ]; then
    if command -v blood >/dev/null 2>&1; then
        echo "Building $APP_NAME with blood..."
        (cd "$SCRIPT_DIR" && blood build -o "$APP_NAME")
    elif [ -x "$HOME/.blood/bin/blood" ]; then
        echo "Building $APP_NAME with $HOME/.blood/bin/blood..."
        (cd "$SCRIPT_DIR" && PATH="$HOME/.blood/bin:$PATH" blood build -o "$APP_NAME")
    else
        echo "Error: '$BIN_SRC' not found and 'blood' compiler is not installed." >&2
        exit 1
    fi
fi

# Verify assets exist
if [ ! -d "$SCRIPT_DIR/assets/scenes" ] || [ ! -d "$SCRIPT_DIR/assets/audio" ]; then
    echo "Error: missing assets/scenes or assets/audio next to install.sh." >&2
    exit 1
fi

mkdir -p "$BIN_DIR" "$SHARE_DIR/assets/scenes" "$SHARE_DIR/assets/audio" \
         "$APPS_DIR" "$ICON_PNG_DIR" "$ICON_SVG_DIR"

# 1. Binary
install -m 755 "$BIN_SRC" "$BIN_DIR/$APP_NAME"

# 2. Assets
cp -f "$SCRIPT_DIR/assets/scenes/"*.rgb "$SHARE_DIR/assets/scenes/"
cp -f "$SCRIPT_DIR/assets/audio/"*.pcm "$SHARE_DIR/assets/audio/"

# 3. Icons
if [ -f "$SCRIPT_DIR/assets/logo.png" ]; then
    install -m 644 "$SCRIPT_DIR/assets/logo.png" "$ICON_PNG_DIR/$APP_NAME.png"
fi
if [ -f "$SCRIPT_DIR/assets/logo.svg" ]; then
    install -m 644 "$SCRIPT_DIR/assets/logo.svg" "$ICON_SVG_DIR/$APP_NAME.svg"
fi

# 4. App launcher (.desktop)
cat > "$APPS_DIR/$APP_NAME.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=VIGIL
Comment=Minimalist pixel-art study timer written in Blood
Exec="$BIN_DIR/$APP_NAME"
Icon=$APP_NAME
Terminal=false
Categories=Education;Utility;
StartupWMClass=VIGIL
EOF
chmod 644 "$APPS_DIR/$APP_NAME.desktop"

gtk-update-icon-cache -f -t "$HOME/.local/share/icons/hicolor" 2>/dev/null || true
update-desktop-database "$APPS_DIR" 2>/dev/null || true

# 5. Optional Desktop shortcut prompt
ADD_DESKTOP=0
case "$DESKTOP_MODE" in
    yes) ADD_DESKTOP=1 ;;
    no)  ADD_DESKTOP=0 ;;
    ask)
        if [ -t 0 ]; then
            read -r -p "Add a VIGIL shortcut to your Desktop? / Masaustune kisayol eklensin mi? [y/N]: " ans
            case "$ans" in
                y|Y|yes|YES|e|E|evet|EVET) ADD_DESKTOP=1 ;;
                *) ADD_DESKTOP=0 ;;
            esac
        else
            ADD_DESKTOP=0
        fi
        ;;
esac

if [ "$ADD_DESKTOP" -eq 1 ]; then
    mkdir -p "$DESKTOP_DIR"
    cat > "$DESKTOP_DIR/$APP_NAME.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=VIGIL
Comment=Minimalist pixel-art study timer written in Blood
Exec="$BIN_DIR/$APP_NAME"
Icon=$ICON_PNG_DIR/$APP_NAME.png
Terminal=false
Categories=Education;Utility;
StartupWMClass=VIGIL
EOF
    chmod +x "$DESKTOP_DIR/$APP_NAME.desktop"
    gio set "$DESKTOP_DIR/$APP_NAME.desktop" metadata::trusted true 2>/dev/null || true
    echo "Desktop shortcut installed at $DESKTOP_DIR/$APP_NAME.desktop"
else
    echo "Skipped Desktop shortcut."
fi

echo "VIGIL installed:"
echo "  Binary : $BIN_DIR/$APP_NAME"
echo "  Assets : $SHARE_DIR/assets"
echo "  Icon   : $ICON_PNG_DIR/$APP_NAME.png"
echo "  Menu   : $APPS_DIR/$APP_NAME.desktop"
