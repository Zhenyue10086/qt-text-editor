#include "clientsession.h"

#include <QAbstractSocket>
#include <QTcpSocket>

ClientSession::ClientSession(qintptr socketDescriptor, const QString &peer, QObject *parent)
    : QObject(parent)
    , m_descriptor(socketDescriptor)
    , m_peer(peer)
{
}

void ClientSession::start()
{
    // 在工作线程内创建并接管套接字，之后该套接字只在本线程中使用
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientSession::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientSession::onDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ClientSession::onSocketError);

    if (!m_socket->setSocketDescriptor(m_descriptor)) {
        emit failed(this, QStringLiteral("套接字描述符接管失败：%1").arg(m_socket->errorString()));
        emit disconnected(this);
    }
}

void ClientSession::sendObject(const QJsonObject &object)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(Chat::encodeLine(object));
}

void ClientSession::closeSession()
{
    if (!m_socket) {
        finishDisconnected();
        return;
    }
    if (m_socket->state() == QAbstractSocket::UnconnectedState) {
        finishDisconnected();
        return;
    }
    // disconnectFromHost 会先把缓冲区里的数据发完，再关闭连接
    m_socket->disconnectFromHost();
}

void ClientSession::onReadyRead()
{
    const QList<QJsonObject> objects = m_parser.feed(m_socket->readAll());
    for (const QJsonObject &object : objects)
        emit jsonReceived(this, object);

    if (m_parser.overflowed()) {
        emit failed(this, QStringLiteral("收到超长数据，连接被关闭"));
        closeSession();
    }
}

void ClientSession::onSocketError()
{
    // 对端正常关闭时会伴随 RemoteHostClosedError，这里交给 disconnected 处理
    if (m_socket->error() != QAbstractSocket::RemoteHostClosedError)
        emit failed(this, QStringLiteral("%1：%2").arg(m_peer, m_socket->errorString()));
}

void ClientSession::onDisconnected()
{
    finishDisconnected();
}

void ClientSession::finishDisconnected()
{
    if (m_disconnectedEmitted)
        return;
    m_disconnectedEmitted = true;
    emit disconnected(this);
}
