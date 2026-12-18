#ifndef CLIENTSESSION_H
#define CLIENTSESSION_H

#include "chatprotocol.h"

#include <QObject>
#include <QString>

class QTcpSocket;

/**
 * 一个客户端连接对应一个 ClientSession 对象，它被 moveToThread 到独立线程，
 * 该线程中的 QTcpSocket 负责这个连接的全部读写。
 *
 * 主线程中的 ChatServer 只通过信号/槽与它通信：
 *  - 会话线程 -> 主线程：jsonReceived / disconnected / failed（均为跨线程队列连接）
 *  - 主线程 -> 会话线程：sendObject / closeSession（队列连接）
 */
class ClientSession : public QObject
{
    Q_OBJECT

public:
    ClientSession(qintptr socketDescriptor, const QString &peer, QObject *parent = nullptr);

public slots:
    void start();
    void sendObject(const QJsonObject &object);
    void closeSession();

signals:
    void jsonReceived(ClientSession *session, const QJsonObject &object);
    void disconnected(ClientSession *session);
    void failed(ClientSession *session, const QString &message);

private slots:
    void onReadyRead();
    void onDisconnected();
    void onSocketError();

private:
    void finishDisconnected();

    qintptr m_descriptor;
    QString m_peer;
    QTcpSocket *m_socket = nullptr;
    Chat::JsonLineParser m_parser;
    bool m_disconnectedEmitted = false;
};

#endif // CLIENTSESSION_H
