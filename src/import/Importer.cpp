#include "Importer.h"

#include "Csv.h"
#include "core/domain/Consultation.h"
#include "core/domain/Patient.h"
#include "data/repositories/ConsultationRepository.h"
#include "data/repositories/PatientRepository.h"

#include <QHash>
#include <QSet>

#include <SQLiteCpp/Transaction.h>

namespace notamed::import {

namespace {

const char* name(core::PatientProblem problem)
{
    using P = core::PatientProblem;
    switch (problem) {
    case P::MissingLastName:
        return "MissingLastName";
    case P::MissingFirstName:
        return "MissingFirstName";
    case P::BirthDateInFuture:
        return "BirthDateInFuture";
    case P::BirthDateTooOld:
        return "BirthDateTooOld";
    case P::MissingInsertionDate:
        return "MissingInsertionDate";
    case P::InsertionDateInFuture:
        return "InsertionDateInFuture";
    case P::InvalidPhone:
        return "InvalidPhone";
    }
    return "?";
}

const char* name(core::ConsultationProblem problem)
{
    using P = core::ConsultationProblem;
    switch (problem) {
    case P::MissingDate:
        return "MissingDate";
    case P::DateInFuture:
        return "DateInFuture";
    case P::LineWithoutMedication:
        return "LineWithoutMedication";
    }
    return "?";
}

template <typename Problem>
QString describe(const std::vector<Problem>& problems)
{
    QStringList names;
    for (const Problem problem : problems) {
        names << QString::fromLatin1(name(problem));
    }
    return names.join(u", ");
}

// Reads a CSV file, naming it in the error.
CsvTable readTable(const QString& file, const QByteArray& data)
{
    try {
        return parseCsv(data);
    } catch (const CsvError& e) {
        throw CsvError((file + ": " + e.what()).toStdString());
    }
}

// One CSV file, with the columns the importer reads found by name.
struct Columns
{
    QString file;
    const CsvTable& table;

    [[nodiscard]] int require(const QString& column) const
    {
        const int index = table.column(column);
        if (index < 0) {
            throw CsvError(
                QStringLiteral("%1 has no column \"%2\"").arg(file, column).toStdString());
        }
        return index;
    }
};

// Empty text: no date. Returns false for text that is not an ISO date.
bool parseDate(const QString& text, QDate& date)
{
    date = {};
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return true;
    }
    date = QDate::fromString(trimmed, Qt::ISODate);
    return date.isValid();
}

std::vector<core::ConsultationLine> parseLines(const QString& cell)
{
    std::vector<core::ConsultationLine> lines;
    for (const QString& part : cell.split(u';', Qt::SkipEmptyParts)) {
        const QStringList fields = part.split(u'|'); // name, then quantity and duration
        core::ConsultationLine line;
        line.medicationName = fields.value(0);
        line.quantity = fields.value(1);
        line.duration = fields.value(2);
        lines.push_back(line);
    }
    return lines;
}

int countMedications(data::Database& db)
{
    return db.connection().execAndGet("SELECT count(*) FROM medication").getInt();
}

struct PendingConsultation
{
    int row; // as the user counts them in the file: the header is row 1
    QString patientRef;
    core::Consultation consultation;
};

} // namespace

ImportReport importCsv(data::Database& db, const QByteArray& patientsCsv,
                       const QByteArray& consultationsCsv, const QDate& today)
{
    ImportReport report;
    const QString patientsFile = QStringLiteral("patients.csv");
    const QString consultationsFile = QStringLiteral("consultations.csv");

    // Read both files first: a patient without an insertion date gets that of their first
    // consultation.
    const CsvTable patientsTable = readTable(patientsFile, patientsCsv);
    const Columns pc{patientsFile, patientsTable};
    const int pRef = pc.require(QStringLiteral("ref"));
    const int pLast = pc.require(QStringLiteral("last_name"));
    const int pFirst = pc.require(QStringLiteral("first_name"));
    const int pBirth = pc.require(QStringLiteral("birth_date"));
    const int pAddress = pc.require(QStringLiteral("address"));
    const int pPhone = pc.require(QStringLiteral("phone"));
    const int pInsertion = pc.require(QStringLiteral("insertion_date"));

    std::vector<PendingConsultation> pending;
    QHash<QString, QDate> firstConsultation;
    if (!consultationsCsv.trimmed().isEmpty()) {
        const CsvTable table = readTable(consultationsFile, consultationsCsv);
        const Columns cc{consultationsFile, table};
        const int cRef = cc.require(QStringLiteral("patient_ref"));
        const int cDate = cc.require(QStringLiteral("date"));
        const int cSymptoms = cc.require(QStringLiteral("symptoms"));
        const int cDiseases = cc.require(QStringLiteral("diseases"));
        const int cMedications = cc.require(QStringLiteral("medications"));
        int row = 1;
        for (const QStringList& cells : table.rows) {
            ++row;
            PendingConsultation item{
                .row = row, .patientRef = cells[cRef].trimmed(), .consultation = {}};
            if (!parseDate(cells[cDate], item.consultation.date)) {
                report.errors << QStringLiteral("%1 row %2: the date is not YYYY-MM-DD")
                                     .arg(consultationsFile)
                                     .arg(row);
                continue;
            }
            item.consultation.symptoms = cells[cSymptoms];
            item.consultation.diseases = cells[cDiseases];
            item.consultation.lines = parseLines(cells[cMedications]);
            // A date in the future is not a patient's start: that consultation is rejected below.
            if (item.consultation.date.isValid() && item.consultation.date <= today) {
                const QDate known = firstConsultation.value(item.patientRef);
                if (!known.isValid() || item.consultation.date < known) {
                    firstConsultation.insert(item.patientRef, item.consultation.date);
                }
            }
            pending.push_back(std::move(item));
        }
    }

    // All or nothing: a database failure (not a bad row) undoes the whole import.
    SQLite::Transaction transaction(db.connection());
    const int medicationsBefore = countMedications(db);
    data::PatientRepository patients(db.connection());
    data::ConsultationRepository consultations(db.connection());

    QHash<QString, QUuid> ids;
    QSet<QString> ambiguous; // refs used by several rows: their consultations are not filed
    QSet<QString> seen;      // every ref, also of rows rejected: it must not be reused
    int row = 1;
    for (const QStringList& cells : patientsTable.rows) {
        ++row;
        const QString ref = cells[pRef].trimmed();
        const auto fail = [&](const QString& why) {
            report.errors << QStringLiteral("%1 row %2: %3").arg(patientsFile).arg(row).arg(why);
        };
        if (ref.isEmpty() || seen.contains(ref)) {
            fail(ref.isEmpty() ? QStringLiteral("no ref") : QStringLiteral("ref used twice"));
            if (!ref.isEmpty()) {
                ambiguous.insert(ref);
            }
            continue;
        }
        seen.insert(ref);
        core::Patient patient;
        patient.lastName = cells[pLast];
        patient.firstName = cells[pFirst];
        patient.address = cells[pAddress];
        patient.phone = cells[pPhone];
        if (!parseDate(cells[pBirth], patient.birthDate) ||
            !parseDate(cells[pInsertion], patient.insertionDate)) {
            fail(QStringLiteral("a date is not YYYY-MM-DD"));
            continue;
        }
        if (!patient.insertionDate.isValid()) {
            const QDate first = firstConsultation.value(ref);
            patient.insertionDate = first.isValid() ? first : today;
        }
        try {
            ids.insert(ref, patients.create(patient, today).id);
            ++report.patients;
        } catch (const data::InvalidPatientError& e) {
            fail(describe(e.problems()));
        }
    }

    for (PendingConsultation& item : pending) {
        const auto fail = [&](const QString& why) {
            report.errors
                << QStringLiteral("%1 row %2: %3").arg(consultationsFile).arg(item.row).arg(why);
        };
        if (ambiguous.contains(item.patientRef)) {
            fail(QStringLiteral("patient_ref is used by several patients"));
            continue;
        }
        const auto id = ids.find(item.patientRef);
        if (id == ids.end()) {
            fail(QStringLiteral("no imported patient has this patient_ref"));
            continue;
        }
        item.consultation.patientId = *id;
        try {
            consultations.create(item.consultation, today);
            ++report.consultations;
        } catch (const data::InvalidConsultationError& e) {
            fail(describe(e.problems()));
        }
    }

    report.medicationsAdded = countMedications(db) - medicationsBefore;
    transaction.commit();
    return report;
}

} // namespace notamed::import
