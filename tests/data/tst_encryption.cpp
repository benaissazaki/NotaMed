#include "data/Backups.h"
#include "data/Database.h"
#include "data/Encryption.h"
#include "data/Migrator.h"
#include "data/repositories/PatientRepository.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <SQLiteCpp/Statement.h>
#include <memory>
#include <stdexcept>

using namespace notamed;

namespace {

const QDateTime kNow(QDate(2026, 12, 26), QTime(18, 40));
const QString kPassword = QStringLiteral("éléphant bleu");

QByteArray contentOf(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

void write(const QString& path, const QByteArray& content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

// Every row of every table, to compare databases.
QStringList rowsOf(data::Database& db)
{
    QStringList rows;
    std::vector<std::string> names;
    SQLite::Statement tables(db.connection(), "SELECT name FROM sqlite_schema WHERE type = 'table' "
                                              "AND name NOT LIKE 'sqlite_%' ORDER BY name");
    while (tables.executeStep()) {
        names.push_back(tables.getColumn(0).getString());
    }
    for (const std::string& name : names) {
        SQLite::Statement row(db.connection(), "SELECT * FROM \"" + name + "\"");
        while (row.executeStep()) {
            QString text = QString::fromStdString(name);
            for (int i = 0; i < row.getColumnCount(); ++i) {
                text += u'|' + QString::fromStdString(row.getColumn(i).getString());
            }
            rows << text;
        }
    }
    return rows;
}

} // namespace

class TestEncryption : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_dir;
    QString m_file;
    QString m_images;
    std::unique_ptr<data::Database> m_db;
    // Locking takes a moment: once for all.
    data::EncryptionKey m_key = data::EncryptionKey::generate();
    std::optional<data::KeyLock::Created> m_created;

    [[nodiscard]] data::Encryption encryption() const { return {m_key, m_created->lock}; }
    [[nodiscard]] QString path(const char* name) const { return m_dir->filePath(name); }

    static void addPatient(data::Database& db, const QString& lastName)
    {
        core::Patient p;
        p.lastName = lastName;
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = kNow.date();
        data::PatientRepository(db.connection()).create(p, kNow.date());
    }

    static QStringList names(data::Database& db)
    {
        QStringList names;
        for (const auto& p : data::PatientRepository(db.connection()).list()) {
            names << p.lastName;
        }
        return names;
    }

    std::unique_ptr<data::Database> newDatabase(const QString& file)
    {
        auto db = std::make_unique<data::Database>(file);
        data::Migrator(db->connection()).migrate(data::Migrator::loadFromDirectory());
        return db;
    }

    // No file in the folder holds `text`: nothing is left in clear.
    void nowhere(const QByteArray& text)
    {
        for (const QFileInfo& file :
             QDir(m_dir->path()).entryInfoList(QDir::Files | QDir::Hidden)) {
            QVERIFY2(!contentOf(file.filePath()).contains(text), qPrintable(file.fileName()));
        }
    }

    static data::BackupError::Reason reasonOf(const std::function<void()>& action)
    {
        try {
            action();
        } catch (const data::BackupError& e) {
            return e.reason();
        }
        throw std::logic_error("no error");
    }

private slots:
    void initTestCase() { m_created = data::KeyLock::create(m_key, kPassword); }

    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        QVERIFY(m_dir->isValid());
        m_file = path("main.sqlite");
        m_images = path("images");
        QVERIFY(QDir().mkpath(m_images));
        write(QDir(m_images).filePath(QStringLiteral("logo.png")), "PNG data");
        m_db = newDatabase(m_file);
        addPatient(*m_db, QStringLiteral("Benali"));
    }

    void cleanup()
    {
        m_db.reset();
        m_dir.reset();
    }

    // --- The key and its lock

    void opensWithThePasswordOrTheCode()
    {
        const data::KeyLock& lock = m_created->lock;
        QCOMPARE(m_created->recoveryCode.size(), 24 + 5);
        QVERIFY(lock.unlock(kPassword) == m_key);
        // é typed as e and an accent, as on some keyboards.
        QVERIFY(lock.unlock(kPassword.normalized(QString::NormalizationForm_D)) == m_key);
        QVERIFY(!lock.unlock(QStringLiteral("Éléphant bleu")));
        QVERIFY(!lock.unlock({}));
        QVERIFY(!lock.unlock(m_created->recoveryCode));

        QVERIFY(lock.unlockWithCode(m_created->recoveryCode) == m_key);
        QString typed = m_created->recoveryCode.toLower().replace(u'-', u' ');
        typed.replace(u'0', u'o').replace(u'1', u'l');
        QVERIFY(lock.unlockWithCode(typed) == m_key);
        QVERIFY(!lock.unlockWithCode(kPassword));
        QVERIFY(!lock.unlockWithCode({}));
    }

    void refusesAnEmptyPassword()
    {
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, (void)data::KeyLock::create(m_key, {}));
    }

    void isStoredWithoutTheKey()
    {
        const QByteArray json = m_created->lock.toJson();
        QVERIFY(data::KeyLock::fromJson(json) == m_created->lock);
        const QByteArray raw(reinterpret_cast<const char*>(m_key.bytes().data()),
                             data::EncryptionKey::kSize);
        QVERIFY(!json.contains(raw.toBase64()));
        QVERIFY(!json.contains(raw.toHex()));

        QVERIFY(!data::KeyLock::fromJson({}));
        QVERIFY(!data::KeyLock::fromJson("{}"));
        QVERIFY(!data::KeyLock::fromJson(json.first(json.size() / 2)));
        // A crafted file must not ask for all the memory.
        QByteArray greedy = json;
        greedy.replace("\"blocks\":65536", "\"blocks\":4000000000");
        QVERIFY(greedy != json);
        QVERIFY(!data::KeyLock::fromJson(greedy));
    }

    // --- The database

    void encryptsAnExistingDatabase()
    {
        const QStringList before = rowsOf(*m_db);
        QVERIFY(!data::Database::isEncrypted(m_file));
        SQLite::Database& connection = m_db->connection(); // as the repositories hold it

        m_db->encrypt(encryption());
        QVERIFY(data::Database::isEncrypted(m_file));
        QCOMPARE(&m_db->connection(), &connection);
        QCOMPARE(rowsOf(*m_db), before);
        QCOMPARE(connection.execAndGet("PRAGMA journal_mode").getString(), std::string("wal"));
        QCOMPARE(connection.execAndGet("PRAGMA foreign_keys").getInt(), 1);
        addPatient(*m_db, QStringLiteral("Zerrouki"));
        nowhere("Benali");
        nowhere("Zerrouki");
        QVERIFY(!QFile::exists(m_file + QStringLiteral(".convert")));

        // The next start, with the password.
        m_db.reset();
        const auto lock = data::KeyLock::load(data::Database::keyFilePath(m_file));
        QVERIFY(lock);
        const auto key = lock->unlock(kPassword);
        QVERIFY(key);
        m_db = std::make_unique<data::Database>(m_file, data::Encryption{*key, *lock});
        QCOMPARE(names(*m_db), (QStringList{"Benali", "Zerrouki"}));
        QVERIFY(m_db->state().problem.isEmpty());
    }

    void doesNotOpenWithoutTheRightKey()
    {
        m_db->encrypt(encryption());
        m_db.reset();
        QVERIFY_THROWS_EXCEPTION(SQLite::Exception, data::Database{m_file});
        const data::Encryption other{data::EncryptionKey::generate(), m_created->lock};
        QVERIFY_THROWS_EXCEPTION(SQLite::Exception, data::Database(m_file, other));
        // And nothing was changed by trying.
        m_db = std::make_unique<data::Database>(m_file, encryption());
        QCOMPARE(names(*m_db), QStringList{"Benali"});
    }

    void decrypts()
    {
        const QStringList before = rowsOf(*m_db);
        m_db->encrypt(encryption());
        m_db->decrypt();
        QVERIFY(!m_db->encryption());
        QVERIFY(!data::Database::isEncrypted(m_file));
        QVERIFY(!QFile::exists(data::Database::keyFilePath(m_file)));
        m_db = std::make_unique<data::Database>(m_file);
        QCOMPARE(rowsOf(*m_db), before);
    }

    void changesThePassword()
    {
        m_db->encrypt(encryption());
        const QByteArray file = contentOf(m_file);
        m_db->changePassword(QStringLiteral("nouveau"));
        QCOMPARE(contentOf(m_file), file); // only the lock changes
        const auto lock = data::KeyLock::load(data::Database::keyFilePath(m_file));
        QVERIFY(lock);
        QVERIFY(!lock->unlock(kPassword));
        QVERIFY(lock->unlock(QStringLiteral("nouveau")) == m_key);
        QVERIFY(lock->unlockWithCode(m_created->recoveryCode) == m_key);
    }

    void staysAsItWasWhenItCannotBeEncrypted()
    {
        const QStringList before = rowsOf(*m_db);
        // The key file cannot be written (a folder is in the way): nothing is encrypted.
        const QString keyFile = data::Database::keyFilePath(m_file);
        QVERIFY(QDir().mkpath(keyFile + QStringLiteral("/locked")));
        QVERIFY_THROWS_EXCEPTION(data::EncryptionError, m_db->encrypt(encryption()));
        QVERIFY(!m_db->encryption());
        QVERIFY(QDir(keyFile).removeRecursively());

        // Another program has the database open.
        {
            data::Database other(m_file);
            addPatient(other, QStringLiteral("Haddad"));
            QVERIFY_THROWS_EXCEPTION(data::EncryptionError, m_db->encrypt(encryption()));
        }
        QVERIFY(!m_db->encryption());
        QVERIFY(!data::Database::isEncrypted(m_file));
        QCOMPARE(names(*m_db), (QStringList{"Benali", "Haddad"})); // still open, still usable
        addPatient(*m_db, QStringLiteral("Zerrouki"));
        QCOMPARE(rowsOf(*m_db).size(), before.size() + 2);
        QVERIFY(!QFile::exists(m_file + QStringLiteral(".convert")));

        // Then it can.
        m_db->encrypt(encryption());
        QCOMPARE(names(*m_db).size(), 3);
    }

    void replacesWhatAnInterruptedConversionLeft()
    {
        write(m_file + QStringLiteral(".convert"), "half a copy");
        m_db->encrypt(encryption());
        QCOMPARE(names(*m_db), QStringList{"Benali"});
    }

    // --- Backups

    void backsUpEncrypted()
    {
        m_db->encrypt(encryption());
        const QString backup = path("encrypted.notamed");
        data::writeBackup(*m_db, m_images, backup, kNow);
        nowhere("Benali");
        QVERIFY(!contentOf(backup).contains("PNG data"));
        QVERIFY(!QFile::exists(backup + QStringLiteral(".part")));

        QCOMPARE(reasonOf([&] { (void)data::inspectBackup(backup); }),
                 data::BackupError::Reason::Locked);
        QCOMPARE(
            reasonOf([&] { (void)data::inspectBackup(backup, data::EncryptionKey::generate()); }),
            data::BackupError::Reason::Locked);
        // The file itself has what the password or the code opens.
        const auto lock = data::backupLock(backup);
        QVERIFY(lock);
        const data::BackupInfo info =
            data::inspectBackup(backup, lock->unlockWithCode(m_created->recoveryCode));
        QCOMPARE(info.createdAt, kNow);
        QCOMPARE(info.patients, 1);
    }

    void restores_data()
    {
        QTest::addColumn<bool>("encryptedBackup");
        QTest::addColumn<bool>("encryptedDatabase");
        QTest::addColumn<bool>("sameKey");
        QTest::newRow("plain into plain") << false << false << false;
        QTest::newRow("plain into encrypted") << false << true << false;
        QTest::newRow("encrypted into plain") << true << false << false;
        QTest::newRow("encrypted into the same") << true << true << true;
        QTest::newRow("encrypted into another") << true << true << false;
    }

    void restores()
    {
        QFETCH(bool, encryptedBackup);
        QFETCH(bool, encryptedDatabase);
        QFETCH(bool, sameKey);
        if (encryptedBackup) {
            m_db->encrypt(encryption());
        }
        const QStringList rows = rowsOf(*m_db);
        const QString backup = path("source.notamed");
        data::writeBackup(*m_db, m_images, backup, kNow);

        // Another computer, with its own data and no logo.
        const QString file = path("other.sqlite");
        auto other = newDatabase(file);
        addPatient(*other, QStringLiteral("Autre"));
        std::optional<data::Encryption> own;
        if (encryptedDatabase) {
            const data::EncryptionKey key = sameKey ? m_key : data::EncryptionKey::generate();
            own = data::Encryption{key, sameKey ? m_created->lock
                                                : data::KeyLock::create(key, "autre").lock};
            other->encrypt(*own);
        }
        const QString images = path("other-images");
        const QString work = path("work");
        if (encryptedBackup && !sameKey) {
            QCOMPARE(reasonOf([&] { data::restoreBackup(*other, backup, images, work); }),
                     data::BackupError::Reason::Locked);
            QCOMPARE(names(*other), QStringList{"Autre"});
            QVERIFY(QDir(work).isEmpty());
        }
        const auto key = encryptedBackup && !sameKey ? std::optional(m_key) : std::nullopt;
        data::restoreBackup(*other, backup, images, work, key);
        QCOMPARE(rowsOf(*other), rows);
        QCOMPARE(contentOf(QDir(images).filePath(QStringLiteral("logo.png"))),
                 QByteArray("PNG data"));
        QVERIFY(QDir(work).isEmpty());

        // The next start: encrypted, or not, as it was.
        other.reset();
        QCOMPARE(data::Database::isEncrypted(file), encryptedDatabase);
        other = own ? std::make_unique<data::Database>(file, *own)
                    : std::make_unique<data::Database>(file);
        QCOMPARE(rowsOf(*other), rows);
        addPatient(*other, QStringLiteral("Zerrouki"));
        QCOMPARE(names(*other).size(), 2);
    }

    void refusesADamagedEncryptedBackup()
    {
        for (int i = 0; i < 200; ++i) {
            addPatient(*m_db, QStringLiteral("Patient%1").arg(i));
        }
        m_db->encrypt(encryption());
        const QString backup = path("damaged.notamed");
        data::writeBackup(*m_db, m_images, backup, kNow);
        const QByteArray good = contentOf(backup);
        const QStringList before = rowsOf(*m_db);

        const qsizetype database = good.indexOf('}', good.lastIndexOf("salt")) + 2;
        QByteArray garbled = good;
        garbled.replace(garbled.size() - 8192, 4096, QByteArray(4096, '\xff'));
        QByteArray firstPage = good;
        firstPage.replace(database + 100, 100, QByteArray(100, '\xff'));
        for (const QByteArray& bytes : {garbled, firstPage, good.first(good.size() / 2),
                                        good.first(database), good.first(100)}) {
            write(backup, bytes);
            QCOMPARE(reasonOf([&] { (void)data::inspectBackup(backup, m_key); }),
                     data::BackupError::Reason::Damaged);
            QCOMPARE(reasonOf([&] { data::restoreBackup(*m_db, backup, m_images, path("work")); }),
                     data::BackupError::Reason::Damaged);
        }
        QCOMPARE(rowsOf(*m_db), before);
    }

    void encryptsEarlierBackups()
    {
        const QString backup = path("earlier.notamed");
        data::writeBackup(*m_db, m_images, backup, kNow);
        const QStringList rows = rowsOf(*m_db);
        m_db->encrypt(encryption());

        data::encryptBackup(backup, encryption());
        nowhere("Benali");
        const QByteArray encrypted = contentOf(backup);
        data::encryptBackup(backup, encryption()); // already done
        QCOMPARE(contentOf(backup), encrypted);

        addPatient(*m_db, QStringLiteral("Zerrouki"));
        data::restoreBackup(*m_db, backup, m_images, path("work"));
        QCOMPARE(rowsOf(*m_db), rows);

        // Something else is left as it is.
        write(path("notes.notamed"), "Some notes");
        QCOMPARE(reasonOf([&] { data::encryptBackup(path("notes.notamed"), encryption()); }),
                 data::BackupError::Reason::NotABackup);
        QCOMPARE(contentOf(path("notes.notamed")), QByteArray("Some notes"));
    }

    // One USB stick for two computers: the backup of the other one is not written over.
    void keepsTheLockedBackupOfAnotherComputer()
    {
        auto other = newDatabase(path("other.sqlite"));
        other->encrypt(encryption());
        const QString folder = path("stick");
        const QString today = data::dailyBackupPath(folder, kNow.date());
        data::writeBackup(*other, m_images, today, kNow);
        const QByteArray bytes = contentOf(today);

        data::keepFullerBackup(*m_db, today);
        QVERIFY(!QFile::exists(today));
        const QStringList kept = QDir(folder).entryList(QDir::Files);
        QCOMPARE(kept, QStringList{QStringLiteral("Sauvegarde 2026-12-26 %1.notamed")
                                       .arg(QString::fromLatin1(m_key.id().toHex().first(8)))});
        QCOMPARE(contentOf(QDir(folder).filePath(kept.first())), bytes);

        // A later one of the same day takes its place.
        addPatient(*other, QStringLiteral("Autre"));
        data::writeBackup(*other, m_images, today, kNow);
        const QByteArray later = contentOf(today);
        data::keepFullerBackup(*m_db, today);
        QCOMPARE(QDir(folder).entryList(QDir::Files), kept);
        QCOMPARE(contentOf(QDir(folder).filePath(kept.first())), later);

        // Its own is replaced, as before.
        m_db->encrypt(encryption());
        data::writeBackup(*m_db, m_images, today, kNow);
        data::keepFullerBackup(*m_db, today);
        QVERIFY(QFile::exists(today));
    }

    // Those of the other computer go as this one's do; those kept on purpose stay.
    void prunesTheBackupsOfAnotherComputer()
    {
        const QDir folder(path("prune"));
        QVERIFY(QDir().mkpath(folder.path()));
        for (int i = 0; i < 40; ++i) {
            const QString day = kNow.date().addDays(-i).toString(Qt::ISODate);
            write(folder.filePath(QStringLiteral("Sauvegarde %1.notamed").arg(day)), "x");
            write(folder.filePath(QStringLiteral("Sauvegarde %1 1a2b3c4d.notamed").arg(day)), "x");
            write(folder.filePath(QStringLiteral("Sauvegarde %1 09-12.notamed").arg(day)), "x");
        }
        data::pruneBackups(folder.path(), kNow.date(), {.daily = 7, .months = 0});
        const auto count = [&folder](const char* name) {
            return folder.entryList({QString::fromLatin1(name)}, QDir::Files).size();
        };
        QCOMPARE(count("Sauvegarde 20[0-9][0-9]-[0-9][0-9]-[0-9][0-9].notamed"), 7);
        QCOMPARE(count("* 1a2b3c4d.notamed"), 7);
        QCOMPARE(count("* 09-12.notamed"), 40);
    }

    // What a computer that stopped half way left, maybe in clear, goes.
    void removesInterruptedWork()
    {
        const QString convert = m_file + QStringLiteral(".convert");
        write(convert, "Benali");
        m_db = nullptr;
        m_db = std::make_unique<data::Database>(m_file);
        QVERIFY(!QFile::exists(convert));

        const QDir work(path("work"));
        QVERIFY(QDir().mkpath(work.path()));
        write(work.filePath(QStringLiteral("restore.part")), "Benali");
        data::removeInterruptedRestore(work.path());
        QVERIFY(!work.exists(QStringLiteral("restore.part")));

        const QString part = work.filePath(QStringLiteral("Sauvegarde 2026-12-20.notamed.part"));
        write(part, "Benali");
        const QDate written = QFileInfo(part).lastModified().date();
        data::pruneBackups(work.path(), written);
        QVERIFY(QFile::exists(part)); // maybe being written
        data::pruneBackups(work.path(), written.addDays(1));
        QVERIFY(!QFile::exists(part));
    }

    void tellsItsOwnPlainBackupsFromOthers()
    {
        const QDir folder(path("mixed"));
        const QString own = folder.filePath(QStringLiteral("own.notamed"));
        const QString old = own + QStringLiteral(".old"); // could not be removed
        const QString lone = folder.filePath(QStringLiteral("lone.notamed.old"));
        const QString foreign = folder.filePath(QStringLiteral("foreign.notamed"));
        data::writeBackup(*m_db, m_images, own, kNow);
        QVERIFY(QFile::copy(own, old));
        QVERIFY(QFile::copy(own, lone));
        auto other = newDatabase(path("other.sqlite"));
        addPatient(*other, QStringLiteral("Autre"));
        data::writeBackup(*other, m_images, foreign, kNow);

        m_db->encrypt(encryption());
        const data::PlainBackups found = data::plainBackups(*m_db, folder.path());
        QStringList files = found.own;
        files.sort();
        QCOMPARE(files, (QStringList{lone, own, old}));
        QCOMPARE(found.foreign, QStringList{foreign});
        for (const QString& file : std::as_const(files)) {
            data::encryptBackup(file, encryption());
        }
        QVERIFY(data::plainBackups(*m_db, folder.path()).own.isEmpty());
        QVERIFY(data::backupLock(own));
        QVERIFY(data::backupLock(lone));
        QVERIFY(!QFile::exists(old));
    }

    // Signs that mean something in a URI or in SQL, and accents.
    void encryptsWhateverTheFolder()
    {
        const QDir folder(path("L'été 100% #1 & co+"));
        QVERIFY(QDir().mkpath(folder.path()));
        const QString file = folder.filePath(QStringLiteral("données.sqlite"));
        auto db = newDatabase(file);
        addPatient(*db, QStringLiteral("Benali"));
        db->encrypt(encryption());
        QVERIFY(data::Database::isEncrypted(file));
        QCOMPARE(names(*db), QStringList{"Benali"});
        QVERIFY(folder.entryList({QStringLiteral("*.convert*")}, QDir::Files).isEmpty());
    }

    // The key file is lost: the newest encrypted backup has the same lock.
    void findsTheLockInTheBackups()
    {
        const QString stick = path("stick");
        const QString computer = path("computer");
        QVERIFY(data::backupLocks({stick, computer}).empty());
        data::writeBackup(*m_db, m_images, data::dailyBackupPath(stick, kNow.date()), kNow);
        QVERIFY(data::backupLocks({stick, computer}).empty()); // plain
        m_db->encrypt(encryption());
        data::writeBackup(*m_db, m_images, data::dailyBackupPath(stick, kNow.date().addDays(-3)),
                          kNow);
        QVERIFY(data::backupLocks({stick, computer}) == std::vector{m_created->lock});
        m_db->changePassword(QStringLiteral("nouveau"));
        data::writeBackup(*m_db, m_images, data::dailyBackupPath(computer, kNow.date().addDays(-1)),
                          kNow);
        for (const QStringList& folders :
             {QStringList{stick, computer}, QStringList{computer, stick}}) {
            const auto locks = data::backupLocks(folders);
            QCOMPARE(locks.size(), std::size_t(1)); // the latest one of this key
            QVERIFY(locks.front().unlock(QStringLiteral("nouveau")) == m_key);
        }

        // Another computer's, made later: both are found.
        auto other = newDatabase(path("other.sqlite"));
        const data::EncryptionKey key = data::EncryptionKey::generate();
        other->encrypt({key, data::KeyLock::create(key, QStringLiteral("autre")).lock});
        data::writeBackup(*other, m_images, data::dailyBackupPath(stick, kNow.date()), kNow);
        const auto locks = data::backupLocks({stick, computer});
        QCOMPARE(locks.size(), std::size_t(2));
        QVERIFY(locks.front().isFor(key));
        QVERIFY(locks.back().isFor(m_key));
    }

    // Trying a wrong key on a database whose last changes are still in its -wal (the computer
    // stopped) loses nothing.
    void tellsTheRightKey()
    {
        m_db->encrypt(encryption());
        addPatient(*m_db, QStringLiteral("Zerrouki"));
        const QString copy = path("stopped.sqlite");
        QVERIFY(QFile(m_file + QStringLiteral("-wal")).size() > 0);
        QVERIFY(QFile::copy(m_file, copy));
        QVERIFY(QFile::copy(m_file + QStringLiteral("-wal"), copy + QStringLiteral("-wal")));
        const QByteArray bytes = contentOf(copy);
        QVERIFY(!data::opens(data::EncryptionKey::generate(), copy));
        QCOMPARE(contentOf(copy), bytes);
        QVERIFY(data::opens(m_key, copy));
        data::Database db(copy, encryption());
        QCOMPARE(names(db), (QStringList{"Benali", "Zerrouki"}));
    }

    // --- An existing setup

    // Files written by NotaMed 1.4.0 (tests/data/v1.4.0): see its README.
    void takesOverAnEarlierVersion()
    {
        const QDir released(QStringLiteral(NOTAMED_TEST_DATA "/v1.4.0"));
        m_db.reset();
        QVERIFY(QFile::remove(m_file));
        QVERIFY(QFile::copy(released.filePath("notamed.sqlite"), m_file));
        QVERIFY(QFile::setPermissions(m_file, QFile::ReadOwner | QFile::WriteOwner));
        const QString backup = path("released.notamed");
        QVERIFY(QFile::copy(released.filePath("Sauvegarde 2026-12-24.notamed"), backup));
        QVERIFY(QFile::setPermissions(backup, QFile::ReadOwner | QFile::WriteOwner));

        m_db = std::make_unique<data::Database>(m_file);
        data::Migrator(m_db->connection()).migrate(data::Migrator::loadFromDirectory());
        const QStringList rows = rowsOf(*m_db);
        QCOMPARE(m_db->state().patients, 3);
        QCOMPARE(m_db->state().consultations, 4);

        m_db->encrypt(encryption());
        QCOMPARE(rowsOf(*m_db), rows);
        // Its backup is restored as it is, then once encrypted.
        for (int i = 0; i < 2; ++i) {
            addPatient(*m_db, QStringLiteral("Zerrouki"));
            data::restoreBackup(*m_db, backup, m_images, path("work"));
            QCOMPARE(rowsOf(*m_db), rows);
            data::encryptBackup(backup, encryption());
        }
        QVERIFY(data::Database::isEncrypted(m_file));
    }
};

QTEST_GUILESS_MAIN(TestEncryption)
#include "tst_encryption.moc"
