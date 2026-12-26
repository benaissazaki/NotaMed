#include "Unlocker.h"

#include "PasswordRules.h"

#include <utility>

namespace notamed::app {

Unlocker::Unlocker(data::KeyLock lock, QString keyFile, QObject* parent)
    : QObject(parent)
    , m_lock(std::move(lock))
    , m_keyFile(std::move(keyFile))
{
}

bool Unlocker::unlock(const QString& password)
{
    const auto key = m_lock.unlock(password);
    if (!key) {
        setError(tr("This is not the password. Check the Caps Lock key and the keyboard."));
        return false;
    }
    setError({});
    m_encryption = data::Encryption{*key, m_lock};
    emit unlocked();
    return true;
}

bool Unlocker::checkCode(const QString& code)
{
    m_key = m_lock.unlockWithCode(code);
    setError(m_key ? QString() : tr("This is not the recovery code. Check each character."));
    return m_key.has_value();
}

bool Unlocker::choosePassword(const QString& password, const QString& repeated)
{
    if (!m_key) {
        return false;
    }
    if (const QString problem = PasswordRules::problem(password, repeated); !problem.isEmpty()) {
        setError(problem);
        return false;
    }
    data::KeyLock lock = m_lock.withPassword(*m_key, password);
    try {
        lock.save(m_keyFile);
    } catch (const data::EncryptionError& e) {
        qWarning("Cannot change the password: %s", e.what());
        setError(tr("The new password could not be saved. Your data was not changed."));
        return false;
    }
    setError({});
    m_encryption = data::Encryption{*m_key, std::move(lock)};
    emit unlocked();
    return true;
}

void Unlocker::setError(const QString& error)
{
    if (error != m_error) {
        m_error = error;
        emit errorChanged();
    }
}

} // namespace notamed::app
