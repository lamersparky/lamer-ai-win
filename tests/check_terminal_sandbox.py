#!/usr/bin/env python3
"""Regression checks for the approval-gated, current-user Bash runner."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def read(path: str) -> str:
    return (ROOT / path).read_text(encoding="utf-8")

def check(label: str, condition: bool) -> None:
    if not condition:
        raise AssertionError(label)
    print(f"PASS {label}")

manager_h = read("src/plugins/aitoolsmanager.h")
manager = read("src/plugins/aitoolsmanager.cpp")
app_h = read("src/assistantpopup.h")
app = read("src/assistantpopup.cpp")
qml = read("src/plasmoid/main.qml")
readme = read("README.md")

check("terminal function tool remains registered and selectable",
      'QStringLiteral("run_terminal_command")' in manager
      and "kTerminalTool" in manager and "availableToolIds()" in manager)
check("commands accept complete Bash scripts without an allowlist",
      'QStringLiteral("maxLength"), 12000' in manager
      and "There is no command allowlist" in manager
      and "multi-line Bash script" in manager)
check("working directories may resolve anywhere the current user can access",
      "terminalWorkingDirectory" in manager_h
      and "canonicalCandidate" in manager
      and "pathIsInside(root, canonicalCandidate)" not in manager)
check("runner launches Bash directly as the desktop user's account",
      "terminalShellExecutable" in manager_h
      and "terminalShellArguments" in manager_h
      and 'findExecutable(QStringLiteral("bash"))' in manager
      and 'QStringLiteral("--noprofile")' in manager
      and 'QStringLiteral("--norc")' in manager
      and "terminalProcess_.start(aiTools_.terminalShellExecutable(), shellArguments)" in app
      and "terminalProcess_.setWorkingDirectory(result.path)" in app)
check("Bubblewrap and namespace isolation have been removed",
      all(token not in manager + app for token in (
          "Bubblewrap", "bwrap", "terminalSandboxExecutable", "terminalSandboxArguments",
          "--unshare-user", "--unshare-pid", "--ro-bind", "--clearenv")))
check("command preview still requires a user approval result",
      "needsApproval = true" in manager
      and "User approval is required" in manager)
check("desktop still shows the exact command and working directory before approval",
      "COMMAND PREVIEW" in app
      and "commandPreview->setPlainText(result.content)" in app
      and "Working directory: %1" in app)
terminal_review_start = app.index('if (result.needsApproval && toolId == QStringLiteral("run_terminal_command"))')
terminal_review_end = app.index('} else if (result.needsApproval)', terminal_review_start)
terminal_review = app[terminal_review_start:terminal_review_end]
check("approval still requires a continuous three-second hold and release",
      "QElapsedTimer approvalHoldElapsed" in terminal_review
      and "QPushButton::pressed" in terminal_review
      and "QPushButton::released" in terminal_review
      and "approvalHoldElapsed.elapsed() >= 3000" in terminal_review
      and "NOT APPROVED · HOLD FOR THE FULL 3 SECONDS" in terminal_review
      and "connect(runButton, &QPushButton::clicked" not in terminal_review)
check("visible hold progress indicator remains in place",
      "HOLD RUN FOR 3 SECONDS TO APPROVE" in terminal_review
      and "approvalProgress->setValue(qMin(3000, elapsed))" in terminal_review
      and "3 SECONDS COMPLETE · RELEASE TO RUN" in terminal_review)
check("live output, timeout, output cap, stop and closed stdin remain",
      "QProcess terminalProcess_" in app_h
      and "readyReadStandardOutput" in app
      and "10 * 60 * 1000" in app
      and "maximumCapturedBytes = 96 * 1024" in app
      and 'QStringLiteral("Stop")' in app
      and "terminalProcess_.closeWriteChannel()" in app)
check("Gemma is instructed not to repeat visible terminal output in chat",
      "The user can see terminal output live" in manager
      and "Do not copy, quote, or summarize the raw terminal transcript in chat" in manager
      and "explain or interpret findings only when useful or requested" in manager)
check("widget tool remains available",
      'text: "Run Terminal Command"' in qml
      and 'bridge.setToolEnabled("run_terminal_command", checked)' in qml)
check("README documents unrestricted current-user execution and approval",
      "current desktop user" in readme
      and "not a sandbox" in readme
      and "continuous three-second press-and-hold" in readme)

print("All terminal runner regression checks passed.")
