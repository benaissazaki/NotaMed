// notamed_import: adds patients and consultations from CSV files to a NotaMed database.
// For migrating a practice from another system; the doctor does not need it. See README.
#include "Csv.h"
#include "Importer.h"
#include "data/Database.h"
#include "data/Migrator.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QTemporaryDir>
#include <QTextStream>

#include <exception>

using namespace notamed;

namespace {

QByteArray readFile(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error("Cannot read " + path.toStdString());
    }
    return file.readAll();
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    // The names of NotaMed itself, so that the default database is the app's.
    QCoreApplication::setOrganizationName(QStringLiteral("notamed"));
    QCoreApplication::setApplicationName(QStringLiteral("notamed"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Adds patients and consultations from CSV files to NotaMed's database.\n"
                       "Close NotaMed first. Without --commit nothing is written: the import runs "
                       "on a copy and reports what it would do."));
    parser.addHelpOption();
    parser.addOption({"db", "The database file (default: NotaMed's own).", "file"});
    parser.addOption({"patients",
                      "patients.csv: ref,last_name,first_name,birth_date,address,phone,"
                      "insertion_date",
                      "file"});
    parser.addOption({"consultations",
                      "consultations.csv: patient_ref,date,symptoms,diseases,"
                      "medications (name|quantity|duration;...)",
                      "file"});
    parser.addOption({"add-to-existing", "Import even though the database already has patients "
                                         "(running it twice would duplicate them)."});
    parser.addOption({"commit", "Write to the database, after saving it as <file>.before-import."});
    parser.process(app);

    QTextStream out(stdout);
    QTextStream err(stderr);
    if (!parser.isSet(QStringLiteral("patients"))) {
        err << "--patients is required (see --help)\n";
        return 2;
    }

    try {
        const QByteArray patientsCsv = readFile(parser.value(QStringLiteral("patients")));
        const QByteArray consultationsCsv =
            parser.isSet(QStringLiteral("consultations"))
                ? readFile(parser.value(QStringLiteral("consultations")))
                : QByteArray();
        const bool commit = parser.isSet(QStringLiteral("commit"));
        const QString dbPath = parser.isSet(QStringLiteral("db"))
                                   ? parser.value(QStringLiteral("db"))
                                   : data::Database::defaultFilePath();
        const bool exists = QFileInfo::exists(dbPath);

        // NotaMed holds this lock while it runs (see SingleInstance): importing under it
        // would write into a database in use. Held here too, so it cannot start meanwhile.
        QDir().mkpath(QFileInfo(dbPath).absolutePath());
        QLockFile lock(QFileInfo(dbPath).absoluteDir().filePath(QStringLiteral("notamed.lock")));
        lock.setStaleLockTime(0);
        if (!lock.tryLock(0)) {
            err << "NotaMed is open (or another import is running): close it first\n";
            return 2;
        }

        if (exists && data::Database::isEncrypted(dbPath)) {
            err << "This database is protected by a password (or damaged): nothing can be "
                   "imported into it.\n";
            return 2;
        }
        // Before anything is written, not even the safety copy.
        const int existing = exists ? data::Database(dbPath).state().patients : 0;
        if (existing > 0 && !parser.isSet(QStringLiteral("add-to-existing"))) {
            err << "The database already has " << existing
                << " patients: running the import again would duplicate them. Use "
                   "--add-to-existing if that is what you want.\n";
            return 2;
        }

        QTemporaryDir scratch;
        QString workPath = dbPath;
        if (!commit) {
            workPath = scratch.filePath(QStringLiteral("copy.sqlite"));
            if (exists) {
                data::Database(dbPath).backupTo(workPath);
            }
        } else if (exists) {
            const QString safety = dbPath + QStringLiteral(".before-import");
            if (QFileInfo::exists(safety)) {
                err << safety << " already exists: move it away first\n";
                return 2;
            }
            data::Database(dbPath).backupTo(safety);
            out << "Saved " << safety << "\n";
        }

        data::Database db(workPath);
        data::Migrator(db.connection()).migrate(data::Migrator::loadFromDirectory());
        const import::ImportReport report =
            import::importCsv(db, patientsCsv, consultationsCsv, QDate::currentDate());

        for (const QString& line : report.errors) {
            err << line << "\n";
        }
        out << (commit ? "Imported: " : "Would import: ") << report.patients << " patients, "
            << report.consultations << " consultations, " << report.medicationsAdded
            << " new medications. Rejected rows: " << report.errors.size() << "\n";
        if (!commit) {
            out << "Nothing was written. Add --commit to import.\n";
        }
        return report.errors.isEmpty() ? 0 : 1;
    } catch (const std::exception& e) {
        err << "Error: " << e.what() << "\n";
        return 2;
    }
}
