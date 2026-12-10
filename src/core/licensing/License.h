#pragma once

#include <QByteArray>
#include <QDate>
#include <QString>
#include <QStringList>

namespace cabinet::core {

// Offline licence keys, signed with Ed25519. The vendor keeps the secret key and issues
// keys with tools/license; the application holds only the public key and checks them
// without any network.
//
// A key is "LIC1." + base64url(payload) + "." + base64url(signature), where the payload
// is the licence as compact JSON (see licensePayload()) and the signature covers its
// exact bytes.

struct License
{
    QString product;      // the application's technical name: keys never cross apps
    QString licensee;     // who it was sold to
    QString edition;      // e.g. "standard" or "pro"; "" for none
    QStringList features; // extra features enabled, by name
    QDate issued;
    QDate expires;   // invalid: never
    QString machine; // the machine code it is tied to; "" for any computer

    bool operator==(const License&) const = default;
};

enum class LicenseStatus
{
    Valid,
    Missing,      // no key
    Malformed,    // not a key
    BadSignature, // not signed by the vendor's key, or changed since
    WrongProduct, // a key for another application
    Expired,
    WrongMachine, // tied to another computer
};

struct LicenseCheck
{
    LicenseStatus status = LicenseStatus::Missing;
    License license; // what the key says, when it could be read
};

// The canonical payload: compact JSON with sorted keys and empty fields left out.
[[nodiscard]] QByteArray licensePayload(const License& license);

// Signs a payload with a 64-byte Ed25519 secret key and returns the key text.
[[nodiscard]] QString signLicense(const QByteArray& payload, const QByteArray& secretKey);

// Checks key text against the vendor's 32-byte public key, for `product` on the computer
// whose code is `machineCode`, on `today`. Surrounding whitespace is ignored.
[[nodiscard]] LicenseCheck checkLicense(const QString& key, const QByteArray& publicKey,
                                        const QString& product, const QString& machineCode,
                                        const QDate& today);

struct LicenseKeyPair
{
    QByteArray secretKey; // 64 bytes: keep it private
    QByteArray publicKey; // 32 bytes: embedded in the application
};

// A key pair from 32 random bytes (QRandomGenerator::system() in the tool).
[[nodiscard]] LicenseKeyPair licenseKeyPair(const QByteArray& seed);

// A short code naming this computer for `product`, "ABCD-EFGH-JKMN-PQRS", derived from the
// system's machine id (QSysInfo::machineUniqueId()). Customers send it to get a key tied
// to their computer; the id itself is never shown.
[[nodiscard]] QString machineCode(const QByteArray& machineId, const QString& product);

} // namespace cabinet::core
