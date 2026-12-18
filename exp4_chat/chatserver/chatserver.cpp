#include "chatserver.h"

#include "chatprotocol.h"
#include "clientsession.h"
#include "logthread.h"

#include <QDebug>
#include <QHostAddress>
#include <QJsonArray>
#include <QRegularExpression>
#include <QTcpSocket>
#include <QThread>
#include <QTimer>

ChatServer::ChatServer(QObject *parent)
    : QObject(parent)
    , m_tcpServer(new ChatTcpServer(this))
{
    connect(m_tcpServer, &ChatTcpServer::descriptorReady, this, &ChatServer::onDescriptor);
}

ChatServer::~ChatServer()
{
    shutdown();
}

QStringList ChatServer::onlineUsers() const
{
    QStringList users = m_users.keys();
    users.sort();          // 固定顺序，保证所有客户端看到的用户列表一致
    return users;
}

QStringList ChatServer::sessionThreadNames() const
{
    QStringList names;
    for (const Info &info : m_sessions) {
        if (info.thread)
            names.append(info.thread->objectName());
    }
    names.sort();
    return names;
}

void ChatServer::log(const QString &line)
{
    if (m_log)
        m_log->post(line);
    else
        qDebug().noquote() << line;
}

bool ChatServer::start(quint16 port, QString *error)
{
    if (m_running)
        return true;
    if (!m_tcpServer->listen(QHostAddress::Any, port)) {
        if (error)
            *error = m_tcpServer->errorString();
        return false;
    }

    m_running = true;
    m_port = m_tcpServer->serverPort();
    log(QStringLiteral("服务器启动：监听端口 %1，接受任意网卡连接").arg(m_port));
    emit runningChanged(true);
    emit usersChanged(QStringList());
    emit clientCountChanged(0);
    return true;
}

void ChatServer::stop()
{
    if (!m_running)
        return;

    m_running = false;
    m_tcpServer->close();
    log(QStringLiteral("服务器停止：关闭监听端口 %1").arg(m_port));

    const QList<ClientSession *> sessions = m_sessions.keys();
    for (ClientSession *session : sessions) {
        auto it = m_sessions.find(session);
        if (it != m_sessions.end())
            it->closing = true;
        send(session, Chat::makeServerShutdown());
    }
    for (ClientSession *session : sessions)
        closeSessionLater(session);

    m_users.clear();
    emit usersChanged(QStringList());
    emit clientCountChanged(0);
    emit runningChanged(false);
    QTimer::singleShot(600, this, &ChatServer::forceCleanup);
    log(QStringLiteral("服务器已停止"));
}

void ChatServer::shutdown()
{
    if (m_running)
        stop();
    forceCleanup();

    const QList<QThread *> threads = m_threads;
    for (QThread *thread : threads) {
        if (thread && thread->isRunning()) {
            thread->quit();
            thread->wait(1500);
        }
    }
    m_threads.clear();
}

void ChatServer::forceCleanup()
{
    if (m_running || m_sessions.isEmpty())
        return;   // 已重新启动或没有残留会话时不处理

    const QList<ClientSession *> sessions = m_sessions.keys();
    log(QStringLiteral("强制结束 %1 个残留会话线程").arg(sessions.size()));
    for (ClientSession *session : sessions) {
        const auto it = m_sessions.find(session);
        QThread *thread = (it != m_sessions.end()) ? it->thread : nullptr;
        if (thread && thread->isRunning()) {
            thread->quit();
            thread->wait(1000);
        }
    }
    m_sessions.clear();
    m_users.clear();
    emit usersChanged(QStringList());
    emit clientCountChanged(0);
}

void ChatServer::onDescriptor(qintptr descriptor)
{
    if (!m_running) {
        QTcpSocket socket;
        if (socket.setSocketDescriptor(descriptor))
            socket.close();
        return;
    }

    const QString peerLabel = QStringLiteral("socket#%1").arg(descriptor);

    auto *thread = new QThread(this);
    thread->setObjectName(QStringLiteral("ClientSession-%1").arg(++m_sessionCounter));

    auto *session = new ClientSession(descriptor, peerLabel);
    session->moveToThread(thread);

    Info info;
    info.thread = thread;
    info.peer = peerLabel;
    m_sessions.insert(session, info);
    m_threads.append(thread);

    connect(thread, &QThread::started, session, &ClientSession::start);
    connect(session, &ClientSession::jsonReceived, this, &ChatServer::onSessionJson);
    connect(session, &ClientSession::disconnected, this, &ChatServer::onSessionDisconnected);
    connect(session, &ClientSession::failed, this, &ChatServer::onSessionError);
    connect(session, &ClientSession::disconnected, thread, &QThread::quit);
    connect(thread, &QThread::finished, session, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    connect(thread, &QThread::finished, this, [this, thread] { m_threads.removeAll(thread); });

    thread->start();
    log(QStringLiteral("新客户端连接：%1，已创建线程 %2").arg(peerLabel, thread->objectName()));
}

void ChatServer::onSessionJson(ClientSession *session, const QJsonObject &object)
{
    auto it = m_sessions.find(session);
    if (it == m_sessions.end())
        return;

    const QString threadName = it->thread ? it->thread->objectName() : QStringLiteral("?");
    const QString who = it->loggedIn ? it->username : it->peer;
    log(QStringLiteral("线程 %1 收到来自 %2 的 JSON：\n%3")
            .arg(threadName, who, Chat::pretty(object)));

    const QString type = object.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("login")) {
        handleLogin(session, it.value(), object);
        return;
    }
    if (type == QStringLiteral("logout")) {
        if (it->loggedIn) {
            it->loggedOut = true;
            log(QStringLiteral("收到用户 %1 的 logout，准备关闭连接").arg(it->username));
        }
        closeSessionLater(session);
        return;
    }
    if (!it->loggedIn) {
        send(session, Chat::makeError(QStringLiteral("请先登录")));
        return;
    }
    if (type == QStringLiteral("message")) {
        handleMessage(session, it.value(), object);
    } else if (type == QStringLiteral("private")) {
        handlePrivate(session, it.value(), object);
    } else {
        log(QStringLiteral("忽略未知消息类型：%1").arg(type));
        send(session, Chat::makeError(QStringLiteral("未知消息类型：%1").arg(type)));
    }
}

void ChatServer::handleLogin(ClientSession *session, Info &info, const QJsonObject &object)
{
    if (!m_running) {
        send(session, Chat::makeLoginFail(QStringLiteral("服务器已停止")));
        closeSessionLater(session);
        return;
    }
    if (info.loggedIn) {
        send(session, Chat::makeError(QStringLiteral("已经登录")));
        return;
    }

    const QString username = object.value(QStringLiteral("username")).toString().trimmed();
    static const QRegularExpression whitespace(QStringLiteral("\\s"));
    if (username.isEmpty() || username.size() > 16) {
        send(session, Chat::makeLoginFail(QStringLiteral("昵称长度应为 1～16 个字符")));
        closeSessionLater(session);
        return;
    }
    if (username.contains(whitespace)) {
        send(session, Chat::makeLoginFail(QStringLiteral("昵称不能包含空白字符")));
        closeSessionLater(session);
        return;
    }
    if (m_users.contains(username)) {
        log(QStringLiteral("昵称 %1 已被占用，拒绝登录").arg(username));
        send(session, Chat::makeLoginFail(QStringLiteral("昵称“%1”已被占用").arg(username)));
        closeSessionLater(session);
        return;
    }

    info.username = username;
    info.loggedIn = true;
    m_users.insert(username, session);

    log(QStringLiteral("用户 %1 登录成功（线程 %2，在线 %3 人）")
            .arg(username, info.thread ? info.thread->objectName() : QStringLiteral("?"))
            .arg(m_users.size()));

    send(session, Chat::makeLoginOk(username, onlineUsers()));
    broadcastUserList(session);   // 新客户端已在 login_ok 中拿到列表，不再重复发送
    broadcastSystemMessage(QStringLiteral("%1 加入了聊天室").arg(username), session);

    emit usersChanged(onlineUsers());
    emit clientCountChanged(onlineCount());
}

void ChatServer::handleMessage(ClientSession *session, Info &info, const QJsonObject &object)
{
    Q_UNUSED(session)
    const QString text = object.value(QStringLiteral("text")).toString().trimmed();
    if (text.isEmpty())
        return;
    if (text.size() > 2000)
        return;

    QJsonObject message{{QStringLiteral("type"), QStringLiteral("message")},
                        {QStringLiteral("sender"), info.username},
                        {QStringLiteral("text"), text}};
    log(QStringLiteral("广播消息来自 %1：%2").arg(info.username, text));
    broadcast(message);
}

void ChatServer::handlePrivate(ClientSession *session, Info &info, const QJsonObject &object)
{
    const QString target = object.value(QStringLiteral("target")).toString().trimmed();
    const QString text = object.value(QStringLiteral("text")).toString().trimmed();
    if (target.isEmpty() || text.isEmpty())
        return;
    if (text.size() > 2000)
        return;
    if (target == info.username) {
        send(session, Chat::makeError(QStringLiteral("不能给自己发送私聊")));
        return;
    }
    ClientSession *targetSession = m_users.value(target, nullptr);
    if (!targetSession) {
        send(session, Chat::makeError(QStringLiteral("私聊失败：用户“%1”不在线").arg(target)));
        log(QStringLiteral("私聊失败：%1 -> %2（用户不在线）").arg(info.username, target));
        return;
    }

    QJsonObject message{{QStringLiteral("type"), QStringLiteral("private")},
                        {QStringLiteral("sender"), info.username},
                        {QStringLiteral("target"), target},
                        {QStringLiteral("text"), text}};
    log(QStringLiteral("私聊：%1 -> %2：%3").arg(info.username, target, text));
    send(targetSession, message);
    send(session, message);   // 回显给发送者，保证双方看到一致内容
}

void ChatServer::onSessionDisconnected(ClientSession *session)
{
    auto it = m_sessions.find(session);
    if (it == m_sessions.end())
        return;

    const Info info = *it;
    m_sessions.erase(it);

    if (info.loggedIn) {
        m_users.remove(info.username);
        QString reason = QStringLiteral("异常断开（未发送 logout）");
        QString notice = QStringLiteral("%1 异常断开了连接").arg(info.username);
        if (info.closing) {
            reason = QStringLiteral("服务器停止，连接关闭");
        } else if (info.loggedOut) {
            reason = QStringLiteral("退出聊天室");
            notice = QStringLiteral("%1 退出了聊天室").arg(info.username);
        }
        log(QStringLiteral("用户 %1 %2，剩余在线 %3 人")
                .arg(info.username, reason)
                .arg(m_users.size()));

        if (m_running) {
            broadcastUserList();
            broadcastSystemMessage(notice);
            emit usersChanged(onlineUsers());
        }
    } else {
        log(QStringLiteral("未登录的客户端 %1 已断开").arg(info.peer));
    }

    emit clientCountChanged(onlineCount());
}

void ChatServer::onSessionError(ClientSession *session, const QString &message)
{
    auto it = m_sessions.find(session);
    const QString who = (it != m_sessions.end() && it->loggedIn) ? it->username
                                                                  : (it != m_sessions.end() ? it->peer
                                                                                             : QStringLiteral("?"));
    log(QStringLiteral("套接字错误（%1）：%2").arg(who, message));
}

void ChatServer::send(ClientSession *session, const QJsonObject &object)
{
    if (!session)
        return;

    auto it = m_sessions.find(session);
    const QString recipient = (it != m_sessions.end() && it->loggedIn) ? it->username
                                                                        : (it != m_sessions.end() ? it->peer
                                                                                                   : QStringLiteral("?"));
    log(QStringLiteral("发送给 %1：\n%2").arg(recipient, Chat::pretty(object)));

    // 队列连接：真正写套接字发生在该会话自己的线程中
    QMetaObject::invokeMethod(
        session, [session, object]() { session->sendObject(object); }, Qt::QueuedConnection);
}

void ChatServer::closeSessionLater(ClientSession *session)
{
    QMetaObject::invokeMethod(
        session, [session]() { session->closeSession(); }, Qt::QueuedConnection);
}

void ChatServer::broadcast(const QJsonObject &object, ClientSession *except)
{
    for (auto it = m_sessions.begin(); it != m_sessions.end(); ++it) {
        if (it->loggedIn && !it->closing && it.key() != except)
            send(it.key(), object);
    }
}

void ChatServer::broadcastUserList(ClientSession *except)
{
    broadcast(Chat::makeUserList(onlineUsers()), except);
}

void ChatServer::broadcastSystemMessage(const QString &text, ClientSession *except)
{
    QJsonObject message{{QStringLiteral("type"), QStringLiteral("message")},
                        {QStringLiteral("sender"), QStringLiteral("系统")},
                        {QStringLiteral("text"), text}};
    broadcast(message, except);
}
