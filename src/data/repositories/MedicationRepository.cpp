#include "data/repositories/MedicationRepository.h"

#include "core/text/SearchNormalizer.h"
#include "data/Migrator.h"
#include "data/repositories/RepositorySupport.h"

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>
#include <algorithm>
#include <string>

namespace notamed::data {

using core::Medication;

namespace {

constexpr int kOfficialMigration = 7;
// Below this many of its 5,400 medications, the official list was removed.
constexpr int kOfficialPresent = 2700;
// The ids of that migration all start alike, like no other: their time is its fixed one.
constexpr auto kIsOfficial = "id GLOB '019fba9e-d800-7*' AND created_at = updated_at";
constexpr auto kIsPrescribed =
    "EXISTS (SELECT 1 FROM consultation_medication WHERE medication_id = medication.id)";

constexpr auto kColumns = "id, name, created_at, updated_at";

Medication read(const SQLite::Statement& row)
{
    Medication m;
    m.id = sql::toUuid(row.getColumn(0));
    m.name = sql::toQString(row.getColumn(1));
    m.createdAt = sql::toDateTime(row.getColumn(2));
    m.updatedAt = sql::toDateTime(row.getColumn(3));
    return m;
}

} // namespace

MedicationRepository::MedicationRepository(SQLite::Database& db)
    : m_db(db)
{
}

std::vector<Medication> MedicationRepository::list(const QString& search) const
{
    return detail::guarded([&] {
        const QStringList words = core::normalizeForSearch(search).split(u' ', Qt::SkipEmptyParts);
        std::string sql = std::string("SELECT ") + kColumns + " FROM medication";
        for (qsizetype i = 0; i < words.size(); ++i) {
            sql += i == 0 ? " WHERE " : " AND ";
            // A dose may be typed, or stored, without its space.
            sql += words.at(i).front().isDigit() ? "instr(replace(search_text, ' ', ''), ?) > 0"
                                                 : "instr(search_text, ?) > 0";
        }
        sql += words.isEmpty() ? " ORDER BY search_text"
                               : " ORDER BY instr(search_text, ?) <> 1, search_text";
        SQLite::Statement statement(m_db, sql);
        detail::bindWords(statement, words);
        if (!words.isEmpty()) {
            statement.bind(static_cast<int>(words.size()) + 1, sql::toSql(words.front()));
        }
        std::vector<Medication> medications;
        while (statement.executeStep()) {
            medications.push_back(read(statement));
        }
        return medications;
    });
}

std::optional<Medication> MedicationRepository::findById(const QUuid& id) const
{
    return detail::guarded([&]() -> std::optional<Medication> {
        SQLite::Statement statement(m_db, std::string("SELECT ") + kColumns +
                                              " FROM medication WHERE id = ?");
        statement.bind(1, sql::toSql(id));
        if (!statement.executeStep()) {
            return std::nullopt;
        }
        return read(statement);
    });
}

std::optional<Medication> MedicationRepository::findByName(const QString& name) const
{
    Medication wanted;
    wanted.name = name;
    return detail::guarded([&]() -> std::optional<Medication> {
        SQLite::Statement statement(m_db, std::string("SELECT ") + kColumns +
                                              " FROM medication WHERE search_text = ?");
        statement.bind(1, sql::toSql(core::searchText(core::normalized(wanted))));
        if (!statement.executeStep()) {
            return std::nullopt;
        }
        return read(statement);
    });
}

Medication MedicationRepository::findOrCreate(const QString& name)
{
    if (auto existing = findByName(name)) {
        return *existing;
    }
    Medication input;
    input.name = name;
    return create(input);
}

Medication MedicationRepository::create(const Medication& input)
{
    Medication m = checked(input);
    return detail::guarded([&] {
        m.id = QUuid::createUuidV7();
        m.createdAt = QDateTime::currentDateTimeUtc();
        SQLite::Statement statement(m_db,
                                    "INSERT INTO medication (id, name, search_text, created_at, "
                                    "updated_at) VALUES (?, ?, ?, ?, ?)");
        statement.bind(1, sql::toSql(m.id));
        statement.bind(2, sql::toSql(m.name));
        statement.bind(3, sql::toSql(core::searchText(m)));
        statement.bind(4, sql::toSql(m.createdAt));
        statement.bind(5, sql::toSql(m.createdAt));
        statement.exec();
        return *findById(m.id);
    });
}

Medication MedicationRepository::update(const Medication& input)
{
    const Medication m = checked(input);
    return detail::guarded([&] {
        SQLite::Statement statement(
            m_db, "UPDATE medication SET name = ?, search_text = ?, updated_at = ? WHERE id = ?");
        statement.bind(1, sql::toSql(m.name));
        statement.bind(2, sql::toSql(core::searchText(m)));
        statement.bind(3, sql::toSql(QDateTime::currentDateTimeUtc()));
        statement.bind(4, sql::toSql(m.id));
        if (statement.exec() == 0) {
            throw NotFoundError("No such medication");
        }
        return *findById(m.id);
    });
}

void MedicationRepository::remove(const QUuid& id)
{
    detail::guarded([&] {
        SQLite::Statement used(m_db,
                               "SELECT 1 FROM consultation_medication WHERE medication_id = ?");
        used.bind(1, sql::toSql(id));
        if (used.executeStep()) {
            throw InvalidMedicationError({core::MedicationProblem::InUse});
        }
        SQLite::Statement statement(m_db, "DELETE FROM medication WHERE id = ?");
        statement.bind(1, sql::toSql(id));
        if (statement.exec() == 0) {
            throw NotFoundError("No such medication");
        }
    });
}

OfficialMedications MedicationRepository::official() const
{
    return detail::guarded([&] {
        SQLite::Statement counts(m_db, std::string("SELECT count(*), total(") + kIsPrescribed +
                                           ") FROM medication WHERE " + kIsOfficial);
        counts.executeStep();
        const int all = counts.getColumn(0).getInt();
        const int prescribed = counts.getColumn(1).getInt();
        return OfficialMedications{.unused = all - prescribed,
                                   .prescribed = prescribed,
                                   .removed = all < kOfficialPresent};
    });
}

int MedicationRepository::removeOfficial()
{
    return detail::guarded([&] {
        return m_db.exec(std::string("DELETE FROM medication WHERE ") + kIsOfficial + " AND NOT " +
                         kIsPrescribed);
    });
}

int MedicationRepository::restoreOfficial()
{
    const std::vector<Migration> migrations = Migrator::loadFromDirectory();
    const auto list = std::ranges::find(migrations, kOfficialMigration, &Migration::version);
    return detail::guarded([&] { return m_db.exec(list->sql); }); // skips what is there
}

Medication MedicationRepository::checked(const Medication& input) const
{
    Medication m = core::normalized(input);
    if (auto problems = core::validate(m); !problems.empty()) {
        throw InvalidMedicationError(std::move(problems));
    }
    const bool taken = detail::guarded([&] {
        SQLite::Statement statement(m_db,
                                    "SELECT 1 FROM medication WHERE search_text = ? AND id <> ?");
        statement.bind(1, sql::toSql(core::searchText(m)));
        statement.bind(2, sql::toSql(m.id));
        return statement.executeStep();
    });
    if (taken) {
        throw InvalidMedicationError({core::MedicationProblem::DuplicateName});
    }
    return m;
}

} // namespace notamed::data
