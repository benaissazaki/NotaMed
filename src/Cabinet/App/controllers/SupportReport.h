#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace cabinet::app {

// A text file describing this computer and how Cabinet is doing, for the doctor to send when
// something is wrong. It holds nothing about patients, and Cabinet never sends it itself.
// Works without AppServices too: that is when the database could not be opened.
class SupportReport : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // The report written last, and its name; empty before.
    Q_PROPERTY(QUrl file READ file NOTIFY changed FINAL)
    Q_PROPERTY(QString fileName READ fileName NOTIFY changed FINAL)
    // Why the last one could not be written; empty when it was.
    Q_PROPERTY(QString error READ error NOTIFY changed FINAL)

public:
    using QObject::QObject;

    [[nodiscard]] QUrl file() const { return m_file; }
    [[nodiscard]] QString fileName() const { return m_file.fileName(); }
    [[nodiscard]] QString error() const { return m_error; }

    // Writes "Rapport Cabinet 2026-12-12 14-30.txt" on the desktop.
    Q_INVOKABLE bool create();
    // Writes it in `folder`.
    bool createIn(const QString& folder);

    [[nodiscard]] static QString text();

signals:
    void changed();

private:
    static QStringList computer();
    static QStringList licence();
    static QStringList data();
    static QStringList backups();
    static QStringList printers();
    static QStringList log();

    QUrl m_file;
    QString m_error;
};

} // namespace cabinet::app
