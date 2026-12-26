#include "data/Encryption.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QUrl>

#include <SQLiteCpp/Backup.h>
#include <algorithm>
#include <monocypher.h>
#include <sqlite3mc_amalgamation.h>
#include <stdexcept>
#include <vector>

#ifdef Q_OS_WIN
#include <io.h>
#else
#include <unistd.h>
#endif

namespace notamed::data {

namespace {

// What one guess of the password costs: 64 MB and three passes, a fraction of a second.
constexpr std::uint32_t kBlocks = 64 * 1024;
constexpr std::uint32_t kPasses = 3;
// The most accepted from a file, which may be crafted to exhaust the memory.
constexpr std::uint32_t kMaxBlocks = 512 * 1024;
constexpr std::uint32_t kMaxPasses = 16;

constexpr int kSaltSize = 16;
constexpr int kNonceSize = 24;
constexpr int kMacSize = 16;
constexpr int kKeyIdSize = 16;
constexpr int kLockVersion = 1;

// Crockford's base 32: no I, L, O or U, which are misread. 24 of them make 120 bits.
constexpr QLatin1StringView kCodeAlphabet("0123456789ABCDEFGHJKMNPQRSTVWXYZ");
constexpr int kCodeLength = 24;
constexpr int kCodeGroup = 4;

const std::uint8_t* bytesOf(const QByteArray& data)
{
    return reinterpret_cast<const std::uint8_t*>(data.constData());
}

std::uint8_t* bytesOf(QByteArray& data)
{
    return reinterpret_cast<std::uint8_t*>(data.data());
}

// From the operating system's generator, made for keys.
QByteArray randomBytes(int size)
{
    QByteArray bytes(size, Qt::Uninitialized);
    std::ranges::generate(
        bytes, [] { return static_cast<char>(QRandomGenerator::system()->generate() & 0xFFU); });
    return bytes;
}

// The same password gives the same bytes on every keyboard: é is one letter or e and an accent.
QByteArray secretOf(const QString& password)
{
    return password.normalized(QString::NormalizationForm_C).toUtf8();
}

QByteArray secretOfCode(const QString& code)
{
    QByteArray secret;
    for (const QChar typed : code.toUpper()) {
        QChar c = typed;
        if (c == u'O') {
            c = u'0';
        } else if (c == u'I' || c == u'L') {
            c = u'1';
        }
        if (kCodeAlphabet.contains(c)) {
            secret.append(c.toLatin1());
        }
    }
    return secret;
}

// The key that `secret` stands for, by Argon2id.
EncryptionKey stretch(const QByteArray& secret, const QByteArray& salt, std::uint32_t blocks,
                      std::uint32_t passes)
{
    std::vector<std::uint64_t> work(std::size_t{blocks} * 1024 / sizeof(std::uint64_t));
    EncryptionKey::Bytes bytes{};
    crypto_argon2(
        bytes.data(), static_cast<std::uint32_t>(bytes.size()), work.data(),
        {.algorithm = CRYPTO_ARGON2_ID, .nb_blocks = blocks, .nb_passes = passes, .nb_lanes = 1},
        {.pass = bytesOf(secret),
         .salt = bytesOf(salt),
         .pass_size = static_cast<std::uint32_t>(secret.size()),
         .salt_size = static_cast<std::uint32_t>(salt.size())},
        crypto_argon2_no_extras);
    EncryptionKey key(bytes);
    crypto_wipe(bytes.data(), bytes.size());
    return key;
}

// How SQLite3 Multiple Ciphers takes a key that is not a password.
void useCipher(SQLite::Database& db)
{
    // Named, so that files stay readable if the library's default changes.
    db.exec("PRAGMA cipher = 'chacha20'");
}

std::string rawKey(const EncryptionKey& key)
{
    const auto& bytes = key.bytes();
    return "raw:" + QByteArray::fromRawData(reinterpret_cast<const char*>(bytes.data()),
                                            static_cast<qsizetype>(bytes.size()))
                        .toHex()
                        .toStdString();
}

// sqlite3_key() or sqlite3_rekey() with `key`, or none for a plain file.
void applyKey(SQLite::Database& db, int (*apply)(sqlite3*, const void*, int),
              const std::optional<EncryptionKey>& key)
{
    std::string raw = key ? rawKey(*key) : std::string();
    const int result =
        apply(db.getHandle(), key ? raw.data() : nullptr, static_cast<int>(raw.size()));
    crypto_wipe(raw.data(), raw.size());
    if (result != SQLITE_OK) {
        throw SQLite::Exception(db.getHandle(), result);
    }
}

} // namespace

EncryptionKey::~EncryptionKey()
{
    crypto_wipe(m_bytes.data(), m_bytes.size());
}

EncryptionKey EncryptionKey::generate()
{
    QByteArray random = randomBytes(kSize);
    Bytes bytes{};
    std::ranges::copy(random, bytes.begin());
    EncryptionKey key(bytes);
    crypto_wipe(random.data(), static_cast<std::size_t>(random.size()));
    crypto_wipe(bytes.data(), bytes.size());
    return key;
}

QByteArray EncryptionKey::id() const
{
    static constexpr std::string_view kPurpose = "NotaMed key id";
    QByteArray id(kKeyIdSize, Qt::Uninitialized);
    crypto_blake2b_keyed(bytesOf(id), kKeyIdSize, m_bytes.data(), m_bytes.size(),
                         reinterpret_cast<const std::uint8_t*>(kPurpose.data()), kPurpose.size());
    return id;
}

KeyLock::Slot KeyLock::lock(const EncryptionKey& key, const QByteArray& secret)
{
    Slot slot{.blocks = kBlocks,
              .passes = kPasses,
              .salt = randomBytes(kSaltSize),
              .nonce = randomBytes(kNonceSize),
              .mac = QByteArray(kMacSize, Qt::Uninitialized),
              .lockedKey = QByteArray(EncryptionKey::kSize, Qt::Uninitialized)};
    const EncryptionKey stretched = stretch(secret, slot.salt, slot.blocks, slot.passes);
    crypto_aead_lock(bytesOf(slot.lockedKey), bytesOf(slot.mac), stretched.bytes().data(),
                     bytesOf(slot.nonce), nullptr, 0, key.bytes().data(), key.bytes().size());
    return slot;
}

std::optional<EncryptionKey> KeyLock::open(const Slot& slot, const QByteArray& secret) const
{
    if (secret.isEmpty()) {
        return std::nullopt;
    }
    const EncryptionKey stretched = stretch(secret, slot.salt, slot.blocks, slot.passes);
    EncryptionKey::Bytes bytes{};
    if (crypto_aead_unlock(bytes.data(), bytesOf(slot.mac), stretched.bytes().data(),
                           bytesOf(slot.nonce), nullptr, 0, bytesOf(slot.lockedKey),
                           bytes.size()) != 0) {
        return std::nullopt;
    }
    EncryptionKey key(bytes);
    crypto_wipe(bytes.data(), bytes.size());
    return isFor(key) ? std::optional(key) : std::nullopt;
}

KeyLock::Created KeyLock::create(const EncryptionKey& key, const QString& password)
{
    if (password.isEmpty()) {
        throw std::invalid_argument("An empty password protects nothing");
    }
    QString code;
    for (int i = 0; i < kCodeLength; ++i) {
        if (i > 0 && i % kCodeGroup == 0) {
            code += u'-';
        }
        code += kCodeAlphabet.at(QRandomGenerator::system()->bounded(kCodeAlphabet.size()));
    }
    KeyLock result;
    result.m_keyId = key.id();
    result.m_password = lock(key, secretOf(password));
    result.m_recovery = lock(key, secretOfCode(code));
    return {.lock = std::move(result), .recoveryCode = std::move(code)};
}

std::optional<EncryptionKey> KeyLock::unlock(const QString& password) const
{
    return open(m_password, secretOf(password));
}

std::optional<EncryptionKey> KeyLock::unlockWithCode(const QString& code) const
{
    return open(m_recovery, secretOfCode(code));
}

std::optional<EncryptionKey> KeyLock::unlockWithEither(const QString& secret) const
{
    if (auto key = unlock(secret)) {
        return key;
    }
    return secretOfCode(secret).size() == kCodeLength ? unlockWithCode(secret) : std::nullopt;
}

KeyLock KeyLock::withPassword(const EncryptionKey& key, const QString& password) const
{
    if (password.isEmpty() || !isFor(key)) {
        throw std::invalid_argument("An empty password, or the key of another lock");
    }
    KeyLock result = *this;
    result.m_password = lock(key, secretOf(password));
    return result;
}

QByteArray KeyLock::toJson() const
{
    const auto base64 = [](const QByteArray& data) { return QString::fromLatin1(data.toBase64()); };
    const auto json = [&base64](const Slot& slot) {
        return QJsonObject{{"blocks", static_cast<qint64>(slot.blocks)},
                           {"passes", static_cast<qint64>(slot.passes)},
                           {"salt", base64(slot.salt)},
                           {"nonce", base64(slot.nonce)},
                           {"mac", base64(slot.mac)},
                           {"key", base64(slot.lockedKey)}};
    };
    return QJsonDocument(QJsonObject{{"version", kLockVersion},
                                     {"keyId", base64(m_keyId)},
                                     {"password", json(m_password)},
                                     {"recovery", json(m_recovery)}})
        .toJson(QJsonDocument::Compact);
}

std::optional<KeyLock> KeyLock::fromJson(const QByteArray& json)
{
    bool valid = true;
    // The bytes named `name`, which must be `size` long.
    const auto bytes = [&valid](const QJsonObject& object, QLatin1StringView name, qsizetype size) {
        const QByteArray data = QByteArray::fromBase64(object.value(name).toString().toLatin1());
        valid = valid && data.size() == size;
        return data;
    };
    const auto number = [&valid](const QJsonObject& object, QLatin1StringView name,
                                 std::uint32_t least, std::uint32_t most) {
        const qint64 value = object.value(name).toInteger(-1);
        valid = valid && value >= least && value <= most;
        return valid ? static_cast<std::uint32_t>(value) : 0U;
    };
    const auto slot = [&](const QJsonObject& object) {
        return Slot{.blocks = number(object, QLatin1StringView("blocks"), 8, kMaxBlocks),
                    .passes = number(object, QLatin1StringView("passes"), 1, kMaxPasses),
                    .salt = bytes(object, QLatin1StringView("salt"), kSaltSize),
                    .nonce = bytes(object, QLatin1StringView("nonce"), kNonceSize),
                    .mac = bytes(object, QLatin1StringView("mac"), kMacSize),
                    .lockedKey = bytes(object, QLatin1StringView("key"), EncryptionKey::kSize)};
    };

    const QJsonObject object = QJsonDocument::fromJson(json).object();
    KeyLock result;
    valid = object.value(QLatin1StringView("version")).toInteger() == kLockVersion;
    result.m_keyId = bytes(object, QLatin1StringView("keyId"), kKeyIdSize);
    result.m_password = slot(object.value(QLatin1StringView("password")).toObject());
    result.m_recovery = slot(object.value(QLatin1StringView("recovery")).toObject());
    return valid ? std::optional(result) : std::nullopt;
}

void KeyLock::save(const QString& filePath) const
{
    const QByteArray json = toJson();
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly) || file.write(json) != json.size() || !file.commit()) {
        throw EncryptionError("Cannot write the key file");
    }
}

std::optional<KeyLock> KeyLock::load(const QString& filePath)
{
    QFile file(filePath);
    return file.open(QIODevice::ReadOnly) ? fromJson(file.readAll()) : std::nullopt;
}

bool isEncryptedFile(const QString& filePath)
{
    static constexpr QByteArrayView kPlain("SQLite format 3\0", 16);
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray start = file.read(kPlain.size());
    return !start.isEmpty() && start != kPlain; // empty: a database not written yet
}

SQLite::Database openFile(const QString& filePath, int flags,
                          const std::optional<EncryptionKey>& key)
{
    SQLite::Database db(filePath.toStdString(), flags);
    if (key) {
        useCipher(db);
        applyKey(db, sqlite3_key, key);
        db.exec("PRAGMA temp_store = MEMORY"); // nothing in clear in temporary files
    }
    return db;
}

void copyDatabase(SQLite::Database& to, SQLite::Database& from)
{
    SQLite::Backup copy(to, from);
    copy.executeStep();
    if (copy.getTotalPageCount() == 0 || copy.getRemainingPageCount() != 0) {
        throw EncryptionError("The database is in use: it cannot be copied");
    }
}

void encryptInto(SQLite::Database& from, const QString& filePath, const EncryptionKey& key)
{
    // As a URI, the only way to give the key of the copy. An absolute path has a slash before
    // its drive letter, and a network path two more.
    const QString absolute = QFileInfo(filePath).absoluteFilePath();
    const QString path = absolute.startsWith(u'/') ? absolute : u'/' + absolute;
    std::string raw = rawKey(key);
    std::string sql = "VACUUM INTO 'file://" +
                      QUrl::toPercentEncoding(path, "/:", "'").toStdString() +
                      "?cipher=chacha20&key=" + raw + "'";
    crypto_wipe(raw.data(), raw.size());
    const int result = from.tryExec(sql);
    crypto_wipe(sql.data(), sql.size());
    if (result != SQLite::OK) {
        throw SQLite::Exception(from.getHandle(), result);
    }
    // The key could have been ignored: never take the copy at its word.
    if (!isEncryptedFile(filePath) || !opens(key, filePath)) {
        throw EncryptionError("The copy is not encrypted");
    }
    // SQLite leaves that to its caller here.
    if (QFile file(filePath); !file.open(QIODevice::ReadWrite) || !syncToDisk(file)) {
        throw EncryptionError("The copy cannot be written to the disk");
    }
}

bool syncToDisk(QFile& file)
{
#ifdef Q_OS_WIN
    return file.flush() && _commit(file.handle()) == 0;
#else
    return file.flush() && fsync(file.handle()) == 0;
#endif
}

bool opens(const EncryptionKey& key, const QString& filePath)
{
    try {
        SQLite::Database db = openFile(filePath, SQLite::OPEN_READWRITE, key);
        // Closing it must not write what a -wal holds into the database, read with a wrong key.
        sqlite3_db_config(db.getHandle(), SQLITE_DBCONFIG_NO_CKPT_ON_CLOSE, 1, nullptr);
        (void)db.execAndGet("SELECT count(*) FROM sqlite_schema");
        return true;
    } catch (const SQLite::Exception&) {
        return false;
    }
}

void changeFileKey(const QString& filePath, const std::optional<EncryptionKey>& from,
                   const std::optional<EncryptionKey>& to)
{
    {
        SQLite::Database db = openFile(filePath, SQLite::OPEN_READWRITE, from);
        db.exec("PRAGMA journal_mode = DELETE"); // the key cannot change in WAL mode
        useCipher(db);
        applyKey(db, sqlite3_rekey, to);
    }
    SQLite::Database db = openFile(filePath, SQLite::OPEN_READONLY, to);
    if (isEncryptedFile(filePath) != to.has_value() ||
        db.execAndGet("PRAGMA quick_check").getString() != "ok") {
        throw EncryptionError("The converted copy is damaged");
    }
}

} // namespace notamed::data
