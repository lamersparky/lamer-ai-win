#include "assistantpopup.h"
#ifdef LAMER_AI_HAVE_QTDBUS
#include "assistantdbus.h"
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#endif

#include <QApplication>
#include <QGuiApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QIcon>
#include <QSystemTrayIcon>
#include <QTextStream>

int main(int argc, char *argv[])
{
    // Set the desktop identity before QApplication construction. Qt's platform
    // integration may contact xdg-desktop-portal during construction, so setting
    // this afterward is too late for portal and Wayland app-id registration.
    QCoreApplication::setApplicationName(QStringLiteral("lamer-ai"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Lamer AI"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LAMER_AI_VERSION));
    QCoreApplication::setOrganizationName(QStringLiteral("Domain of Lamer"));
    QGuiApplication::setDesktopFileName(QStringLiteral("lamer-ai"));

    // Avoid platform-native dialog helpers: affected KDE/Plasma integrations can
    // crash while closing dialogs. All application dialogs use Qt Widgets UI.
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs, true);
    QApplication app(argc, argv);
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/brain-circuit.svg")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("A local GGUF assistant for KDE Plasma with text-file attachments and large-file plugins."));
    parser.addHelpOption();
    QCommandLineOption backgroundOption(QStringLiteral("background"),
        QStringLiteral("Start the assistant service without opening the desktop window."));
    parser.addOption(backgroundOption);
    if (QCoreApplication::arguments().contains(QStringLiteral("--version"))) {
        QTextStream(stdout) << "lamer-ai version " << LAMER_AI_VERSION
                            << " ---- 01101011 01100001 01110100 01110010 01101001 01101110 01100001\n";
        return 0;
    }
    parser.process(app);
#ifdef LAMER_AI_HAVE_QTDBUS
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    const QString serviceName = QStringLiteral("org.lamersparky.LamerAI");
    const auto *busInterface = sessionBus.interface();
    bool alreadyRunningNow = false;
    if (busInterface) {
        const QDBusReply<bool> alreadyRunning = busInterface->isServiceRegistered(serviceName);
        alreadyRunningNow = alreadyRunning.isValid() && alreadyRunning.value();
    }
    if (alreadyRunningNow) {
        QDBusMessage showCall = QDBusMessage::createMethodCall(
            serviceName, QStringLiteral("/org/lamersparky/LamerAI"), serviceName, QStringLiteral("ShowWindow"));
        sessionBus.call(showCall, QDBus::Block, 2500);
        return 0;
    }
#endif
    AssistantPopup popup;
#ifdef LAMER_AI_HAVE_QTDBUS
    new AssistantDBusAdaptor(&popup);
    const bool serviceRegistered = sessionBus.registerService(QStringLiteral("org.lamersparky.LamerAI"));
    const bool objectRegistered = serviceRegistered && sessionBus.registerObject(
        QStringLiteral("/org/lamersparky/LamerAI"), &popup, QDBusConnection::ExportAdaptors);
    if (!objectRegistered)
        QTextStream(stderr) << "lamer-ai: could not register the Plasma widget D-Bus service: "
                            << sessionBus.lastError().message() << '\n';
#endif
    // A background instance is the shared service for the Plasma widget.
    // The widget already provides the panel entry point, so do not add a
    // duplicate notification-area icon for that service process.
    const bool backgroundService = parser.isSet(backgroundOption);
    if (!backgroundService && QSystemTrayIcon::isSystemTrayAvailable()) {
        popup.showTrayIcon();
    } else if (!backgroundService) {
        QTextStream(stderr) << "lamer-ai: no system tray is available; continuing with the main window only.\n";
    }

    // The main window uses Qt::Tool (see AssistantPopup) so it does not create
    // a separate task-manager entry alongside the native Plasma applet.
    if (!backgroundService)
        popup.showWindow();
    return app.exec();
}
