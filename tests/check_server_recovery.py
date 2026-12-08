#!/usr/bin/env python3
"""Static regression checks for crash-surviving llama-server recovery."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
header = (ROOT / "src/assistantpopup.h").read_text(encoding="utf-8")

checks = {
    "server identity is persisted after the child process starts":
        "&QProcess::started, this, &AssistantPopup::persistServerIdentity" in source
        and 'QStringLiteral("server/lastPid")' in source
        and 'QStringLiteral("server/lastPort")' in source
        and 'QStringLiteral("server/lastModel")' in source,
    "identity includes boot ID and process start time to guard PID reuse":
        "/proc/sys/kernel/random/boot_id" in source and "/proc/%1/stat" in source
        and "lastStartTicks" in source,
    "recovery validates command, model, port and localhost binding":
        "isExpectedLlamaServerProcess" in source
        and 'QByteArrayLiteral("--model")' in source
        and 'QByteArrayLiteral("--port")' in source
        and 'QByteArrayLiteral("--host")' in source,
    "startup discovers a unique orphaned local llama-server when no record exists":
        'QDir(QStringLiteral("/proc"))' in source
        and 'QFileInfo(executable).fileName() != QStringLiteral("llama-server")' in source
        and "matches.size() == 1" in source and "matches.size() > 1" in source,
    "ambiguous server discovery prevents launching another memory-heavy copy":
        "ambiguousServerDetected_ = true" in source
        and "No additional model server was started" in source,
    "recovery probes the existing local health endpoint":
        "beginRecoveredServerCheck()" in source and 'apiBaseUrl_ + QStringLiteral("/health")' in source,
    "recovered model skips the new-model startup greeting":
        "if (!wasRecovered)" in source and "requestStartupGreeting();" in source,
    "recovered server is monitored for exit and reports health timeout":
        "recoveredServerPollTimer_" in header and "recoveredServerTimeout_" in header
        and "health check did not respond" in source,
    "model is reconnected without launching a duplicate process":
        "if (serverRecovered_)" in source and "beginRecoveredServerCheck();" in source,
    "recovered server can be unloaded without owning its QProcess":
        "::kill(static_cast<pid_t>(recoveredServerPid_), SIGTERM)" in source
        and "::kill(pid, SIGKILL)" in source and "recoveredServerProcessMatches()" in source,
    "Plasma telemetry reports the recovered server process RSS":
        "serverRecovered_\n        ? recoveredServerPid_" in source,
    "recovered model locks model and context selection":
        "!serverRecovered_ && serverProcess_.state() == QProcess::NotRunning" in source
        and "if (!supported.contains(size) || modelReady_ || serverRecovered_" in source,
    "Plasma offers reconnect status and graceful unload for recovered servers":
        'QStringLiteral("Reconnect model")' in source
        and "if ((!modelReady_ && !serverRecovered_)" in source,
}

for label, passed in checks.items():
    print(("PASS: " if passed else "FAIL: ") + label)
if not all(checks.values()):
    raise SystemExit(1)
print("All llama-server recovery static regression checks passed.")
