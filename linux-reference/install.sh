#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$ROOT/build"
PREFIX="${HOME}/.local"
DATA_HOME="${XDG_DATA_HOME:-${HOME}/.local/share}"
PLASMOID_ID="com.lamersparky.lamerai"
PLASMOID_PACKAGE_DIR="$BUILD_DIR/plasmoid/package"
PLASMOID_DIR="$DATA_HOME/plasma/plasmoids/$PLASMOID_ID"
APP_DIR="$DATA_HOME/applications"
ICON_DIR="$DATA_HOME/icons/hicolor/scalable/apps"
APP_BIN="$PREFIX/bin/lamer-ai"
DESKTOP_FILE="$APP_DIR/lamer-ai.desktop"
DBUS_SERVICE_DIR="$DATA_HOME/dbus-1/services"
DBUS_SERVICE="$DBUS_SERVICE_DIR/org.lamersparky.LamerAI.service"


validate_widget_scroll_and_cursor() {
  local qml_file="$1"
  [[ -s "$qml_file" ]] || return 1

  # The current transcript uses a Flickable with explicit manual vertical
  # scrolling, a one-shot layout-settle timer, and a scrollbar anchored right.
  # New transcript content and widget reopening both schedule a bottom follow.
  grep -Fq 'id: transcriptFlick' "$qml_file" &&
  grep -Fq 'flickableDirection: Flickable.VerticalFlick' "$qml_file" &&
  grep -Fq 'boundsBehavior: Flickable.StopAtBounds' "$qml_file" &&
  grep -Fq 'function scheduleFollowOutput()' "$qml_file" &&
  grep -Fq 'function replaceTranscript(html)' "$qml_file" &&
  grep -Fq 'transcriptArea.text = html' "$qml_file" &&
  grep -Fq 'transcriptPositionTimer.restart()' "$qml_file" &&
  grep -Fq 'repeat: false' "$qml_file" &&
  grep -Fq 'transcriptFlick.contentY = Math.max(' "$qml_file" &&
  grep -Fq 'transcriptFlick.contentHeight - transcriptFlick.height' "$qml_file" &&
  grep -Fq 'anchors.left: transcriptFlick.right' "$qml_file" &&
  grep -Fq 'anchors.rightMargin: 46' "$qml_file" &&
  grep -Fq 'id: scrollTranscriptToTopButton' "$qml_file" &&
  grep -Fq 'id: scrollTranscriptToBottomButton' "$qml_file" &&
  grep -Fq 'icon-up-arrow.png' "$qml_file" &&
  grep -Fq 'icon-down-arrow.png' "$qml_file" &&
  grep -Fq 'cursorShape: Qt.ArrowCursor' "$qml_file" &&
  grep -Fq 'transcriptFlick.scheduleFollowOutput()' "$qml_file" &&
  ! grep -Fq 'cursorShape: Qt.PointingHandCursor' "$qml_file"
}

if [[ "$DATA_HOME" != /* ]]; then
  printf 'XDG_DATA_HOME must be an absolute path: %s\n' "$DATA_HOME" >&2
  exit 1
fi

for tool in cmake pkg-config kpackagetool6; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    printf 'Missing required tool: %s\n' "$tool" >&2
    if [[ "$tool" == "kpackagetool6" ]]; then
      printf 'Install the KDE Frameworks 6 KPackage tools for your distribution.\n' >&2
    fi
    exit 1
  fi
done

if ! pkg-config --exists Qt6Widgets Qt6Network Qt6DBus Qt6Qml Qt6Quick; then
  cat >&2 <<'MSG'
Qt 6 development files were not found (Widgets, Network, DBus, Qml, and Quick are required for Lamer AI and its native Plasma widget).
No installation changes have been made. On Ubuntu, the likely packages are:
  qt6-base-dev qt6-declarative-dev qt6-base-dev-tools cmake build-essential
Install them only if you approve, then rerun install.sh.
MSG
  exit 2
fi

# Build everything before changing the installed application.
cmake -S "$ROOT" -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$PREFIX" \
  -DCMAKE_INSTALL_BINDIR=bin \
  -DCMAKE_INSTALL_DATADIR="$DATA_HOME"
cmake --build "$BUILD_DIR" --parallel "$(getconf _NPROCESSORS_ONLN 2>/dev/null || printf '4')"

# Refresh staged QML even when reusing an existing build directory.
install -D -m 0644 "$ROOT/src/plasmoid/main.qml" "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml"
if ! grep -Fq 'A little space to think bigger' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'source: Qt.resolvedUrl("../images/ui-sprites/logo.png")' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'width: 270' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'height: 54' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq '../images/lamer-observatory.jpg' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   [[ ! -s "$PLASMOID_PACKAGE_DIR/contents/images/lamer-observatory.jpg" ]] || \
   [[ ! -s "$PLASMOID_PACKAGE_DIR/contents/images/ui-sprites/logo.png" ]]; then
  printf 'The Plasma widget is missing its LAMER-AI branded Observatory titlebar.\n' >&2
  exit 34
fi
if ! grep -Fq 'Plasmoid.icon: "lamer-ai"' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Eq '^[[:space:]]*compactRepresentation[[:space:]]*:' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'root.expanded = !root.expanded' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Eq '^[[:space:]]*fullRepresentation[[:space:]]*:' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml"; then
  printf 'Staged applet must define a compact button that toggles PlasmoidItem.expanded, and a full chat representation.\n' >&2
  exit 11
fi
if ! grep -Fq 'bridge.unreadMessage' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'bridge.setWidgetVisible(root.expanded)' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'SetWidgetVisible' "$ROOT/src/assistantdbus.cpp" || \
   ! grep -Fq 'UnreadMessageChanged' "$ROOT/src/plasmoid/lamerbridge.cpp" || \
   [[ ! -s "$PLASMOID_PACKAGE_DIR/contents/images/brain-circuit-red.svg" ]]; then
  printf 'The staged applet is missing its unread Gemma reply indicator or visibility acknowledgment.\n' >&2
  exit 33
fi
if grep -Fq 'Plasmoid.activationTogglesExpanded' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml"; then
  printf 'Staged applet contains an unsupported Plasma property: activationTogglesExpanded.\n' >&2
  exit 16
fi
if ! grep -Fq 'text: "CLEAR"' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'bridge.clearConversation()' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'ClearConversation' "$ROOT/src/assistantdbus.cpp" || \
   ! grep -Fq 'text: "STUDIO"' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'bridge.toggleDesktopApp()' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml"; then
  printf 'Staged applet is missing the compact Clear or Studio control and its shared D-Bus action.\n' >&2
  exit 17
fi
# The widget uses an icon-only eject control with an accessible Unload name.
# Verify the artwork and complete safe path rather than obsolete visible text:
# QML control -> bridge invokable -> D-Bus client -> adaptor -> guarded backend.
if ! grep -Fq '"../images/icon-eject.svg"' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'Accessible.name: bridge.modelReady ? "Unload model" : "Load model"' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'bridge.unloadModel()' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'Q_INVOKABLE void unloadModel();' "$ROOT/src/plasmoid/lamerbridge.h" || \
   ! grep -Fq 'QStringLiteral("UnloadModel")' "$ROOT/src/plasmoid/lamerbridge.cpp" || \
   ! grep -Fq 'bool UnloadModel();' "$ROOT/src/assistantdbus.h" || \
   ! grep -Fq 'AssistantDBusAdaptor::UnloadModel()' "$ROOT/src/assistantdbus.cpp" || \
   ! grep -Fq 'unloadModelFromPlasmoid()' "$ROOT/src/assistantdbus.cpp" || \
   ! grep -Fq 'bool AssistantPopup::unloadModelFromPlasmoid()' "$ROOT/src/assistantpopup.cpp"; then
  printf 'Staged applet is missing the safe model-unload control or one of its shared D-Bus/backend actions.\n' >&2
  exit 18
fi
if ! grep -Fq 'textFormat: TextEdit.RichText' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'transcriptHtml' "$ROOT/src/plasmoid/lamerbridge.h"; then
  printf 'Staged applet is missing rich-text transcript support.\n' >&2
  exit 19
fi
if ! grep -Fq 'promptEdit_ = new QPlainTextEdit(chatPage_)' "$ROOT/src/assistantpopup.cpp" || \
   grep -Fq 'RICH TEXT' "$ROOT/src/assistantpopup.cpp" || \
   grep -Fq 'setAcceptRichText(true)' "$ROOT/src/assistantpopup.cpp"; then
  printf 'The desktop prompt must remain a plain-text editor without rich-text controls.\n' >&2
  exit 22
fi
if ! validate_widget_scroll_and_cursor "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml"; then
  printf 'Staged applet is missing the Flickable manual-scroll, right-side scrollbar, or arrow-cursor behavior.\n' >&2
  exit 20
fi
if [[ ! -s "$PLASMOID_PACKAGE_DIR/contents/images/ui-sprites/icon-power.png" || \
      ! -s "$PLASMOID_PACKAGE_DIR/contents/images/ui-sprites/icon-up-arrow.png" ]]; then
  printf 'Staged applet is missing its compact power or matching up-arrow artwork.\n' >&2
  exit 35
fi
if grep -Fq 'ABOUT / LICENSE' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   grep -Fq 'aboutVisible' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml"; then
  printf 'The compact widget must not waste space on a duplicate About/License panel.\n' >&2
  exit 24
fi
if ! grep -Fq 'contextSizeCombo_' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'contextSelector' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'SetContextSize' "$ROOT/src/assistantdbus.cpp" || \
   ! grep -Fq 'QString::number(contextSize_)' "$ROOT/src/assistantpopup.cpp"; then
  printf 'The desktop and widget must both expose the model context-size selector.\n' >&2
  exit 26
fi
if ! grep -Fq 'requestContextTokenCount' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq '/v1/chat/completions/input_tokens' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'handleContextCountReady' "$ROOT/src/plasmoid/lamerbridge.h" || \
   ! grep -Fq 'CONTEXT' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml"; then
  printf 'The live context-window counter is incomplete in the desktop or widget.\n' >&2
  exit 27
fi
if ! grep -Fq 'promptEdit_->setEnabled(!pluginRunning && !stoppingServer_)' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'enabled: !bridge.pluginActive' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'enabled: bridge.modelReady && !bridge.busy' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml"; then
  printf 'Chat input must remain editable during inference while Send alone is locked.\n' >&2
  exit 28
fi
if grep -Eq 'applyViewMode|finishViewModeTransition|viewMode_' "$ROOT/src/assistantpopup.cpp" || \
   grep -Fq 'View ▾' "$ROOT/src/assistantpopup.cpp"; then
  printf 'The old Micro/Medium/Full Screen view-mode system must be removed.\n' >&2
  exit 29
fi
if ! grep -Fq 'src/plugins/aitoolsmanager.cpp' "$ROOT/CMakeLists.txt" || \
   ! grep -Fq 'QSaveFile' "$ROOT/src/plugins/aitoolsmanager.cpp" || \
   ! grep -Fq 'save_text_to_file' "$ROOT/src/plugins/aitoolsmanager.cpp" || \
   ! grep -Fq 'read_source_file' "$ROOT/src/plugins/aitoolsmanager.cpp" || \
   ! grep -Fq 'processToolCall' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'SetToolEnabled' "$ROOT/src/assistantdbus.cpp" || \
   ! grep -Fq 'setToolEnabled' "$ROOT/src/plasmoid/lamerbridge.cpp" || \
   ! grep -Fq 'Controls.Menu' "$ROOT/src/plasmoid/main.qml" || \
   ! grep -Fq 'Save Text to File' "$ROOT/src/plasmoid/main.qml"; then
  printf 'The native AI tool registry, guarded file writer, or desktop/widget tool selection is incomplete.\n' >&2
  exit 32
fi
if ! grep -Fq 'terminalShellExecutable' "$ROOT/src/plugins/aitoolsmanager.cpp" || \
   ! grep -Fq 'terminalProcess_.start(aiTools_.terminalShellExecutable(), shellArguments)' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'terminalProcess_.setWorkingDirectory(result.path)' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'approvalHoldElapsed.elapsed() >= 3000' "$ROOT/src/assistantpopup.cpp" || \
   grep -Eq 'terminalSandbox|Bubblewrap|bwrap|--unshare' "$ROOT/src/plugins/aitoolsmanager.cpp" "$ROOT/src/assistantpopup.cpp"; then
  printf 'The approval-gated current-user Bash terminal runner is incomplete or still contains sandbox launch code.\n' >&2
  exit 37
fi
if ! grep -Fq 'src/plugins/resumebuilderplugin.cpp' "$ROOT/CMakeLists.txt" || \
   ! grep -Fq 'Resume Builder' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'NEVER invent employers' "$ROOT/src/plugins/resumebuilderplugin.cpp" || \
   ! grep -Fq 'QSaveFile file(path)' "$ROOT/src/assistantpopup.cpp"; then
  printf 'The Resume Builder plugin is missing its form, truthful-generation rules, or reviewed-save path.\n' >&2
  exit 34
fi
if ! grep -Fq 'persistServerIdentity' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'recoverExistingServer' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'isExpectedLlamaServerProcess' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'Recovered existing Gemma model' "$ROOT/src/assistantpopup.cpp"; then
  printf 'Crash-surviving llama-server detection and health-check recovery are incomplete.\n' >&2
  exit 35
fi
if ! grep -Fq 'cleanedSpeechText' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'voiceOptionsButton_' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'choosePiperVoiceModel' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'LISTEN</a>' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'Qt.PointingHandCursor' "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml"; then
  printf 'Piper manual voice playback controls or speech cleanup are missing.\n' >&2
  exit 30
fi
if ! grep -Fq 'toolsPage_ = new QWidget(pageStack_)' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'toggleToolsPage' "$ROOT/src/assistantpopup.cpp" || \
   ! grep -Fq 'toolsSectionButton_' "$ROOT/src/assistantpopup.h"; then
  printf 'The native AI Tools section is missing from the desktop workspace.\n' >&2
  exit 36
fi
if ! grep -Fq 'Lamer AI 0.12' "$ROOT/README.md" || \
   ! grep -Fq 'MIT License' "$ROOT/LICENSE" || \
   ! grep -Fq 'Version %1' "$ROOT/src/assistantpopup.cpp"; then
  printf 'The 0.12 documentation or desktop About/license information is missing.\n' >&2
  exit 31
fi

# Confirm the staged applet is a complete, self-contained Plasma 6 KPackage.
BRIDGE_DIR="$PLASMOID_PACKAGE_DIR/contents/ui/org/lamersparky/lamerbridge"
for required in \
  "$PLASMOID_PACKAGE_DIR/metadata.json" \
  "$PLASMOID_PACKAGE_DIR/contents/ui/main.qml" \
  "$PLASMOID_PACKAGE_DIR/contents/images/lamer-team.jpg" \
  "$PLASMOID_PACKAGE_DIR/contents/images/lamer-observatory.jpg" \
  "$PLASMOID_PACKAGE_DIR/contents/images/brain-circuit-red.svg" \
  "$BRIDGE_DIR/qmldir" \
  "$BRIDGE_DIR/liblamerbridgeplugin.so" \
  "$BRIDGE_DIR/liblamerbridge.so"; do
  if [[ ! -s "$required" ]]; then
    printf 'The built Plasma applet package is incomplete; missing: %s\n' "$required" >&2
    exit 8
  fi
done
if ! grep -Fq 'module org.lamersparky.lamerbridge' "$BRIDGE_DIR/qmldir" || \
   ! grep -Fq 'plugin lamerbridgeplugin' "$BRIDGE_DIR/qmldir"; then
  printf 'The generated QML module descriptor does not name the expected Lamer bridge plugin.\n' >&2
  exit 9
fi
if command -v ldd >/dev/null 2>&1; then
  for library in "$BRIDGE_DIR/liblamerbridgeplugin.so" "$BRIDGE_DIR/liblamerbridge.so"; do
    if ldd "$library" 2>&1 | grep -q 'not found'; then
      printf 'The Plasma bridge has unresolved shared-library dependencies: %s\n' "$library" >&2
      ldd "$library" >&2 || true
      exit 10
    fi
  done
fi

# Install the desktop application, icon, and D-Bus activation service via CMake.
# The Plasmoid itself is deliberately installed by kpackagetool6 below.
cmake --install "$BUILD_DIR"
install -D -m 0644 "$BUILD_DIR/lamer-ai.desktop" "$DESKTOP_FILE"
install -D -m 0644 "$ROOT/resources/brain-circuit.svg" "$ICON_DIR/lamer-ai.svg"
install -D -m 0644 "$BUILD_DIR/org.lamersparky.LamerAI.service" "$DBUS_SERVICE"

if [[ ! -x "$APP_BIN" ]]; then
  printf 'Installation did not produce an executable at %s\n' "$APP_BIN" >&2
  exit 3
fi
for required in "$DESKTOP_FILE" "$ICON_DIR/lamer-ai.svg" "$DBUS_SERVICE" \
                "$DATA_HOME/licenses/lamer-ai/LICENSE"; do
  if [[ ! -s "$required" ]]; then
    printf 'Installation did not produce required file: %s\n' "$required" >&2
    exit 4
  fi
done
if ! grep -Fq 'MIT License' "$DATA_HOME/licenses/lamer-ai/LICENSE" || \
   ! grep -Fq 'Copyright (c) 2026 Steven Christopher Lamer' "$DATA_HOME/licenses/lamer-ai/LICENSE"; then
  printf 'The installed MIT license file is missing or incomplete.\n' >&2
  exit 23
fi
if ! grep -Fqx "Exec=\"$APP_BIN\"" "$DESKTOP_FILE" || ! grep -Fqx "TryExec=$APP_BIN" "$DESKTOP_FILE"; then
  printf 'Desktop entry Exec/TryExec does not point to the installed binary: %s\n' "$DESKTOP_FILE" >&2
  exit 6
fi

# Use KDE's KPackage tool so Plasma registers the applet under Plasma/Applet.
# --show detects an existing installation; --upgrade handles updates.
# Force a clean replacement; some KPackage versions leave stale QML on upgrade.
if kpackagetool6 --type Plasma/Applet --show "$PLASMOID_ID" >/dev/null 2>&1; then
  kpackagetool6 --type Plasma/Applet --remove "$PLASMOID_ID" || true
fi
if [[ -d "$PLASMOID_DIR" ]]; then
  rm -rf -- "$PLASMOID_DIR"
fi
kpackagetool6 --type Plasma/Applet --install "$PLASMOID_PACKAGE_DIR"

# Do not report success unless KDE itself can look up the installed applet.
if ! kpackagetool6 --type Plasma/Applet --show "$PLASMOID_ID"; then
  printf 'KDE KPackage could not find %s after installation.\n' "$PLASMOID_ID" >&2
  exit 12
fi
if [[ ! -s "$PLASMOID_DIR/metadata.json" || ! -s "$PLASMOID_DIR/contents/ui/main.qml" ]]; then
  printf 'KPackage reported the applet, but its files are missing from %s\n' "$PLASMOID_DIR" >&2
  exit 13
fi
if ! grep -Fq 'Plasmoid.icon: "lamer-ai"' "$PLASMOID_DIR/contents/ui/main.qml" || \
   ! grep -Eq '^[[:space:]]*compactRepresentation[[:space:]]*:' "$PLASMOID_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'root.expanded = !root.expanded' "$PLASMOID_DIR/contents/ui/main.qml" || \
   ! grep -Eq '^[[:space:]]*fullRepresentation[[:space:]]*:' "$PLASMOID_DIR/contents/ui/main.qml"; then
  printf 'Installed applet is missing its explicit compact click target or full chat representation.\n' >&2
  exit 15
fi
if ! validate_widget_scroll_and_cursor "$PLASMOID_DIR/contents/ui/main.qml"; then
  printf 'Installed applet is missing the Flickable manual-scroll, right-side scrollbar, or arrow-cursor behavior.\n' >&2
  exit 21
fi
if ! grep -Fq 'contextSelector' "$PLASMOID_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'bridge.requestContextCount' "$PLASMOID_DIR/contents/ui/main.qml" || \
   ! grep -Fq 'TranscriptUpdated' "$ROOT/src/assistantdbus.cpp" || \
   grep -Fq 'ABOUT / LICENSE' "$PLASMOID_DIR/contents/ui/main.qml"; then
  printf 'The installed widget is missing the 0.12 context controls or has a duplicate About panel.\n' >&2
  exit 25
fi
if [[ ! -s "$PLASMOID_DIR/contents/images/lamer-team.jpg" || ! -s "$PLASMOID_DIR/contents/images/lamer-observatory.jpg" || ! -s "$PLASMOID_DIR/contents/images/brain-circuit-red.svg" || \
      ! -s "$PLASMOID_DIR/contents/images/ui-sprites/icon-power.png" || \
      ! -s "$PLASMOID_DIR/contents/images/ui-sprites/icon-up-arrow.png" ]]; then
  printf 'The installed widget is missing its bundled artwork.\n' >&2
  exit 32
fi

if command -v ldd >/dev/null 2>&1; then
  for library in \
    "$PLASMOID_DIR/contents/ui/org/lamersparky/lamerbridge/liblamerbridgeplugin.so" \
    "$PLASMOID_DIR/contents/ui/org/lamersparky/lamerbridge/liblamerbridge.so"; do
    if ldd "$library" 2>&1 | grep -q 'not found'; then
      printf 'The installed Plasma bridge cannot resolve a shared library: %s\n' "$library" >&2
      ldd "$library" >&2 || true
      exit 14
    fi
  done
fi

if command -v desktop-file-validate >/dev/null 2>&1; then
  desktop-file-validate "$DESKTOP_FILE"
fi

# No Desktop shortcut is created; the application-menu entry remains installed.

# Refresh D-Bus activation and KDE's service cache.
if command -v dbus-send >/dev/null 2>&1; then
  dbus-send --session --type=method_call --dest=org.freedesktop.DBus \
    /org/freedesktop/DBus org.freedesktop.DBus.ReloadConfig >/dev/null 2>&1 || true
fi
if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database "$APP_DIR" >/dev/null 2>&1 || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
  gtk-update-icon-cache -f -t "$DATA_HOME/icons/hicolor" >/dev/null 2>&1 || true
fi
if command -v kbuildsycoca6 >/dev/null 2>&1; then
  kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
fi

# Make a standalone Plasma package archive for the Add Widgets / Install from File UI.
PLASMOID_ARCHIVE="$BUILD_DIR/LamerAI-0.12.plasmoid"
(
  cd "$PLASMOID_PACKAGE_DIR"
  cmake -E tar cf "$PLASMOID_ARCHIVE" --format=zip .
)

printf '\nLamer AI 0.12 installed.\n'
printf 'Desktop application: %s\n' "$APP_BIN"
printf 'Plasma applet ID: %s\n' "$PLASMOID_ID"
printf 'Plasma applet directory: %s\n' "$PLASMOID_DIR"
printf 'Standalone widget package: %s\n' "$PLASMOID_ARCHIVE"
printf 'KPackage registration: VERIFIED\n'
printf 'Open Add Widgets and search for: Lamer AI\n'
