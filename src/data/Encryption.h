#pragma once

#include "data/DataError.h"

#include <QByteArray>
#include <QString>

#include <SQLiteCpp/Database.h>
#include <array>
#include <cstdint>
#include <optional>
#include <string>

class QFile;

namespace notamed::data {

// Encryption is optional. When it is on, the database and its backups are encrypted with a
// random key. That key is never stored as it is, only locked twice: with the doctor's password,
// and with a recovery code to keep on paper. Changing the password only locks the key again.

// Encryption could not be turned on or off, or its key could not be stored.
class EncryptionError : public DataError
{
public:
    using DataError::DataError;
};

// The key itself, wiped from memory when no longer used.
class EncryptionKey
{
public:
    static constexpr std::size_t kSize = 32;
    using Bytes = std::array<std::uint8_t, kSize>;

    explicit EncryptionKey(const Bytes& bytes)
        : m_bytes(bytes)
    {
    }
    ~EncryptionKey();
    EncryptionKey(const EncryptionKey&) = default;
    EncryptionKey& operator=(const EncryptionKey&) = default;
    EncryptionKey(EncryptionKey&&) = default;
    EncryptionKey& operator=(EncryptionKey&&) = default;

    [[nodiscard]] static EncryptionKey generate();

    [[nodiscard]] const Bytes& bytes() const { return m_bytes; }
    // Tells keys apart without giving anything away about them.
    [[nodiscard]] QByteArray id() const;

    bool operator==(const EncryptionKey&) const = default;

private:
    Bytes m_bytes;
};

// The key, locked: safe to store beside what it encrypts.
class KeyLock
{
public:
    struct Created;

    // Locks `key` with `password` and a new recovery code. The password must not be empty.
    [[nodiscard]] static Created create(const EncryptionKey& key, const QString& password);

    // The key, or nothing when that is not the password. Takes a moment, to slow down guessing.
    [[nodiscard]] std::optional<EncryptionKey> unlock(const QString& password) const;
    // The same with the recovery code, however it is typed: case, spaces and dashes do not
    // matter, nor O for 0 and I or L for 1.
    [[nodiscard]] std::optional<EncryptionKey> unlockWithCode(const QString& code) const;

    // With either, where one field takes both.
    [[nodiscard]] std::optional<EncryptionKey> unlockWithEither(const QString& secret) const;

    // The same lock and recovery code, with another password. `key` must be the one locked.
    [[nodiscard]] KeyLock withPassword(const EncryptionKey& key, const QString& password) const;

    // Of the key locked: see EncryptionKey::id().
    [[nodiscard]] const QByteArray& keyId() const { return m_keyId; }
    // Whether this is the lock of `key`.
    [[nodiscard]] bool isFor(const EncryptionKey& key) const { return key.id() == m_keyId; }

    [[nodiscard]] QByteArray toJson() const;
    // Nothing when `json` is not a lock.
    [[nodiscard]] static std::optional<KeyLock> fromJson(const QByteArray& json);

    // Writes it in one step: the earlier file stays on any failure. Throws EncryptionError.
    void save(const QString& filePath) const;
    [[nodiscard]] static std::optional<KeyLock> load(const QString& filePath);

    bool operator==(const KeyLock&) const = default;

private:
    // The key encrypted with a secret.
    struct Slot
    {
        std::uint32_t blocks = 0; // the memory (KiB) and passes that a guess costs
        std::uint32_t passes = 0;
        QByteArray salt;
        QByteArray nonce;
        QByteArray mac;
        QByteArray lockedKey;

        bool operator==(const Slot&) const = default;
    };

    [[nodiscard]] static Slot lock(const EncryptionKey& key, const QByteArray& secret);
    [[nodiscard]] std::optional<EncryptionKey> open(const Slot& slot,
                                                    const QByteArray& secret) const;

    QByteArray m_keyId;
    Slot m_password;
    Slot m_recovery;
};

struct KeyLock::Created
{
    KeyLock lock;
    QString recoveryCode; // "7KQ2-M9XF-…": to write down, it is not stored
};

// What an encrypted database is opened with, and what its backups carry.
struct Encryption
{
    EncryptionKey key;
    KeyLock lock;
};

// Whether the file is there and is not a plain SQLite database: encrypted, or damaged.
[[nodiscard]] bool isEncryptedFile(const QString& filePath);

// Opens a SQLite file: with `key` if it is encrypted, without if it is plain.
[[nodiscard]] SQLite::Database openFile(const QString& filePath, int flags,
                                        const std::optional<EncryptionKey>& key);

// Copies the whole of `from` over `to`. SQLite refuses it between plain and encrypted.
void copyDatabase(SQLite::Database& to, SQLite::Database& from);

// Writes a copy of the plain database `from`, encrypted with `key`, to `filePath`, which must not
// exist, and is on the disk for good after. Nothing is written in clear on the way. `from` must
// accept URIs (SQLite::OPEN_URI).
void encryptInto(SQLite::Database& from, const QString& filePath, const EncryptionKey& key);

// Waits until what was written to `file` is on the disk for good. False when it fails.
[[nodiscard]] bool syncToDisk(QFile& file);

// Whether `key` opens the encrypted database in `filePath`, which a wrong one leaves as it is.
[[nodiscard]] bool opens(const EncryptionKey& key, const QString& filePath);

// Encrypts, decrypts or changes the key of the SQLite file, which nothing else may be using,
// then reads it through. Do it to a copy: a failure may leave the file unusable.
void changeFileKey(const QString& filePath, const std::optional<EncryptionKey>& from,
                   const std::optional<EncryptionKey>& to);

} // namespace notamed::data
