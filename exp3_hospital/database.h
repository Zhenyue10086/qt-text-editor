#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QVariantMap>
#include <QString>

/**
 * 数据库访问单例。
 *
 * 整个程序只保留一个 QSqlDatabase 连接，所有页面通过 Database::instance()
 * 取得同一连接，避免多连接造成的锁表和事务不可见问题。
 */
class Database
{
public:
    static Database &instance();

    /// 打开数据库；失败时通过 errorMessage 返回可读原因
    bool open(const QString &filePath, QString *errorMessage);

    bool isOpen() const { return m_open; }
    QSqlDatabase connection() const { return m_db; }
    QString filePath() const { return m_filePath; }

    /// 登录校验：成功返回 true，并输出用户 ID / 姓名
    bool login(const QString &username, const QString &password,
               int *userId, QString *fullName, QString *errorMessage);

    /// 注册新用户，用户名重复时返回 false
    bool registerUser(const QString &fullName, const QString &username,
                      const QString &password, QString *errorMessage);

    /// 写操作日志（History 表）
    void logEvent(int userId, const QString &event);

    /// 患者统计：总人数 / 男 / 女（演示 QSqlQuery 聚合查询）
    QVariantMap patientStatistics();

    /// 密码摘要，数据库中不保存明文密码
    static QString hashPassword(const QString &plain);

private:
    Database() = default;
    ~Database();

    bool createSchema(QString *errorMessage);
    bool seedData(QString *errorMessage);

    QSqlDatabase m_db;
    QString m_filePath;
    bool m_open = false;
};

#endif // DATABASE_H
