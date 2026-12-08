#!/usr/bin/env python3
"""Regression checks for script/program file delivery instructions."""
from pathlib import Path

source = (Path(__file__).resolve().parents[1] / "src/plugins/aitoolsmanager.cpp").read_text(encoding="utf-8")
checks = {
    "script and program requests must create the actual source file":
        "use save_text_to_file to create the actual requested file" in source,
    "build orders are treated as user instructions, not files to save":
        "Treat a build order or task specification provided by the user as instructions to carry out" in source,
    "task Markdown is forbidden unless explicitly requested":
        "Do not create a *_task.md, plan, or other Markdown file unless the user explicitly asks" in source,
    "build-order-only requests stay in chat":
        "If the user asks only for a build order or prompt for another model, provide the requested instructions in chat" in source,
    "delivery instructions use user-neutral wording":
        "When the user asks you to create a script" in source and "Use the filename and extension the user requests" in source,
    "a single-file request must not grow into an unnecessary project":
        "For a single-file request, create only that source file" in source,
    "successful saves must not be followed by duplicate source code":
        "After save_text_to_file returns SUCCESS, do not repeat any saved source code in chat" in source,
    "distinct files in a requested multi-file project can be saved separately":
        "save those files one at a time" in source,
    "failed or declined saves must be reported honestly":
        "If saving fails or is declined, explain that no file was created or updated" in source,
    "the model must not claim unperformed compilation or tests":
        "Never claim code was compiled, executed, or tested unless a supplied tool actually performed" in source,
    "the save tool schema distinguishes source code from build-order text":
        "actual source code, not the build-order text" in source,
    "the save tool description prohibits echoing saved contents":
        "After success, do not repeat the saved contents in chat" in source,
}
for label, passed in checks.items():
    if not passed:
        raise SystemExit(f"FAIL: {label}")
    print(f"PASS: {label}")
print("All script/program delivery regression checks passed.")
