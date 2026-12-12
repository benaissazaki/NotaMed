#include "SingleInstance.h"

#include <QCryptographicHash>
#include <QDir>
#include <QLocalSocket>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace notamed::app {

namespace {

constexpr int kTellTimeoutMs = 1000;
constexpr int kClosingTimeoutMs = 15000;

} // namespace

SingleInstance::SingleInstance(const QString& dataDirectory, QObject* parent)
    : QObject(parent)
    , m_lock(QDir(dataDirectory).filePath(QStringLiteral("notamed.lock")))
    // One name per data folder: another user of this computer has their own NotaMed.
    , m_serverName(QStringLiteral("notamed-") +
                   QString::fromLatin1(
                       QCryptographicHash::hash(dataDirectory.toUtf8(), QCryptographicHash::Sha256)
                           .toHex()
                           .left(16)))
{
    QDir().mkpath(dataDirectory);
    m_lock.setStaleLockTime(0); // held for hours; one left by a crash is still recognised
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&m_server, &QLocalServer::newConnection, this, [this] {
        delete m_server.nextPendingConnection(); // connecting is the whole message
        emit startedAgain();
    });
}

bool SingleInstance::start()
{
    // Without a lock file (a full disk, say), open all the same.
    if (!m_lock.tryLock(0) && m_lock.error() == QLockFile::LockFailedError) {
        if (tellRunningCopy()) {
            return false;
        }
        if (!m_lock.tryLock(kClosingTimeoutMs)) {
            return false;
        }
    }
    QLocalServer::removeServer(m_serverName); // left by a crash
    m_server.listen(m_serverName);
    return true;
}

bool SingleInstance::tellRunningCopy() const
{
#ifdef Q_OS_WIN
    // Windows only lets the program the user just started come to the front: pass that on.
    AllowSetForegroundWindow(ASFW_ANY);
#endif
    QLocalSocket socket;
    socket.connectToServer(m_serverName);
    return socket.waitForConnected(kTellTimeoutMs);
}

} // namespace notamed::app
