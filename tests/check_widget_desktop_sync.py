#!/usr/bin/env python3
"""Verify desktop and widget messages share one transcript and reconcile updates."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
app = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
dbus = (ROOT / "src/assistantdbus.cpp").read_text(encoding="utf-8")
bridge = (ROOT / "src/plasmoid/lamerbridge.cpp").read_text(encoding="utf-8")
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")

checks = {
    "desktop user messages enter the shared transcript":
        'appendMessage(QStringLiteral("YOU"), visibleMessage, true)' in app,
    "each appended message increments the shared transcript revision":
        "++transcriptRevision_;" in app and "emit transcriptUpdated(transcriptRevision_);" in app,
    "D-Bus relays transcript revision notifications":
        "AssistantPopup::transcriptUpdated" in dbus and "emit TranscriptUpdated(revision)" in dbus,
    "widget bridge listens for D-Bus transcript notifications":
        'QStringLiteral("TranscriptUpdated")' in bridge and "handleTranscriptUpdated(int)" in bridge,
    "widget bridge fetches the shared HTML transcript":
        'methodCall(QStringLiteral("GetTranscriptHtml"))' in bridge
        and "emit transcriptHtmlChanged()" in bridge,
    "snapshot reconciliation checks the transcript revision and refetches changed HTML":
        'snapshot.value(QStringLiteral("transcriptRevision"), 0).toInt()' in bridge
        and "if (transcriptChanged)" in bridge
        and "refreshTranscript();" in bridge,
    "open widget reconciles the transcript revision periodically":
        "running: root.expanded" in qml
        and "interval: 1000" in qml
        and "onTriggered: bridge.refresh()" in qml,
    "widget renders every shared transcript property change":
        "function onTranscriptHtmlChanged()" in qml
        and "transcriptFlick.replaceTranscript(bridge.transcriptHtml)" in qml,
}

for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All desktop/widget transcript synchronization checks passed.")
