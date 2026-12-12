#include "BackupSettings.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

namespace notamed::app {

namespace {

constexpr QLatin1StringView kFolderKey("backup/folder");
constexpr QLatin1StringView kDailyKey("backup/daily");
constexpr QLatin1StringView kMonthsKey("backup/months");

} // namespace

QString BackupSettings::defaultFolder()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
        .filePath(QStringLiteral("NotaMed"));
}

QString BackupSettings::folder() const
{
    return QSettings().value(kFolderKey, defaultFolder()).toString();
}

void BackupSettings::chooseFolder(const QUrl& url)
{
    const QString path = url.toLocalFile();
    if (path.isEmpty() || path == folder()) {
        return;
    }
    QSettings().setValue(kFolderKey, path);
    emit folderChanged();
}

int BackupSettings::daily() const
{
    return QSettings().value(kDailyKey, data::Retention{}.daily).toInt();
}

int BackupSettings::months() const
{
    return QSettings().value(kMonthsKey, data::Retention{}.months).toInt();
}

void BackupSettings::setDaily(int value)
{
    value = std::clamp(value, 1, kMaxDaily);
    if (value != daily()) {
        QSettings().setValue(kDailyKey, value);
        emit retentionChanged();
    }
}

void BackupSettings::setMonths(int value)
{
    value = std::clamp(value, 0, kMaxMonths);
    if (value != months()) {
        QSettings().setValue(kMonthsKey, value);
        emit retentionChanged();
    }
}

} // namespace notamed::app
