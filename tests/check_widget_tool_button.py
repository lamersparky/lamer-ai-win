#!/usr/bin/env python3
"""Static regression checks for the compact Plasma tools button."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")
start = qml.index("id: toolsButton")
end = qml.index("Controls.Menu {", start)
button = qml[start:end]

checks = {
    "button has no text-field label": 'text: ""' in button,
    "button is constrained to 30px width": "Layout.minimumWidth: 30" in button
        and "Layout.maximumWidth: 30" in button,
    "button is constrained to 30px height": "Layout.minimumHeight: 30" in button
        and "Layout.maximumHeight: 30" in button,
    "button does not expand in the layout": "Layout.fillWidth: false" in button
        and "Layout.fillHeight: false" in button,
    "button is circular": "radius: width / 2" in button,
    "plus glyph is separately centered": 'text: "+"' in button
        and "anchors.centerIn: parent" in button,
    "button remains accessible": 'Accessible.name: "Choose Gemma tools"' in button,
    "button still opens the existing tools menu": "onClicked: toolsMenu.open()" in button,
}
for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All compact tools-button regression checks passed.")
