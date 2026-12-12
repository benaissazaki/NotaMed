#include "data/Migrator.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Transaction.h>
#include <algorithm>
#include <ranges>

namespace cabinet::data {

namespace {

void sortAndValidate(std::vector<Migration>& migrations)
{
    std::ranges::sort(migrations, {}, &Migration::version);

    for (std::size_t i = 0; i < migrations.size(); ++i) {
        const Migration& m = migrations[i];
        if (m.version <= 0) {
            throw MigrationError("Invalid migration version " + std::to_string(m.version) + " (" +
                                 m.name.toStdString() + ")");
        }
        if (i > 0 && migrations[i - 1].version == m.version) {
            throw MigrationError("Duplicate migration version " + std::to_string(m.version));
        }
    }
}

} // namespace

Migrator::Migrator(SQLite::Database& db)
    : m_db(db)
{
}

std::vector<Migration> Migrator::loadFromDirectory(const QString& directory)
{
    static const QRegularExpression pattern(QStringLiteral(R"(^(\d+)_\w+\.sql$)"));

    const QDir dir(directory);
    if (!dir.exists()) {
        throw MigrationError("Migrations directory not found: " + directory.toStdString());
    }

    std::vector<Migration> migrations;
    const QStringList files = dir.entryList({QStringLiteral("*.sql")}, QDir::Files, QDir::Name);
    for (const QString& fileName : files) {
        const QRegularExpressionMatch match = pattern.match(fileName);
        if (!match.hasMatch()) {
            throw MigrationError("Invalid migration file name: " + fileName.toStdString());
        }

        QFile file(dir.filePath(fileName));
        if (!file.open(QIODevice::ReadOnly)) {
            throw MigrationError("Cannot read migration: " + fileName.toStdString());
        }

        migrations.push_back({
            .version = match.captured(1).toInt(),
            .name = fileName,
            .sql = file.readAll().toStdString(),
        });
    }

    sortAndValidate(migrations);
    return migrations;
}

int Migrator::currentVersion() const
{
    return m_db.execAndGet("PRAGMA user_version").getInt();
}

int Migrator::migrate(std::vector<Migration> migrations)
{
    sortAndValidate(migrations);

    const int current = currentVersion();
    const int latest = migrations.empty() ? 0 : migrations.back().version;
    if (current > latest) {
        throw DatabaseTooNewError("Database schema version " + std::to_string(current) +
                                  " is newer than this application supports (" +
                                  std::to_string(latest) + ")");
    }

    int applied = 0;
    for (const Migration& migration : migrations) {
        if (migration.version <= current) {
            continue;
        }
        try {
            SQLite::Transaction transaction(m_db, SQLite::TransactionBehavior::IMMEDIATE);
            m_db.exec(migration.sql);
            m_db.exec("PRAGMA user_version = " + std::to_string(migration.version));
            transaction.commit();
        } catch (const SQLite::Exception& e) {
            throw MigrationError("Migration " + migration.name.toStdString() +
                                 " failed: " + e.what());
        }
        ++applied;
    }
    return applied;
}

} // namespace cabinet::data
