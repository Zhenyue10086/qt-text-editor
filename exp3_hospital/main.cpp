#include "database.h"
#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QLibraryInfo>
#include <QMessageBox>
#include <QSqlError>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("HospitalManager"));
    QApplication::setApplicationVersion(QStringLiteral("1.0"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));

    QFont font(QStringLiteral("Microsoft YaHei"));
    font.setPointSize(10);
    app.setFont(font);

    // 加载 Qt 中文翻译，使 QMessageBox 等标准按钮显示“是 / 否 / 确定”
    QTranslator translator;
    if (translator.load(QStringLiteral("qtbase_zh_CN"),
                        QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        app.installTranslator(&translator);
    }

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("QtSQL + Model/View 医院诊疗信息管理系统（实验三）"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption dbOption(
        QStringLiteral("db"), QStringLiteral("指定 SQLite 数据库文件路径"),
        QStringLiteral("path"));
    parser.addOption(dbOption);
    parser.process(app);

    QString dbPath = parser.value(dbOption);
    if (dbPath.isEmpty()) {
        dbPath = QDir(QCoreApplication::applicationDirPath())
                     .filePath(QStringLiteral("hospital.db"));
    }
    dbPath = QFileInfo(dbPath).absoluteFilePath();

    QString error;
    if (!Database::instance().open(dbPath, &error)) {
        QMessageBox::critical(
            nullptr, QStringLiteral("数据库连接失败"),
            QStringLiteral("无法连接或初始化数据库，程序即将退出。\n\n"
                           "数据库文件：%1\n错误信息：%2\n\n"
                           "请检查文件是否被占用、路径是否可写。")
                .arg(QDir::toNativeSeparators(dbPath), error));
        return 1;
    }

    MainWindow window;
    window.show();
    return app.exec();
}
