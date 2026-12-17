#!/usr/bin/env python3
"""Guard the Windows portable Piper runtime, Qt playback, and package contract."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "src/assistantpopup.cpp").read_text(encoding="utf-8")
HEADER = (ROOT / "src/assistantpopup.h").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/windows-build.yml").read_text(encoding="utf-8")
PIPER_PATCH = (ROOT / "patches/piper-windows-static-crt.patch").read_text(encoding="utf-8")
README = (ROOT / "README.md").read_text(encoding="utf-8")
CMAKE = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")

checks = {
    "Piper executable is resolved relative to the application":
        'runtime/piper/piper_exe.exe' in SOURCE,
    "Windows voice discovery selects the bundled LibriTTS model":
        'en_US-libritts-high.onnx' in SOURCE and 'QStringLiteral("voices")' in SOURCE,
    "Windows speech uses Qt Multimedia rather than an external audio player":
        'speechMediaPlayer_.setAudioOutput(&speechAudioOutput_)' in SOURCE
        and 'QMediaPlayer::EndOfMedia' in SOURCE
        and 'speechMediaPlayer_.setSource(QUrl::fromLocalFile(currentSpeechPlaybackFile_))' in SOURCE,
    "Windows playback releases WAV handles before deleting temporary files":
        'speechMediaPlayer_.setSource(QUrl())' in SOURCE
        and 'QFile::remove(currentSpeechPlaybackFile_)' in SOURCE,
    "Windows speech backend members and helper declarations exist":
        'QMediaPlayer speechMediaPlayer_' in HEADER
        and 'QAudioOutput speechAudioOutput_' in HEADER
        and 'bool speechPlaybackRunning() const;' in HEADER,
    "CI checks out the exact Piper 1.9.2 commit":
        'OHF-Voice/piper1-gpl' in WORKFLOW
        and 'd38c23a6bfcd8f35341a01f44136883a622402bd' in WORKFLOW,
    "CI builds the actual Piper CLI target":
        '--target piper_exe' in WORKFLOW and 'piper_exe.exe' in WORKFLOW,
    "CI applies the tracked static-runtime patch before configuring Piper":
        'git -C third_party/piper apply --check $staticCrtPatch' in WORKFLOW
        and 'git -C third_party/piper apply $staticCrtPatch' in WORKFLOW,
    "Both separately configured Piper dependencies use the static MSVC runtime":
        PIPER_PATCH.count('-DCMAKE_POLICY_DEFAULT_CMP0091:STRING=NEW') == 2
        and PIPER_PATCH.count('-DCMAKE_MSVC_RUNTIME_LIBRARY:STRING=MultiThreaded') == 2,
    "CI defines the llama license directory before staging upstream notices":
        '$llamaLicenseRoot = Join-Path $thirdParty "llama.cpp"' in WORKFLOW
        and 'New-Item -ItemType Directory -Force -Path $llamaLicenseRoot' in WORKFLOW,
    "CI verifies the bundled voice SHA256":
        '9127a559e11603f10b366d1a20ac7426826081dbc521de4c2420c57728d73f0f' in WORKFLOW,
    "CI smoke-tests Piper synthesis after staging the portable package":
        'Portable Piper speech synthesis is working.' in WORKFLOW and 'piper-smoke.wav' in WORKFLOW,
    "CI includes the Piper source archive and GPL license":
        'piper1-gpl-v1.9.2-source.zip' in WORKFLOW
        and 'third-party-licenses/piper1-gpl/COPYING' in WORKFLOW,
    "Portable corresponding-source bundle includes the applied Windows build patch":
        'Copy-Item "patches/piper-windows-static-crt.patch"' in WORKFLOW
        and 'piper-windows-static-crt.patch")) { throw' in WORKFLOW,
    "README documents the portable runtime and voice licenses":
        'runtime/piper/piper_exe.exe' in README
        and 'en_US-libritts-high.onnx' in README
        and 'CC BY 4.0' in README
        and 'GPL-3.0' in README,
    "CMake installs the README that actually exists in the repository":
        'install(FILES LICENSE README.md DESTINATION .)' in CMAKE,
}

for label, passed in checks.items():
    print(("PASS: " if passed else "FAIL: ") + label)
if not all(checks.values()):
    raise SystemExit(1)
print("All Windows portable Piper regression checks passed.")
