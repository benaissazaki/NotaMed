#pragma once

#include "AppServices.h"
#include "data/Database.h"
#include "data/Migrator.h"

#include <QCoreApplication>
#include <QSettings>
#include <QTemporaryDir>

#include <SQLiteCpp/Database.h>
#include <memory>

// An in-memory database with every migration, AppServices registered as the instance,
// and settings and data files isolated in temporary directories.
struct TestEnvironment
{
    QTemporaryDir settingsDir;
    QTemporaryDir filesDir;
    QTemporaryDir backupDir; // never the real Documents/NotaMed
    std::unique_ptr<notamed::data::Database> db;
    std::unique_ptr<notamed::app::AppServices> services;

    // `onDisk`: in a file of filesDir, as the application's (encryption needs one).
    explicit TestEnvironment(bool onDisk = false)
    {
        QCoreApplication::setOrganizationName(QStringLiteral("notamed-tests"));
        QCoreApplication::setApplicationName(QStringLiteral("notamed-tests"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
        if (!settingsDir.isValid() || !filesDir.isValid() || !backupDir.isValid()) {
            qFatal("Cannot create the test folders"); // never fall back to the real ones
        }
        QSettings().setValue(QStringLiteral("backup/folder"), backupDir.path());

        db = std::make_unique<notamed::data::Database>(
            onDisk ? filesDir.filePath(QStringLiteral("notamed.sqlite"))
                   : notamed::data::Database::inMemory());
        notamed::data::Migrator(db->connection())
            .migrate(notamed::data::Migrator::loadFromDirectory());
        // Without the official medications, so that each test knows the list it has.
        db->connection().exec("DELETE FROM medication");
        services = std::make_unique<notamed::app::AppServices>(*db, filesDir.path());
        notamed::app::AppServices::setInstance(services.get());
    }

    ~TestEnvironment() { notamed::app::AppServices::setInstance(nullptr); }

    TestEnvironment(const TestEnvironment&) = delete;
    TestEnvironment& operator=(const TestEnvironment&) = delete;
};
