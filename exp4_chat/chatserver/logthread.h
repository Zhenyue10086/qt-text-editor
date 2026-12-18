#ifndef LOGTHREAD_H
#define LOGTHREAD_H

#include <QMutex>
#include <QQueue>
#include <QSemaphore>
#include <QString>
#include <QThread>

/**
 * 服务器日志线程（继承 QThread 的写法）。
 *
 * 主线程/会话线程只负责把日志放入队列（post），真正的格式化、写文件和
 * 通知界面由日志线程完成，避免磁盘 I/O 阻塞网络收发和界面刷新。
 * 队列用 QSemaphore 计数，run() 通过 acquire() 等待新日志并批量处理。
 */
class LogThread : public QThread
{
    Q_OBJECT

public:
    explicit LogThread(const QString &filePath, QObject *parent = nullptr);
    ~LogThread() override;

    /// 线程安全：任意线程都可以调用
    void post(const QString &line);

    /// 请求退出（处理完剩余日志后结束）
    void stop();

signals:
    void lineWritten(const QString &timestamp, const QString &line);
    void fileError(const QString &message);

protected:
    void run() override;

private:
    QString m_filePath;
    QMutex m_mutex;
    QQueue<QString> m_queue;
    QSemaphore m_pending;
    bool m_stop = false;
};

#endif // LOGTHREAD_H
