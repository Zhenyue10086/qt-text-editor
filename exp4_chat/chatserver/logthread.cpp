#include "logthread.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QDir>

LogThread::LogThread(const QString &filePath, QObject *parent)
    : QThread(parent)
    , m_filePath(filePath)
{
    setObjectName(QStringLiteral("LogThread"));
}

LogThread::~LogThread()
{
    stop();
    wait(3000);
}

void LogThread::post(const QString &line)
{
    {
        QMutexLocker locker(&m_mutex);
        // 防止磁盘异常时队列无限增长
        if (m_queue.size() > 5000)
            return;
        m_queue.enqueue(line);
    }
    m_pending.release();
}

void LogThread::stop()
{
    {
        QMutexLocker locker(&m_mutex);
        m_stop = true;
    }
    m_pending.release();
}

void LogThread::run()
{
    QDir().mkpath(QFileInfo(m_filePath).absolutePath());
    QFile file(m_filePath);
    if (!file.open(QIODevice::Append | QIODevice::Text)) {
        emit fileError(QStringLiteral("无法打开日志文件：%1（%2）")
                           .arg(m_filePath, file.errorString()));
    }

    for (;;) {
        m_pending.acquire();

        QString line;
        bool hasLine = false;
        bool shouldStop = false;
        {
            QMutexLocker locker(&m_mutex);
            if (m_queue.isEmpty()) {
                shouldStop = m_stop;
            } else {
                line = m_queue.dequeue();
                hasLine = true;
            }
        }
        if (!hasLine) {
            if (shouldStop)
                break;
            continue;
        }

        const QString timestamp = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));

        if (file.isOpen()) {
            QByteArray bytes = QStringLiteral("[%1] %2\n").arg(timestamp, line).toUtf8();
            file.write(bytes);
            file.flush();
        }
        emit lineWritten(timestamp, line);
    }

    if (file.isOpen())
        file.close();
}
