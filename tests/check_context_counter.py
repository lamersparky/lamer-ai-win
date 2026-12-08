#!/usr/bin/env python3
"""Dependency-free static regression checks for the Lamer AI context counter."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def read(relative: str) -> str:
    return (ROOT / relative).read_text(encoding="utf-8")

popup_h = read("src/assistantpopup.h")
popup_cpp = read("src/assistantpopup.cpp")
dbus_h = read("src/assistantdbus.h")
dbus_cpp = read("src/assistantdbus.cpp")
bridge_h = read("src/plasmoid/lamerbridge.h")
bridge_cpp = read("src/plasmoid/lamerbridge.cpp")
qml = read("src/plasmoid/main.qml")
readme = read("README.md")

checks = {
    "shared counter builder": "makeContextCountRequest" in popup_h and "makeContextCountRequest" in popup_cpp,
    "system prompt included": "lamerChatSystemPrompt()" in popup_cpp,
    "draft is included": "QString countDraft = draft.trimmed()" in popup_cpp,
    "attachment wrapper matches sent prompt": "BEGIN ATTACHED FILE: %1" in popup_cpp and "END ATTACHED FILE" in popup_cpp,
    "history trimming is mirrored": "retainedConversation.erase(retainedConversation.begin()" in popup_cpp and "kMaximumRetainedConversationChars" in popup_cpp and "tool_calls" in popup_cpp,
    "desktop has its own request channel": 'QStringLiteral("desktop")' in popup_cpp,
    "widget has its own request channel": 'popup.contextRequestSequence, "widget"' in qml,
    "per-client request tracking": "QHash<QString, QPointer<QNetworkReply>> activeTokenCountReplies_" in popup_h,
    "D-Bus carries the client identity": "const QString &clientId" in dbus_h and "draft << requestId << clientId" in bridge_cpp,
    "widget retries after service connection": "function onConnectedChanged()" in qml and "popup.scheduleContextCount()" in qml,
    "exact counter remains enabled during chat inference": "!activeChatReply_.isNull()" not in popup_cpp[popup_cpp.index("void AssistantPopup::requestContextTokenCount"):popup_cpp.index("QJsonObject AssistantPopup::makeChatRequest")],
    "README documents the complete counter": "same conversation-history trimming" in readme and "independent cancellation" in readme,
}

failed = [name for name, passed in checks.items() if not passed]
for name, passed in checks.items():
    print(("PASS" if passed else "FAIL") + "  " + name)
if failed:
    raise SystemExit(f"{len(failed)} context-counter regression check(s) failed")
print(f"All {len(checks)} context-counter regression checks passed.")
