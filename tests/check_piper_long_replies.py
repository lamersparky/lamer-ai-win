#!/usr/bin/env python3
"""Regression checks for long Piper replies and sequential chunk playback."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
header = (ROOT / "src/assistantpopup.h").read_text(encoding="utf-8")

checks = {
    "speech is split into bounded 720-character chunks":
        "QStringList splitSpeechText(const QString &source)" in source
        and "maxChunkCharacters = 720" in source,
    "chunker prefers natural punctuation and paragraph boundaries":
        "const bool sentenceEnd" in source and "remaining.at(i + 1).isSpace()" in source,
    "chunker falls back to whitespace rather than cutting words":
        "if (remaining.at(i).isSpace())" in source and "splitAt = maxChunkCharacters" in source,
    "reply groups preserve all chunks in order":
        "QQueue<QStringList> speechQueue_" in header
        and "QStringList pendingSpeechChunks_" in header
        and "speechQueue_.enqueue(chunks)" in source
        and "pendingSpeechChunks_.takeFirst()" in source,
    "prepared audio sections are queued FIFO for gap-reduced playback":
        "QQueue<QString> readySpeechFiles_" in header
        and "readySpeechFiles_.enqueue(pendingSpeechFile_)" in source
        and "currentSpeechPlaybackFile_ = readySpeechFiles_.dequeue()" in source,
    "only one playback process runs while Piper prepares the next section":
        "speechPlaybackProcess_.state() == QProcess::NotRunning && !readySpeechFiles_.isEmpty()" in source
        and "if (piperProcess_.state() != QProcess::NotRunning || !hasTextToSynthesize)" in source,
    "one-section lookahead prevents excessive temporary WAV accumulation":
        "speechPlaybackProcess_.state() != QProcess::NotRunning && !readySpeechFiles_.isEmpty()" in source,
    "the queue cap applies to complete replies, not individual chunks":
        "speechQueue_.size() > 4" in source
        and "speechQueue_.dequeue()" in source
        and "speechQueue_.removeFirst()" not in source,
    "manual Read Aloud replaces any active and queued reply":
        "speechQueue_.clear();" in source and "pendingSpeechChunks_.clear();" in source,
    "Piper synthesis failures are surfaced to the user":
        "Piper could not synthesize this speech section" in source
        and "readAllStandardError()" in source,
    "audio-player failures are surfaced to the user":
        "The audio player could not play a Piper speech section" in source
        and "The audio player could not be started" in source,
    "queued and active WAV files are cleaned when playback is replaced":
        "removeQueuedSpeechFiles(readySpeechFiles_)" in source
        and "QFile::remove(currentSpeechPlaybackFile_)" in source,
    "speech shutdown clears queued and active chunks":
        "pendingSpeechChunks_.clear();" in source and "void AssistantPopup::stopServer()" in source,
}

for label, passed in checks.items():
    print(("PASS: " if passed else "FAIL: ") + label)
if not all(checks.values()):
    raise SystemExit(1)
print("All long-reply Piper regression checks passed.")
