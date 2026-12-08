#!/usr/bin/env python3
"""Regression checks for visible Read Aloud hover affordance."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")
checks = {
    "chat transcript uses the Read Aloud-aware browser":
        "chatView_ = new ReadAloudTextBrowser(transcriptPanel);" in source,
    "hovering a speaker link changes the cursor to a pointing hand":
        "setCursor(readAloudLink ? Qt::PointingHandCursor : Qt::IBeamCursor);" in source,
    "hovering a speaker link displays an explicit click-to-play tooltip":
        "Read this reply aloud with Piper — click to play" in source,
    "hover feedback is limited to Read Aloud links":
        'link.startsWith(QStringLiteral("lamer-speak://"))' in source,
    "cursor and tooltip reset when leaving the transcript":
        "void leaveEvent(QEvent *event) override" in source
        and "setToolTip(QString());" in source,
    "Plasma widget changes to a pointing hand over the reply link":
        'transcriptArea.hoveredLink.startsWith("lamer-speak://")' in qml
        and "Qt.PointingHandCursor" in qml,
}
for label, passed in checks.items():
    print(("PASS: " if passed else "FAIL: ") + label)
if not all(checks.values()):
    raise SystemExit(1)
print("All Read Aloud hover checks passed.")
