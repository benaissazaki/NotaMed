#pragma once

#include "AppServices.h"
#include "data/Database.h"
#include "data/Migrator.h"

#include <QCoreApplication>
#include <QSettings>
#include <QTemporaryDir>

#include <memory>

// An in-memory database with every migration, AppServices registered as the instance,
// and settings and data files isolated in temporary directories. Pass a licence public
// key to test a build that requires a licence.
struct TestEnvironment
{
    QTemporaryDir settingsDir;
    QTemporaryDir filesDir;
    QTemporaryDir backupDir; // never the real Documents/Cabinet
    std::unique_ptr<cabinet::data::Database> db;
    std::unique_ptr<cabinet::app::AppServices> services;

    explicit TestEnvironment(const QByteArray& licensePublicKey = {})
    {
        QCoreApplication::setOrganizationName(QStringLiteral("cabinet-tests"));
        QCoreApplication::setApplicationName(QStringLiteral("cabinet-tests"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
        if (!settingsDir.isValid() || !filesDir.isValid() || !backupDir.isValid()) {
            qFatal("Cannot create the test folders"); // never fall back to the real ones
        }
        QSettings().setValue(QStringLiteral("backup/folder"), backupDir.path());

        db = std::make_unique<cabinet::data::Database>(cabinet::data::Database::inMemory());
        cabinet::data::Migrator(db->connection())
            .migrate(cabinet::data::Migrator::loadFromDirectory());
        services =
            std::make_unique<cabinet::app::AppServices>(*db, filesDir.path(), licensePublicKey);
        cabinet::app::AppServices::setInstance(services.get());
    }

    ~TestEnvironment() { cabinet::app::AppServices::setInstance(nullptr); }

    TestEnvironment(const TestEnvironment&) = delete;
    TestEnvironment& operator=(const TestEnvironment&) = delete;
};
