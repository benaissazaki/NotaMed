#pragma once

#include "data/Encryption.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <optional>

class QPrinter;

namespace notamed::app {

// Settings › Security: turns the encryption of the data on or off (see data/Encryption.h),
// changes the password, and encrypts the backups made before.
//
// Turning it on takes two steps, so that the recovery code is kept first: prepare(), then
// turnOn() or forget().
class EncryptionController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool enabled READ enabled NOTIFY enabledChanged FINAL)
    Q_PROPERTY(int minimumLength READ minimumLength CONSTANT FINAL)
    // The code to keep, between prepare() and turnOn(); else "".
    Q_PROPERTY(QString recoveryCode READ recoveryCode NOTIFY recoveryCodeChanged FINAL)
    // Why the last action failed; "" when it did not.
    Q_PROPERTY(QString error READ error NOTIFY errorChanged FINAL)
    // Backups that anyone can still read, while encryption is on.
    Q_PROPERTY(int plainBackups READ plainBackups NOTIFY plainBackupsChanged FINAL)
    // Others, with none of the patients of the data (another computer's): left as they are.
    Q_PROPERTY(int foreignBackups READ foreignBackups NOTIFY plainBackupsChanged FINAL)
    Q_PROPERTY(bool encryptingBackups READ encryptingBackups NOTIFY plainBackupsChanged FINAL)
    // How many could not be encrypted the last time.
    Q_PROPERTY(int failedBackups READ failedBackups NOTIFY plainBackupsChanged FINAL)

public:
    explicit EncryptionController(QObject* parent = nullptr);

    // Whether the data was encrypted when it was last open, kept in the settings: tells a damaged
    // plain database from an encrypted one whose key file is lost.
    static void remember(bool encrypted);
    // False when it was never open on this computer.
    [[nodiscard]] static bool knownToBeOff();

    [[nodiscard]] bool enabled() const;
    [[nodiscard]] static int minimumLength();
    [[nodiscard]] QString recoveryCode() const { return m_recoveryCode; }
    [[nodiscard]] QString error() const { return m_error; }
    [[nodiscard]] int plainBackups() const { return static_cast<int>(m_plainBackups.size()); }
    [[nodiscard]] int foreignBackups() const { return m_foreignBackups; }
    [[nodiscard]] bool encryptingBackups() const { return m_encryptingBackups; }
    [[nodiscard]] int failedBackups() const { return m_failedBackups; }

    // Checks the password and makes the recovery code. Nothing is encrypted yet.
    Q_INVOKABLE bool prepare(const QString& password, const QString& repeated);
    // Prints the recovery code, on the printer and paper of prescriptions.
    Q_INVOKABLE bool printCode();
    bool printCodeOn(QPrinter& printer); // set up as it is (a PDF file in tests)
    // Encrypts the data, then makes today's backup again, encrypted.
    Q_INVOKABLE bool turnOn();
    // Drops what prepare() made.
    Q_INVOKABLE void forget();

    // Both ask for the current password: the computer may have been left open.
    Q_INVOKABLE bool turnOff(const QString& password);
    Q_INVOKABLE bool changePassword(const QString& current, const QString& password,
                                    const QString& repeated);

    // Encrypts the backups counted by `plainBackups`, one at a time so that the window stays
    // alive. Those left when the settings are closed are counted again the next time.
    Q_INVOKABLE void encryptBackups();
    // Counts them again: in the chosen folder and the one on this computer, and the copy of the
    // database that notamed_import made.
    Q_INVOKABLE void findPlainBackups();
    Q_INVOKABLE void clearError() { setError({}); }

signals:
    void enabledChanged();
    void recoveryCodeChanged();
    void errorChanged();
    void plainBackupsChanged();

private:
    // False, with `error` set, when `password` is not the current one.
    bool check(const QString& password);
    void encryptNextBackup();
    void setError(const QString& error);

    std::optional<data::Encryption> m_prepared;
    QString m_recoveryCode;
    QString m_error;
    QStringList m_plainBackups;
    QStringList m_queue;
    bool m_encryptingBackups = false;
    int m_foreignBackups = 0;
    int m_failedBackups = 0;
};

} // namespace notamed::app
