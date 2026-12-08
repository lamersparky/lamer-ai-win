#!/usr/bin/env python3
"""Verify the desktop chat follows newly appended messages after layout settles."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
cpp = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")

start = cpp.index("// Always follow the newly inserted message")
end = cpp.index("++transcriptRevision_", start)
scroll_code = cpp[start:end]
panel_start = cpp.index("auto *transcriptPanel = new QFrame(chatPage_);")
panel_end = cpp.index("auto *contextUsageRow = new QHBoxLayout;", panel_start)
transcript_panel = cpp[panel_start:panel_end]

checks = {
    "every appended message schedules a bottom scroll":
        "verticalScrollBar()->setValue(transcript->verticalScrollBar()->maximum())" in scroll_code,
    "layout gets a second one-shot bottom correction":
        "QTimer::singleShot(70" in scroll_code,
    "scroll correction is guarded by a live transcript pointer":
        "QPointer<QTextBrowser> transcript = chatView_" in scroll_code
        and "if (!transcript)" in scroll_code,
    "desktop transcript has a dedicated non-overlapping right scroll rail":
        "transcriptScrollColumn->setFixedWidth(28);" in transcript_panel
        and "transcriptLayout->addWidget(chatView_, 1);" in transcript_panel
        and "transcriptLayout->addWidget(transcriptScrollColumn);" in transcript_panel,
    "desktop up and down arrows are inside the transcript frame":
        ':/ui-sprites/icon-up-arrow.png' in transcript_panel
        and ':/ui-sprites/icon-down-arrow.png' in transcript_panel
        and 'Scroll chat to the oldest message' in transcript_panel
        and 'Scroll chat to the newest message' in transcript_panel,
    "desktop arrow enabled states follow the actual scrollbar position":
        'QScrollBar::valueChanged' in transcript_panel
        and 'QScrollBar::rangeChanged' in transcript_panel
        and 'scrollToTopButton->setEnabled(scrollBar->value() > scrollBar->minimum())' in transcript_panel
        and 'scrollToBottomButton->setEnabled(scrollBar->value() < scrollBar->maximum())' in transcript_panel,
    "desktop force-unload uses the icon-only nuke graphic":
        ':/icons/icon-nuke.svg' in cpp
        and 'QStringLiteral("Force unload")' not in cpp,
    "desktop model unload uses the transparent eject glyph":
        ':/icons/icon-eject.svg' in cpp
        and 'button->setText(QString());' in cpp,
}

for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All desktop auto-scroll regression checks passed.")
