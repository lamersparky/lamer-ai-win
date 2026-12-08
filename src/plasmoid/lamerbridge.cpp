#include "lamerbridge.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QDBusError>
#include <QVariant>

namespace {
QDBusMessage methodCall(const QString &method)
{
    return QDBusMessage::createMethodCall(
        QStringLiteral("org.lamersparky.LamerAI"),
        QStringLiteral("/org/lamersparky/LamerAI"),
        QStringLiteral("org.lamersparky.LamerAI"), method);
}
}

LamerBridge::LamerBridge(QObject *parent)
    : QObject(parent),
      serviceWatcher_(QString::fromLatin1(kService), QDBusConnection::sessionBus(),
                      QDBusServiceWatcher::WatchForOwnerChange)
{
    connect(&serviceWatcher_, &QDBusServiceWatcher::serviceOwnerChanged,
            this, [this](const QString &, const QString &, const QString &newOwner) {
        setConnected(!newOwner.isEmpty());
        if (!newOwner.isEmpty())
            refresh();
    });
    QDBusConnection::sessionBus().connect(
        QString::fromLatin1(kService), QString::fromLatin1(kPath), QString::fromLatin1(kInterface),
        QStringLiteral("ContextCountReady"), this,
        SLOT(handleContextCountReady(int,int,int,bool)));
    QDBusConnection::sessionBus().connect(
        QString::fromLatin1(kService), QString::fromLatin1(kPath), QString::fromLatin1(kInterface),
        QStringLiteral("TranscriptUpdated"), this, SLOT(handleTranscriptUpdated(int)));
    QDBusConnection::sessionBus().connect(
        QString::fromLatin1(kService), QString::fromLatin1(kPath), QString::fromLatin1(kInterface),
        QStringLiteral("UnreadMessageChanged"), this, SLOT(handleUnreadMessageChanged(bool)));

    // Read a persisted unread state even when the service was already running
    // before Plasma loaded this applet instance.
    refresh();
}

void LamerBridge::setConnected(bool connected)
{
    if (connected_ == connected)
        return;
    connected_ = connected;
    emit connectedChanged();
}

void LamerBridge::setUnreadMessage(bool unread)
{
    if (unreadMessage_ == unread)
        return;
    unreadMessage_ = unread;
    emit unreadMessageChanged();
}

void LamerBridge::setErrorMessage(const QString &message)
{
    if (errorMessage_ == message)
        return;
    errorMessage_ = message;
    emit errorMessageChanged();
}

void LamerBridge::setModelSelectionPending(bool pending)
{
    if (modelSelectionPending_ == pending)
        return;
    modelSelectionPending_ = pending;
    emit modelSelectionPendingChanged();
}

void LamerBridge::refresh()
{
    if (refreshPending_)
        return;

    refreshPending_ = true;
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(methodCall(QStringLiteral("GetSnapshot"))), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        refreshPending_ = false;
        QDBusPendingReply<QVariantMap> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            setConnected(false);
            // A service activation can take a moment on first click. Keep this quiet
            // until the user actually tries to send or load a model.
            return;
        }

        setConnected(true);
        const QVariantMap snapshot = reply.value();
        setUnreadMessage(snapshot.value(QStringLiteral("unreadMessage")).toBool());
        busy_ = snapshot.value(QStringLiteral("busy")).toBool();
        modelReady_ = snapshot.value(QStringLiteral("modelReady")).toBool();
        contextSize_ = snapshot.value(QStringLiteral("contextSize"), 140282).toInt();
        speechEnabled_ = snapshot.value(QStringLiteral("speechEnabled"), false).toBool();
        pluginActive_ = snapshot.value(QStringLiteral("pluginActive")).toBool();
        pluginPaused_ = snapshot.value(QStringLiteral("pluginPaused")).toBool();
        pluginStopping_ = snapshot.value(QStringLiteral("pluginStopping")).toBool();
        pluginCanPause_ = snapshot.value(QStringLiteral("pluginCanPause")).toBool();
        pluginCanCancel_ = snapshot.value(QStringLiteral("pluginCanCancel")).toBool();
        progress_ = snapshot.value(QStringLiteral("progress"), -1).toInt();
        task_ = snapshot.value(QStringLiteral("task"), QStringLiteral("Idle")).toString();
        status_ = snapshot.value(QStringLiteral("status")).toString();
        detail_ = snapshot.value(QStringLiteral("detail")).toString();
        const QStringList nextModelNames = snapshot.value(QStringLiteral("modelNames")).toStringList();
        const QStringList nextModelPaths = snapshot.value(QStringLiteral("modelPaths")).toStringList();
        if (modelNames_ != nextModelNames || modelPaths_ != nextModelPaths) {
            modelNames_ = nextModelNames;
            modelPaths_ = nextModelPaths;
            emit modelListChanged();
        }
        const QStringList nextEnabledTools = snapshot.value(QStringLiteral("enabledTools")).toStringList();
        enabledTools_ = nextEnabledTools;
        const QString nextSelectedModelPath = snapshot.value(QStringLiteral("selectedModelPath")).toString();
        if (selectedModelPath_ != nextSelectedModelPath) {
            selectedModelPath_ = nextSelectedModelPath;
            emit selectedModelChanged();
        }
        const int nextTranscriptRevision = snapshot.value(QStringLiteral("transcriptRevision"), 0).toInt();
        const bool transcriptChanged = nextTranscriptRevision != transcriptRevision_;
        if (transcriptChanged)
            transcriptRevision_ = nextTranscriptRevision;
        setErrorMessage(QString());
        emit snapshotChanged();
        if (transcriptChanged)
            refreshTranscript();
    });
}

void LamerBridge::refreshTranscript()
{
    if (transcriptFetchPending_)
        return;

    transcriptFetchPending_ = true;
    const int requestedRevision = transcriptRevision_;
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(methodCall(QStringLiteral("GetTranscriptHtml"))), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, requestedRevision] {
        transcriptFetchPending_ = false;
        QDBusPendingReply<QString> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            transcriptRevision_ = -1;
            return;
        }

        const QString html = reply.value();
        if (transcriptHtml_ != html) {
            transcriptHtml_ = html;
            emit transcriptHtmlChanged();
        }

        // A message may arrive while the asynchronous fetch is in flight.
        // Re-fetch if the latest lightweight snapshot has a newer revision.
        if (requestedRevision != transcriptRevision_)
            refreshTranscript();
    });
}

void LamerBridge::sendMessage(const QString &message)
{
    const QString cleaned = message.trimmed();
    if (cleaned.isEmpty())
        return;
    if (!connected_ || !modelReady_ || busy_) {
        setErrorMessage(!modelReady_ ? QStringLiteral("Load a model before chatting.")
                                    : QStringLiteral("Lamer AI is busy with another task."));
        return;
    }

    QDBusMessage call = methodCall(QStringLiteral("SendMessage"));
    call << cleaned;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, cleaned] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError() || !reply.value())
            setErrorMessage(reply.isError() ? reply.error().message()
                                            : QStringLiteral("The message could not be submitted."));
        else {
            setErrorMessage(QString());
            emit messageAccepted(cleaned);
        }
        refresh();
    });
}

void LamerBridge::requestContextCount(const QString &draft, int requestId, const QString &clientId)
{
    if (!connected_)
        return;
    latestContextRequestId_ = requestId;
    QDBusMessage call = methodCall(QStringLiteral("RequestContextTokenCount"));
    call << draft << requestId << clientId;
    QDBusConnection::sessionBus().asyncCall(call);
}

void LamerBridge::setToolEnabled(const QString &toolId, bool enabled)
{
    if (!connected_) {
        setErrorMessage(QStringLiteral("Lamer AI is still connecting."));
        return;
    }
    QDBusMessage call = methodCall(QStringLiteral("SetToolEnabled"));
    call << toolId << enabled;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError())
            setErrorMessage(reply.error().message());
        else if (!reply.value())
            setErrorMessage(QStringLiteral("That tool could not be enabled."));
        else
            setErrorMessage(QString());
        refresh();
    });
}

void LamerBridge::setContextSize(int size)
{
    if (!connected_)
        return;
    QDBusMessage call = methodCall(QStringLiteral("SetContextSize"));
    call << size;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError())
            setErrorMessage(reply.error().message());
        else if (!reply.value())
            setErrorMessage(QStringLiteral("Context size can only be changed while the model is unloaded."));
        else
            setErrorMessage(QString());
        refresh();
    });
}

void LamerBridge::setSpeechEnabled(bool enabled)
{
    if (!connected_)
        return;
    QDBusMessage call = methodCall(QStringLiteral("SetSpeechEnabled"));
    call << enabled;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, enabled] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError())
            setErrorMessage(reply.error().message());
        else if (!reply.value())
            setErrorMessage(enabled
                ? QStringLiteral("Piper is not configured. Choose a local ONNX voice in the desktop studio.")
                : QStringLiteral("Voice output could not be updated."));
        else
            setErrorMessage(QString());
        refresh();
    });
}

void LamerBridge::readAloud(const QString &replyId)
{
    if (!connected_ || replyId.isEmpty()) {
        setErrorMessage(QStringLiteral("Lamer AI is not connected."));
        return;
    }
    QDBusMessage call = methodCall(QStringLiteral("SpeakReply"));
    call << replyId;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError())
            setErrorMessage(reply.error().message());
        else if (!reply.value())
            setErrorMessage(QStringLiteral("That reply is no longer available for Read Aloud."));
        else
            setErrorMessage(QString());
    });
}

void LamerBridge::handleContextCountReady(int requestId, int tokenCount, int contextSize, bool exact)
{
    if (requestId != latestContextRequestId_)
        return;
    contextTokens_ = qMax(0, tokenCount);
    contextSize_ = qMax(1, contextSize);
    contextCountExact_ = exact;
    emit contextCountChanged();
}

void LamerBridge::handleTranscriptUpdated(int revision)
{
    if (revision > transcriptRevision_)
        transcriptRevision_ = revision;
    refreshTranscript();
    refresh();
}

void LamerBridge::handleUnreadMessageChanged(bool unread)
{
    setUnreadMessage(unread);
}

void LamerBridge::clearConversation()
{
    if (!connected_) {
        setErrorMessage(QStringLiteral("Lamer AI is still connecting. Try again in a moment."));
        return;
    }

    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(methodCall(QStringLiteral("ClearConversation"))), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            setErrorMessage(reply.error().message());
        } else if (!reply.value()) {
            setErrorMessage(QStringLiteral("Chat could not be cleared while a reply, model startup, or plugin task is running."));
        } else {
            setErrorMessage(QString());
        }
        refresh();
    });
}

void LamerBridge::callVoidMethod(const QString &method)
{
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(methodCall(method)), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError())
            setErrorMessage(reply.error().message());
        else
            setErrorMessage(QString());
        refresh();
    });
}

void LamerBridge::callPluginControl(const QString &method, const QString &failureMessage)
{
    if (!connected_ || !pluginActive_) {
        setErrorMessage(QStringLiteral("There is no active plugin task to control."));
        return;
    }
    if (pluginStopping_) {
        setErrorMessage(QStringLiteral("The plugin is already stopping."));
        return;
    }

    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(methodCall(method)), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, failureMessage] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError())
            setErrorMessage(reply.error().message());
        else if (!reply.value())
            setErrorMessage(failureMessage);
        else
            setErrorMessage(QString());
        refresh();
    });
}

void LamerBridge::pauseResumePlugin()
{
    if (!pluginCanPause_) {
        setErrorMessage(QStringLiteral("The active plugin cannot be paused right now."));
        return;
    }
    callPluginControl(QStringLiteral("PauseResumePlugin"),
                      QStringLiteral("The plugin could not be paused or resumed."));
}

void LamerBridge::cancelPlugin()
{
    if (!pluginCanCancel_) {
        setErrorMessage(QStringLiteral("The active plugin cannot be cancelled right now."));
        return;
    }
    callPluginControl(QStringLiteral("CancelPlugin"),
                      QStringLiteral("The plugin could not be cancelled."));
}

void LamerBridge::loadModel()
{
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(methodCall(QStringLiteral("LoadModel"))), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError())
            setErrorMessage(reply.error().message());
        else if (!reply.value())
            setErrorMessage(QStringLiteral("Select a GGUF model in the widget, then press LOAD."));
        else
            setErrorMessage(QString());
        refresh();
    });
}

void LamerBridge::unloadModel()
{
    if (!connected_ || !modelReady_ || busy_) {
        setErrorMessage(QStringLiteral("The model can only be unloaded when it is idle."));
        return;
    }

    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(methodCall(QStringLiteral("UnloadModel"))), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            setErrorMessage(reply.error().message());
        } else if (!reply.value()) {
            setErrorMessage(QStringLiteral("The model is busy. Finish the active task before unloading it."));
        } else {
            setErrorMessage(QString());
        }
        refresh();
    });
}

void LamerBridge::selectModel(const QString &path)
{
    if (!connected_ || path.isEmpty() || busy_ || modelReady_ || modelSelectionPending_) {
        setErrorMessage(QStringLiteral("Unload the current model and finish active work before selecting another model."));
        return;
    }

    setModelSelectionPending(true);
    QDBusMessage call = methodCall(QStringLiteral("SelectModel"));
    call << path;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        setModelSelectionPending(false);
        if (reply.isError())
            setErrorMessage(reply.error().message());
        else if (!reply.value())
            setErrorMessage(QStringLiteral("That GGUF model is no longer available. Refresh the full studio model list."));
        else
            setErrorMessage(QString());
        refresh();
    });
}

void LamerBridge::setWidgetVisible(bool visible)
{
    if (!connected_)
        return;

    QDBusMessage call = methodCall(QStringLiteral("SetWidgetVisible"));
    call << visible;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        QDBusPendingReply<bool> reply = *watcher;
        watcher->deleteLater();
        if (reply.isError()) {
            setErrorMessage(reply.error().message());
            return;
        }
        setUnreadMessage(reply.value());
    });
}

void LamerBridge::showDesktopApp()
{
    callVoidMethod(QStringLiteral("ShowWindow"));
}

void LamerBridge::toggleDesktopApp()
{
    callVoidMethod(QStringLiteral("ToggleWindow"));
}
