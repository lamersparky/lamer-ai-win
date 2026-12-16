#include "windowsplatform.h"

#include <QDir>
#include <QStandardPaths>
#include <QFileInfo>

#ifdef Q_OS_WIN
#  define NOMINMAX
#  include <windows.h>
#  include <psapi.h>
#endif

namespace LamerWindows {

QString applicationDataDirectory()
{
    const QString root = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(root);
    return root;
}

QString logDirectory()
{
    const QString path = QDir(applicationDataDirectory()).filePath(QStringLiteral("logs"));
    QDir().mkpath(path);
    return path;
}

QString configurationFile()
{
    return QDir(applicationDataDirectory()).filePath(QStringLiteral("lamer-ai.ini"));
}

bool terminateProcess(qint64 processId, bool force, QString *error)
{
#ifdef Q_OS_WIN
    if (processId <= 0) {
        if (error) *error = QStringLiteral("Invalid process identifier.");
        return false;
    }
    const DWORD access = PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION;
    HANDLE process = OpenProcess(access, FALSE, static_cast<DWORD>(processId));
    if (!process) {
        if (error) *error = QStringLiteral("OpenProcess failed with Windows error %1.").arg(GetLastError());
        return false;
    }
    DWORD exitCode = 0;
    const bool alive = GetExitCodeProcess(process, &exitCode) && exitCode == STILL_ACTIVE;
    const bool terminated = alive && TerminateProcess(process, force ? 1 : 0);
    const DWORD code = GetLastError();
    CloseHandle(process);
    if (!terminated && alive) {
        if (error) *error = QStringLiteral("TerminateProcess failed with Windows error %1.").arg(code);
        return false;
    }
    return true;
#else
    Q_UNUSED(processId);
    Q_UNUSED(force);
    if (error) *error = QStringLiteral("Windows process control is unavailable on this platform.");
    return false;
#endif
}

QVariantMap systemTelemetry()
{
    QVariantMap result;
#ifdef Q_OS_WIN
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory)) {
        result.insert(QStringLiteral("memoryTotalBytes"), QVariant::fromValue<qulonglong>(memory.ullTotalPhys));
        result.insert(QStringLiteral("memoryAvailableBytes"), QVariant::fromValue<qulonglong>(memory.ullAvailPhys));
        result.insert(QStringLiteral("memoryLoadPercent"), QVariant::fromValue<quint32>(static_cast<quint32>(memory.dwMemoryLoad)));
    }
    // CPU temperature is intentionally not guessed. Windows does not expose a
    // reliable universal CPU/package temperature API through the base SDK.
#endif
    return result;
}

} // namespace LamerWindows
