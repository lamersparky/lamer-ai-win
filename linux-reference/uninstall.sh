#!/usr/bin/env bash
set -euo pipefail

PREFIX="$HOME/.local"
DATA_HOME="${XDG_DATA_HOME:-$HOME/.local/share}"
APP_BIN="$PREFIX/bin/lamer-ai"
APP_DIR="$DATA_HOME/applications"
ICON_DIR="$DATA_HOME/icons/hicolor/scalable/apps"
DBUS_SERVICE="$DATA_HOME/dbus-1/services/org.lamersparky.LamerAI.service"
LICENSE_FILE="$DATA_HOME/licenses/lamer-ai/LICENSE"
PLASMOID_DIR="$DATA_HOME/plasma/plasmoids/com.lamersparky.lamerai"

rm -f "$APP_BIN"
rm -f "$APP_DIR/lamer-ai.desktop"
rm -f "$ICON_DIR/lamer-ai.svg"
rm -f "$DBUS_SERVICE"
rm -f "$LICENSE_FILE"
rmdir "${LICENSE_FILE%/*}" 2>/dev/null || true
if command -v kpackagetool6 >/dev/null 2>&1; then
  kpackagetool6 --type Plasma/Applet --remove com.lamersparky.lamerai >/dev/null 2>&1 || true
fi
# Also remove legacy direct-copy installations created by earlier installers.
rm -rf "$PLASMOID_DIR"

# Also remove old/default-XDG locations if XDG_DATA_HOME was customized.
if [[ "$DATA_HOME" != "$HOME/.local/share" ]]; then
  rm -f "$HOME/.local/share/applications/lamer-ai.desktop"
  rm -f "$HOME/.local/share/icons/hicolor/scalable/apps/lamer-ai.svg"
  rm -f "$HOME/.local/share/dbus-1/services/org.lamersparky.LamerAI.service"
  rm -f "$HOME/.local/share/licenses/lamer-ai/LICENSE"
  rmdir "$HOME/.local/share/licenses/lamer-ai" 2>/dev/null || true
  rm -rf "$HOME/.local/share/plasma/plasmoids/com.lamersparky.lamerai"
fi

# Ask the running session bus to forget the removed D-Bus activation file.
if command -v dbus-send >/dev/null 2>&1; then
  dbus-send --session --type=method_call --dest=org.freedesktop.DBus \
    /org/freedesktop/DBus org.freedesktop.DBus.ReloadConfig >/dev/null 2>&1 || true
fi
if command -v update-desktop-database >/dev/null 2>&1 && [[ -d "$APP_DIR" ]]; then
  update-desktop-database "$APP_DIR" >/dev/null 2>&1 || true
fi
if command -v kbuildsycoca6 >/dev/null 2>&1; then
  kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
elif command -v kbuildsycoca5 >/dev/null 2>&1; then
  kbuildsycoca5 --noincremental >/dev/null 2>&1 || true
fi

printf 'Removed the Lamer AI executable, KDE launcher, icon, D-Bus activation file, and Plasma widget.\n'
printf 'Models, prompts, source documents, conversations, and application logs were left untouched.\n'
