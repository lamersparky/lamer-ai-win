#pragma once

#include "plugins/kjvscannerplugin.h"
#include "plugins/willstoryplugin.h"
#include "plugins/aitoolsmanager.h"
#include "plugins/resumebuilderplugin.h"

#include <QFile>
#ifdef Q_OS_WIN
#include <QAudioOutput>
#include <QMediaPlayer>
#endif
#include <QHash>
#include <QJsonObject>
#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPointer>
#include <QProcess>
#include <QQueue>
#include <QSystemTrayIcon>
#include <QStackedWidget>
#include <QSize>
#include <QTimer>
#include <QVariantMap>
#include <QStringList>
#include <QVector>

#include <functional>

class QAction;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QMenu;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTextBrowser;
class QWidgetAction;
class QCloseEvent;
class QFileSystemModel;
class QCompleter;
class QDateEdit;

class AssistantPopup final : public QMainWindow
{
    Q_OBJECT

public:
    explicit AssistantPopup(QWidget *parent = nullptr);
    ~AssistantPopup() override;
    void showTrayIcon();
    void showWindow();
    QVariantMap plasmoidSnapshot() const;
    QString plasmoidTranscriptHtml() const;
    bool submitMessageFromPlasmoid(const QString &message);
    bool clearConversationFromPlasmoid();
    bool loadModelFromPlasmoid();
    bool unloadModelFromPlasmoid();
    bool selectModelFromPlasmoid(const QString &path);
    bool pauseResumePluginFromPlasmoid();
    bool cancelPluginFromPlasmoid();
    bool setContextSizeFromPlasmoid(int size);
    bool setSpeechEnabledFromPlasmoid(bool enabled);
    bool speakReplyFromPlasmoid(const QString &replyId);
    bool setToolEnabledFromPlasmoid(const QString &toolId, bool enabled);
    bool setPlasmoidVisibleFromPlasmoid(bool visible);
    void requestContextTokenCount(const QString &draft, int requestId, const QString &clientId);

signals:
    void contextCountReady(int requestId, int tokenCount, int contextSize, bool exact);
    void transcriptUpdated(int revision);
    void plasmoidUnreadMessageChanged(bool unread);

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void handleTrayActivation(QSystemTrayIcon::ActivationReason reason);
    void chooseModelFile();
    void chooseChatTextFile();
    void clearChatAttachment();
    void loadOrUnloadModel();
    void unloadModel();
    void forceUnloadModel();
    void sendMessage();
    void checkServerHealth();
    void requestStartupGreeting();
    void handleServerFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void chooseScannerInput();
    void chooseScannerOutput();
    void chooseChunkOutputDirectory();
    void chunkKjvDocument();
    void handleKjvWorkWindowElapsed();
    void beginKjvScheduledRest();
    void endKjvScheduledRest();
    void startKjvScan();
    void stopKjvScan();
    void processNextKjvSection();
    void togglePauseAutomations();
    void updateSystemTelemetry();
    void updateActivityIndicator();
    void updateKdeLauncherProgress(double progress, bool visible);
    void chooseWillFolder();
    void chooseWillOutput();
    void startWillStoryRun();
    void stopWillStoryRun();
    void processNextWillBatch();
    void submitWillStoryBatch(const WillStoryBatch &batch, bool correctionAttempt);
    void handleWillStoryAnswer(const WillStoryBatch &batch, const QString &answer, const QString &error, bool correctionAttempt);
    void choosePiperVoiceModel();
    void updateContextCounter();
    QJsonObject makeContextCountRequest(const QString &draft, QString *flattened) const;
    void cancelContextCountRequests();
    void setSpeechEnabled(bool enabled);
    void startNextSpeech();
    void finishSpeechPlayback();
    bool speechPlaybackRunning() const;
    void stopSpeechPlayback();
    void speakAssistantReply(const QString &answer, bool manualRequest = false);
    void updateAIToolsMenu();
    void saveAIToolSettings();
    void generateResume();
    void saveResume();
    void browseSaveToolPath();
    void browseSourceRoot();
    void installPathCompleter(QLineEdit *edit);
    bool processToolCall(const QString &answer);

private:
    using ChatCompletionHandler = std::function<void(const QString &, const QString &)>;

    void buildInterface();
    void populateModels();
    QString findServerExecutable() const;
    QString selectedModelPath() const;
    void setStatus(const QString &text, const QString &state);
    void setTaskStatusTooltipEnabled(bool enabled);
    void setPlasmoidUnreadMessage(bool unread);
    void setBusy(bool busy);
    void appendMessage(const QString &speaker, const QString &text, bool userMessage);
    void clearConversation();
    void appendPluginOutput(const QString &text);
    void positionPopup();
    void showPopup(bool atCursor = false);
    void showChatAtCursor();
    void showChatPage();
    void toggleAboutPage();
    void togglePluginsPage();
    void toggleToolsPage();
    void toggleProfilePage();
    void saveUserProfile();
    void handleWillWorkWindowElapsed();
    void beginWillScheduledRest();
    void endWillScheduledRest();
    void beginHealthCheck();
    void recoverExistingServer();
    void beginRecoveredServerCheck();
    void persistServerIdentity();
    void clearServerIdentity();
    bool recoveredServerProcessMatches() const;
    void checkRecoveredServerExit();
    void requestChatCompletion();
    void trimConversationHistory();
    void postChatRequest(const QJsonObject &requestBody, ChatCompletionHandler handler);
    void stopServer();
    void beginServerShutdown(bool force);
    void loadPromptModules();
    void populatePromptModuleSelector(QComboBox *selector, QPlainTextEdit *editor);
    void finishKjvScan(const QString &message, bool successful);
    void finishWillStoryRun(const QString &message, bool successful);
    QJsonObject makeChatRequest() const;
    QJsonObject makeKjvRequest(const QString &section, const QString &sectionLabel) const;
    QJsonObject makeWillStoryRequest(const WillStoryBatch &batch, bool correctionAttempt = false) const;

    struct PromptModule {
        QString name;
        QString body;
        QString path;
    };
    QVector<PromptModule> promptModules_;
    bool promptModulesLoaded_ = false;

    QSystemTrayIcon trayIcon_;
    QLabel *appIconLabel_ = nullptr;
    QWidget *sidebar_ = nullptr;
    QWidget *heroBanner_ = nullptr;
    QPushButton *chatButton_ = nullptr;
    QAction *globalChatAction_ = nullptr;
    QLabel *activityStatusLabel_ = nullptr;
    QProgressBar *activityProgressBar_ = nullptr;
    QMenu *trayMenu_ = nullptr;
    QLabel *taskMenuStatusLabel_ = nullptr;
    QLabel *taskMenuDetailLabel_ = nullptr;
    QProgressBar *taskMenuProgressBar_ = nullptr;
    QAction *taskTooltipStatusAction_ = nullptr;
    bool showTaskStatusInTooltip_ = true;
    QWidget *central_ = nullptr;
    QComboBox *modelCombo_ = nullptr;
    QComboBox *contextSizeCombo_ = nullptr;
    QLabel *contextUsageLabel_ = nullptr;
    QCheckBox *speakRepliesCheckBox_ = nullptr;
    QPushButton *voiceOptionsButton_ = nullptr;
    QPushButton *toolsButton_ = nullptr;
    QMenu *toolsMenu_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QLabel *modelInfoLabel_ = nullptr;
    QLabel *attachedFileLabel_ = nullptr;
    QLabel *scannerProgressLabel_ = nullptr;
    QPushButton *loadButton_ = nullptr;
    QPushButton *forceUnloadButton_ = nullptr;
    QPushButton *sendButton_ = nullptr;
    QPushButton *clearButton_ = nullptr;
    QPushButton *aboutButton_ = nullptr;
    QPushButton *pluginsButton_ = nullptr;
    QPushButton *toolsSectionButton_ = nullptr;
    QPushButton *profileButton_ = nullptr;
    QPushButton *attachFileButton_ = nullptr;
    QPushButton *removeAttachmentButton_ = nullptr;
    QPushButton *scanStartButton_ = nullptr;
    QPushButton *scanStopButton_ = nullptr;
    QPushButton *scanPauseButton_ = nullptr;
    QSpinBox *scannerDelaySeconds_ = nullptr;
    QLabel *systemStatusLabel_ = nullptr;
    QStackedWidget *pageStack_ = nullptr;
    QWidget *chatPage_ = nullptr;
    QWidget *pluginPage_ = nullptr;
    QWidget *toolsPage_ = nullptr;
    QWidget *profilePage_ = nullptr;
    QWidget *aboutPage_ = nullptr;
    QWidget *resumeInputsPanel_ = nullptr;
    QLineEdit *resumeNameEdit_ = nullptr;
    QLineEdit *resumeTargetRoleEdit_ = nullptr;
    QLineEdit *resumeTargetCompanyEdit_ = nullptr;
    QLineEdit *resumeEmailEdit_ = nullptr;
    QLineEdit *resumePhoneEdit_ = nullptr;
    QLineEdit *resumeLocationEdit_ = nullptr;
    QLineEdit *resumeLinkedInEdit_ = nullptr;
    QLineEdit *resumePortfolioEdit_ = nullptr;
    QPlainTextEdit *resumeSummaryEdit_ = nullptr;
    QPlainTextEdit *resumeExperienceEdit_ = nullptr;
    QPlainTextEdit *resumeEducationEdit_ = nullptr;
    QPlainTextEdit *resumeSkillsEdit_ = nullptr;
    QPlainTextEdit *resumeCertificationsEdit_ = nullptr;
    QPlainTextEdit *resumeProjectsEdit_ = nullptr;
    QPlainTextEdit *resumeVolunteerEdit_ = nullptr;
    QPlainTextEdit *resumeAwardsLanguagesEdit_ = nullptr;
    QPlainTextEdit *resumeJobDescriptionEdit_ = nullptr;
    QPlainTextEdit *resumeAdditionalInstructionsEdit_ = nullptr;
    QComboBox *resumeFocusCombo_ = nullptr;
    QComboBox *resumeStyleCombo_ = nullptr;
    QComboBox *resumeLengthCombo_ = nullptr;
    QComboBox *resumeToneCombo_ = nullptr;
    QCheckBox *resumeAtsCheckBox_ = nullptr;
    QCheckBox *resumeCoverLetterCheckBox_ = nullptr;
    QPushButton *resumeGenerateButton_ = nullptr;
    QPushButton *resumeSaveButton_ = nullptr;
    QLabel *resumeStatusLabel_ = nullptr;
    QPlainTextEdit *resumeOutputView_ = nullptr;
    bool resumeGenerationInProgress_ = false;
    QTextBrowser *aboutView_ = nullptr;
    QLineEdit *profileNameEdit_ = nullptr;
    QDateEdit *profileBirthdayEdit_ = nullptr;
    QCheckBox *profileBirthdayEnabledCheckBox_ = nullptr;
    QPlainTextEdit *profileAboutEdit_ = nullptr;
    QPlainTextEdit *profileSystemNotesEdit_ = nullptr;
    QLabel *profileDetectedSystemLabel_ = nullptr;
    QLabel *profileStatusLabel_ = nullptr;
    QPushButton *saveUserProfileButton_ = nullptr;
    QTextBrowser *chatView_ = nullptr;
    QPlainTextEdit *promptEdit_ = nullptr;
    QPlainTextEdit *scannerInstructionsEdit_ = nullptr;
    QComboBox *scannerPromptModules_ = nullptr;
    QPlainTextEdit *scannerOutputView_ = nullptr;
    QLineEdit *scannerInputEdit_ = nullptr;
    QLineEdit *scannerOutputEdit_ = nullptr;
    QSpinBox *scannerChunkSize_ = nullptr;
    QLineEdit *chunkOutputDirectoryEdit_ = nullptr;
    QSpinBox *documentChunkSize_ = nullptr;
    QPushButton *chunkDocumentButton_ = nullptr;
    QCheckBox *groupChunksCheckBox_ = nullptr;
    QSpinBox *chunksPerFolder_ = nullptr;
    QCheckBox *scannerAutoRestCheckBox_ = nullptr;
    QSpinBox *scannerWorkMinutes_ = nullptr;
    QSpinBox *scannerRestMinutes_ = nullptr;
    QProgressBar *scannerProgress_ = nullptr;
    QComboBox *pluginSelector_ = nullptr;
    QStackedWidget *pluginWorkflowStack_ = nullptr;
    QLineEdit *willFolderEdit_ = nullptr;
    QLineEdit *willOutputEdit_ = nullptr;
    QPlainTextEdit *willInstructionsEdit_ = nullptr;
    QComboBox *willPromptModules_ = nullptr;
    QPlainTextEdit *willOutputView_ = nullptr;
    QSpinBox *willFilesPerBatch_ = nullptr;
    QSpinBox *willDelaySeconds_ = nullptr;
    QPushButton *willStartButton_ = nullptr;
    QPushButton *willStopButton_ = nullptr;
    QPushButton *willPauseButton_ = nullptr;
    QLabel *willProgressLabel_ = nullptr;
    QProgressBar *willProgress_ = nullptr;
    QLineEdit *saveToolPathEdit_ = nullptr;
    QLineEdit *sourceRootEdit_ = nullptr;
    QLineEdit *sourceExtensionsEdit_ = nullptr;
    QLineEdit *sourceExcludedDirectoriesEdit_ = nullptr;
    QCheckBox *saveCreateDirectoriesCheckBox_ = nullptr;
    QCheckBox *saveConfirmOverwriteCheckBox_ = nullptr;
    QCheckBox *savePreviewCheckBox_ = nullptr;
    QCheckBox *sourceRecursiveCheckBox_ = nullptr;
    QSpinBox *saveMaximumMBSpin_ = nullptr;
    QSpinBox *sourceMaximumFileKBSpin_ = nullptr;
    QSpinBox *sourceMaximumTotalMBSpin_ = nullptr;
    QPushButton *saveAIToolSettingsButton_ = nullptr;
    QFileSystemModel *pathCompletionModel_ = nullptr;

    QProcess serverProcess_;
    QNetworkAccessManager network_;
    QPointer<QNetworkReply> activeChatReply_;
    QPointer<QNetworkReply> activeContextEraseReply_;
    QHash<QString, QPointer<QNetworkReply>> activeTokenCountReplies_;
    QTimer healthTimer_;
    QTimer startupTimeout_;
    QTimer requestWatchdogTimer_;
    QTimer serverKillTimer_;
    QTimer recoveredServerPollTimer_;
    QTimer recoveredServerTimeout_;
    QString serverExecutable_;
    QString logPath_;
    QString modelPath_;
    QString apiBaseUrl_;
    QString attachedFilePath_;
    QString attachedFileName_;
    QString attachedFileContents_;
    int serverPort_ = 0;
    int transcriptRevision_ = 0;
    bool plasmoidVisible_ = false;
    bool plasmoidUnreadMessage_ = false;
    bool modelReady_ = false;
    bool stoppingServer_ = false;
    bool waitingForHealth_ = false;
    bool recoveringServer_ = false;
    bool serverRecovered_ = false;
    bool ambiguousServerDetected_ = false;
    qint64 recoveredServerPid_ = 0;
    QString recoveredServerBootId_;
    QString recoveredServerStartTicks_;
    bool forceUnloadInProgress_ = false;
    int contextSize_ = 8192;
    int desktopContextRequestId_ = 0;
    int latestDesktopContextTokens_ = 0;
    bool latestDesktopContextExact_ = false;
    bool speechEnabled_ = false;
    bool speechCancellationRequested_ = false;
    QString piperExecutable_;
    QString piperVoicePath_;
    QString pendingSpeechText_;
    QString pendingSpeechFile_;
    QString currentSpeechPlaybackFile_;
    QStringList pendingSpeechChunks_;
    QQueue<QStringList> speechQueue_;
    QQueue<QString> readySpeechFiles_;
    QHash<QString, QString> speechReplyTexts_;
    QStringList speechReplyOrder_;
    quint64 nextSpeechReplyId_ = 0;
    QProcess piperProcess_;
    QProcess speechPlaybackProcess_;
#ifdef Q_OS_WIN
    QMediaPlayer speechMediaPlayer_;
    QAudioOutput speechAudioOutput_;
    bool speechMediaPlaybackActive_ = false;
#endif
    QTimer contextCountTimer_;
    bool requestWatchdogExpired_ = false;
    QVector<QJsonObject> conversation_;
    bool hasInitialPosition_ = false;
    int toolRoundTripCount_ = 0;
    AIToolsManager aiTools_;
    QProcess terminalProcess_;

    KjvScannerPlugin kjvScanner_;
    QFile scannerOutputFile_;
    QString scannerOutputPath_;
    QString scannerInstructions_;
    int scannerSectionNumber_ = 0;
    bool scannerRunning_ = false;
    bool scannerStopRequested_ = false;
    bool scannerRequestInFlight_ = false;
    bool scannerPaused_ = false;
    bool scannerScheduledRestPending_ = false;
    bool scannerScheduledRestActive_ = false;
    qint64 scannerWorkWindowRemainingMs_ = 0;
    double latestTemperatureC_ = -1.0;
    qint64 latestTotalMemoryMB_ = -1;
    qint64 latestServerRssMB_ = -1;
    qint64 latestAvailableMemoryMB_ = -1;
    QTimer scannerDelayTimer_;
    QTimer systemTelemetryTimer_;
    QTimer scannerWorkWindowTimer_;
    QTimer scannerScheduledRestTimer_;

    WillStoryPlugin willStory_;
    QFile willOutputFile_;
    QString willOutputPath_;
    QString willInstructions_;
    int willRequestedFilesPerBatch_ = 9;
    bool willRunning_ = false;
    bool willStopRequested_ = false;
    bool willPaused_ = false;
    bool willRequestInFlight_ = false;
    bool pendingWillCorrection_ = false;
    WillStoryBatch pendingWillCorrectionBatch_;
    QTimer willNextBatchTimer_;
    QTimer willWorkWindowTimer_;
    QTimer willScheduledRestTimer_;
    QCheckBox *willAutoRestCheckBox_ = nullptr;
    QSpinBox *willWorkMinutes_ = nullptr;
    QSpinBox *willRestMinutes_ = nullptr;
    qint64 willWorkWindowRemainingMs_ = 0;
    bool willScheduledRestPending_ = false;
    bool willScheduledRestActive_ = false;
};
