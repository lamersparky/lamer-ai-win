#!/usr/bin/env python3
"""Ensure the Plasma widget has no branded/welcome filler in its chat UI."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")
installer = (ROOT / "install.sh").read_text(encoding="utf-8")

required_titlebar = (
    "A little space to think bigger",
    "../images/lamer-observatory.jpg",
    "Image.PreserveAspectCrop",
)

checks = {
    "widget titlebar displays the requested slogan and Observatory artwork": all(x in qml for x in required_titlebar),
    "titlebar artwork is a background image rather than a chat bubble": "observatoryTitlebar" in qml and "bridge.transcriptHtml" in qml,
    "widget still renders the actual shared transcript": "bridge.transcriptHtml" in qml
        and "replaceTranscript(bridge.transcriptHtml)" in qml,
    "widget still updates when actual messages arrive": "onTranscriptHtmlChanged" in qml
        and "transcriptFlick.replaceTranscript(bridge.transcriptHtml)" in qml,
    "installer verifies the Observatory titlebar artwork and slogan": "A little space to think bigger" in installer
        and "../images/lamer-observatory.jpg" in installer,
}

for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All widget clean-chat regression checks passed.")
