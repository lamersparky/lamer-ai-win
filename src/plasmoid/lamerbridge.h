#pragma once

#include <QObject>
#include <QVariantMap>
#include <QStringList>
#include <QDBusServiceWatcher>
#include <QtQml/qqmlregistration.h>

class LamerBridge : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY snapshotChanged)
    Q_PROPERTY(bool modelReady READ modelReady NOTIFY snapshotChanged)
    Q_PROPERTY(int contextSize READ contextSize NOTIFY snapshotChanged)
    Q_PROPERTY(bool speechEnabled READ speechEnabled NOTIFY snapshotChanged)
    Q_PROPERTY(int contextTokens READ contextTokens NOTIFY contextCountChanged)
    Q_PROPERTY(bool contextCountExact READ contextCountExact NOTIFY contextCountChanged)
    Q_PROPERTY(bool pluginActive READ pluginActive NOTIFY snapshotChanged)
    Q_PROPERTY(bool pluginPaused READ pluginPaused NOTIFY snapshotChanged)
    Q_PROPERTY(bool pluginStopping READ pluginStopping NOTIFY snapshotChanged)
    Q_PROPERTY(bool pluginCanPause READ pluginCanPause NOTIFY snapshotChanged)
    Q_PROPERTY(bool pluginCanCancel READ pluginCanCancel NOTIFY snapshotChanged)
    Q_PROPERTY(int progress READ progress NOTIFY snapshotChanged)
    Q_PROPERTY(QString task READ task NOTIFY snapshotChanged)
    Q_PROPERTY(QString status READ status NOTIFY snapshotChanged)
    Q_PROPERTY(QString detail READ detail NOTIFY snapshotChanged)
    Q_PROPERTY(QStringList modelNames READ modelNames NOTIFY modelListChanged)
    Q_PROPERTY(QStringList modelPaths READ modelPaths NOTIFY modelListChanged)
    Q_PROPERTY(QStringList enabledTools READ enabledTools NOTIFY snapshotChanged)
    Q_PROPERTY(QString selectedModelPath READ selectedModelPath NOTIFY selectedModelChanged)
    Q_PROPERTY(bool modelSelectionPending READ modelSelectionPending NOTIFY modelSelectionPendingChanged)
    Q_PROPERTY(QString transcriptHtml READ transcriptHtml NOTIFY transcriptHtmlChanged)
    Q_PROPERTY(bool unreadMessage READ unreadMessage NOTIFY unreadMessageChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

public:
    explicit LamerBridge(QObject *parent = nullptr);

    bool connected() const { return connected_; }
    bool busy() const { return busy_; }
    bool modelReady() const { return modelReady_; }
    int contextSize() const { return contextSize_; }
    bool speechEnabled() const { return speechEnabled_; }
    int contextTokens() const { return contextTokens_; }
    bool contextCountExact() const { return contextCountExact_; }
    bool pluginActive() const { return pluginActive_; }
    bool pluginPaused() const { return pluginPaused_; }
    bool pluginStopping() const { return pluginStopping_; }
    bool pluginCanPause() const { return pluginCanPause_; }
    bool pluginCanCancel() const { return pluginCanCancel_; }
    int progress() const { return progress_; } // -1 means indeterminate/no percentage.
    QString task() const { return task_; }
    QString status() const { return status_; }
    QString detail() const { return detail_; }
    QStringList modelNames() const { return modelNames_; }
    QStringList modelPaths() const { return modelPaths_; }
    QStringList enabledTools() const { return enabledTools_; }
    QString selectedModelPath() const { return selectedModelPath_; }
    bool modelSelectionPending() const { return modelSelectionPending_; }
    QString transcriptHtml() const { return transcriptHtml_; }
    bool unreadMessage() const { return unreadMessage_; }
    QString errorMessage() const { return errorMessage_; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void sendMessage(const QString &message);
    Q_INVOKABLE void requestContextCount(const QString &draft, int requestId, const QString &clientId);
    Q_INVOKABLE void setToolEnabled(const QString &toolId, bool enabled);
    Q_INVOKABLE void setContextSize(int size);
    Q_INVOKABLE void setSpeechEnabled(bool enabled);
    Q_INVOKABLE void readAloud(const QString &replyId);
    Q_INVOKABLE void clearConversation();
    Q_INVOKABLE void loadModel();
    Q_INVOKABLE void unloadModel();
    Q_INVOKABLE void selectModel(const QString &path);
    Q_INVOKABLE void pauseResumePlugin();
    Q_INVOKABLE void cancelPlugin();
    Q_INVOKABLE void showDesktopApp();
    Q_INVOKABLE void toggleDesktopApp();
    Q_INVOKABLE void setWidgetVisible(bool visible);

signals:
    void connectedChanged();
    void snapshotChanged();
    void modelListChanged();
    void selectedModelChanged();
    void modelSelectionPendingChanged();
    void transcriptHtmlChanged();
    void unreadMessageChanged();
    void contextCountChanged();
    void messageAccepted(const QString &message);
    void errorMessageChanged();

private slots:
    void handleContextCountReady(int requestId, int tokenCount, int contextSize, bool exact);
    void handleTranscriptUpdated(int revision);
    void handleUnreadMessageChanged(bool unread);

private:
    void setConnected(bool connected);
    void setErrorMessage(const QString &message);
    void setUnreadMessage(bool unread);
    void setModelSelectionPending(bool pending);
    void callVoidMethod(const QString &method);
    void callPluginControl(const QString &method, const QString &failureMessage);
    void refreshTranscript();

    static constexpr auto kService = "org.lamersparky.LamerAI";
    static constexpr auto kPath = "/org/lamersparky/LamerAI";
    static constexpr auto kInterface = "org.lamersparky.LamerAI";

    QDBusServiceWatcher serviceWatcher_;
    bool connected_ = false;
    bool busy_ = false;
    bool modelReady_ = false;
    int contextSize_ = 140282;
    bool speechEnabled_ = false;
    int contextTokens_ = 0;
    int latestContextRequestId_ = -1;
    bool contextCountExact_ = false;
    bool pluginActive_ = false;
    bool pluginPaused_ = false;
    bool pluginStopping_ = false;
    bool pluginCanPause_ = false;
    bool pluginCanCancel_ = false;
    bool refreshPending_ = false;
    bool transcriptFetchPending_ = false;
    int transcriptRevision_ = -1;
    int progress_ = -1;
    QString task_ = QStringLiteral("Idle");
    QString status_ = QStringLiteral("Lamer AI is ready to connect");
    QString detail_ = QStringLiteral("Open this widget to connect to your local assistant.");
    QStringList modelNames_;
    QStringList modelPaths_;
    QStringList enabledTools_;
    QString selectedModelPath_;
    bool modelSelectionPending_ = false;
    QString transcriptHtml_;
    bool unreadMessage_ = false;
    QString errorMessage_;
};
