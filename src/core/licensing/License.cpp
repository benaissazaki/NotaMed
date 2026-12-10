#include "core/licensing/License.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <monocypher-ed25519.h>
#include <monocypher.h>

namespace cabinet::core {

namespace {

constexpr auto kPrefix = "LIC1.";
constexpr qsizetype kSignatureSize = 64;
constexpr qsizetype kPublicKeySize = 32;
constexpr qsizetype kSecretKeySize = 64;
constexpr auto kBase64 = QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals;

const uint8_t* bytes(const QByteArray& data)
{
    return reinterpret_cast<const uint8_t*>(data.constData());
}

License fromPayload(const QJsonObject& o)
{
    License l;
    l.product = o.value(QStringLiteral("product")).toString();
    l.licensee = o.value(QStringLiteral("licensee")).toString();
    l.edition = o.value(QStringLiteral("edition")).toString();
    for (const QJsonValue& feature : o.value(QStringLiteral("features")).toArray()) {
        l.features << feature.toString();
    }
    l.issued = QDate::fromString(o.value(QStringLiteral("issued")).toString(), Qt::ISODate);
    l.expires = QDate::fromString(o.value(QStringLiteral("expires")).toString(), Qt::ISODate);
    l.machine = o.value(QStringLiteral("machine")).toString();
    return l;
}

} // namespace

QByteArray licensePayload(const License& license)
{
    // QJsonObject keeps its keys sorted, so the same licence gives the same bytes.
    QJsonObject o;
    o.insert(QStringLiteral("product"), license.product);
    o.insert(QStringLiteral("licensee"), license.licensee);
    if (!license.edition.isEmpty()) {
        o.insert(QStringLiteral("edition"), license.edition);
    }
    if (!license.features.isEmpty()) {
        o.insert(QStringLiteral("features"), QJsonArray::fromStringList(license.features));
    }
    if (license.issued.isValid()) {
        o.insert(QStringLiteral("issued"), license.issued.toString(Qt::ISODate));
    }
    if (license.expires.isValid()) {
        o.insert(QStringLiteral("expires"), license.expires.toString(Qt::ISODate));
    }
    if (!license.machine.isEmpty()) {
        o.insert(QStringLiteral("machine"), license.machine);
    }
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

QString signLicense(const QByteArray& payload, const QByteArray& secretKey)
{
    if (secretKey.size() != kSecretKeySize) {
        return {};
    }
    QByteArray signature(kSignatureSize, '\0');
    crypto_ed25519_sign(reinterpret_cast<uint8_t*>(signature.data()), bytes(secretKey),
                        bytes(payload), static_cast<size_t>(payload.size()));
    return QString::fromLatin1(kPrefix) + QString::fromLatin1(payload.toBase64(kBase64)) + u'.' +
           QString::fromLatin1(signature.toBase64(kBase64));
}

LicenseCheck checkLicense(const QString& key, const QByteArray& publicKey, const QString& product,
                          const QString& machineCode, const QDate& today)
{
    LicenseCheck check;
    const QString text = key.trimmed();
    if (text.isEmpty()) {
        return check; // Missing
    }
    check.status = LicenseStatus::Malformed;
    if (!text.startsWith(QLatin1String(kPrefix)) || publicKey.size() != kPublicKeySize) {
        return check;
    }
    const QStringList parts = text.mid(qsizetype(qstrlen(kPrefix))).split(u'.');
    if (parts.size() != 2) {
        return check;
    }
    const auto payload = QByteArray::fromBase64Encoding(
        parts[0].toLatin1(), kBase64 | QByteArray::AbortOnBase64DecodingErrors);
    const auto signature = QByteArray::fromBase64Encoding(
        parts[1].toLatin1(), kBase64 | QByteArray::AbortOnBase64DecodingErrors);
    if (!payload || !signature || signature.decoded.size() != kSignatureSize) {
        return check;
    }
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(payload.decoded, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return check;
    }
    check.license = fromPayload(document.object());

    if (crypto_ed25519_check(bytes(signature.decoded), bytes(publicKey), bytes(payload.decoded),
                             static_cast<size_t>(payload.decoded.size())) != 0) {
        check.status = LicenseStatus::BadSignature;
    } else if (check.license.product != product) {
        check.status = LicenseStatus::WrongProduct;
    } else if (check.license.expires.isValid() && today > check.license.expires) {
        check.status = LicenseStatus::Expired;
    } else if (!check.license.machine.isEmpty() &&
               check.license.machine.compare(machineCode, Qt::CaseInsensitive) != 0) {
        check.status = LicenseStatus::WrongMachine;
    } else {
        check.status = LicenseStatus::Valid;
    }
    return check;
}

LicenseKeyPair licenseKeyPair(const QByteArray& seed)
{
    LicenseKeyPair pair;
    if (seed.size() != 32) {
        return pair;
    }
    QByteArray seedCopy = seed; // wiped by Monocypher
    pair.secretKey = QByteArray(kSecretKeySize, '\0');
    pair.publicKey = QByteArray(kPublicKeySize, '\0');
    crypto_ed25519_key_pair(reinterpret_cast<uint8_t*>(pair.secretKey.data()),
                            reinterpret_cast<uint8_t*>(pair.publicKey.data()),
                            reinterpret_cast<uint8_t*>(seedCopy.data()));
    return pair;
}

QString machineCode(const QByteArray& machineId, const QString& product)
{
    // Crockford's base32 (no I, L, O, U): easy to read out and type.
    static const char alphabet[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    const QByteArray hash =
        QCryptographicHash::hash(product.toUtf8() + ':' + machineId, QCryptographicHash::Sha256);
    QString code;
    quint64 bits = 0;
    int available = 0;
    qsizetype next = 0;
    while (code.size() < 19) {
        if (code.size() % 5 == 4) {
            code += u'-';
            continue;
        }
        if (available < 5) {
            bits = (bits << 8) | static_cast<quint8>(hash.at(next++));
            available += 8;
        }
        available -= 5;
        code += QLatin1Char(alphabet[(bits >> available) & 0x1F]);
    }
    return code;
}

} // namespace cabinet::core
