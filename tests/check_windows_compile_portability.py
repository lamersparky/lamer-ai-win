#!/usr/bin/env python3
"""Guard the first Windows CI portability fixes against POSIX leakage."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
PLATFORM = (ROOT / "windows/platform/windowsplatform.cpp").read_text(encoding="utf-8")


def windows_active_lines(source: str) -> list[tuple[int, str]]:
    """Evaluate only Q_OS_WIN conditionals, preserving other source lines."""
    active = True
    stack: list[tuple[bool, bool]] = []  # (parent active, condition)
    result: list[tuple[int, str]] = []
    for number, line in enumerate(source.splitlines(), 1):
        directive = line.strip()
        if directive == "#ifdef Q_OS_WIN":
            condition = True
            stack.append((active, condition))
            active = active and condition
            continue
        if directive == "#ifndef Q_OS_WIN":
            condition = False
            stack.append((active, condition))
            active = active and condition
            continue
        if directive == "#else" and stack:
            parent, condition = stack[-1]
            active = parent and not condition
            continue
        if directive == "#endif" and stack:
            parent, _condition = stack.pop()
            active = parent
            continue
        if active:
            result.append((number, line))
    if stack:
        raise AssertionError("Unclosed Q_OS_WIN preprocessor conditional")
    return result


active = windows_active_lines(SOURCE)
joined = "\n".join(line for _number, line in active)
for forbidden in ("#include <signal.h>", "#include <unistd.h>", "::kill(", "pid_t", "usleep("):
    offenders = [(number, line.strip()) for number, line in active if forbidden in line]
    if offenders:
        raise AssertionError(f"Windows build still sees {forbidden}: {offenders}")

expected = 'QVariant::fromValue<quint32>(static_cast<quint32>(memory.dwMemoryLoad))'
if expected not in PLATFORM:
    raise AssertionError("Windows memoryLoadPercent must use an explicit quint32 QVariant")

if "return false;" not in SOURCE[SOURCE.index("bool AssistantPopup::recoveredServerProcessMatches() const"):SOURCE.index("void AssistantPopup::recoverExistingServer()")]:
    raise AssertionError("Windows recovered-process matching must remain disabled until native validation exists")

print("Windows compile-portability checks passed.")
