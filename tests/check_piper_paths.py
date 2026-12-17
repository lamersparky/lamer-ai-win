#!/usr/bin/env python3
"""Regression checks for the user's dedicated local Piper installation."""
from pathlib import Path

source = Path(__file__).resolve().parents[1] / "src" / "assistantpopup.cpp"
text = source.read_text(encoding="utf-8")
checks = {
    "Piper executable in user's AI virtual environment": '/AI/piper/venv/bin/piper',
    "Piper voice model in user's AI voice directory": '/AI/piper/voices/en_US-lessac-medium.onnx',
    "Piper voice directory included in recursive search": '/AI/piper/voices',
    "Piper executable remains configurable": 'qEnvironmentVariable("PIPER_EXECUTABLE")',
    "Piper voice remains configurable": 'qEnvironmentVariable("PIPER_VOICE")',
    "Voice model still requires matching JSON config": 'QFileInfo(path + QStringLiteral(".json")).isFile()',
    "Windows Piper resolves from the portable runtime": 'runtime/piper/piper_exe.exe',
    "Windows bundled voice is the LibriTTS high model": 'en_US-libritts-high.onnx',
    "Windows voice is found in the application voices folder": 'QStringLiteral("voices")',
}
missing = [label for label, needle in checks.items() if needle not in text]
for label in checks:
    print(("PASS: " if label not in missing else "FAIL: ") + label)
if missing:
    raise SystemExit(1)
