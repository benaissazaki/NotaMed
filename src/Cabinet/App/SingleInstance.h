#pragma once

#include <QLocalServer>
#include <QLockFile>
#include <QObject>
#include <QString>

namespace cabinet::app {

// Keeps Cabinet to one running copy per data folder. The first holds a lock file there; a
// later one tells the first, which then shows its window, and quits.
class SingleInstance : public QObject
{
    Q_OBJECT

public:
    explicit SingleInstance(const QString& dataDirectory, QObject* parent = nullptr);

    // Whether this copy may run. When the running one is closing (it makes a backup), waits
    // for it. Otherwise false, once the running copy has been told.
    [[nodiscard]] bool start();

    // Stops answering later copies, which then wait for this one to be gone.
    void stop() { m_server.close(); }

signals:
    void startedAgain();

private:
    [[nodiscard]] bool tellRunningCopy() const;

    QLockFile m_lock;
    QString m_serverName;
    QLocalServer m_server{this};
};

} // namespace cabinet::app
