#include "AppServices.h"
#include "SingleInstance.h"
#include "data/Database.h"
#include "data/FileStore.h"
#include "data/Migrator.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtQml/qqmlextensionplugin.h>

#include <exception>
#include <memory>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

// QML modules are static libraries: import their plugins explicitly.
Q_IMPORT_QML_PLUGIN(Cabinet_ThemePlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_StylePlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_AppPlugin)

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    // Held while Cabinet runs: the installer asks to close it first (AppMutex in
    // packaging/windows/installer.iss).
    CreateMutexW(nullptr, FALSE, L"CabinetRunning");
#endif
    // Technical names decide where data and settings live: keep them stable even if
    // the product name changes. The visible name is the display name.
    QGuiApplication::setOrganizationName(QStringLiteral("cabinet"));
    QGuiApplication::setApplicationName(QStringLiteral("cabinet"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Cabinet"));
    QGuiApplication::setApplicationVersion(QStringLiteral(CABINET_VERSION));
    // Matches packaging/linux/cabinet.desktop, so Wayland desktops show the right icon.
    QGuiApplication::setDesktopFileName(QStringLiteral("cabinet"));
    QIcon icon;
    for (const int size : {16, 24, 32, 48, 64, 128, 256, 512}) {
        icon.addFile(QStringLiteral(":/icons/app-%1.png").arg(size), QSize(size, size));
    }
    QGuiApplication::setWindowIcon(icon);

    // Opened twice (a double double-click, or forgotten behind another window): show the
    // Cabinet already running instead.
    const QString dataDirectory = cabinet::data::FileStore::defaultDataDirectory();
    cabinet::app::SingleInstance instance(dataDirectory);
    if (!instance.start()) {
        return 0;
    }
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &instance,
                     &cabinet::app::SingleInstance::stop);

    std::unique_ptr<cabinet::data::Database> database;
    try {
        database =
            std::make_unique<cabinet::data::Database>(cabinet::data::Database::defaultFilePath());
        cabinet::data::Migrator(database->connection())
            .migrate(cabinet::data::Migrator::loadFromDirectory());
    } catch (const std::exception& e) {
        qCritical("Cannot open the database: %s", e.what());
        return 1;
    }

    // The vendor's licence public key, embedded when CABINET_ENABLE_LICENSING is on.
    const QByteArray licenseKey = QByteArray::fromHex(CABINET_LICENSE_PUBLIC_KEY);
    cabinet::app::AppServices services(*database, dataDirectory, licenseKey);
    cabinet::app::AppServices::setInstance(&services);

    QQuickStyle::setStyle(QStringLiteral("Cabinet.Style"));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Cabinet.App", "Main");

    // Backups: at startup, once a day (PCs are often switched off without quitting), and on
    // quitting. The first one waits for the window to be on screen.
    const cabinet::app::BackupManager* backups = services.backups();
    if (auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().value(0))) {
        QObject::connect(
            window, &QQuickWindow::frameSwapped, backups, &cabinet::app::BackupManager::backUpIfDue,
            static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::SingleShotConnection));
        QObject::connect(&instance, &cabinet::app::SingleInstance::startedAgain, window, [window] {
            window->setWindowStates(window->windowStates() & ~Qt::WindowMinimized);
            window->raise();
            window->requestActivate();
        });
    }
    QObject::connect(&app, &QCoreApplication::aboutToQuit, backups,
                     &cabinet::app::BackupManager::backUpNow);

    return QGuiApplication::exec();
}
