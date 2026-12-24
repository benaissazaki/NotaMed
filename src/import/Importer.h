#pragma once

#include "data/Database.h"

#include <QByteArray>
#include <QDate>
#include <QStringList>

namespace notamed::import {

struct ImportReport
{
    int patients = 0;
    int consultations = 0;
    int medicationsAdded = 0;
    // One line per rejected row ("patients.csv row 3: MissingLastName"). Never holds what
    // a patient's file contains.
    QStringList errors;
};

// Adds the patients, then the consultations, of two CSV files (see README, "Migrating from
// CSV") to `db`, whose migrations are applied. A row that cannot be stored is reported and
// skipped. `consultationsCsv` may be empty. Throws CsvError for a file that cannot be read
// (no such column) and data::DataError for a database failure.
//
// patients.csv:      ref,last_name,first_name,birth_date,address,phone,insertion_date
// consultations.csv: patient_ref,date,symptoms,diseases,medications
//   medications: "name|quantity|duration;name|quantity"
ImportReport importCsv(data::Database& db, const QByteArray& patientsCsv,
                       const QByteArray& consultationsCsv, const QDate& today);

} // namespace notamed::import
