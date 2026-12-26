# NotaMed

Patient records and prescriptions for a doctor's practice, as a simple desktop application.

NotaMed is made for general practitioners who want to stop writing prescriptions by hand,
without learning a complicated program. It runs entirely on the doctor's own computer: the
data stays in one file on that machine, with no account, no server and no internet connection.
The interface is in French.

![The patient list and a new patient's file](docs/guides/images/nouveau-patient.png)

## What it does

- **Patients.** A file for each patient, found by typing a name, a date of birth or a phone
  number.
- **Consultations.** Symptoms, diseases and the medicines prescribed, kept in the patient's
  file.
- **Medicines.** The list starts with the 5,400 medicines of Algeria's official nomenclature
  (see [The medicine list](#the-medicine-list)). The doctor can add their own, rename or remove
  any of them, or take the whole official list out and put it back (Réglages › Ordonnances).
  Typing a few letters, or a dose such as `5mg`, finds the right one.
- **Prescriptions.** Printed on A5 (half a page) or A4, under the doctor's name, speciality,
  address and logo, in black or the colour of their choice.
- **Renewing.** One click starts a new consultation with the medicines of the patient's latest
  prescription.
- **Backups.** A copy of all the data is saved every day in a folder the doctor chooses, such as
  a USB stick, and can be restored from Réglages.
- **Password** (optional). Encrypts the data and the backups, from Réglages › Sécurité: NotaMed
  asks for it each time it opens. A recovery code, printed when it is turned on, opens them if
  the password is forgotten. Without either, nobody can.
- **Shortcuts** for the usual actions: `Ctrl+N` new, `Ctrl+F` search, `Ctrl+S` save,
  `Ctrl+P` print, `Ctrl+Tab` change tab.

[The doctor's guide](docs/guides/guide-medecin.pdf) (in French, two pages) shows the steps with
screenshots.

## Install

On Windows 10 or later (64-bit), download `NotaMed-Setup-<version>.exe` from the
[releases](../../releases), run it and follow the steps. Nothing else is needed.

The data lives in the user's application data folder, under `notamed`. A support report (from
Réglages, then Support) gathers what is needed to find a problem, without any patient's
information.

## Build from source

You need Qt 6.9 or later (Quick, Quick Controls 2, Pdf, Linguist Tools), CMake 3.25 or later,
Ninja and a C++20 compiler. Windows 10 is the oldest system supported, so Qt 6.12 is the
newest version that runs there. The other libraries are downloaded when CMake configures the
project, each pinned by its hash.

    cmake --preset debug
    cmake --build --preset debug
    ctest --preset debug            # also: --preset debug-asan, with the sanitizers

    cmake --build --preset debug --target all_qmllint      # QML lint
    cmake --build --preset debug --target NotaMed_lupdate  # update translations/app_fr.ts

Run `build/debug/src/app/notamed` to start it. Setting `NOTAMED_SCREENSHOT_DIR` to a folder
before running `build/debug/tests/app/tst_app` saves a screenshot of every screen there.

### Windows installer

CI builds `NotaMed-Setup-<version>.exe` on every push (the `NotaMed-Setup` file of the run on
GitHub), then installs, updates and uninstalls it. On a Windows PC with Qt, MSVC and Inno
Setup 6:

    cmake --preset release
    cmake --build --preset release
    cmake --install build/release --component app --prefix C:/full/path/to/notamed/dist
    ISCC packaging/windows/installer.iss

## How it is built

C++20, Qt 6 with QML, and SQLite through [SQLiteCpp](https://github.com/SRombauts/SQLiteCpp).
The code is in four layers (domain, data, printing, interface), each tested on its own, and
the whole interface is tested by loading the real QML offscreen.

- [ARCHITECTURE.md](ARCHITECTURE.md): the layers, the database and its migrations, and the
  decisions behind them. Read it first.
- [docs/adding-a-section.md](docs/adding-a-section.md): adding a page to the sidebar, from the
  domain up to the tests.

Changes to the database are migrations in `src/data/migrations`, run once each when the
application starts. A released migration is never edited.

## Migrating from CSV

`notamed_import` (in `bin`, next to NotaMed, with no shortcut) adds patients and consultations
from CSV files, to move a practice over from another system. The doctor does not need it.
Close NotaMed first, then run it from a terminal:

    notamed_import --patients patients.csv --consultations consultations.csv            # dry run
    notamed_import --patients patients.csv --consultations consultations.csv --commit   # import

Without `--commit` nothing is written: it imports into a copy and reports what it would do.
With it, the database is first saved as `notamed.sqlite.before-import`. `--db FILE` picks
another database. It refuses to run while NotaMed is open, and when the database already has
patients (running it twice would duplicate them) unless `--add-to-existing` is given. When the
data is protected by a password, it asks for it (or for the recovery code), and the copies it
makes are encrypted too.

A row that cannot be stored (bad date, missing name, unknown or repeated `ref`) is reported
with its row number and reason, never the patient's data, and skipped; the exit code is then 1.
The import is all or nothing for anything else: if the database fails partway, nothing is
written.

Files are UTF-8 (in Excel: "CSV UTF-8"; others are refused) with a header row and commas (quotes may hold commas and line breaks). Dates
are `YYYY-MM-DD`.

- `patients.csv`: `ref,last_name,first_name,birth_date,address,phone,insertion_date`. `ref` is
  any unique key from the old system; it only links consultations and is not stored. An empty
  `birth_date` means unknown; an empty `insertion_date` becomes that of the patient's first
  consultation, else today.
- `consultations.csv`: `patient_ref,date,symptoms,diseases,medications`. `medications` is
  `name|quantity|duration;name|quantity` (quantity and duration may be left out). A name not in the medicine list is added to it.

## The medicine list

`src/data/migrations/0007_official_medications.sql` adds the medicines registered in Algeria
(5,400). It is made from the Algerian ministry's Excel file of registered products (the
*nomenclature*, version of August 2026) by `tools/medications_migration.py`, which spells out
the abbreviations of the forms and puts the doses in a uniform shape:

    tools/medications_migration.py NOMENCLATURE.xlsx src/data/migrations/0007_official_medications.sql

The script needs Python 3 and `openpyxl`. For a newer list, make a new migration with only the
medicines that are not in the earlier ones, never an edit of this one: a medicine that a doctor
has renamed or removed is not touched by a migration that holds only what is new. It must add
nothing where the official list was taken out (`MedicationRepository::official()`), and its
medicines must be known there as official too.

## Releasing a version

    make version V=1.2.1        # changes CMakeLists.txt: commit it, merge into master
    git tag v1.2.1
    git push origin master v1.2.1

Once every test has passed, CI creates the GitHub release with its installer.

A new library, font or Qt version also changes the legal notices in `packaging/licenses` (for
Qt: `tools/qt_notices.py`); the installer ships them in the `licenses` folder.
