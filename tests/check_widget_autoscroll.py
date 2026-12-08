#!/usr/bin/env python3
"""Verify the widget always follows the latest transcript, including on reopen."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")
bridge = (ROOT / "src/plasmoid/lamerbridge.cpp").read_text(encoding="utf-8")
flick_start = qml.index("Flickable {\n                        id: transcriptFlick")
flick_end = qml.index("\n                    }\n\n                    Connections {", flick_start)
flick = qml[flick_start:flick_end]

checks = {
    "all transcript replacements schedule an unconditional bottom follow":
        "function replaceTranscript(html)" in flick
        and "transcriptArea.text = html" in flick
        and "scheduleFollowOutput()" in flick,
    "bottom follow uses the actual content and viewport heights":
        "transcriptFlick.contentY = Math.max(" in flick
        and "transcriptFlick.contentHeight - transcriptFlick.height" in flick,
    "rich-text height changes restart the one-shot layout settle timer":
        "onContentHeightChanged:" in flick
        and "transcriptPositionTimer.restart()" in flick
        and "interval: 55" in flick
        and "repeat: false" in flick,
    "opening the widget explicitly schedules a bottom follow after refresh":
        "bridge.refresh()" in qml
        and "transcriptFlick.scheduleFollowOutput()" in qml,
    "shared transcript changes arrive through the bridge signal":
        "function onTranscriptHtmlChanged()" in qml
        and "transcriptFlick.replaceTranscript(bridge.transcriptHtml)" in qml
        and "if (transcriptHtml_ != html)" in bridge
        and "emit transcriptHtmlChanged()" in bridge,
    "manual reading position is not restored over the newest messages":
        "savedContentY" not in flick
        and "pendingFollowOutput" not in flick
        and "followOutput" not in flick,
    "scroll rail reserves text space on the right":
        "anchors.rightMargin: 46" in qml,
    "up and down controls are inside the bordered transcript panel":
        'id: scrollTranscriptToTopButton' in qml
        and 'id: scrollTranscriptToBottomButton' in qml
        and 'anchors.top: parent.top' in qml
        and 'anchors.bottom: parent.bottom' in qml
        and qml.index('id: scrollTranscriptToTopButton') < qml.index('id: scrollTranscriptToBottomButton')
        and qml.index('id: scrollTranscriptToBottomButton') < qml.index('function onTranscriptHtmlChanged()'),
    "scroll controls use matching compact arrow assets":
        'ui-sprites/icon-up-arrow.png' in qml
        and 'ui-sprites/icon-down-arrow.png' in qml,
    "context caption row no longer contains a separate scroll button":
        'text: "CONTEXT"' in qml
        and qml.index('text: "CONTEXT"') < qml.index('id: clearChatButton'),
}

for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All widget auto-scroll regression checks passed.")
