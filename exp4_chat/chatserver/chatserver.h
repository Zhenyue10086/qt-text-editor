#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QTcpServer>

class ClientSession;
class LogThread;
class QThread;

/// 重写 incomingConnection，直接拿到套接字描述符，交给会话线程创建 QTcpSocket
class ChatTcpServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatTcpServer(QObject *parent = nullptr) : QTcpServer(parent) {}

signals:
    void descriptorReady(qintptr descriptor);

protected:
    void incomingConnection(qintptr socketDescriptor) override
    {
        emit descriptorReady(socketDescriptor);
    }
};

/**
 * 聊天室服务器核心逻辑（运行在 UI 主线程）。
 *
 * 每个客户端连接由一个 ClientSession + 独立 QThread 负责网络读写；
 * 服务器只在主线程中维护用户表并通过队列连接与会话线程通信，因此
 * 用户表不需要加锁，广播顺序也能保持一致。
 */
class ChatServer : public QObject
{
    Q_OBJECT

public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    void setLogThread(LogThread *logThread) { m_log = logThread; }

    bool start(quint16 port, QString *error = nullptr);
    void stop();
    void shutdown();                 // 停止并同步结束所有会话线程（关闭窗口时调用）
    bool isRunning() const { return m_running; }
    quint16 port() const { return m_port; }
    int onlineCount() const { return m_users.size(); }
    QStringList onlineUsers() const;
    QStringList sessionThreadNames() const;

signals:
    void usersChanged(const QStringList &users);
    void runningChanged(bool running);
    void clientCountChanged(int count);

private slots:
    void onDescriptor(qintptr descriptor);
    void onSessionJson(ClientSession *session, const QJsonObject &object);
    void onSessionDisconnected(ClientSession *session);
    void onSessionError(ClientSession *session, const QString &message);
    void forceCleanup();

private:
    struct Info {
        QThread *thread = nullptr;
        QString peer;
        QString username;
        bool loggedIn = false;
        bool closing = false;      // 服务器停止导致的关闭
        bool loggedOut = false;    // 收到客户端 logout
    };

    void handleLogin(ClientSession *session, Info &info, const QJsonObject &object);
    void handleMessage(ClientSession *session, Info &info, const QJsonObject &object);
    void handlePrivate(ClientSession *session, Info &info, const QJsonObject &object);
    void send(ClientSession *session, const QJsonObject &object);
    void broadcast(const QJsonObject &object, ClientSession *except = nullptr);
    void broadcastUserList(ClientSession *except = nullptr);
    void broadcastSystemMessage(const QString &text, ClientSession *except = nullptr);
    void log(const QString &line);
    void closeSessionLater(ClientSession *session);

    QHash<ClientSession *, Info> m_sessions;
    QHash<QString, ClientSession *> m_users;
    QList<QThread *> m_threads;
    ChatTcpServer *m_tcpServer = nullptr;
    LogThread *m_log = nullptr;
    bool m_running = false;
    quint16 m_port = 0;
    int m_sessionCounter = 0;
};

#endif // CHATSERVER_H
