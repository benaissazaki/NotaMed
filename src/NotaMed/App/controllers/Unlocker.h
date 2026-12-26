#pragma once

#include "data/Encryption.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <optional>
#include <vector>

namespace notamed::app {

// Opens the encrypted data when NotaMed starts, before there is a database: with the password,
// or with the recovery code and then a new password. Created by main() (or a test) and given
// to UnlockWindow.
class Unlocker : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Given to UnlockWindow")

    // Why the last try failed; "" when it did not.
    Q_PROPERTY(QString error READ error NOTIFY errorChanged FINAL)

public:
    // Whether a key opens the database.
    using Check = std::function<bool(const data::EncryptionKey&)>;

    // `lock` is stored in `keyFile`, where a new password is written.
    Unlocker(data::KeyLock lock, QString keyFile, QObject* parent = nullptr);
    // When `keyFile` is lost: `locks` come from backups, some maybe of other computers. Only a key
    // that passes `check` counts.
    Unlocker(std::vector<data::KeyLock> locks, Check check, QString keyFile,
             QObject* parent = nullptr);

    [[nodiscard]] QString error() const { return m_error; }
    // What opens the database, once unlocked.
    [[nodiscard]] const std::optional<data::Encryption>& encryption() const { return m_encryption; }

    Q_INVOKABLE bool unlock(const QString& password);
    // True when `code` is right: choosePassword() is next, and nothing is unlocked until then.
    Q_INVOKABLE bool checkCode(const QString& code);
    Q_INVOKABLE bool choosePassword(const QString& password, const QString& repeated);
    Q_INVOKABLE void clearError() { setError({}); }

signals:
    void errorChanged();
    void unlocked();

private:
    // The key that `open` gets from one of the locks, with that lock.
    [[nodiscard]] std::optional<data::Encryption>
    find(const std::function<std::optional<data::EncryptionKey>(const data::KeyLock&)>& open) const;
    void setError(const QString& error);

    std::vector<data::KeyLock> m_locks;
    Check m_check; // none: any key counts
    QString m_keyFile;
    std::optional<data::Encryption> m_found; // found with the code
    std::optional<data::Encryption> m_encryption;
    QString m_error;
};

} // namespace notamed::app
