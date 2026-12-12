#pragma once

#include "core/licensing/License.h"

#include <QDate>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace cabinet::data {
class Database;
}

namespace cabinet::app {

// The application's licence, when the build requires one (CABINET_ENABLE_LICENSING). The key
// is kept in the data folder (license.key). Without a valid licence the app is read-only:
// the database refuses every write (PRAGMA query_only), so nothing can be added or
// changed, while everything can still be opened, searched, printed and exported. Pages
// grey out their actions with `readOnly`.
//
// Exposed to QML as AppServices.license.
class LicenseManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Use AppServices.license")

    // False when the build does not require a licence: everything below is then inert.
    Q_PROPERTY(bool enabled READ enabled CONSTANT FINAL)
    // "notRequired", "valid", "missing", "malformed", "badSignature", "wrongProduct",
    // "expired" or "wrongMachine".
    Q_PROPERTY(QString status READ status NOTIFY changed FINAL)
    Q_PROPERTY(bool readOnly READ readOnly NOTIFY changed FINAL)
    Q_PROPERTY(QString licensee READ licensee NOTIFY changed FINAL)
    Q_PROPERTY(QString edition READ edition NOTIFY changed FINAL)
    Q_PROPERTY(QDate expires READ expires NOTIFY changed FINAL) // invalid: never
    // Why the app is read-only; "" when it is not.
    Q_PROPERTY(QString readOnlyText READ readOnlyText NOTIFY changed FINAL)
    // The licence ends within `warnDays` days (a setting of this computer, from kMinWarnDays
    // to kMaxWarnDays), and the sentence saying when. `endingVerySoon`: within kMinWarnDays.
    Q_PROPERTY(bool endingSoon READ endingSoon NOTIFY changed FINAL)
    Q_PROPERTY(bool endingVerySoon READ endingVerySoon NOTIFY changed FINAL)
    Q_PROPERTY(QString endingText READ endingText NOTIFY changed FINAL)
    Q_PROPERTY(int warnDays READ warnDays WRITE setWarnDays NOTIFY changed FINAL)
    Q_PROPERTY(int minWarnDays MEMBER kMinWarnDays CONSTANT FINAL)
    Q_PROPERTY(int maxWarnDays MEMBER kMaxWarnDays CONSTANT FINAL)
    // This computer's code, to send to the vendor for a key tied to it.
    Q_PROPERTY(QString machineCode READ machineCode CONSTANT FINAL)

public:
    static constexpr int kMinWarnDays = 7;
    static constexpr int kMaxWarnDays = 90;

    // An empty `publicKey` means no licence is required. `product` is the app's technical
    // name; `machineId` identifies this computer (QSysInfo::machineUniqueId()).
    LicenseManager(data::Database& db, QString filesDirectory, QString product,
                   QByteArray publicKey, QByteArray machineId, QObject* parent = nullptr);

    [[nodiscard]] bool enabled() const { return !m_publicKey.isEmpty(); }
    [[nodiscard]] QString status() const;
    [[nodiscard]] bool readOnly() const;
    [[nodiscard]] QString licensee() const { return m_check.license.licensee; }
    [[nodiscard]] QString edition() const { return m_check.license.edition; }
    [[nodiscard]] QDate expires() const { return m_check.license.expires; }
    [[nodiscard]] QString readOnlyText() const;
    [[nodiscard]] bool endingSoon() const { return endsWithin(warnDays()); }
    [[nodiscard]] bool endingVerySoon() const { return endsWithin(kMinWarnDays); }
    [[nodiscard]] QString endingText() const;
    [[nodiscard]] int warnDays() const;
    void setWarnDays(int days);
    [[nodiscard]] QString machineCode() const { return m_machineCode; }

    // Whether the licence enables `feature` (always true when no licence is required).
    Q_INVOKABLE [[nodiscard]] bool hasFeature(const QString& feature) const;

    // Checks and saves a key (pasted text, or a file holding it). Returns false and keeps
    // the current licence when the key is not valid here; `lastStatus` says why.
    Q_INVOKABLE bool activate(const QString& key);
    Q_INVOKABLE bool activateFile(const QUrl& file);
    Q_INVOKABLE [[nodiscard]] QString lastStatus() const { return m_lastStatus; }
    // Forgets the saved key: the app becomes read-only.
    Q_INVOKABLE void remove();

    // The day used to check expiry; today unless a test sets it.
    void setToday(const QDate& today);

signals:
    void changed();

private:
    [[nodiscard]] QDate today() const;
    // The licence is valid, and its last day is at most `days` away.
    [[nodiscard]] bool endsWithin(int days) const;
    [[nodiscard]] QString keyPath() const;
    [[nodiscard]] core::LicenseCheck check(const QString& key) const;
    void apply(const core::LicenseCheck& check);
    static QString statusName(core::LicenseStatus status);

    data::Database& m_db;
    QString m_filesDirectory;
    QString m_product;
    QByteArray m_publicKey;
    QString m_machineCode;
    QDate m_today;
    core::LicenseCheck m_check;
    QString m_lastStatus;
};

} // namespace cabinet::app
