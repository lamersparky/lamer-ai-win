#!/usr/bin/env python3
"""Ensure the widget studio button toggles only the desktop window."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")
bridge_h = (ROOT / "src/plasmoid/lamerbridge.h").read_text(encoding="utf-8")
bridge_cpp = (ROOT / "src/plasmoid/lamerbridge.cpp").read_text(encoding="utf-8")
dbus_h = (ROOT / "src/assistantdbus.h").read_text(encoding="utf-8")
dbus_cpp = (ROOT / "src/assistantdbus.cpp").read_text(encoding="utf-8")
main_cpp = (ROOT / "src/main.cpp").read_text(encoding="utf-8")

checks = {
    "widget studio button uses the toggle action": 'onClicked: bridge.toggleDesktopApp()' in qml,
    "widget studio button uses the supplied STUDIO badge": 'text: "STUDIO"' in qml
        and 'source: Qt.resolvedUrl("../images/ui-sprites/studio.png")' in qml,
    "widget clear button uses the supplied CLEAR sprite": 'text: "CLEAR"' in qml
        and 'source: Qt.resolvedUrl("../images/ui-sprites/button-clear.png")' in qml,
    "bridge exposes the widget toggle action": "Q_INVOKABLE void toggleDesktopApp();" in bridge_h,
    "bridge calls the dedicated D-Bus toggle method": 'callVoidMethod(QStringLiteral("ToggleWindow"))' in bridge_cpp,
    "D-Bus adaptor declares the dedicated toggle method": "void ToggleWindow();" in dbus_h,
    "visible desktop window is hidden": "assistant->isVisible() && !assistant->isMinimized()" in dbus_cpp
        and "assistant->hide();" in dbus_cpp,
    "hidden or minimized desktop window is shown": "assistant->showWindow();" in dbus_cpp,
    "existing ShowWindow remains available for normal app activation": 'QStringLiteral("ShowWindow")' in main_cpp,
}

for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All widget studio-toggle regression checks passed.")
