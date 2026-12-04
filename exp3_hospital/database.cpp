#include "database.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDate>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

int ageFromDob(const QString &dob)
{
    const QDate birth = QDate::fromString(dob, QStringLiteral("yyyy-MM-dd"));
    if (!birth.isValid())
        return 0;
    const QDate today = QDate::currentDate();
    int age = today.year() - birth.year();
    if (today.month() < birth.month()
        || (today.month() == birth.month() && today.day() < birth.day())) {
        --age;
    }
    return qMax(age, 0);
}

} // namespace

Database &Database::instance()
{
    static Database db;
    return db;
}

Database::~Database()
{
    if (m_db.isValid()) {
        const QString name = m_db.connectionName();
        m_db.close();
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(name);
    }
}

QString Database::hashPassword(const QString &plain)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(plain.toUtf8(), QCryptographicHash::Sha256).toHex());
}

bool Database::open(const QString &filePath, QString *errorMessage)
{
    const auto fail = [errorMessage](const QString &text) {
        if (errorMessage)
            *errorMessage = text;
        return false;
    };

    if (QSqlDatabase::contains(QStringLiteral("hospital")))
        QSqlDatabase::removeDatabase(QStringLiteral("hospital"));

    // 确保数据库所在目录存在（首次运行时自动创建）
    const QFileInfo info(filePath);
    const QDir dir = info.absoluteDir();
    if (!dir.exists() && !QDir().mkpath(dir.absolutePath()))
        return fail(QStringLiteral("无法创建数据库目录：%1").arg(dir.absolutePath()));

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("hospital"));
    m_db.setDatabaseName(filePath);

    if (!m_db.open())
        return fail(m_db.lastError().text());

    m_filePath = filePath;

    // PRAGMA 查询必须在初始化事务开始前结束，否则 SQLite 无法提交事务
    {
        QSqlQuery pragma(m_db);
        pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
        pragma.exec(QStringLiteral("PRAGMA journal_mode = WAL"));
    }

    if (!createSchema(errorMessage)) {
        m_db.close();
        return false;
    }
    if (!seedData(errorMessage)) {
        m_db.close();
        return false;
    }

    m_open = true;
    return true;
}

bool Database::createSchema(QString *errorMessage)
{
    // 字段长度按实验指导书给出的表结构调整：身份证/手机号使用文本，
    // 身高体重使用实数，性别使用整数（0 女 1 男）。
    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS \"User\" ("
            " ID INTEGER PRIMARY KEY AUTOINCREMENT,"
            " FULLNAME TEXT(20) NOT NULL,"
            " USERNAME TEXT(20) NOT NULL UNIQUE,"
            " PASSWORD TEXT(64) NOT NULL)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS Department ("
            " ID INTEGER PRIMARY KEY AUTOINCREMENT,"
            " NAME TEXT(30) NOT NULL UNIQUE)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS Doctor ("
            " ID INTEGER PRIMARY KEY AUTOINCREMENT,"
            " EMPLOYEENO TEXT(20) NOT NULL UNIQUE,"
            " NAME TEXT(20) NOT NULL,"
            " DEPARTMENT_ID INTEGER NOT NULL REFERENCES Department(ID))"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS Patient ("
            " ID INTEGER PRIMARY KEY AUTOINCREMENT,"
            " ID_CARD TEXT(18) NOT NULL UNIQUE,"
            " NAME TEXT(20) NOT NULL,"
            " SEX INTEGER NOT NULL DEFAULT 0,"
            " DOB TEXT(10) NOT NULL,"
            " HEIGHT REAL NOT NULL DEFAULT 0,"
            " WEIGHT REAL NOT NULL DEFAULT 0,"
            " MOBILEPHONE TEXT(11),"
            " AGE INTEGER NOT NULL DEFAULT 0,"
            " CREATEDTIMESTAMP TEXT NOT NULL DEFAULT (datetime('now','localtime')))"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS History ("
            " ID INTEGER PRIMARY KEY AUTOINCREMENT,"
            " USER_ID INTEGER REFERENCES \"User\"(ID),"
            " EVENT TEXT(100) NOT NULL,"
            " TIMESTAMP TEXT NOT NULL DEFAULT (datetime('now','localtime')))"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_patient_name ON Patient(NAME)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_history_time ON History(TIMESTAMP)"),
    };

    for (const QString &sql : statements) {
        QSqlQuery query(m_db);
        if (!query.exec(sql)) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("数据库初始化失败：%1\n（请确认目标文件是有效的 SQLite 数据库，"
                                               "且当前用户有写入权限）")
                                    .arg(query.lastError().text());
            }
            return false;
        }
    }
    return true;
}

bool Database::seedData(QString *errorMessage)
{
    QSqlQuery count(m_db);
    if (!count.exec(QStringLiteral("SELECT COUNT(*) FROM \"User\""))
        || !count.next()) {
        if (errorMessage)
            *errorMessage = count.lastError().text();
        return false;
    }
    if (count.value(0).toInt() > 0) {
        count.finish();   // SQLite 提交事务前必须结束仍在使用的语句
        return true;      // 已有数据，不再重复初始化
    }
    count.finish();

    if (!m_db.transaction()) {
        if (errorMessage)
            *errorMessage = m_db.lastError().text();
        return false;
    }

    const auto run = [this](const QString &sql, const QVariantList &values) {
        QSqlQuery query(m_db);
        query.prepare(sql);
        for (const QVariant &value : values)
            query.addBindValue(value);
        return query.exec();
    };

    // 科室
    const QStringList departments = {QStringLiteral("内科"), QStringLiteral("外科"),
                                     QStringLiteral("儿科"), QStringLiteral("骨科"),
                                     QStringLiteral("检验科")};
    for (const QString &name : departments) {
        if (!run(QStringLiteral("INSERT INTO Department(NAME) VALUES(?)"), {name})) {
            if (errorMessage)
                *errorMessage = QStringLiteral("初始化科室失败：%1").arg(m_db.lastError().text());
            m_db.rollback();
            return false;
        }
    }

    // 医生
    const QList<QPair<QString, QPair<QString, QString>>> doctors = {
        {QStringLiteral("EMP001"), {QStringLiteral("张伟"), QStringLiteral("内科")}},
        {QStringLiteral("EMP002"), {QStringLiteral("李娜"), QStringLiteral("外科")}},
        {QStringLiteral("EMP003"), {QStringLiteral("王强"), QStringLiteral("儿科")}},
        {QStringLiteral("EMP004"), {QStringLiteral("赵敏"), QStringLiteral("骨科")}},
        {QStringLiteral("EMP005"), {QStringLiteral("孙丽"), QStringLiteral("检验科")}},
    };
    for (const auto &doctor : doctors) {
        if (!run(QStringLiteral("INSERT INTO Doctor(EMPLOYEENO,NAME,DEPARTMENT_ID)"
                                " VALUES(?,?,(SELECT ID FROM Department WHERE NAME=?))"),
                 {doctor.first, doctor.second.first, doctor.second.second})) {
            if (errorMessage)
                *errorMessage = QStringLiteral("初始化医生失败：%1").arg(m_db.lastError().text());
            m_db.rollback();
            return false;
        }
    }

    // 用户：管理员 admin / 123456
    if (!run(QStringLiteral("INSERT INTO \"User\"(FULLNAME,USERNAME,PASSWORD) VALUES(?,?,?)"),
             {QStringLiteral("系统管理员"), QStringLiteral("admin"),
              hashPassword(QStringLiteral("123456"))})) {
        if (errorMessage)
            *errorMessage = QStringLiteral("初始化用户失败：%1").arg(m_db.lastError().text());
        m_db.rollback();
        return false;
    }

    // 患者示例数据
    struct SeedPatient {
        const char *idCard;
        const char *name;
        int sex;
        const char *dob;
        double height;
        double weight;
        const char *phone;
    };
    const QList<SeedPatient> patients = {
        {"110101199003074514", "刘洋", 1, "1990-03-07", 175.0, 68.0, "13800138001"},
        {"310101199512120029", "陈静", 0, "1995-12-12", 163.0, 52.0, "13900139002"},
        {"440305198811230018", "王磊", 1, "1988-11-23", 178.0, 75.0, "13700137003"},
        {"320102195506180025", "李秀英", 0, "1955-06-18", 158.0, 55.0, "13600136004"},
        {"510107200102150031", "张浩", 1, "2001-02-15", 180.0, 70.0, "13500135005"},
        {"370102199807090047", "赵丽", 0, "1998-07-09", 165.0, 50.0, "13400134006"},
        {"420106197912310014", "周杰", 1, "1979-12-31", 172.0, 72.0, "13300133007"},
        {"350203200305200027", "吴敏", 0, "2003-05-20", 160.0, 48.0, "13200132008"},
    };
    for (const SeedPatient &p : patients) {
        const QString dob = QString::fromLatin1(p.dob);
        if (!run(QStringLiteral("INSERT INTO Patient(ID_CARD,NAME,SEX,DOB,HEIGHT,WEIGHT,"
                                "MOBILEPHONE,AGE) VALUES(?,?,?,?,?,?,?,?)"),
                 {QString::fromLatin1(p.idCard), QString::fromUtf8(p.name), p.sex, dob,
                  p.height, p.weight, QString::fromLatin1(p.phone), ageFromDob(dob)})) {
            if (errorMessage)
                *errorMessage = QStringLiteral("初始化患者失败：%1").arg(m_db.lastError().text());
            m_db.rollback();
            return false;
        }
    }

    if (!m_db.commit()) {
        if (errorMessage)
            *errorMessage = m_db.lastError().text();
        return false;
    }
    return true;
}

bool Database::login(const QString &username, const QString &password,
                     int *userId, QString *fullName, QString *errorMessage)
{
    if (!m_open) {
        if (errorMessage)
            *errorMessage = QStringLiteral("数据库未连接");
        return false;
    }
    if (username.trimmed().isEmpty() || password.isEmpty()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("用户名和密码不能为空");
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT ID, FULLNAME, PASSWORD FROM \"User\""
                                 " WHERE USERNAME = ? LIMIT 1"));
    query.addBindValue(username.trimmed());
    if (!query.exec()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("查询用户失败：%1").arg(query.lastError().text());
        return false;
    }
    if (!query.next()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("用户名或密码错误");
        return false;
    }

    const int id = query.value(0).toInt();
    const QString name = query.value(1).toString();
    const QString stored = query.value(2).toString();
    if (hashPassword(password) != stored) {
        if (errorMessage)
            *errorMessage = QStringLiteral("用户名或密码错误");
        return false;
    }

    if (userId)
        *userId = id;
    if (fullName)
        *fullName = name;
    return true;
}

bool Database::registerUser(const QString &fullName, const QString &username,
                            const QString &password, QString *errorMessage)
{
    const QString name = fullName.trimmed();
    const QString user = username.trimmed();
    if (name.isEmpty() || user.isEmpty() || password.isEmpty()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("姓名、用户名和密码均不能为空");
        return false;
    }

    QSqlQuery exists(m_db);
    exists.prepare(QStringLiteral("SELECT COUNT(*) FROM \"User\" WHERE USERNAME = ?"));
    exists.addBindValue(user);
    if (exists.exec() && exists.next() && exists.value(0).toInt() > 0) {
        if (errorMessage)
            *errorMessage = QStringLiteral("用户名“%1”已被占用").arg(user);
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("INSERT INTO \"User\"(FULLNAME,USERNAME,PASSWORD)"
                                 " VALUES(?,?,?)"));
    query.addBindValue(name);
    query.addBindValue(user);
    query.addBindValue(hashPassword(password));
    if (!query.exec()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("注册失败：%1").arg(query.lastError().text());
        return false;
    }
    return true;
}

void Database::logEvent(int userId, const QString &event)
{
    if (!m_open)
        return;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("INSERT INTO History(USER_ID, EVENT) VALUES(?,?)"));
    if (userId > 0)
        query.addBindValue(userId);
    else
        query.addBindValue(QVariant());   // 未登录（如登录失败）时写 NULL
    query.addBindValue(event);
    if (!query.exec())
        qWarning() << "写操作日志失败：" << query.lastError().text();
}

QVariantMap Database::patientStatistics()
{
    QVariantMap result{{QStringLiteral("total"), 0},
                       {QStringLiteral("male"), 0},
                       {QStringLiteral("female"), 0}};
    if (!m_open)
        return result;

    // 使用 QSqlQuery 完成聚合统计（通用查询示例）
    QSqlQuery query(m_db);
    if (query.exec(QStringLiteral("SELECT COUNT(*), SUM(SEX = 1), SUM(SEX = 0) FROM Patient"))
        && query.next()) {
        result[QStringLiteral("total")] = query.value(0).toInt();
        result[QStringLiteral("male")] = query.value(1).toInt();
        result[QStringLiteral("female")] = query.value(2).toInt();
    }
    return result;
}
