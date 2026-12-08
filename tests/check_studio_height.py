#!/usr/bin/env python3
from pathlib import Path

source = Path(__file__).resolve().parents[1] / "src" / "assistantpopup.cpp"
text = source.read_text(encoding="utf-8")
assert "setMinimumSize(860, 620);" in text, "Existing small-screen minimum size must remain unchanged"
assert "resize(1040, 872);" in text, "Studio default height should be 872 px"
assert "chatView_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);" in text, "Chat transcript must keep expanding with the Studio window"
assert "maximumPopupSize" in text and "resize(size().boundedTo(maximumPopupSize));" in text, "Popup must continue respecting available screen geometry"
print("Studio height regression check passed")
