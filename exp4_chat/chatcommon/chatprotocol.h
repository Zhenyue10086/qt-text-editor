#ifndef CHATPROTOCOL_H
#define CHATPROTOCOL_H

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

/**
 * 聊天室通信协议（公共库）。
 *
 * 传输格式：一个 JSON 对象占一行（Compact JSON + '\n'），
 * 便于用 QTcpSocket 的 readyRead 按行拆包，避免 TCP 粘包/半包问题。
 *
 * 消息类型：
 *   login       客户端 -> 服务器  {type, username}
 *   login_ok    服务器 -> 客户端  {type, username, userlist}
 *   login_fail  服务器 -> 客户端  {type, reason}
 *   userlist    服务器 -> 全部    {type, userlist}
 *   message     客户端 <-> 服务器 {type, sender, text}        广播
 *   private     客户端 <-> 服务器 {type, sender, target, text} 私聊
 *   error       服务器 -> 客户端  {type, text}
 *   logout      客户端 -> 服务器  {type}
 *   server_shutdown 服务器 -> 全部 {type}
 */
namespace Chat {

constexpr quint16 DefaultPort = 8888;
constexpr int MaxLineBytes = 256 * 1024;   // 单行上限，防止恶意超长数据

QByteArray encodeLine(const QJsonObject &object);
QString pretty(const QJsonObject &object);
QStringList toStringList(const QJsonValue &value);

QJsonObject makeLogin(const QString &username);
QJsonObject makeLoginOk(const QString &username, const QStringList &users);
QJsonObject makeLoginFail(const QString &reason);
QJsonObject makeUserList(const QStringList &users);
QJsonObject makeMessage(const QString &text);
QJsonObject makePrivate(const QString &target, const QString &text);
QJsonObject makeLogout();
QJsonObject makeServerShutdown();
QJsonObject makeError(const QString &text);

/// 按行拆包 + JSON 解析；内部维护缓冲区，可处理半包与粘包
class JsonLineParser
{
public:
    QList<QJsonObject> feed(const QByteArray &data);
    void clear();
    bool overflowed() const { return m_overflow; }
    int badLines() const { return m_badLines; }

private:
    QByteArray m_buffer;
    bool m_overflow = false;
    int m_badLines = 0;
};

} // namespace Chat

#endif // CHATPROTOCOL_H
