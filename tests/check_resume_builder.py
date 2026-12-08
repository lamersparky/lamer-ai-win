#!/usr/bin/env python3
"""Static regression checks for the Gemma Resume Builder plugin."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
header = (ROOT / "src/assistantpopup.h").read_text(encoding="utf-8")
plugin_h = (ROOT / "src/plugins/resumebuilderplugin.h").read_text(encoding="utf-8")
plugin_cpp = (ROOT / "src/plugins/resumebuilderplugin.cpp").read_text(encoding="utf-8")
cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")

checks = {
    "Resume Builder source is compiled into the application":
        "src/plugins/resumebuilderplugin.cpp" in cmake and "src/plugins/resumebuilderplugin.h" in cmake,
    "Resume Builder is a selectable plugin workflow":
        'pluginSelector_->addItem(QStringLiteral("Resume Builder"))' in source
        and 'pluginWorkflowStack_->addWidget(resumeInputsPanel_)' in source,
    "form collects contact, experience, education, skills and credentials":
        all(name in header for name in ("resumeNameEdit_", "resumeEmailEdit_", "resumePhoneEdit_",
            "resumeExperienceEdit_", "resumeEducationEdit_", "resumeSkillsEdit_", "resumeCertificationsEdit_")),
    "form supports job tailoring and ATS preferences":
        all(name in header for name in ("resumeJobDescriptionEdit_", "resumeFocusCombo_",
            "resumeStyleCombo_", "resumeLengthCombo_", "resumeAtsCheckBox_", "resumeCoverLetterCheckBox_")),
    "plugin validates candidate name and at least one background section":
        "Enter the candidate's full name" in plugin_cpp and "Add at least one background section" in plugin_cpp,
    "resume system prompt explicitly forbids invented facts":
        "NEVER invent employers" in plugin_cpp and "Do not fabricate metrics" in plugin_cpp,
    "resume request is isolated from conversation history":
        "ResumeBuilderPlugin::buildUserPrompt" in source
        and "your chat history is not included" in source,
    "resume input size is capped against the selected context window":
        "maximumResumeCharacters" in source and "contextSize_) * 3 / 2" in source,
    "resume generation is sent to the local model endpoint":
        "postChatRequest(requestBody" in source and 'QStringLiteral("model"), QStringLiteral("local-gemma")' in source,
    "generated document remains editable before saving":
        "resumeOutputView_ = new QPlainTextEdit" in source and "resumeOutputView_->setPlainText(answer.trimmed())" in source,
    "force-unloading during generation restores the form without losing entries":
        "resumeGenerationInProgress_ = true" in source
        and "resumeGenerationInProgress_ = false" in source
        and "Resume generation was interrupted because the model is unloading" in source
        and "void AssistantPopup::beginServerShutdown(bool force)" in source,
    "reviewed resume is saved atomically through QSaveFile":
        "QSaveFile file(path)" in source and "file.commit()" in source,
    "save action uses the shared non-native asynchronous dialog":
        'QStringLiteral("Save the reviewed resume")' in source and "showNonNativeFileDialog(this" in source,
}

for label, passed in checks.items():
    print(("PASS: " if passed else "FAIL: ") + label)
if not all(checks.values()):
    raise SystemExit(1)
print("All Resume Builder static regression checks passed.")
