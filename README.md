# LAMER-AI 0.0 — Windows Fork

**Independent native Windows branch.** This fork is based on the supplied LAMER-AI 0.12 archive.
The original Linux project remains represented by `CMakeLists.linux.txt` and its original source/resources.

## Current engineering status

This archive establishes the Windows fork boundary, Windows-specific CMake configuration,
a Qt Local IPC server with a versioned JSON-lines protocol, a Windows platform utility layer,
and a compact Qt Quick companion shell.

**This remains an engineering build, not a release-ready Windows application.** The broader
Windows port still has outstanding work in process recovery, telemetry, PowerShell tool
execution, and full companion-shell synchronization.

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

## Bundled speech runtime

The portable package includes the maintained **Piper 1.9.2** Windows CLI as a separate
process at `runtime/piper/piper_exe.exe`, together with its runtime DLLs and adjacent
`espeak-ng-data`. Windows audio is played through Qt Multimedia, so a separate audio player
or Piper installation is not required and no PATH configuration is needed.

The default voice is **LibriTTS high**:

- `voices/en_US-libritts-high.onnx`
- `voices/en_US-libritts-high.onnx.json`
- `voices/MODEL_CARD` and `voices/VOICE-LICENSES.txt`

The model is sourced from `rhasspy/piper-voices` v1.0.0. Its model card identifies
LibriTTS train-clean-360 as the training dataset and lists CC BY 4.0 for that dataset.
The repository metadata identifies the model files as MIT-licensed. The model card and
attribution note ship in the portable folder.

The Piper engine is GPL-3.0. It remains a separate executable process. The package includes
its `COPYING` file, the exact Piper v1.9.2 source archive, and source snapshots for the
eSpeak NG and open_jtalk build dependencies under `third-party-licenses/`. ONNX Runtime
notices are included from the pinned Microsoft NuGet package.

Additional local Piper voices can still be selected through Voice…. Developers may override
the bundled defaults with `PIPER_EXECUTABLE` and `PIPER_VOICE`, but neither variable is
required for the default portable installation.

## Build direction

- Build target: Windows 10 x64, MSVC 2022, Qt 6.7+.
- CI target: GitHub Actions `windows-2022`.
- Inference runtime: pinned llama.cpp v1.2.0, CPU-only portable build.
- Speech runtime: pinned Piper 1.9.2, Windows x64 CLI, bundled DLLs and eSpeak data.
- Audio playback: Qt Multimedia, with no external player process.
- Deployment: portable directory with Qt/QML dependencies, `runtime/llama-server.exe`,
  `runtime/piper/`, and `voices/`.
- External runtime asset: a user-selected GGUF model. Piper and its default voice are bundled.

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
6. Port telemetry and test Windows path/reparse-point protections.
7. Build on Windows CI, deploy Qt/QML dependencies, and test on a clean Windows 10 VM.

## Binary mark

LAMER-AI Windows fork 0.0 — portable Piper runtime integration.

Katrina — Apostle #7, Security & Auditing  
`01101011 01100001 01110100 01110010 01101001 01101110 01100001`
