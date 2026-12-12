#pragma once

#include "data/Backups.h"

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace notamed::app {

// Where backups go and how many are kept. Per computer (QSettings), saved as soon as
// changed: every instance reads the same values.
class BackupSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString folder READ folder NOTIFY folderChanged FINAL)
    Q_PROPERTY(QUrl folderUrl READ folderUrl NOTIFY folderChanged FINAL)
    // The newest backups kept, then one a month for `months` months (see data::Retention).
    Q_PROPERTY(int daily READ daily WRITE setDaily NOTIFY retentionChanged FINAL)
    Q_PROPERTY(int months READ months WRITE setMonths NOTIFY retentionChanged FINAL)
    Q_PROPERTY(int maxDaily MEMBER kMaxDaily CONSTANT FINAL)
    Q_PROPERTY(int maxMonths MEMBER kMaxMonths CONSTANT FINAL)

public:
    static constexpr int kMaxDaily = 365;
    static constexpr int kMaxMonths = 120;

    using QObject::QObject;

    // Documents/NotaMed, unless another folder was chosen.
    [[nodiscard]] QString folder() const;
    [[nodiscard]] QUrl folderUrl() const { return QUrl::fromLocalFile(folder()); }
    [[nodiscard]] static QString defaultFolder();
    Q_INVOKABLE void chooseFolder(const QUrl& url);

    [[nodiscard]] int daily() const;
    [[nodiscard]] int months() const;
    // Kept within 1 to kMaxDaily, and 0 to kMaxMonths.
    void setDaily(int value);
    void setMonths(int value);
    [[nodiscard]] data::Retention retention() const
    {
        return {.daily = daily(), .months = months()};
    }

signals:
    void folderChanged();
    void retentionChanged();
};

} // namespace notamed::app
