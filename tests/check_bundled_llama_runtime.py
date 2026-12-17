#!/usr/bin/env python3
"""Verify the Windows portable package builds and discovers bundled llama-server."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WORKFLOW = (ROOT / ".github/workflows/windows-build.yml").read_text(encoding="utf-8")
SOURCE = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
README = (ROOT / "README.md").read_text(encoding="utf-8")

required_workflow = (
    "repository: ggml-org/llama.cpp",
    "ref: 7b923e60af99239b876f33c192b736623ab573cf",
    "path: third_party/llama.cpp",
    "-DLLAMA_BUILD_SERVER=ON",
    "-DLLAMA_BUILD_TOOLS=ON",
    "-DLLAMA_BUILD_IS_DEV=OFF",
    "-DBUILD_SHARED_LIBS=OFF",
    "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded",
    "-DGGML_NATIVE=OFF",
    "-DGGML_OPENMP=OFF",
    "--target llama-server",
    'Join-Path $PWD "package/runtime"',
    'Join-Path $runtime "llama-server.exe"',
    "third-party-licenses/llama.cpp",
    "--version",
)
for item in required_workflow:
    if item not in WORKFLOW:
        raise AssertionError(f"Windows workflow is missing bundled-runtime requirement: {item}")

required_source = (
    'QDir(appDir).filePath(QStringLiteral("runtime/llama-server.exe"))',
    'QStandardPaths::findExecutable(QStringLiteral("llama-server.exe"))',
    'qEnvironmentVariable("LAMER_AI_SERVER")',
    "The portable package is missing runtime/llama-server.exe",
)
for item in required_source:
    if item not in SOURCE:
        raise AssertionError(f"Windows app cannot resolve bundled llama-server: {item}")

if "llama-server.exe" not in README or "GGUF model files are not bundled" not in README:
    raise AssertionError("Windows README must distinguish bundled runtime from user-supplied models.")

print("Bundled Windows llama-server integration checks passed.")
