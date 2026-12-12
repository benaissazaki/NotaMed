#include "AppServices.h"
#include "LogFile.h"
#include "SingleInstance.h"
#include "data/Database.h"
#include "data/FileStore.h"
#include "data/Migrator.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSysInfo>
#include <QtQml/qqmlextensionplugin.h>

#include <exception>
#include <memory>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

// QML modules are static libraries: import their plugins explicitly.
Q_IMPORT_QML_PLUGIN(NotaMed_ThemePlugin)
Q_IMPORT_QML_PLUGIN(NotaMed_StylePlugin)
Q_IMPORT_QML_PLUGIN(NotaMed_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(NotaMed_AppPlugin)

namespace {

// Opening NotaMed again shows `window`, the one already open.
void showWhenStartedAgain(const notamed::app::SingleInstance& instance, QQuickWindow* window)
{
    QObject::connect(&instance, &notamed::app::SingleInstance::startedAgain, window, [window] {
        window->setWindowStates(window->windowStates() & ~Qt::WindowMinimized);
        window->raise();
        window->requestActivate();
    });
}

// Says why NotaMed cannot open, instead of the application, until the window is closed.
int showStartupError(const notamed::app::SingleInstance& instance, const std::exception& error)
{
    const bool tooNew = dynamic_cast<const notamed::data::DatabaseTooNewError*>(&error) != nullptr;
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("tooNew"), tooNew},
                                 {QStringLiteral("details"), QString::fromUtf8(error.what())}});
    engine.loadFromModule("NotaMed.App", "StartupError");
    if (auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().value(0))) {
        showWhenStartedAgain(instance, window);
        QGuiApplication::exec();
    }
    return 1;
}

} // namespace

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    // Held while NotaMed runs: the installer asks to close it first (AppMutex in
    // packaging/windows/installer.iss).
    CreateMutexW(nullptr, FALSE, L"NotaMedRunning");
#endif
    // Technical names decide where data and settings live: keep them stable even if
    // the product name changes. The visible name is the display name.
    QGuiApplication::setOrganizationName(QStringLiteral("notamed"));
    QGuiApplication::setApplicationName(QStringLiteral("notamed"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("NotaMed"));
    QGuiApplication::setApplicationVersion(QStringLiteral(NOTAMED_VERSION));
    // Matches packaging/linux/notamed.desktop, so Wayland desktops show the right icon.
    QGuiApplication::setDesktopFileName(QStringLiteral("notamed"));
    QIcon icon;
    for (const int size : {16, 24, 32, 48, 64, 128, 256, 512}) {
        icon.addFile(QStringLiteral(":/icons/app-%1.png").arg(size), QSize(size, size));
    }
    QGuiApplication::setWindowIcon(icon);

    // Opened twice (a double double-click, or forgotten behind another window): show the
    // NotaMed already running instead.
    const QString dataDirectory = notamed::data::FileStore::defaultDataDirectory();
    notamed::app::SingleInstance instance(dataDirectory);
    if (!instance.start()) {
        return 0;
    }
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &instance,
                     &notamed::app::SingleInstance::stop);

    const notamed::app::LogFile log(notamed::app::LogFile::pathIn(dataDirectory));
    qInfo("NotaMed %s started on %s", NOTAMED_VERSION, qPrintable(QSysInfo::prettyProductName()));

    QQuickStyle::setStyle(QStringLiteral("NotaMed.Style"));

    std::unique_ptr<notamed::data::Database> database;
    try {
        database =
            std::make_unique<notamed::data::Database>(notamed::data::Database::defaultFilePath());
        notamed::data::Migrator(database->connection())
            .migrate(notamed::data::Migrator::loadFromDirectory());
    } catch (const std::exception& e) {
        qCritical("Cannot open the database: %s", e.what());
        return showStartupError(instance, e);
    }

    // The vendor's licence public key, embedded when NOTAMED_ENABLE_LICENSING is on.
    const QByteArray licenseKey = QByteArray::fromHex(NOTAMED_LICENSE_PUBLIC_KEY);
    notamed::app::AppServices services(*database, dataDirectory, licenseKey);
    notamed::app::AppServices::setInstance(&services);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("NotaMed.App", "Main");

    // Backups: at startup, once a day (PCs are often switched off without quitting), and on
    // quitting. The first one waits for the window to be on screen.
    const notamed::app::BackupManager* backups = services.backups();
    if (auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().value(0))) {
        QObject::connect(
            window, &QQuickWindow::frameSwapped, backups, &notamed::app::BackupManager::backUpIfDue,
            static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::SingleShotConnection));
        showWhenStartedAgain(instance, window);
    }
    QObject::connect(&app, &QCoreApplication::aboutToQuit, backups,
                     &notamed::app::BackupManager::backUpNow);

    const int result = QGuiApplication::exec();
    qInfo("NotaMed closed");
    return result;
}
