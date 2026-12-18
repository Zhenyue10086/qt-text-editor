#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include "chatprotocol.h"

#include <QObject>
#include <QString>
#include <QStringList>

class QTcpSocket;
class QTimer;

/**
 * 客户端网络工作对象，运行在独立 QThread（moveToThread 写法）。
 * 主线程只通过信号/槽与它交互，避免网络等待阻塞界面。
 */
class ChatClient : public QObject
{
    Q_OBJECT

public:
    explicit ChatClient(QObject *parent = nullptr);

public slots:
    void connectToServer(const QString &host, quint16 port, const QString &username);
    void sendObject(const QJsonObject &object);
    void disconnectFromServer();
    void shutdown();

signals:
    void loginSucceeded(const QString &username, const QStringList &users);
    void loginFailed(const QString &reason);
    void connectionFailed(const QString &reason);
    void disconnectedFromServer(const QString &reason);
    void userListChanged(const QStringList &users);
    void messageReceived(const QJsonObject &object);

private slots:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onSocketError();
    void onConnectTimeout();

private:
    void ensureSocket();

    QTcpSocket *m_socket = nullptr;
    QTimer *m_connectTimer = nullptr;
    Chat::JsonLineParser m_parser;
    QString m_username;
    bool m_connected = false;
    bool m_loggedIn = false;
    bool m_manualDisconnect = false;
    bool m_loginRejected = false;
    bool m_serverShutdown = false;
    bool m_connectionErrorReported = false;
};

#endif // CHATCLIENT_H
