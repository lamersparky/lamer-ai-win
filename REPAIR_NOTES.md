# Lamer AI 0.11 urgent repair

This source update addresses the four requested interface and installation changes.

## Changes

- Replaced all three existing-directory pickers (AI Tools source root, KJV chunk destination, and Will Storyteller folder) with an explicitly non-native `QFileDialog`. The selected path is checked to be an existing directory before it is returned. This avoids the KDE/Wayland native/portal picker path implicated by the reported post-selection crash; the crash itself could not be reproduced in this build environment.
- Removed the reusable prompt-module selector from Chat. Reusable prompt modules remain available with the KJV Scanner and Will Storyteller workflows in Plugins.
- Condensed the Plugins workspace with tighter spacing, shorter workflow labels, compact form spacing, and side-by-side Save Text to File / Source Code Reader settings cards.
- Removed creation of `~/Desktop/Lamer AI.desktop` from the installer. The normal application-menu entry under `~/.local/share/applications` and the Plasma widget installation are retained. The uninstaller no longer deletes a Desktop shortcut that may have been created or customized by the user.

## Verification

- `tests/check_ai_tools.py`: passed.
- `tests/check_context_counter.py`: passed (12 checks).
- `bash -n install.sh`: passed.
- `bash -n uninstall.sh`: passed.
- Archive integrity: checked after packaging.
- A native Qt build and interactive KDE/Wayland test were not possible in this environment because the Qt 6 Widgets development package (`Qt6Widgets` pkg-config module) is unavailable.

The directory-picker change is a defensive mitigation based on the code path and reported behavior, not a claim that the crash was reproduced here.


## Unread Gemma reply indicator

- The compact Plasma brain icon switches from the normal blue icon to a red brain when a completed Gemma chat reply arrives while the widget is closed. The tooltip and accessible label announce that a new reply is waiting.
- Opening the widget acknowledges the message immediately through the shared D-Bus service and returns the icon to blue. A reply that completes while the widget is already open does not create an unread indicator because it is visible as it arrives.
- Unread state is persisted through `QSettings`, so it remains red across an application restart until the widget is opened. Intermediate tool requests and plugin progress do not independently trigger the indicator; the final Gemma chat response does.
- `tests/check_unread_indicator.py` contains dependency-free static regression checks for the unread state, D-Bus path, QML icon state, and packaged SVG.
- This feature is source-checked but still requires a live Plasma 6 runtime test. A native Qt build could not be performed in the current environment because Qt 6 development packages are unavailable.

## Compact widget tools button

- Replaced the oversized `+` ToolButton treatment with a fixed 30×30 px circular control.
- The plus glyph is now a separately centered text element, while the button itself has no text-field label or expandable layout behavior.
- Fixed minimum, preferred, and maximum dimensions prevent the control from stretching beside the multiline prompt field.
- Preserved the existing tool menu, tooltip, enabled state, and accessible name.
- Added `tests/check_widget_tool_button.py` for dependency-free static regression checks.

## Clean conversation startup patch

- Removed the canned “Welcome to your local studio” message from startup. The
  Plasma widget and desktop chat now begin with an empty transcript.
- Removed the synthetic “I'm ready” chat bubble after model load. Readiness is
  still reported by the model status indicator.
- Clearing the conversation now leaves the transcript empty instead of adding
  another LAMER AI placeholder bubble.
- Actual user messages and Gemma-generated replies remain in the shared chat.
- Added `tests/check_clean_chat_start.py` to guard the clean transcript behavior.


## Widget clean-conversation follow-up

- Removed the Plasma widget's own illustrated title/welcome band from
  `src/plasmoid/main.qml`. It was separate from the desktop transcript, which
  is why the earlier clean-chat patch did not remove it from the widget.
- The widget now begins with live connection/model status and controls; its
  conversation viewport displays only the shared transcript (real user and
  Gemma messages), with no branded welcome card or slogan.
- Added a widget-specific regression test and installer guard so this static
  welcome content cannot silently return in a future package.

## KDE/Wayland file-dialog crash hardening

- Disabled platform-native dialog helpers before `QApplication` construction with `Qt::AA_DontUseNativeDialogs`. This also keeps message boxes on the Qt Widgets implementation rather than the KDE platform-theme dialog helper.
- Replaced every file and directory selector with one shared non-native `QFileDialog` helper. The helper uses asynchronous `QDialog::open()` rather than `exec()`, validates accepted paths, and schedules the dialog for deletion after either acceptance or cancellation.
- Covered GGUF model selection, Piper voice selection, Chat attachments, KJV input/output, KJV chunk destination, Will folder/output, and AI Tools source/output paths.
- Added `tests/check_safe_file_dialogs.py` and expanded `tests/check_ai_tools.py` to guard the global workaround and asynchronous selector implementation.
- All Python regression tests and installer/uninstaller shell syntax checks pass. A native Qt build was not possible in this environment because the Qt 6 development package (`Qt6Config.cmake`) is unavailable. The original GUI crash was not reproduced here, so this is a defensive application-side fix rather than a claim of a reproduced crash trace.


## Observatory titlebar and model-generated startup greeting

- Restored `lamer-observatory.jpg` as the Plasma widget's titlebar artwork, with the title “A little space to think bigger” overlaid on a dark gradient for legibility. The image remains presentation-only and is not inserted into the conversation transcript.
- After the local model health endpoint confirms readiness, LAMER-AI submits a short internal greeting instruction to the selected model. The user sees only Gemma's generated response; no canned assistant bubble or synthetic visible user message is inserted.
- The widget reports “Gemma is greeting you…” while that real model response is being generated.
- Updated source regression checks and installer validation to require the Observatory titlebar instead of forbidding the earlier slogan/artwork.


## Resume Builder and llama-server crash recovery

- Added a Resume Builder plugin to the desktop Plugins workspace. Its form gathers contact details, target role/company, work history, education/training, skills, certifications/licenses, projects, volunteer/leadership experience, awards/languages, job description, and output preferences.
- Resume generation uses the shared local `/v1/chat/completions` endpoint with a standalone system/user request. It does not include the chat transcript. The resume prompt explicitly forbids invented employers, dates, qualifications, credentials, achievements, and numerical metrics. Generated text stays editable and is saved only on user action through the non-native asynchronous file dialog and `QSaveFile`.
- LAMER-AI now persists the launched server PID, port, model, executable, Linux boot ID, and process start ticks. On startup it validates the prior process identity and checks `/health` before reusing it. A fallback `/proc` scan adopts only one unambiguous local `llama-server`; it refuses to guess when multiple candidates exist.
- Recovered-server state is monitored for process exit, can be retried after a health timeout, and supports graceful/forced unload without a `QProcess` parent handle. PID reuse is guarded by boot ID and process start-time checks before signaling a recovered process.
- Added `tests/check_resume_builder.py` and `tests/check_server_recovery.py`. Existing file-dialog regression counts and clean-start readiness checks were updated for the new Save dialog and recovered-model status.
- Static Python regression checks and shell syntax checks are run before packaging. A native Qt build remains required on the target machine because Qt 6 development libraries are not present in this validation environment.


## LAMER-AI workspace and reply controls

- Added the LAMER-AI brand above the existing Observatory banner tagline in the Plasma widget and updated the applet title and tooltip branding.
- Replaced the bare per-reply speaker glyph with a styled, labeled LISTEN pill. It continues to target the exact Gemma reply and uses the existing local Piper playback path. The desktop transcript and Plasma transcript show a pointing-hand cursor while hovering the Read Aloud link.
- Moved native AI Tools configuration out of the Plugins workflow selector into its own Tools page in the desktop sidebar, directly between Plugins and About. KJV Scanner, Will Storyteller, and Resume Builder remain in Plugins. The Chat `+ Tools` selector and shared D-Bus tool selection are unchanged.
- Added regression checks for widget branding, read-aloud styling and hover behavior, and the dedicated Tools navigation.
- All dependency-free `tests/check_*.py` checks pass. A native build could not be completed in this environment because Qt 6 development files are not installed; CMake configuration stops at `find_package(Qt6 6.7)`.


## Widget activation focus and banner branding follow-up

- When the Plasma widget popup opens, a bounded focus retry timer repeatedly requests popup focus for the message field while Plasma completes popup activation. Retries stop when the message field obtains active focus, the popup closes, or the retry limit is reached. The caret is placed at the end of any existing draft text.
- Enlarged the `LAMER-AI` Observatory banner brand from 10 px to 17 px while retaining the existing tagline and artwork.
- Added `tests/check_widget_autofocus.py` and strengthened `tests/check_widget_branding.py` to guard focus recovery and the enlarged brand size.
- These source-level checks do not replace an interactive Plasma/Wayland test on the target desktop.

## Native structured AI tool-calling integration

- The previous chat path described a custom `<lamer_tool_call>` text envelope in the system prompt, but did not send any function schemas in the `/v1/chat/completions` request. The response parser also looked only at `message.content`, so a structured `message.tool_calls` response from llama-server would have been treated as an empty model response.
- Added `AIToolsManager::toolDefinitions()` to expose only enabled tools as JSON-schema function definitions. The schemas describe Save Text to File, List Source Files, Read Source File, and Search Source Code, including required and optional arguments and bounded source-root descriptions.
- Chat and context-token requests now include the same enabled `tools`, `tool_choice: auto`, and `parallel_tool_calls: false` fields. The server was already launched with `--jinja`, which is required by llama.cpp's OpenAI-style function-calling path.
- The response parser now accepts llama-server's structured `message.tool_calls` payload, including both the flat `{name, arguments}` representation documented by llama.cpp and the nested OpenAI `{function:{name, arguments}}` representation. JSON-string and object arguments are accepted; malformed arguments and unexpected parallel calls are rejected before dispatch.
- Structured calls are normalized into the existing local dispatcher path. After execution, conversation history now contains an assistant `tool_calls` message and a matching `role: tool` result with the same `tool_call_id`, preserving the function-calling protocol for Gemma's next turn. The model-generated call ID is retained; legacy text-envelope requests receive a generated ID. History trimming counts tool-call payloads and removes whole oldest exchanges, never leaving an orphaned tool result. Existing safeguards remain authoritative: only enabled registered IDs execute, source reads stay inside the configured root, and saves still require the existing preview/approval flow. One operation is requested at a time, with the four-operation per-turn cap unchanged. The legacy text envelope remains accepted for compatibility.
- Updated `README.md` with the tool enablement workflow, model-template requirement, structured request/response sequence, and practical troubleshooting notes. Expanded `tests/check_ai_tools.py` to check the native schema/request/response path and verify the existing safety checks.
- All dependency-free Python regression tests pass. CMake configuration was attempted but a native build could not be performed in this environment because Qt 6.7 development package configuration (`Qt6Config.cmake`) is unavailable. A live inference test with the user's installed llama-server and Gemma GGUF is still required to confirm the exact runtime chat-template behavior.


## Shared AI Tools project directory and save-path audit

- Fixed the Save Text to File path resolver: relative filenames (for example `notes.txt` or `reports/notes.txt`) now resolve beneath the configured Project directory instead of the user's home directory. Absolute paths remain explicit destinations and are still shown in the save approval preview.
- Added lexical containment checks for relative save paths and canonical-parent checks that reject a parent directory symlink resolving outside the configured project root, including when deeper destination folders do not yet exist.
- Updated the save function schema and prompt-facing description to match runtime behavior. When no default filename is configured, `path` is now required by the advertised schema; when one is configured, `path` remains optional.
- Made the default filename optional in the Tools settings form. This corrects the prior contradiction where the UI blocked saving all tool settings even though an explicit destination supplied in chat is sufficient.
- Clarified the Tools UI so the Project directory is presented as the shared working directory for file creation and source browsing. Updated README documentation to describe the real path behavior.
- Static regression coverage now checks project-root-relative writes, traversal rejection, parent-symlink escape rejection, optional fallback filename handling, and the search schema's 500-character limit against its handler.
- Reader tools now disclose partial scans: listings report unreadable/oversized entries and files excluded by the aggregate-size limit; searches report unreadable directories/files, oversized files, and binary files they skip, and clipped search snippets end with an ellipsis.
- Read Source File now distinguishes an explicitly requested short line range from a range clipped by the 1200-line cap, and explicitly reports per-line and total excerpt truncation.
- Full Python source-regression suite passes. A native Qt build and live UI/tool round-trip remain the final checks on the target workstation.


## First Windows CI compiler repair

- Guarded the Linux-only `signal.h` and `unistd.h` includes and the recovered-server POSIX signal/sleep calls so MSVC does not compile Unix process APIs.
- Disabled recovered-server process adoption on Windows until native Windows process identity validation and shutdown behavior are implemented. The owned `QProcess` lifecycle remains available; this avoids guessing at a PID or terminating an unrelated process.
- Made the Windows memory-load telemetry value an explicit `quint32` QVariant to avoid MSVC's ambiguous `DWORD` conversion.
- These changes address the first observed Windows CI compile errors. They do not constitute a completed process-recovery port or a release-ready Windows application.
