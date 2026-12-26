#include "EncryptionController.h"

#include "AppServices.h"
#include "PasswordRules.h"
#include "PrescriptionPrinter.h"
#include "data/Backups.h"
#include "data/Database.h"
#include "print/RecoverySheet.h"

#include <QFile>
#include <QPrinter>
#include <QSettings>
#include <QTimer>

#include <utility>

namespace notamed::app {

namespace {

constexpr QLatin1StringView kEncryptedKey("data/encrypted");
// What notamed_import adds to the name of the database, for its safety copy.
constexpr QLatin1StringView kBeforeImport(".before-import");

data::Database& database()
{
    return AppServices::instance()->database();
}

} // namespace

EncryptionController::EncryptionController(QObject* parent)
    : QObject(parent)
{
    findPlainBackups();
}

void EncryptionController::remember(bool encrypted)
{
    QSettings().setValue(kEncryptedKey, encrypted);
}

bool EncryptionController::knownToBeOff()
{
    return !QSettings().value(kEncryptedKey, true).toBool();
}

bool EncryptionController::enabled() const
{
    return database().encryption().has_value();
}

int EncryptionController::minimumLength()
{
    return PasswordRules::kMinimumLength;
}

bool EncryptionController::prepare(const QString& password, const QString& repeated)
{
    if (const QString problem = PasswordRules::problem(password, repeated); !problem.isEmpty()) {
        setError(problem);
        return false;
    }
    setError({});
    const data::EncryptionKey key = data::EncryptionKey::generate();
    data::KeyLock::Created created = data::KeyLock::create(key, password);
    m_prepared = data::Encryption{key, std::move(created.lock)};
    m_recoveryCode = std::move(created.recoveryCode);
    emit recoveryCodeChanged();
    return true;
}

bool EncryptionController::printCode()
{
    const PrescriptionPrinter prescriptions; // as it would print now
    if (prescriptions.printerName().isEmpty()) {
        setError(tr("No printer is installed on this computer. Write the code down."));
        return false;
    }
    QPrinter printer(QPrinter::HighResolution);
    printer.setPrinterName(prescriptions.printerName());
    printer.setPageSize(
        QPageSize(prescriptions.paper() == QStringLiteral("A4") ? QPageSize::A4 : QPageSize::A5));
    return printCodeOn(printer);
}

bool EncryptionController::printCodeOn(QPrinter& printer)
{
    const print::RecoverySheetData sheet{.code = m_recoveryCode,
                                         .date = QDate::currentDate(),
                                         .pageSize = printer.pageLayout().pageSize().id()};
    printer.setDocName(QStringLiteral("NotaMed"));
    printer.setPageOrientation(QPageLayout::Portrait);
    printer.setFullPage(true); // the document places itself from the edge of the paper
    if (m_recoveryCode.isEmpty() || !printer.isValid() ||
        !print::paintDocument(printer, print::recoverySheet(sheet))) {
        setError(tr("The code could not be printed. Check that the printer is on, or write the "
                    "code down."));
        return false;
    }
    setError({});
    return true;
}

bool EncryptionController::turnOn()
{
    if (!m_prepared) {
        return false;
    }
    try {
        database().encrypt(*m_prepared);
    } catch (const data::EncryptionError& e) {
        qWarning("Cannot turn encryption on: %s", e.what());
        setError(tr("Your data could not be encrypted. It was not changed."));
        return false;
    }
    qInfo("Encryption turned on");
    remember(true);
    forget();
    emit enabledChanged();
    AppServices::instance()->backups()->backUpNow();
    findPlainBackups();
    return true;
}

void EncryptionController::forget()
{
    setError({});
    m_prepared.reset();
    m_recoveryCode.fill(u' ');
    m_recoveryCode.clear();
    emit recoveryCodeChanged();
}

bool EncryptionController::check(const QString& password)
{
    const auto& encryption = database().encryption();
    if (!encryption || !encryption->lock.unlock(password)) {
        setError(tr("This is not the current password."));
        return false;
    }
    return true;
}

bool EncryptionController::turnOff(const QString& password)
{
    if (!check(password)) {
        return false;
    }
    try {
        database().decrypt();
    } catch (const data::EncryptionError& e) {
        qWarning("Cannot turn encryption off: %s", e.what());
        setError(tr("Your data could not be decrypted. It was not changed."));
        return false;
    }
    qInfo("Encryption turned off");
    remember(false);
    setError({});
    emit enabledChanged();
    AppServices::instance()->backups()->backUpNow();
    findPlainBackups();
    return true;
}

bool EncryptionController::changePassword(const QString& current, const QString& password,
                                          const QString& repeated)
{
    if (!check(current)) {
        return false;
    }
    if (const QString problem = PasswordRules::problem(password, repeated); !problem.isEmpty()) {
        setError(problem);
        return false;
    }
    try {
        database().changePassword(password);
    } catch (const data::EncryptionError& e) {
        qWarning("Cannot change the password: %s", e.what());
        setError(tr("The password could not be changed: the earlier one stays."));
        return false;
    }
    setError({});
    AppServices::instance()->backups()->backUpNow(); // today's opens with the new one
    return true;
}

void EncryptionController::findPlainBackups()
{
    m_plainBackups.clear();
    m_foreignBackups = 0;
    if (enabled()) {
        const BackupManager* backups = AppServices::instance()->backups();
        QStringList folders{BackupSettings().folder(), backups->fallbackFolder()};
        folders.removeDuplicates();
        for (const QString& folder : std::as_const(folders)) {
            const data::PlainBackups found = data::plainBackups(database(), folder);
            m_plainBackups << found.own;
            m_foreignBackups += static_cast<int>(found.foreign.size());
        }
        const QString beforeImport = database().filePath() + kBeforeImport;
        if (QFile::exists(beforeImport) && !data::Database::isEncrypted(beforeImport)) {
            m_plainBackups << beforeImport;
        }
    }
    emit plainBackupsChanged();
}

void EncryptionController::encryptBackups()
{
    if (m_encryptingBackups || !enabled()) {
        return;
    }
    m_failedBackups = 0;
    m_queue = m_plainBackups;
    m_encryptingBackups = true;
    emit plainBackupsChanged();
    QTimer::singleShot(0, this, &EncryptionController::encryptNextBackup);
}

void EncryptionController::encryptNextBackup()
{
    if (m_queue.isEmpty() || !enabled()) {
        m_encryptingBackups = false;
        findPlainBackups();
        return;
    }
    const QString file = m_queue.takeFirst();
    try {
        if (file.endsWith(kBeforeImport)) { // a database, not a backup
            data::Database(file).encrypt(*database().encryption());
        } else {
            data::encryptBackup(file, *database().encryption());
        }
        m_plainBackups.removeOne(file);
    } catch (const std::exception& e) {
        qWarning("Cannot encrypt an earlier backup: %s", e.what());
        ++m_failedBackups;
    }
    emit plainBackupsChanged();
    QTimer::singleShot(0, this, &EncryptionController::encryptNextBackup);
}

void EncryptionController::setError(const QString& error)
{
    if (error != m_error) {
        m_error = error;
        emit errorChanged();
    }
}

} // namespace notamed::app
