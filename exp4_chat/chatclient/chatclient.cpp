#include "chatclient.h"

#include "chatprotocol.h"

#include <QAbstractSocket>
#include <QJsonObject>
#include <QTcpSocket>
#include <QTimer>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
{
}

void ChatClient::ensureSocket()
{
    if (m_socket)
        return;

    m_socket = new QTcpSocket(this);
    m_connectTimer = new QTimer(this);
    m_connectTimer->setSingleShot(true);
    m_connectTimer->setInterval(5000);

    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ChatClient::onSocketError);
    connect(m_connectTimer, &QTimer::timeout, this, &ChatClient::onConnectTimeout);
}

void ChatClient::connectToServer(const QString &host, quint16 port, const QString &username)
{
    ensureSocket();

    m_username = username.trimmed();
    m_connected = false;
    m_loggedIn = false;
    m_manualDisconnect = false;
    m_loginRejected = false;
    m_serverShutdown = false;
    m_connectionErrorReported = false;
    m_parser.clear();

    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->abort();

    m_connectTimer->start();
    m_socket->connectToHost(host, port);
}

void ChatClient::sendObject(const QJsonObject &object)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(Chat::encodeLine(object));
}

void ChatClient::disconnectFromServer()
{
    ensureSocket();
    m_manualDisconnect = true;
    if (m_connectTimer)
        m_connectTimer->stop();

    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        if (m_loggedIn) {
            m_socket->write(Chat::encodeLine(Chat::makeLogout()));
            m_socket->flush();
        }
        m_socket->disconnectFromHost();
    } else {
        m_socket->abort();
    }
}

void ChatClient::shutdown()
{
    m_manualDisconnect = true;
    if (m_connectTimer)
        m_connectTimer->stop();
    if (m_socket) {
        if (m_socket->state() == QAbstractSocket::ConnectedState) {
            if (m_loggedIn)
                m_socket->write(Chat::encodeLine(Chat::makeLogout()));
            m_socket->flush();
            m_socket->waitForBytesWritten(500);
        }
        m_socket->abort();
    }
}

void ChatClient::onConnected()
{
    m_connected = true;
    m_connectTimer->stop();
    sendObject(Chat::makeLogin(m_username));
}

void ChatClient::onReadyRead()
{
    const QList<QJsonObject> objects = m_parser.feed(m_socket->readAll());
    for (const QJsonObject &object : objects) {
        const QString type = object.value(QStringLiteral("type")).toString();
        if (type == QStringLiteral("login_ok")) {
            m_loggedIn = true;
            emit loginSucceeded(object.value(QStringLiteral("username")).toString(),
                                Chat::toStringList(object.value(QStringLiteral("userlist"))));
        } else if (type == QStringLiteral("login_fail")) {
            m_loginRejected = true;
            emit loginFailed(object.value(QStringLiteral("reason")).toString());
        } else if (type == QStringLiteral("userlist")) {
            emit userListChanged(Chat::toStringList(object.value(QStringLiteral("userlist"))));
        } else if (type == QStringLiteral("server_shutdown")) {
            m_serverShutdown = true;
            emit messageReceived(object);
        } else {
            emit messageReceived(object);
        }
    }
}

void ChatClient::onSocketError()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState)
        return;   // 已连接后的错误交给 disconnected 处理

    if (m_connectionErrorReported || m_manualDisconnect || m_loginRejected)
        return;

    m_connectionErrorReported = true;
    if (m_connectTimer)
        m_connectTimer->stop();
    emit connectionFailed(m_socket->errorString());
}

void ChatClient::onConnectTimeout()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState || m_loggedIn)
        return;
    if (m_connectionErrorReported)
        return;

    m_connectionErrorReported = true;
    m_socket->abort();
    emit connectionFailed(QStringLiteral("连接超时（5 秒）"));
}

void ChatClient::onDisconnected()
{
    if (m_connectTimer)
        m_connectTimer->stop();

    const bool wasConnected = m_connected;
    const bool wasLoggedIn = m_loggedIn;
    const bool manual = m_manualDisconnect;
    const bool rejected = m_loginRejected;
    const bool shutdown = m_serverShutdown;
    const bool errorReported = m_connectionErrorReported;

    m_connected = false;
    m_loggedIn = false;
    m_username.clear();
    m_manualDisconnect = false;
    m_loginRejected = false;
    m_serverShutdown = false;
    m_connectionErrorReported = false;

    if (manual || rejected || errorReported || !wasConnected)
        return;

    if (shutdown)
        emit disconnectedFromServer(QStringLiteral("服务器已关闭"));
    else if (wasLoggedIn)
        emit disconnectedFromServer(QStringLiteral("与服务器的连接已断开"));
    else
        emit disconnectedFromServer(QStringLiteral("连接被服务器关闭"));
}
