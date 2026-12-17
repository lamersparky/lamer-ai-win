# LAMER-AI 0.0 — Windows Fork

**Independent native Windows branch.** This fork is based on the supplied LAMER-AI 0.12 archive.
The original Linux project remains represented by `CMakeLists.linux.txt` and its original source/resources.

## Current engineering status

This archive establishes the Windows fork boundary, Windows-specific CMake configuration,
a Qt Local IPC server with a versioned JSON-lines protocol, a Windows platform utility layer,
and a compact Qt Quick companion shell.

**This is an engineering foundation, not a release-ready Windows application.**
The existing desktop application still contains Linux-specific process recovery, telemetry,
audio playback, and Bash integration. The new IPC server and companion shell are not yet
wired into the full `AssistantPopup` state contract. The full PowerShell tool runner,
Windows Piper playback, process identity/recovery, and acceptance tests remain outstanding.

## Bundled inference runtime

The portable Windows x64 package includes its own `runtime/llama-server.exe`, built from
**ggml-org/llama.cpp v1.2.0** for the CPU backend. The server is built with static llama/ggml
libraries and the static MSVC runtime, so users do not need to install llama.cpp or place
`llama-server.exe` on PATH.

LAMER-AI launches the bundled server automatically. Developers can override it by setting
`LAMER_AI_SERVER` to another `llama-server.exe` path.

**GGUF model files are not bundled.** Select an existing local GGUF model or browse to its
location. Models are never downloaded or packaged automatically. Upstream and vendor license
notices for the bundled runtime are included under `third-party-licenses/llama.cpp/`.

## Build direction

- Build target: Windows 10 x64, MSVC 2022, Qt 6.7+.
- CI target: GitHub Actions `windows-2022`.
- Inference runtime: pinned llama.cpp v1.2.0, CPU-only portable build.
- Deployment: portable directory using `windeployqt`, QML module deployment, and bundled
  `runtime/llama-server.exe`.
- External runtime assets: user-selected GGUF model, `piper.exe`, and ONNX voice.
- Models and voices are never downloaded or bundled automatically.

## Important files

- `CMakeLists.txt`: Windows fork configuration.
- `CMakeLists.linux.txt`: original Linux build configuration retained separately.
- `windows/platform/`: Windows path, process, and telemetry primitives.
- `windows/ipc/`: versioned `QLocalServer` IPC foundation.
- `windows/companion/`: Qt Quick companion visual shell.
- `tests/`: inherited and Windows-specific regression checks.

## Next required engineering stages

1. Complete compile-time separation of Linux APIs in `AssistantPopup`.
2. Replace Bash execution with PowerShell while retaining approval and project-root controls.
3. Integrate the IPC protocol with the full desktop snapshot/transcript/action contract.
4. Implement the full companion interface and bidirectional synchronization.
5. Implement Windows llama-server process discovery, identity validation, and recovery.
6. Port Piper playback to Qt Multimedia and Windows Piper paths.
7. Port telemetry and test Windows path/reparse-point protections.
8. Add Windows-native regression and clean-VM acceptance suites.
9. Build on Windows CI, deploy Qt/QML dependencies, and test on a clean Windows 10 VM.

## Binary mark

LAMER-AI Windows fork 0.0 — source branch established.

Katrina — Apostle #7, Security & Auditing  
`01101011 01100001 01110100 01110010 01101001 01101110 01100001`
