#!/usr/bin/env python3
"""Regression checks for per-reply manual Piper playback."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
header = (ROOT / "src/assistantpopup.h").read_text(encoding="utf-8")
dbus_h = (ROOT / "src/assistantdbus.h").read_text(encoding="utf-8")
dbus_cpp = (ROOT / "src/assistantdbus.cpp").read_text(encoding="utf-8")
bridge_h = (ROOT / "src/plasmoid/lamerbridge.h").read_text(encoding="utf-8")
bridge_cpp = (ROOT / "src/plasmoid/lamerbridge.cpp").read_text(encoding="utf-8")
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")

checks = {
    "read-aloud control is attached only to non-empty GEMMA replies":
        'speaker == QStringLiteral("GEMMA")' in source and "!cleanedSpeechText(text).isEmpty()" in source
        and "lamer-speak://%1" in source,
    "speaker control is a labeled, styled Listen pill rather than a lone glyph":
        "LISTEN</a>" in source and "background:#153744" in source
        and "border-radius:9px;padding:4px 10px" in source,
    "speaker link is connected to the native transcript":
        "QTextBrowser::anchorClicked" in source and 'url.scheme() != QStringLiteral("lamer-speak")' in source,
    "click speaks the exact reply associated with that message":
        "speechReplyTexts_.constFind(replyId)" in source and "speakAssistantReply(reply.value(), true)" in source,
    "manual playback bypasses automatic speech preference":
        "if (!manualRequest && !speechEnabled_)" in source,
    "manual playback interrupts current audio and queued speech":
        "speechQueue_.clear();" in source and "stopProcess(speechPlaybackProcess_);" in source
        and "stopProcess(piperProcess_);" in source,
    "manual playback validates the existing Piper executable and ONNX voice":
        "piperExecutable_ = findPiperExecutable();" in source
        and "piperVoicePath_ = findPiperVoiceModel();" in source,
    "automatic speech is disabled while manual read-aloud remains available":
        "// Replies are silent by default; playback remains available through the per-reply control." in source
        and "speakAssistantReply(answer);" not in source
        and "speakAssistantReply(reply.value(), true)" in source
        and "if (!manualRequest && !speechEnabled_)" in source,
    "manual request parameter defaults to automatic mode":
        "void speakAssistantReply(const QString &answer, bool manualRequest = false);" in header,
    "read-aloud reply lookup is cleared with the transcript":
        "speechReplyTexts_.clear();" in source and "speechReplyOrder_.clear();" in source,
    "Plasma D-Bus adaptor exposes the same read-aloud action":
        "bool SpeakReply(const QString &replyId);" in dbus_h
        and "assistant->speakReplyFromPlasmoid(replyId)" in dbus_cpp,
    "Plasma bridge forwards read-aloud clicks to D-Bus":
        "Q_INVOKABLE void readAloud(const QString &replyId);" in bridge_h
        and 'methodCall(QStringLiteral("SpeakReply"))' in bridge_cpp,
    "Plasma transcript activates the speaker link":
        "onLinkActivated: function(link)" in qml and "bridge.readAloud(link.substring(prefix.length))" in qml,
    "Plasma speaker link uses a hand cursor on hover":
        "transcriptArea.hoveredLink.startsWith(\"lamer-speak://\")" in qml
        and "Qt.PointingHandCursor" in qml,
}

for label, passed in checks.items():
    print(("PASS: " if passed else "FAIL: ") + label)
if not all(checks.values()):
    raise SystemExit(1)
print("All Read Aloud regression checks passed.")
