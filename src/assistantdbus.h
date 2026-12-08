#pragma once

#include <QDBusAbstractAdaptor>
#include <QVariantMap>

class AssistantPopup;

class AssistantDBusAdaptor final : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.lamersparky.LamerAI")

public:
    explicit AssistantDBusAdaptor(AssistantPopup *assistant);

public slots:
    QVariantMap GetSnapshot() const;
    QString GetTranscriptHtml() const;
    bool SendMessage(const QString &message);
    bool ClearConversation();
    bool LoadModel();
    bool UnloadModel();
    bool SelectModel(const QString &path);
    bool PauseResumePlugin();
    bool CancelPlugin();
    bool SetContextSize(int size);
    bool SetSpeechEnabled(bool enabled);
    bool SpeakReply(const QString &replyId);
    void RequestContextTokenCount(const QString &draft, int requestId, const QString &clientId);
    bool SetToolEnabled(const QString &toolId, bool enabled);
    bool SetWidgetVisible(bool visible);
    void ShowWindow();
    void ToggleWindow();

signals:
    void ContextCountReady(int requestId, int tokenCount, int contextSize, bool exact);
    void TranscriptUpdated(int revision);
    void UnreadMessageChanged(bool unread);
};
