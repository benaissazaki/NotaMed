#include "SupportReport.h"

#include "AppServices.h"
#include "FormDates.h"
#include "LogFile.h"
#include "PrescriptionPrinter.h"
#include "data/Database.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPrinterInfo>
#include <QSaveFile>
#include <QScreen>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#else
#include <unistd.h>
#endif

namespace cabinet::app {

namespace {

constexpr int kLogLines = 60;

qint64 memorySize()
{
#ifdef Q_OS_WIN
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    return GlobalMemoryStatusEx(&memory) ? static_cast<qint64>(memory.ullTotalPhys) : 0;
#else
    return static_cast<qint64>(sysconf(_SC_PHYS_PAGES)) * sysconf(_SC_PAGE_SIZE);
#endif
}

QString sizeText(qint64 bytes)
{
    return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
}

QString dataDirectory()
{
    const AppServices* services = AppServices::instance();
    return services != nullptr ? services->filesDirectory()
                               : data::FileStore::defaultDataDirectory();
}

// Paths in the user's folder hold their name: "~" says as much.
QString withoutUserName(QString text)
{
    const QString home = QDir::homePath();
    text.replace(home, QStringLiteral("~"), Qt::CaseInsensitive);
    return text.replace(QDir::toNativeSeparators(home), QStringLiteral("~"), Qt::CaseInsensitive);
}

} // namespace

bool SupportReport::create()
{
    return createIn(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation));
}

bool SupportReport::createIn(const QString& folder)
{
    const QString name =
        QStringLiteral("Rapport Cabinet %1.txt")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH-mm")));
    const QString path = QDir(folder).filePath(name);
    QSaveFile file(path);
    // (The mark at the start tells every text editor that the accents are in UTF-8.)
    const bool written = file.open(QIODevice::WriteOnly | QIODevice::Text) &&
                         file.write("\xEF\xBB\xBF" + text().toUtf8()) > 0 && file.commit();
    m_file = written ? QUrl::fromLocalFile(path) : QUrl();
    m_error = written ? QString() : tr("The report could not be written to the desktop.");
    emit changed();
    return written;
}

QString SupportReport::text()
{
    QStringList lines{
        tr("Cabinet report, %1")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("dd/MM/yyyy HH:mm")))};
    for (const QStringList& section :
         {computer(), licence(), data(), backups(), printers(), log()}) {
        if (!section.isEmpty()) {
            lines << QString() << section;
        }
    }
    return withoutUserName(lines.join(u'\n')) + u'\n';
}

QStringList SupportReport::computer()
{
    QStringList lines{
        tr("Version: %1").arg(QCoreApplication::applicationVersion()),
        tr("System: %1 (%2)")
            .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture()),
        tr("Memory: %1").arg(sizeText(memorySize())),
    };
    for (const QScreen* screen : QGuiApplication::screens()) {
        const QSize pixels = screen->size() * screen->devicePixelRatio();
        lines << tr("Screen: %1 × %2, scale %3%")
                     .arg(pixels.width())
                     .arg(pixels.height())
                     .arg(qRound(screen->devicePixelRatio() * 100));
    }
    return lines;
}

QStringList SupportReport::licence()
{
    const AppServices* services = AppServices::instance();
    if (services == nullptr) {
        return {};
    }
    const LicenseManager* license = AppServices::instance()->license();
    if (!license->enabled()) {
        return {};
    }
    QString state = license->readOnlyText();
    if (!license->readOnly()) {
        state = license->expires().isValid()
                    ? tr("valid until %1").arg(formDate(license->expires()))
                    : tr("valid, no end date");
    }
    return {tr("Licence: %1 (%2)").arg(state, license->status()),
            tr("This computer's code: %1").arg(license->machineCode())};
}

QStringList SupportReport::data()
{
    const QString folder = dataDirectory();
    QStringList lines{
        tr("Data folder: %1").arg(folder),
        tr("Free space there: %1").arg(sizeText(QStorageInfo(folder).bytesAvailable())),
        tr("Database size: %1")
            .arg(sizeText(
                QFileInfo(QDir(folder).filePath(QStringLiteral("cabinet.sqlite"))).size())),
    };
    AppServices* services = AppServices::instance();
    if (services == nullptr) {
        return lines << tr("Database: cannot be opened");
    }
    const data::DatabaseState state = services->database().state();
    if (!state.problem.isEmpty()) {
        return lines << tr("Database: damaged (%1)").arg(state.problem);
    }
    return lines << tr("Database: intact, version %1").arg(state.version)
                 << tr("Patients: %1").arg(state.patients)
                 << tr("Consultations: %1").arg(state.consultations)
                 << tr("Medications: %1").arg(state.medications);
}

QStringList SupportReport::backups()
{
    const QString folder = BackupSettings().folder();
    QStringList lines{tr("Backup folder: %1").arg(folder)};
    if (QFileInfo(folder).isDir()) {
        lines << tr("Free space there: %1").arg(sizeText(QStorageInfo(folder).bytesAvailable()))
              << tr("Daily backups there: %1").arg(data::dailyBackups(folder).size());
    } else {
        lines << tr("This folder cannot be found.");
    }
    if (AppServices* services = AppServices::instance()) {
        lines << services->backups()->lastBackupText();
        if (!services->backups()->error().isEmpty()) {
            lines << services->backups()->error();
        }
    }
    return lines;
}

QStringList SupportReport::printers()
{
    const QStringList names = QPrinterInfo::availablePrinterNames();
    if (names.isEmpty()) {
        return {tr("Printers: none")};
    }
    const QString byDefault = QPrinterInfo::defaultPrinterName();
    const PrescriptionPrinter prescriptions; // as it would print now
    return {tr("Printers: %1").arg(names.join(QStringLiteral(", "))),
            tr("Default printer: %1").arg(byDefault.isEmpty() ? tr("none") : byDefault),
            tr("Prescriptions: %1, on %2 paper")
                .arg(prescriptions.printerName(), prescriptions.paper())};
}

QStringList SupportReport::log()
{
    return QStringList{tr("Latest messages:")}
           << LogFile::lastLines(LogFile::pathIn(dataDirectory()), kLogLines);
}

} // namespace cabinet::app
