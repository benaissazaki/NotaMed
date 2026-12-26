#include "AppServices.h"
#include "BackupSettings.h"
#include "LogFile.h"
#include "SingleInstance.h"
#include "Unlocker.h"
#include "data/Backups.h"
#include "data/Database.h"
#include "data/FileStore.h"
#include "data/Migrator.h"

#include <QEventLoop>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSysInfo>
#include <QtQml/qqmlextensionplugin.h>

#include <exception>
#include <memory>
#include <optional>
#include <stdexcept>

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

// Asks for the password of the encrypted database, until it is given or the window is closed.
std::optional<notamed::data::Encryption> askPassword(const notamed::app::SingleInstance& instance,
                                                     const notamed::data::KeyLock& lock,
                                                     const QString& keyFile)
{
    notamed::app::Unlocker unlocker(lock, keyFile);
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("unlocker"), QVariant::fromValue(&unlocker)}});
    engine.loadFromModule("NotaMed.App", "UnlockWindow");
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().value(0));
    if (window == nullptr) {
        throw std::runtime_error("Cannot ask for the password");
    }
    showWhenStartedAgain(instance, window);
    // Its own loop: closing this window must not quit the application before it starts.
    QGuiApplication::setQuitOnLastWindowClosed(false);
    QEventLoop loop;
    QObject::connect(&unlocker, &notamed::app::Unlocker::unlocked, &loop, &QEventLoop::quit);
    QObject::connect(window, &QWindow::visibleChanged, &loop, [&loop](bool visible) {
        if (!visible) {
            loop.quit();
        }
    });
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, &loop, &QEventLoop::quit);
    loop.exec();
    window->hide();
    QGuiApplication::setQuitOnLastWindowClosed(true);
    return unlocker.encryption();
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
        using notamed::data::Database;
        const QString path = Database::defaultFilePath();
        if (Database::isEncrypted(path)) {
            const QString keyFile = Database::keyFilePath(path);
            auto lock = notamed::data::KeyLock::load(keyFile);
            const bool keyFileLost = !lock;
            if (keyFileLost) { // the backups have it too
                lock = notamed::data::latestLock(
                    {notamed::app::BackupSettings().folder(),
                     notamed::app::AppServices::fallbackBackupFolder(dataDirectory)});
            }
            if (!lock) {
                throw std::runtime_error("The database is damaged, or its key file is missing");
            }
            const auto encryption = askPassword(instance, *lock, keyFile);
            if (!encryption) {
                return 0; // closed without the password
            }
            database = std::make_unique<Database>(path, *encryption);
            if (keyFileLost) { // only now: the lock is the right one
                qWarning("The key file was lost: written again from a backup");
                encryption->lock.save(keyFile);
            }
        } else {
            database = std::make_unique<Database>(path);
        }
        notamed::data::Migrator(database->connection())
            .migrate(notamed::data::Migrator::loadFromDirectory());
    } catch (const std::exception& e) {
        qCritical("Cannot open the database: %s", e.what());
        return showStartupError(instance, e);
    }

    notamed::app::AppServices services(*database, dataDirectory);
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
