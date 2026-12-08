#!/usr/bin/env python3
"""Ensure opening the Plasma widget automatically focuses the chat prompt."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")

checks = {
    "popup keeps a bounded retry counter for focus recovery": "property int promptFocusRetries: 0" in qml
        and "popup.promptFocusRetries >= 12" in qml,
    "focus is retried while the widget popup is expanded": "id: promptFocusTimer" in qml
        and "interval: 90" in qml
        and "repeat: true" in qml
        and "popup.focusPrompt()" in qml,
    "prompt receives popup focus and caret moves to the end": "promptField.forceActiveFocus(Qt.PopupFocusReason)" in qml
        and "promptField.cursorPosition = promptField.length" in qml,
    "activating the widget restarts the focus retry timer": "popup.promptFocusTimer.restart()" in qml
        and "onExpandedChanged:" in qml,
    "focus retries stop when prompt is focused or popup closes": "promptField.activeFocus" in qml
        and "!root.expanded" in qml,
    "existing prompt remains the message entry field": "id: promptField" in qml
        and "popup.sendPrompt()" in qml,
}

for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All widget auto-focus regression checks passed.")
