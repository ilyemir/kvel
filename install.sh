#!/usr/bin/env bash
set -euo pipefail

APP_NAME="vigil"
BIN_DIR="$HOME/.local/bin"
SHARE_DIR="$HOME/.local/share/$APP_NAME"
APPS_DIR="$HOME/.local/share/applications"
ICON_PNG_DIR="$HOME/.local/share/icons/hicolor/256x256/apps"
ICON_SVG_DIR="$HOME/.local/share/icons/hicolor/scalable/apps"
GNOME_EXT_UUID="vigil@ilyemir.github.io"
GNOME_EXT_DIR="$HOME/.local/share/gnome-shell/extensions/$GNOME_EXT_UUID"
DESKTOP_DIR="$(xdg-user-dir DESKTOP 2>/dev/null || echo "$HOME/Desktop")"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

DESKTOP_MODE="ask"
GNOME_BAR=1
UNINSTALL=0

for arg in "$@"; do
    case "$arg" in
        --desktop)      DESKTOP_MODE="yes" ;;
        --no-desktop)   DESKTOP_MODE="no" ;;
        --no-gnome-bar) GNOME_BAR=0 ;;
        --uninstall)    UNINSTALL=1 ;;
        -h|--help)
            cat <<EOF
Usage: ./install.sh [--desktop | --no-desktop | --no-gnome-bar | --uninstall]

Installs VIGIL (Blood) to ~/.local/bin, assets & Waybar snippet to
~/.local/share/vigil, icons to ~/.local/share/icons/hicolor, app launcher to
~/.local/share/applications/vigil.desktop, and the GNOME Shell top-bar
extension ($GNOME_EXT_UUID) when GNOME Shell is detected.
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
    if command -v gnome-extensions >/dev/null 2>&1; then
        gnome-extensions disable "$GNOME_EXT_UUID" 2>/dev/null || true
        gnome-extensions uninstall "$GNOME_EXT_UUID" 2>/dev/null || true
    fi
    rm -rf "$GNOME_EXT_DIR"
    rm -f "$BIN_DIR/$APP_NAME"
    rm -rf "$SHARE_DIR"
    rm -f "$APPS_DIR/$APP_NAME.desktop"
    rm -f "$DESKTOP_DIR/$APP_NAME.desktop"
    rm -f "$ICON_PNG_DIR/$APP_NAME.png"
    rm -f "$ICON_SVG_DIR/$APP_NAME.svg"
    gtk-update-icon-cache -f -t "$HOME/.local/share/icons/hicolor" 2>/dev/null || true
    update-desktop-database "$APPS_DIR" 2>/dev/null || true
    echo "Removed VIGIL from $HOME/.local, Desktop, and GNOME Shell extensions."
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

mkdir -p "$BIN_DIR" "$SHARE_DIR/assets/scenes" "$SHARE_DIR/assets/audio" "$SHARE_DIR/waybar" \
         "$APPS_DIR" "$ICON_PNG_DIR" "$ICON_SVG_DIR"

# 1. Binary
install -m 755 "$BIN_SRC" "$BIN_DIR/$APP_NAME"

# 2. Assets & Waybar module snippet
cp -f "$SCRIPT_DIR/assets/scenes/"*.rgb "$SHARE_DIR/assets/scenes/"
cp -f "$SCRIPT_DIR/assets/audio/"*.pcm "$SHARE_DIR/assets/audio/"
if [ -d "$SCRIPT_DIR/extras/waybar" ]; then
    cp -f "$SCRIPT_DIR/extras/waybar/"* "$SHARE_DIR/waybar/"
fi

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

# 5. GNOME Shell Top-Bar Extension (event-driven, GNOME 45-51)
EXT_SRC="$SCRIPT_DIR/extras/gnome-extension/$GNOME_EXT_UUID"
GNOME_INSTALLED=0
if [ "$GNOME_BAR" -eq 1 ] && [ -d "$EXT_SRC" ] && command -v gnome-shell >/dev/null 2>&1; then
    mkdir -p "$HOME/.local/share/gnome-shell/extensions"
    PACK_OUT=""
    if command -v gnome-extensions >/dev/null 2>&1; then
        TMP_PACK="$(mktemp -d)"
        if gnome-extensions pack --force -o "$TMP_PACK" "$EXT_SRC" >/dev/null 2>&1; then
            PACK_OUT="$TMP_PACK/$GNOME_EXT_UUID.shell-extension.zip"
            if gnome-extensions install --force "$PACK_OUT" >/dev/null 2>&1; then
                GNOME_INSTALLED=1
            fi
        fi
        rm -rf "$TMP_PACK"
    fi
    if [ "$GNOME_INSTALLED" -eq 0 ]; then
        rm -rf "$GNOME_EXT_DIR"
        mkdir -p "$GNOME_EXT_DIR"
        cp -f "$EXT_SRC/"* "$GNOME_EXT_DIR/"
        GNOME_INSTALLED=1
    fi
    if command -v gsettings >/dev/null 2>&1; then
        CUR_EXTS="$(gsettings get org.gnome.shell enabled-extensions 2>/dev/null || echo '[]')"
        if [[ "$CUR_EXTS" != *"'$GNOME_EXT_UUID'"* ]]; then
            NEW_EXTS="$(python3 -c '
import ast, sys
cur = ast.literal_eval(sys.argv[1]) if sys.argv[1].strip() not in ("", "@as []") else []
u = sys.argv[2]
if u not in cur:
    cur.append(u)
print("[" + ", ".join(repr(x) for x in cur) + "]")
' "$CUR_EXTS" "$GNOME_EXT_UUID" 2>/dev/null || true)"
            if [ -n "$NEW_EXTS" ]; then
                gsettings set org.gnome.shell enabled-extensions "$NEW_EXTS" 2>/dev/null || true
            fi
        fi
    fi
    if command -v gnome-extensions >/dev/null 2>&1; then
        gnome-extensions enable "$GNOME_EXT_UUID" 2>/dev/null || true
    fi
fi

# 6. Optional Desktop shortcut prompt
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
echo "  Waybar : $SHARE_DIR/waybar"
echo "  Icon   : $ICON_PNG_DIR/$APP_NAME.png"
echo "  Menu   : $APPS_DIR/$APP_NAME.desktop"
if [ "$GNOME_INSTALLED" -eq 1 ]; then
    echo "  GNOME  : $GNOME_EXT_DIR (enabled; log out/in once on Wayland if not yet shown)"
fi
