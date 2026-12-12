#include "LogFile.h"

#include <QDateTime>
#include <QDir>

#include <algorithm>

namespace cabinet::app {

namespace {

LogFile* s_log = nullptr;
QtMessageHandler s_console = nullptr;

const char* levelName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:
        return "debug";
    case QtInfoMsg:
        return "info";
    case QtWarningMsg:
        return "warning";
    case QtCriticalMsg:
    case QtFatalMsg:
        return "error";
    }
    return "";
}

} // namespace

LogFile::LogFile(const QString& filePath)
    : m_file(filePath)
{
    // Without the file (a full disk, say) Cabinet works all the same.
    (void)m_file.open(QIODevice::Append | QIODevice::Unbuffered);
    s_log = this;
    s_console = qInstallMessageHandler(&LogFile::handle);
}

LogFile::~LogFile()
{
    qInstallMessageHandler(s_console);
    s_log = nullptr;
}

QString LogFile::pathIn(const QString& dataDirectory)
{
    return QDir(dataDirectory).filePath(QStringLiteral("cabinet.log"));
}

QStringList LogFile::lastLines(const QString& filePath, int count)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n', Qt::SkipEmptyParts);
    return lines.mid(std::max<qsizetype>(lines.size() - count, 0));
}

void LogFile::handle(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    s_log->write(type, message);
    s_console(type, context, message);
}

void LogFile::write(QtMsgType type, const QString& message)
{
    const QMutexLocker lock(&m_mutex);
    startAgainWhenFull();
    if (m_file.isOpen()) {
        m_file.write(QStringLiteral("%1 %2: %3\n")
                         .arg(QDateTime::currentDateTime().toString(Qt::ISODate),
                              QString::fromLatin1(levelName(type)), message)
                         .toUtf8());
    }
}

void LogFile::startAgainWhenFull()
{
    if (m_file.size() < kMaxSize) {
        return;
    }
    const QString path = m_file.fileName();
    const QString old = path + QStringLiteral(".old");
    m_file.close();
    QFile::remove(old);
    QFile::rename(path, old);
    (void)m_file.open(QIODevice::Append | QIODevice::Unbuffered);
}

} // namespace cabinet::app
