#!/usr/bin/env python3
"""Static regression checks for the Plasma unread-reply indicator."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative: str) -> str:
    path = ROOT / relative
    if not path.is_file():
        raise AssertionError(f"missing required file: {relative}")
    return path.read_text(encoding="utf-8")


def check(label: str, condition: bool) -> None:
    if not condition:
        raise AssertionError(label)
    print(f"PASS {label}")

app_h = read("src/assistantpopup.h")
app_cpp = read("src/assistantpopup.cpp")
dbus_h = read("src/assistantdbus.h")
dbus_cpp = read("src/assistantdbus.cpp")
bridge_h = read("src/plasmoid/lamerbridge.h")
bridge_cpp = read("src/plasmoid/lamerbridge.cpp")
qml = read("src/plasmoid/main.qml")
cmake = read("CMakeLists.txt")
red_icon = read("resources/brain-circuit-red.svg")

check("assistant persists unread state", 'QSettings().setValue(QStringLiteral("plasmoid/unreadMessage"), unread)' in app_cpp
      and 'settings.value(QStringLiteral("plasmoid/unreadMessage"), false)' in app_cpp)
check("only completed Gemma replies create unread state", app_cpp.index('appendMessage(QStringLiteral("GEMMA"), answer, false);')
      < app_cpp.index('setPlasmoidUnreadMessage(true);'))
check("widget visibility acknowledgment clears unread state", "setPlasmoidVisibleFromPlasmoid(bool visible)" in app_cpp
      and 'if (visible)' in app_cpp and 'setPlasmoidUnreadMessage(false)' in app_cpp
      and 'setPlasmoidUnreadMessage(false);' in app_cpp[app_cpp.index("void AssistantPopup::clearConversation()") :])
check("unread state is exposed through snapshot", '{QStringLiteral("unreadMessage"), plasmoidUnreadMessage_}' in app_cpp)
check("D-Bus has widget visibility and unread notification", "SetWidgetVisible(bool visible)" in dbus_h
      and "UnreadMessageChanged(bool unread)" in dbus_h
      and 'QStringLiteral("UnreadMessageChanged")' in bridge_cpp)
check("bridge exposes a notifying unread property", "Q_PROPERTY(bool unreadMessage READ unreadMessage NOTIFY unreadMessageChanged)" in bridge_h
      and "void handleUnreadMessageChanged(bool unread);" in bridge_h)
check("bridge synchronizes persisted unread state on startup", "refresh();" in bridge_cpp
      and 'snapshot.value(QStringLiteral("unreadMessage"))' in bridge_cpp)
check("widget reports open and closed state", "bridge.setWidgetVisible(root.expanded)" in qml
      and "Component.onDestruction: bridge.setWidgetVisible(false)" in qml)
check("compact icon turns red for unread replies", 'source: bridge.unreadMessage ? Qt.resolvedUrl("../images/brain-circuit-red.svg") : "lamer-ai"' in qml
      and 'color: bridge.unreadMessage ? "#f06570"' in qml)
check("tooltip announces an unread Gemma reply", '"New Gemma reply · click to read"' in qml)
check("red brain icon is packaged with the applet", 'configure_file(resources/brain-circuit-red.svg "${PLASMOID_PACKAGE_DIR}/contents/images/brain-circuit-red.svg" COPYONLY)' in cmake)
check("red icon is a valid SVG asset", red_icon.lstrip().startswith("<svg") and "#e33b4b" in red_icon)
print("All unread-indicator static regression checks passed.")
