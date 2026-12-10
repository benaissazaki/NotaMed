#include "AppServices.h"
#include "data/Database.h"
#include "data/FileStore.h"
#include "data/Migrator.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QtQml/qqmlextensionplugin.h>

#include <exception>
#include <memory>

// QML modules are static libraries: import their plugins explicitly.
Q_IMPORT_QML_PLUGIN(Cabinet_ThemePlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_StylePlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_ComponentsPlugin)
Q_IMPORT_QML_PLUGIN(Cabinet_AppPlugin)

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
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

    std::unique_ptr<cabinet::data::Database> database;
    try {
        database = std::make_unique<cabinet::data::Database>(cabinet::data::Database::defaultFilePath());
        cabinet::data::Migrator(database->connection())
            .migrate(cabinet::data::Migrator::loadFromDirectory());
    } catch (const std::exception& e) {
        qCritical("Cannot open the database: %s", e.what());
        return 1;
    }

    // The vendor's licence public key, embedded when CABINET_ENABLE_LICENSING is on.
    const QByteArray licenseKey = QByteArray::fromHex(CABINET_LICENSE_PUBLIC_KEY);
    cabinet::app::AppServices services(*database, cabinet::data::FileStore::defaultDataDirectory(),
                                    licenseKey);
    cabinet::app::AppServices::setInstance(&services);

    QQuickStyle::setStyle(QStringLiteral("Cabinet.Style"));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Cabinet.App", "Main");

    return QGuiApplication::exec();
}
