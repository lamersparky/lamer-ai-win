#!/usr/bin/env python3
"""Regression checks for the LAMER-AI Plasma widget banner branding."""
from pathlib import Path

qml = (Path(__file__).resolve().parents[1] / "src/plasmoid/main.qml").read_text(encoding="utf-8")
checks = {
    "Plasma applet title uses the LAMER-AI brand": 'Plasmoid.title: "LAMER-AI"' in qml,
    "widget tooltip uses the LAMER-AI brand": 'toolTipMainText: "LAMER-AI"' in qml,
    "banner uses the supplied compact LAMER-AI logo above the existing tagline":
        'source: Qt.resolvedUrl("../images/ui-sprites/logo.png")' in qml
        and 'text: "A little space to think bigger"' in qml,
    "logo is constrained to a compact image instead of filling the titlebar":
        "width: 270" in qml and "height: 54" in qml
        and "fillMode: Image.PreserveAspectFit" in qml,
}
for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All widget branding regression checks passed.")
