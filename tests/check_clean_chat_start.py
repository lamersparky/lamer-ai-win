#!/usr/bin/env python3
"""Regression checks ensuring the shared chat transcript contains no canned welcome filler."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
qml = (ROOT / "src/plasmoid/main.qml").read_text(encoding="utf-8")


def function_body(signature: str, next_signature: str) -> str:
    start = source.index(signature)
    end = source.index(next_signature, start)
    return source[start:end]

constructor = function_body("AssistantPopup::AssistantPopup(", "AssistantPopup::~AssistantPopup()")
health_check = function_body("void AssistantPopup::checkServerHealth()", "void AssistantPopup::requestStartupGreeting()")
startup_greeting = function_body("void AssistantPopup::requestStartupGreeting()", "void AssistantPopup::unloadModel()")
clear_conversation = function_body("void AssistantPopup::clearConversation()", "void AssistantPopup::appendMessage(")

checks = {
    "startup does not inject branded welcome copy": "Welcome to your local studio" not in source
        and "appendMessage(" not in constructor,
    "model load requests a genuine model-generated greeting": "requestStartupGreeting();" in health_check
        and "requestChatCompletion();" in startup_greeting
        and 'QStringLiteral("role"), QStringLiteral("user")' in startup_greeting
        and "appendMessage(" not in startup_greeting,
    "startup greeting is not a hard-coded assistant transcript line": 'appendMessage(QStringLiteral("GEMMA")' not in startup_greeting,
    "clearing the chat leaves a clean empty transcript": "chatView_->clear();" in clear_conversation
        and "appendMessage(" not in clear_conversation,
    "real user messages remain in the conversation": 'appendMessage(QStringLiteral("YOU"), visibleMessage, true)' in source,
    "actual Gemma replies remain in the conversation": 'appendMessage(QStringLiteral("GEMMA"), answer, false)' in source,
    "Plasma widget still displays the shared live transcript": "bridge.transcriptHtml" in qml
        and "replaceTranscript(bridge.transcriptHtml)" in qml,
    "model readiness remains visible outside the transcript": 'QStringLiteral("Gemma loaded · ready for questions")' in health_check
        and 'QStringLiteral("Recovered existing Gemma model' in health_check,
    "greeting activity is reported while Gemma generates": 'setStatus(QStringLiteral("Gemma is greeting you…")' in startup_greeting,
}

for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL {label}")
    print(f"PASS {label}")
print("All clean-chat-start regression checks passed.")
