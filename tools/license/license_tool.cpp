// notamed-license: makes the vendor's signing keys and issues licence keys.
//
//   notamed-license keygen                      new key pair (private key kept outside the repo)
//   notamed-license issue --licensee "Dr X" [--edition pro] [--features a,b]
//                      [--expires 2027-12-31] [--machine ABCD-EFGH-JKMN-PQRS]
//   notamed-license check <key> [--machine CODE]  what a key says, and whether it is valid
//
// The private key signs keys: keep it safe and backed up. Losing it means no new keys
// for the apps already shipped with its public key.

#include "core/licensing/License.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTextStream>

#include <array>

namespace {

using namespace notamed::core;

const QString kProduct = QStringLiteral("notamed");

QTextStream& out()
{
    static QTextStream stream(stdout);
    return stream;
}

QTextStream& err()
{
    static QTextStream stream(stderr);
    return stream;
}

QString defaultPrivateKey()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
        .filePath(kProduct + QStringLiteral("-license/private.key"));
}

QString defaultPublicKey()
{
    return QStringLiteral(NOTAMED_SOURCE_DIR "/packaging/license-public.key");
}

QByteArray readHex(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QByteArray::fromHex(file.readAll().trimmed());
}

bool writeFile(const QString& path, const QByteArray& content, bool secret)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    if (secret) {
        file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    }
    return file.write(content) == content.size();
}

int keygen(const QCommandLineParser& args)
{
    const QString privatePath = args.value(QStringLiteral("private-key"));
    const QString publicPath = args.value(QStringLiteral("public-key"));
    if (QFile::exists(privatePath) && !args.isSet(QStringLiteral("force"))) {
        // Keep it: replacing it would invalidate every key issued with it. Its second half
        // is the public key, written again in case it is missing.
        const QByteArray secretKey = readHex(privatePath);
        if (secretKey.size() != 64 ||
            !writeFile(publicPath, secretKey.right(32).toHex() + '\n', false)) {
            err() << "Cannot read " << privatePath << " or write " << publicPath << ".\n";
            return 1;
        }
        out() << "Kept the existing private key: " << privatePath << "\n"
              << "Public key:  " << publicPath << "\n"
              << "(--force makes a new pair, invalidating every key already issued.)\n";
        return 0;
    }
    std::array<quint32, 8> random{};
    QRandomGenerator::system()->fillRange(random.data(), random.size());
    const QByteArray seed(reinterpret_cast<const char*>(random.data()), 32);
    const LicenseKeyPair pair = licenseKeyPair(seed);
    if (!writeFile(privatePath, pair.secretKey.toHex() + '\n', true) ||
        !writeFile(publicPath, pair.publicKey.toHex() + '\n', false)) {
        err() << "Cannot write the keys.\n";
        return 1;
    }
    out() << "Private key: " << privatePath << "  (keep it secret, back it up)\n"
          << "Public key:  " << publicPath << "  (commit it; rebuild the app)\n";
    return 0;
}

int issue(const QCommandLineParser& args)
{
    const QByteArray secretKey = readHex(args.value(QStringLiteral("private-key")));
    if (secretKey.size() != 64) {
        err() << "No private key at " << args.value(QStringLiteral("private-key"))
              << " (run keygen first).\n";
        return 1;
    }
    License license;
    license.product = kProduct;
    license.licensee = args.value(QStringLiteral("licensee")).trimmed();
    license.edition = args.value(QStringLiteral("edition")).trimmed();
    for (const QString& feature :
         args.value(QStringLiteral("features")).split(u',', Qt::SkipEmptyParts)) {
        license.features << feature.trimmed();
    }
    license.issued = QDate::currentDate();
    if (args.isSet(QStringLiteral("expires"))) {
        license.expires = QDate::fromString(args.value(QStringLiteral("expires")), Qt::ISODate);
        if (!license.expires.isValid()) {
            err() << "--expires takes a date as YYYY-MM-DD.\n";
            return 1;
        }
    }
    license.machine = args.value(QStringLiteral("machine")).trimmed().toUpper();
    if (license.licensee.isEmpty()) {
        err() << "--licensee is required.\n";
        return 1;
    }
    out() << signLicense(licensePayload(license), secretKey) << '\n';
    return 0;
}

int check(const QCommandLineParser& args)
{
    const QStringList positional = args.positionalArguments();
    if (positional.size() < 2) {
        err() << "Usage: check <key> [--machine CODE]\n";
        return 1;
    }
    const QByteArray publicKey = readHex(args.value(QStringLiteral("public-key")));
    const QString machine = args.value(QStringLiteral("machine")).trimmed().toUpper();
    const LicenseCheck result =
        checkLicense(positional.at(1), publicKey, kProduct, machine, QDate::currentDate());
    static const char* const names[] = {"valid",           "missing",         "malformed",
                                        "bad signature",   "another product", "expired",
                                        "another computer"};
    out() << "Status:   " << names[static_cast<int>(result.status)] << '\n'
          << "Licensee: " << result.license.licensee << '\n'
          << "Edition:  " << result.license.edition << '\n'
          << "Features: " << result.license.features.join(QStringLiteral(", ")) << '\n'
          << "Issued:   " << result.license.issued.toString(Qt::ISODate) << '\n'
          << "Expires:  "
          << (result.license.expires.isValid() ? result.license.expires.toString(Qt::ISODate)
                                               : QStringLiteral("never"))
          << '\n'
          << "Machine:  "
          << (result.license.machine.isEmpty() ? QStringLiteral("any") : result.license.machine)
          << '\n';
    return result.status == LicenseStatus::Valid ? 0 : 2;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    QCommandLineParser args;
    args.setApplicationDescription(QStringLiteral("Makes signing keys and licence keys for ") +
                                   kProduct + QStringLiteral(".\nCommands: keygen, issue, check."));
    args.addHelpOption();
    args.addPositionalArgument(QStringLiteral("command"), QStringLiteral("keygen, issue or check"));
    args.addOptions({
        {QStringLiteral("private-key"), QStringLiteral("Private key file."), QStringLiteral("path"),
         defaultPrivateKey()},
        {QStringLiteral("public-key"), QStringLiteral("Public key file."), QStringLiteral("path"),
         defaultPublicKey()},
        {QStringLiteral("force"), QStringLiteral("keygen: replace an existing key pair.")},
        {QStringLiteral("licensee"), QStringLiteral("issue: who the licence is for."),
         QStringLiteral("name")},
        {QStringLiteral("edition"), QStringLiteral("issue: edition name."), QStringLiteral("name")},
        {QStringLiteral("features"), QStringLiteral("issue: comma-separated features."),
         QStringLiteral("list")},
        {QStringLiteral("expires"), QStringLiteral("issue: last valid day (YYYY-MM-DD)."),
         QStringLiteral("date")},
        {QStringLiteral("machine"), QStringLiteral("issue/check: machine code of the computer."),
         QStringLiteral("code")},
    });
    args.process(app);

    const QString command = args.positionalArguments().value(0);
    if (command == QLatin1String("keygen")) {
        return keygen(args);
    }
    if (command == QLatin1String("issue")) {
        return issue(args);
    }
    if (command == QLatin1String("check")) {
        return check(args);
    }
    args.showHelp(1);
}
