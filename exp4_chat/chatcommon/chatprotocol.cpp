#include "chatprotocol.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QStringList>

namespace Chat {

QByteArray encodeLine(const QJsonObject &object)
{
    QByteArray line = QJsonDocument(object).toJson(QJsonDocument::Compact);
    line.append('\n');
    return line;
}

QString pretty(const QJsonObject &object)
{
    return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Indented));
}

QStringList toStringList(const QJsonValue &value)
{
    QStringList result;
    for (const QJsonValue &item : value.toArray())
        result.append(item.toString());
    return result;
}

QJsonObject makeLogin(const QString &username)
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("login")},
                       {QStringLiteral("username"), username}};
}

QJsonObject makeLoginOk(const QString &username, const QStringList &users)
{
    QJsonObject object{{QStringLiteral("type"), QStringLiteral("login_ok")},
                       {QStringLiteral("username"), username},
                       {QStringLiteral("userlist"), QJsonArray::fromStringList(users)}};
    return object;
}

QJsonObject makeLoginFail(const QString &reason)
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("login_fail")},
                       {QStringLiteral("reason"), reason}};
}

QJsonObject makeUserList(const QStringList &users)
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("userlist")},
                       {QStringLiteral("userlist"), QJsonArray::fromStringList(users)}};
}

QJsonObject makeMessage(const QString &text)
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("message")},
                       {QStringLiteral("text"), text}};
}

QJsonObject makePrivate(const QString &target, const QString &text)
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("private")},
                       {QStringLiteral("target"), target},
                       {QStringLiteral("text"), text}};
}

QJsonObject makeLogout()
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("logout")}};
}

QJsonObject makeServerShutdown()
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("server_shutdown")}};
}

QJsonObject makeError(const QString &text)
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("error")},
                       {QStringLiteral("text"), text}};
}

QList<QJsonObject> JsonLineParser::feed(const QByteArray &data)
{
    QList<QJsonObject> objects;
    m_buffer.append(data);

    if (m_buffer.size() > MaxLineBytes) {
        // 单行过长或恶意数据，丢弃缓冲，防止内存无限增长
        m_overflow = true;
        m_buffer.clear();
        return objects;
    }

    int newline = m_buffer.indexOf('\n');
    while (newline >= 0) {
        const QByteArray line = m_buffer.left(newline).trimmed();
        m_buffer.remove(0, newline + 1);

        if (!line.isEmpty()) {
            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
            if (parseError.error == QJsonParseError::NoError && document.isObject())
                objects.append(document.object());
            else
                ++m_badLines;
        }
        newline = m_buffer.indexOf('\n');
    }
    return objects;
}

void JsonLineParser::clear()
{
    m_buffer.clear();
    m_overflow = false;
    m_badLines = 0;
}

} // namespace Chat
