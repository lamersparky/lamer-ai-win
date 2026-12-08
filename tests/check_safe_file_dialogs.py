#!/usr/bin/env python3
"""Regression checks for safe, asynchronous KDE/Wayland file dialogs."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
main_cpp = (ROOT / "src/main.cpp").read_text(encoding="utf-8")
app_cpp = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")

checks = {
    "global native-dialog workaround is applied before QApplication":
        main_cpp.index("QApplication::setAttribute(Qt::AA_DontUseNativeDialogs")
        < main_cpp.index("QApplication app(argc, argv)"),
    "shared helper explicitly disables native dialogs":
        "dialog->setOption(QFileDialog::DontUseNativeDialog, true)" in app_cpp,
    "shared helper uses asynchronous QDialog::open":
        "dialog->open();" in app_cpp and "dialog.exec()" not in app_cpp,
    "shared helper releases dialog on accepted and rejected completion":
        "&QDialog::finished, dialog, &QObject::deleteLater" in app_cpp,
    "no native convenience file pickers remain":
        all(api not in app_cpp for api in (
            "QFileDialog::getOpenFileName",
            "QFileDialog::getSaveFileName",
            "QFileDialog::getExistingDirectory",
        )),
    "GGUF, Piper, Chat, KJV, Will, AI Tools and Resume selectors use shared helper":
        all(method in app_cpp for method in (
            "void AssistantPopup::chooseModelFile()",
            "void AssistantPopup::choosePiperVoiceModel()",
            "void AssistantPopup::chooseChatTextFile()",
            "void AssistantPopup::chooseScannerInput()",
            "void AssistantPopup::chooseScannerOutput()",
            "void AssistantPopup::chooseWillFolder()",
            "void AssistantPopup::chooseWillOutput()",
            "void AssistantPopup::browseSaveToolPath()",
            "void AssistantPopup::browseSourceRoot()",
            "void AssistantPopup::chooseChunkOutputDirectory()",
        )) and app_cpp.count("showNonNativeFileDialog(") == 12,
}

for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All safe-file-dialog regression checks passed.")
