#include "serverwindow.h"

#include "chatserver.h"
#include "logthread.h"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("聊天室服务器 - 多线程版"));
    resize(900, 760);
    setMinimumSize(720, 600);

    m_server = new ChatServer(this);

    const QString logFile = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("server.log"));
    m_logThread = new LogThread(logFile, this);
    connect(m_logThread, &LogThread::lineWritten, this, &ServerWindow::onLogLine);
    connect(m_logThread, &LogThread::fileError, this, &ServerWindow::onLogFileError);
    m_logThread->start();
    m_server->setLogThread(m_logThread);

    buildUi();
    applyStyle();

    connect(m_server, &ChatServer::runningChanged, this, &ServerWindow::onRunningChanged);
    connect(m_server, &ChatServer::usersChanged, this, &ServerWindow::onUsersChanged);
    connect(m_server, &ChatServer::clientCountChanged, this, &ServerWindow::onClientCountChanged);

    onRunningChanged(false);
    onUsersChanged(QStringList());
    onClientCountChanged(0);
    statusBar()->showMessage(QStringLiteral("日志文件：%1").arg(logFile));
}

ServerWindow::~ServerWindow()
{
    if (m_server)
        m_server->shutdown();
    if (m_logThread) {
        m_logThread->stop();
        m_logThread->wait(3000);
    }
}

void ServerWindow::buildUi()
{
    auto *central = new QWidget(this);
    setCentralWidget(central);

    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *banner = new QLabel(QStringLiteral("陈文灏的聊天室（2024414290304）"), central);
    banner->setObjectName(QStringLiteral("banner"));
    banner->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    banner->setFixedHeight(54);
    root->addWidget(banner);

    auto *body = new QWidget(central);
    auto *bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(18, 14, 18, 10);
    bodyLayout->setSpacing(10);
    root->addWidget(body, 1);

    auto *controls = new QHBoxLayout;
    controls->setSpacing(8);

    auto *portLabel = new QLabel(QStringLiteral("监听端口"), body);
    controls->addWidget(portLabel);

    m_portEdit = new QLineEdit(QStringLiteral("8888"), body);
    m_portEdit->setObjectName(QStringLiteral("portEdit"));
    m_portEdit->setFixedWidth(82);
    m_portEdit->setAlignment(Qt::AlignCenter);
    m_portEdit->setMaxLength(5);
    controls->addWidget(m_portEdit);

    m_startButton = new QPushButton(QStringLiteral("启动服务器"), body);
    m_startButton->setObjectName(QStringLiteral("startButton"));
    m_startButton->setCursor(Qt::PointingHandCursor);
    m_startButton->setFixedHeight(34);
    m_startButton->setMinimumWidth(120);
    controls->addWidget(m_startButton);

    m_statusLabel = new QLabel(body);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    controls->addWidget(m_statusLabel);

    controls->addStretch(1);

    m_countLabel = new QLabel(body);
    m_countLabel->setObjectName(QStringLiteral("countLabel"));
    controls->addWidget(m_countLabel);
    bodyLayout->addLayout(controls);

    m_threadLabel = new QLabel(body);
    m_threadLabel->setObjectName(QStringLiteral("threadLabel"));
    m_threadLabel->setWordWrap(true);
    bodyLayout->addWidget(m_threadLabel);

    auto *splitter = new QSplitter(Qt::Horizontal, body);
    splitter->setChildrenCollapsible(false);

    auto *logPanel = new QWidget(splitter);
    auto *logLayout = new QVBoxLayout(logPanel);
    logLayout->setContentsMargins(0, 0, 0, 0);
    logLayout->setSpacing(6);

    auto *logTitle = new QLabel(QStringLiteral("服务器日志（同时写入 server.log）"), logPanel);
    logTitle->setObjectName(QStringLiteral("sectionTitle"));
    logLayout->addWidget(logTitle);

    m_logView = new QPlainTextEdit(logPanel);
    m_logView->setObjectName(QStringLiteral("logView"));
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(4000);
    m_logView->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    m_logView->setFont(QFont(QStringLiteral("Consolas"), 9));
    logLayout->addWidget(m_logView, 1);

    auto *userPanel = new QWidget(splitter);
    auto *userLayout = new QVBoxLayout(userPanel);
    userLayout->setContentsMargins(0, 0, 0, 0);
    userLayout->setSpacing(6);

    auto *userTitle = new QLabel(QStringLiteral("在线用户"), userPanel);
    userTitle->setObjectName(QStringLiteral("sectionTitle"));
    userLayout->addWidget(userTitle);

    m_userList = new QListWidget(userPanel);
    m_userList->setObjectName(QStringLiteral("userList"));
    userLayout->addWidget(m_userList, 1);

    auto *modelNote = new QLabel(
        QStringLiteral("线程模型：\n"
                       "· 每个客户端独立 QThread\n"
                       "· 套接字只在其所属线程读写\n"
                       "· 用户表仅在主线程维护\n"
                       "· 日志由独立 LogThread 落盘"),
        userPanel);
    modelNote->setObjectName(QStringLiteral("modelNote"));
    modelNote->setWordWrap(true);
    userLayout->addWidget(modelNote);

    splitter->addWidget(logPanel);
    splitter->addWidget(userPanel);
    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes(QList<int>{620, 210});
    bodyLayout->addWidget(splitter, 1);

    auto *bottom = new QHBoxLayout;
    auto *clearButton = new QPushButton(QStringLiteral("清空日志显示"), body);
    clearButton->setObjectName(QStringLiteral("clearButton"));
    clearButton->setCursor(Qt::PointingHandCursor);
    bottom->addWidget(clearButton);
    bottom->addStretch(1);
    auto *developer = new QLabel(
        QStringLiteral("开发者：陈文灏 2024414290304  ·  Qt 6 / QTcpServer / QThread / JSON"), body);
    developer->setObjectName(QStringLiteral("developerLabel"));
    bottom->addWidget(developer);
    bodyLayout->addLayout(bottom);

    connect(m_startButton, &QPushButton::clicked, this, &ServerWindow::onStartStopClicked);
    connect(clearButton, &QPushButton::clicked, m_logView, &QPlainTextEdit::clear);
}

void ServerWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(
        "QMainWindow { background: #f3f4f6; }"
        "QWidget { color: #1f2937; font-size: 13px; }"
        "QLabel#banner { background: #0e9e7e; color: #ffffff;"
        " font-size: 21px; font-weight: 600; padding-left: 18px; }"
        "QLabel#sectionTitle { font-weight: 600; color: #374151; }"
        "QLabel#statusLabel { font-weight: 600; }"
        "QLabel#countLabel { color: #374151; }"
        "QLabel#threadLabel { color: #6b7280; font-size: 12px; }"
        "QLabel#modelNote { color: #6b7280; font-size: 11px; background: #ffffff;"
        " border: 1px solid #e5e7eb; border-radius: 6px; padding: 8px; }"
        "QLabel#developerLabel { color: #6b7280; font-size: 12px; }"
        "QLineEdit { border: 1px solid #d1d5db; border-radius: 6px; padding: 6px 8px;"
        " background: #ffffff; }"
        "QLineEdit:disabled { background: #f3f4f6; color: #9ca3af; }"
        "QPushButton { border: 1px solid #d1d5db; border-radius: 7px; padding: 6px 16px;"
        " background: #ffffff; color: #374151; }"
        "QPushButton:hover { background: #f9fafb; }"
        "QListWidget { background: #ffffff; border: 1px solid #e5e7eb; border-radius: 8px;"
        " padding: 4px; }"
        "QPlainTextEdit#logView { background: #ffffff; border: 1px solid #e5e7eb;"
        " border-radius: 8px; }"
        "QStatusBar { background: #ffffff; border-top: 1px solid #e5e7eb; color: #6b7280; }"));
}

void ServerWindow::onStartStopClicked()
{
    if (m_server->isRunning()) {
        m_server->stop();
        return;
    }

    bool ok = false;
    const int port = m_portEdit->text().toInt(&ok);
    if (!ok || port < 1 || port > 65535) {
        QMessageBox::warning(this, QStringLiteral("端口无效"),
                             QStringLiteral("请输入 1～65535 之间的端口号。"));
        return;
    }

    QString error;
    if (!m_server->start(static_cast<quint16>(port), &error)) {
        QMessageBox::warning(this, QStringLiteral("启动失败"),
                             QStringLiteral("无法启动服务器：%1").arg(error));
    }
}

void ServerWindow::onRunningChanged(bool running)
{
    m_portEdit->setEnabled(!running);
    m_startButton->setText(running ? QStringLiteral("停止服务器") : QStringLiteral("启动服务器"));
    if (running) {
        m_startButton->setStyleSheet(QStringLiteral(
            "QPushButton { background: #dc2626; border: 1px solid #dc2626; color: #ffffff;"
            " font-weight: 600; } QPushButton:hover { background: #b91c1c; }"));
        m_statusLabel->setText(QStringLiteral("● 运行中 · 端口 %1").arg(m_server->port()));
        m_statusLabel->setStyleSheet(QStringLiteral("color: #059669;"));
    } else {
        m_startButton->setStyleSheet(QStringLiteral(
            "QPushButton { background: #2563eb; border: 1px solid #2563eb; color: #ffffff;"
            " font-weight: 600; } QPushButton:hover { background: #1d4ed8; }"));
        m_statusLabel->setText(QStringLiteral("● 已停止"));
        m_statusLabel->setStyleSheet(QStringLiteral("color: #dc2626;"));
    }
}

void ServerWindow::onUsersChanged(const QStringList &users)
{
    m_userList->clear();
    m_userList->addItems(users);
    const QStringList threads = m_server->sessionThreadNames();
    if (users.isEmpty())
        m_threadLabel->setText(QStringLiteral("当前没有在线用户"));
    else
        m_threadLabel->setText(QStringLiteral("当前 %1 个用户；会话线程：%2")
                                   .arg(users.size())
                                   .arg(threads.join(QStringLiteral("、"))));
}

void ServerWindow::onClientCountChanged(int count)
{
    m_countLabel->setText(QStringLiteral("在线 %1 人").arg(count));
}

void ServerWindow::onLogLine(const QString &timestamp, const QString &line)
{
    m_logView->appendPlainText(QStringLiteral("[%1] %2").arg(timestamp, line));
    m_logView->verticalScrollBar()->setValue(m_logView->verticalScrollBar()->maximum());
}

void ServerWindow::onLogFileError(const QString &message)
{
    statusBar()->showMessage(message, 8000);
}

void ServerWindow::closeEvent(QCloseEvent *event)
{
    // 同步关闭所有会话线程，避免窗口退出后线程仍在运行
    if (m_server)
        m_server->shutdown();
    if (m_logThread) {
        m_logThread->stop();
        m_logThread->wait(3000);
    }
    QMainWindow::closeEvent(event);
}
