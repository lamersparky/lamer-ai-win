#pragma once

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>
#include <QVariantMap>

struct AIToolResult
{
    bool success = false;
    bool needsApproval = false;
    QString toolId;
    QString path;
    QString content;
    QString message;
    bool destinationExisted = false;
    qint64 destinationSize = -1;
    QDateTime destinationModified;
};

class AIToolsManager final
{
public:
    AIToolsManager();

    static QStringList availableToolIds();
    static QString toolDisplayName(const QString &toolId);

    QStringList enabledTools() const;
    void setEnabledTools(const QStringList &toolIds);
    void setToolEnabled(const QString &toolId, bool enabled);
    bool isToolEnabled(const QString &toolId) const;

    QString defaultSavePath() const;
    void setDefaultSavePath(const QString &path);
    bool createMissingDirectories() const;
    void setCreateMissingDirectories(bool enabled);
    bool confirmOverwrite() const;
    void setConfirmOverwrite(bool enabled);
    bool previewBeforeSave() const;
    void setPreviewBeforeSave(bool enabled);
    qint64 maximumSaveBytes() const;
    void setMaximumSaveBytes(qint64 bytes);

    QString terminalWorkspace() const;
    QString terminalWorkingDirectory(const QString &requestedPath, QString *error) const;
    QString terminalShellExecutable() const;
    bool terminalShellArguments(const QString &command, const QString &workingDirectory,
                                QStringList *arguments, QString *error) const;

    QString sourceRoot() const;
    void setSourceRoot(const QString &path);
    QString sourceExtensions() const;
    void setSourceExtensions(const QString &extensions);
    QString excludedDirectories() const;
    void setExcludedDirectories(const QString &directories);
    bool recursiveSourceScan() const;
    void setRecursiveSourceScan(bool enabled);
    qint64 maximumSourceFileBytes() const;
    void setMaximumSourceFileBytes(qint64 bytes);
    qint64 maximumSourceTotalBytes() const;
    void setMaximumSourceTotalBytes(qint64 bytes);

    QJsonArray toolDefinitions() const;
    QString systemPrompt() const;
    AIToolResult execute(const QJsonObject &request, bool approveWrite = false,
                         const AIToolResult *approvalPreview = nullptr) const;

private:
    AIToolResult listSourceFiles(const QJsonObject &arguments) const;
    AIToolResult readSourceFile(const QJsonObject &arguments) const;
    AIToolResult searchSourceCode(const QJsonObject &arguments) const;
    AIToolResult saveTextToFile(const QJsonObject &arguments, bool approveWrite,
                                const AIToolResult *approvalPreview) const;
    AIToolResult previewTerminalCommand(const QJsonObject &arguments) const;

    QString resolveSourcePath(const QString &requestedPath, QString *error) const;
    bool pathIsInside(const QString &root, const QString &candidate) const;
    QStringList normalizedExtensions() const;
    QStringList normalizedExcludedDirectories() const;
};
