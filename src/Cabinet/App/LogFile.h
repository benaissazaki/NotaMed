#pragma once

#include <QFile>
#include <QMutex>
#include <QString>

namespace cabinet::app {

// Keeps what Cabinet reports (qInfo, qWarning, qCritical) in a file, for support: an
// application started from an icon has nowhere else to say it. While one exists, every
// message goes to it, and still to the console.
//
// The file is kept small: past kMaxSize it becomes "<name>.old", replacing the earlier one.
class LogFile
{
public:
    static constexpr qint64 kMaxSize = 1024 * 1024;

    explicit LogFile(const QString& filePath);
    ~LogFile();

    LogFile(const LogFile&) = delete;
    LogFile& operator=(const LogFile&) = delete;

private:
    static void handle(QtMsgType type, const QMessageLogContext& context, const QString& message);
    void write(QtMsgType type, const QString& message);
    void startAgainWhenFull();

    QFile m_file;
    QMutex m_mutex; // messages come from any thread
};

} // namespace cabinet::app
