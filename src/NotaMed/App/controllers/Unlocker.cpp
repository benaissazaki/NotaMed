#include "Unlocker.h"

#include "PasswordRules.h"

#include <utility>

namespace notamed::app {

Unlocker::Unlocker(data::KeyLock lock, QString keyFile, QObject* parent)
    : Unlocker(std::vector{std::move(lock)}, {}, std::move(keyFile), parent)
{
}

Unlocker::Unlocker(std::vector<data::KeyLock> locks, Check check, QString keyFile, QObject* parent)
    : QObject(parent)
    , m_locks(std::move(locks))
    , m_check(std::move(check))
    , m_keyFile(std::move(keyFile))
{
}

std::optional<data::Encryption> Unlocker::find(
    const std::function<std::optional<data::EncryptionKey>(const data::KeyLock&)>& open) const
{
    for (const data::KeyLock& lock : m_locks) {
        const auto key = open(lock);
        if (key && (!m_check || m_check(*key))) {
            return data::Encryption{*key, lock};
        }
    }
    return std::nullopt;
}

bool Unlocker::unlock(const QString& password)
{
    auto found = find([&password](const data::KeyLock& lock) { return lock.unlock(password); });
    if (!found) {
        setError(tr("This is not the password. Check the Caps Lock key and the keyboard."));
        return false;
    }
    setError({});
    m_encryption = std::move(found);
    emit unlocked();
    return true;
}

bool Unlocker::checkCode(const QString& code)
{
    m_found = find([&code](const data::KeyLock& lock) { return lock.unlockWithCode(code); });
    setError(m_found ? QString() : tr("This is not the recovery code. Check each character."));
    return m_found.has_value();
}

bool Unlocker::choosePassword(const QString& password, const QString& repeated)
{
    if (!m_found) {
        return false;
    }
    if (const QString problem = PasswordRules::problem(password, repeated); !problem.isEmpty()) {
        setError(problem);
        return false;
    }
    data::KeyLock lock = m_found->lock.withPassword(m_found->key, password);
    try {
        lock.save(m_keyFile);
    } catch (const data::EncryptionError& e) {
        qWarning("Cannot change the password: %s", e.what());
        setError(tr("The new password could not be saved. Your data was not changed."));
        return false;
    }
    setError({});
    m_encryption = data::Encryption{m_found->key, std::move(lock)};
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
