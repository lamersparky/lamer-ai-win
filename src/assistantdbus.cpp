#include "assistantdbus.h"
#include "assistantpopup.h"

AssistantDBusAdaptor::AssistantDBusAdaptor(AssistantPopup *assistant)
    : QDBusAbstractAdaptor(assistant)
{
    setAutoRelaySignals(true);
    if (assistant) {
        connect(assistant, &AssistantPopup::contextCountReady, this,
                [this](int requestId, int tokenCount, int contextSize, bool exact) {
            emit ContextCountReady(requestId, tokenCount, contextSize, exact);
        });
        connect(assistant, &AssistantPopup::transcriptUpdated, this,
                [this](int revision) { emit TranscriptUpdated(revision); });
        connect(assistant, &AssistantPopup::plasmoidUnreadMessageChanged, this,
                [this](bool unread) { emit UnreadMessageChanged(unread); });
    }
}

QVariantMap AssistantDBusAdaptor::GetSnapshot() const
{
    const auto *assistant = qobject_cast<const AssistantPopup *>(parent());
    return assistant ? assistant->plasmoidSnapshot() : QVariantMap{};
}

QString AssistantDBusAdaptor::GetTranscriptHtml() const
{
    const auto *assistant = qobject_cast<const AssistantPopup *>(parent());
    return assistant ? assistant->plasmoidTranscriptHtml() : QString();
}

bool AssistantDBusAdaptor::SendMessage(const QString &message)
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->submitMessageFromPlasmoid(message);
}

bool AssistantDBusAdaptor::ClearConversation()
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->clearConversationFromPlasmoid();
}

bool AssistantDBusAdaptor::LoadModel()
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->loadModelFromPlasmoid();
}

bool AssistantDBusAdaptor::UnloadModel()
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->unloadModelFromPlasmoid();
}

bool AssistantDBusAdaptor::SelectModel(const QString &path)
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->selectModelFromPlasmoid(path);
}

bool AssistantDBusAdaptor::PauseResumePlugin()
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->pauseResumePluginFromPlasmoid();
}

bool AssistantDBusAdaptor::CancelPlugin()
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->cancelPluginFromPlasmoid();
}

bool AssistantDBusAdaptor::SetContextSize(int size)
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->setContextSizeFromPlasmoid(size);
}

bool AssistantDBusAdaptor::SetSpeechEnabled(bool enabled)
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->setSpeechEnabledFromPlasmoid(enabled);
}

bool AssistantDBusAdaptor::SpeakReply(const QString &replyId)
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->speakReplyFromPlasmoid(replyId);
}

void AssistantDBusAdaptor::RequestContextTokenCount(const QString &draft, int requestId, const QString &clientId)
{
    if (auto *assistant = qobject_cast<AssistantPopup *>(parent()))
        assistant->requestContextTokenCount(draft, requestId, clientId);
}

bool AssistantDBusAdaptor::SetWidgetVisible(bool visible)
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant ? assistant->setPlasmoidVisibleFromPlasmoid(visible) : false;
}

void AssistantDBusAdaptor::ShowWindow()
{
    if (auto *assistant = qobject_cast<AssistantPopup *>(parent()))
        assistant->showWindow();
}

void AssistantDBusAdaptor::ToggleWindow()
{
    if (auto *assistant = qobject_cast<AssistantPopup *>(parent())) {
        if (assistant->isVisible() && !assistant->isMinimized())
            assistant->hide();
        else
            assistant->showWindow();
    }
}

bool AssistantDBusAdaptor::SetToolEnabled(const QString &toolId, bool enabled)
{
    auto *assistant = qobject_cast<AssistantPopup *>(parent());
    return assistant && assistant->setToolEnabledFromPlasmoid(toolId, enabled);
}
