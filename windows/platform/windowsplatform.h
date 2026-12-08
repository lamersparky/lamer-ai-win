#pragma once

#include <QString>
#include <QProcess>
#include <QVariantMap>

namespace LamerWindows {

// Per-user paths use Qt's Windows-aware Known Folder resolution.
QString applicationDataDirectory();
QString logDirectory();
QString configurationFile();

// Safely request termination of a process owned by the current user.
// Returns false when the process cannot be opened or verified.
bool terminateProcess(qint64 processId, bool force, QString *error = nullptr);

// Windows telemetry. Unavailable values are omitted rather than fabricated.
QVariantMap systemTelemetry();

} // namespace LamerWindows
