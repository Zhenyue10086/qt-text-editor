#include "clientwindow.h"

#include "chatclient.h"
#include "chatprotocol.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QCoreApplication>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollBar>
#include <QSplitter>
#include <QStackedWidget>
#include <QTextEdit>
#include <QThread>
#include <QTime>
#include <QVBoxLayout>

ClientWindow::ClientWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("聊天室客户端"));
    resize(720, 620);
    setMinimumSize(560, 480);

    buildUi();
    applyStyle();

    m_thread = new QThread(this);
    m_thread->setObjectName(QStringLiteral("ChatClientThread"));
    m_client = new ChatClient;
    m_client->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, m_client, &QObject::deleteLater);

    connect(m_client, &ChatClient::loginSucceeded, this, &ClientWindow::onLoginSucceeded);
    connect(m_client, &ChatClient::loginFailed, this, &ClientWindow::onLoginFailed);
    connect(m_client, &ChatClient::connectionFailed, this, &ClientWindow::onConnectionFailed);
    connect(m_client, &ChatClient::disconnectedFromServer, this, &ClientWindow::onDisconnectedFromServer);
    connect(m_client, &ChatClient::userListChanged, this, &ClientWindow::onUserListChanged);
    connect(m_client, &ChatClient::messageReceived, this, &ClientWindow::onMessageReceived);

    m_thread->start();
    m_stack->setCurrentIndex(0);
    m_nickEdit->setFocus();
}

ClientWindow::~ClientWindow()
{
    if (m_thread && m_thread->isRunning()) {
        m_thread->quit();
        m_thread->wait(1500);
    }
}

void ClientWindow::buildUi()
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

    m_stack = new QStackedWidget(central);
    root->addWidget(m_stack, 1);

    // ---------------- 登录页 ----------------
    auto *loginPage = new QWidget(m_stack);
    loginPage->setObjectName(QStringLiteral("loginPage"));
    auto *loginOuter = new QVBoxLayout(loginPage);
    loginOuter->setContentsMargins(20, 20, 20, 20);
    loginOuter->addStretch(1);

    auto *card = new QFrame(loginPage);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setFixedWidth(440);
    auto *shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(30);
    shadow->setOffset(0, 8);
    shadow->setColor(QColor(15, 23, 42, 40));
    card->setGraphicsEffect(shadow);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(34, 28, 34, 26);
    cardLayout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("登录聊天室"), card);
    title->setObjectName(QStringLiteral("loginTitle"));
    title->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(title);

    auto *subtitle = new QLabel(QStringLiteral("多客户端在线 · 广播消息 · 私聊（服务器中转）"), card);
    subtitle->setObjectName(QStringLiteral("loginSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(subtitle);
    cardLayout->addSpacing(10);

    auto *form = new QGridLayout;
    form->setHorizontalSpacing(10);
    form->setVerticalSpacing(12);

    auto *hostLabel = new QLabel(QStringLiteral("服务器 IP："), card);
    form->addWidget(hostLabel, 0, 0);
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), card);
    m_hostEdit->setObjectName(QStringLiteral("hostEdit"));
    form->addWidget(m_hostEdit, 0, 1);

    auto *portLabel = new QLabel(QStringLiteral("端口："), card);
    form->addWidget(portLabel, 1, 0);
    m_portEdit = new QLineEdit(QStringLiteral("8888"), card);
    m_portEdit->setObjectName(QStringLiteral("portEdit"));
    m_portEdit->setMaxLength(5);
    form->addWidget(m_portEdit, 1, 1);

    auto *nickLabel = new QLabel(QStringLiteral("昵称："), card);
    form->addWidget(nickLabel, 2, 0);
    m_nickEdit = new QLineEdit(card);
    m_nickEdit->setObjectName(QStringLiteral("nickEdit"));
    m_nickEdit->setPlaceholderText(QStringLiteral("例如：wliu"));
    m_nickEdit->setMaxLength(16);
    form->addWidget(m_nickEdit, 2, 1);
    cardLayout->addLayout(form);

    m_loginError = new QLabel(card);
    m_loginError->setObjectName(QStringLiteral("loginError"));
    m_loginError->setWordWrap(true);
    m_loginError->setVisible(false);
    cardLayout->addWidget(m_loginError);

    m_loginInfo = new QLabel(card);
    m_loginInfo->setObjectName(QStringLiteral("loginInfo"));
    m_loginInfo->setWordWrap(true);
    cardLayout->addWidget(m_loginInfo);

    m_connectButton = new QPushButton(QStringLiteral("登录聊天室"), card);
    m_connectButton->setObjectName(QStringLiteral("connectButton"));
    m_connectButton->setCursor(Qt::PointingHandCursor);
    m_connectButton->setDefault(true);
    m_connectButton->setFixedHeight(40);
    cardLayout->addSpacing(4);
    cardLayout->addWidget(m_connectButton);

    auto *hint = new QLabel(QStringLiteral("提示：请先启动 chatserver，再使用昵称登录"), card);
    hint->setObjectName(QStringLiteral("loginHint"));
    hint->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(hint);

    loginOuter->addWidget(card, 0, Qt::AlignHCenter);
    loginOuter->addStretch(1);
    m_stack->addWidget(loginPage);

    // ---------------- 聊天页 ----------------
    auto *chatPage = new QWidget(m_stack);
    chatPage->setObjectName(QStringLiteral("chatPage"));
    auto *chatLayout = new QVBoxLayout(chatPage);
    chatLayout->setContentsMargins(14, 12, 14, 10);
    chatLayout->setSpacing(8);

    auto *topBar = new QHBoxLayout;
    m_currentUserLabel = new QLabel(chatPage);
    m_currentUserLabel->setObjectName(QStringLiteral("currentUserLabel"));
    topBar->addWidget(m_currentUserLabel);
    topBar->addStretch(1);
    m_connLabel = new QLabel(QStringLiteral("● 已连接"), chatPage);
    m_connLabel->setObjectName(QStringLiteral("connLabel"));
    topBar->addWidget(m_connLabel);
    chatLayout->addLayout(topBar);

    auto *splitter = new QSplitter(Qt::Horizontal, chatPage);
    splitter->setChildrenCollapsible(false);

    m_chatView = new QTextEdit(splitter);
    m_chatView->setObjectName(QStringLiteral("chatView"));
    m_chatView->setReadOnly(true);
    m_chatView->setStyleSheet(QStringLiteral("QTextEdit#chatView { background: #ffffff; }"));

    auto *userPanel = new QWidget(splitter);
    auto *userLayout = new QVBoxLayout(userPanel);
    userLayout->setContentsMargins(0, 0, 0, 0);
    userLayout->setSpacing(6);

    auto *userTitle = new QLabel(QStringLiteral("在线用户（* 表示自己）"), userPanel);
    userTitle->setObjectName(QStringLiteral("sectionTitle"));
    userLayout->addWidget(userTitle);

    m_userList = new QListWidget(userPanel);
    m_userList->setObjectName(QStringLiteral("userList"));
    userLayout->addWidget(m_userList, 1);

    splitter->addWidget(m_chatView);
    splitter->addWidget(userPanel);
    splitter->setStretchFactor(0, 5);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes(QList<int>{470, 160});
    chatLayout->addWidget(splitter, 1);

    auto *bottomBar = new QHBoxLayout;
    bottomBar->setSpacing(8);

    m_targetCombo = new QComboBox(chatPage);
    m_targetCombo->setObjectName(QStringLiteral("targetCombo"));
    m_targetCombo->setFixedWidth(140);
    m_targetCombo->addItem(QStringLiteral("所有人（广播）"));
    bottomBar->addWidget(m_targetCombo);

    m_inputEdit = new QLineEdit(chatPage);
    m_inputEdit->setObjectName(QStringLiteral("inputEdit"));
    m_inputEdit->setPlaceholderText(QStringLiteral("输入消息，按回车发送"));
    bottomBar->addWidget(m_inputEdit, 1);

    m_sendButton = new QPushButton(QStringLiteral("发送"), chatPage);
    m_sendButton->setObjectName(QStringLiteral("sendButton"));
    m_sendButton->setCursor(Qt::PointingHandCursor);
    m_sendButton->setFixedHeight(34);
    bottomBar->addWidget(m_sendButton);

    m_logoutButton = new QPushButton(QStringLiteral("退出"), chatPage);
    m_logoutButton->setObjectName(QStringLiteral("logoutButton"));
    m_logoutButton->setCursor(Qt::PointingHandCursor);
    m_logoutButton->setFixedHeight(34);
    bottomBar->addWidget(m_logoutButton);

    chatLayout->addLayout(bottomBar);
    m_stack->addWidget(chatPage);

    auto *footer = new QLabel(
        QStringLiteral("开发者：陈文灏 2024414290304  ·  Qt 6 / QTcpSocket / QThread / JSON"), central);
    footer->setObjectName(QStringLiteral("developerLabel"));
    footer->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    footer->setContentsMargins(0, 0, 14, 6);
    root->addWidget(footer);

    connect(m_connectButton, &QPushButton::clicked, this, &ClientWindow::onConnectClicked);
    connect(m_nickEdit, &QLineEdit::returnPressed, this, &ClientWindow::onConnectClicked);
    connect(m_portEdit, &QLineEdit::returnPressed, this, &ClientWindow::onConnectClicked);
    connect(m_hostEdit, &QLineEdit::returnPressed, this, &ClientWindow::onConnectClicked);
    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::onSendClicked);
    connect(m_inputEdit, &QLineEdit::returnPressed, this, &ClientWindow::onSendClicked);
    connect(m_logoutButton, &QPushButton::clicked, this, &ClientWindow::onLogoutClicked);
}

void ClientWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget#loginPage, QWidget#chatPage { background: #f3f4f6; }"
        "QWidget { color: #1f2937; font-size: 13px; }"
        "QLabel#banner { background: #0e9e7e; color: #ffffff;"
        " font-size: 21px; font-weight: 600; padding-left: 18px; }"
        "QLabel#developerLabel { color: #6b7280; font-size: 12px; }"
        "QFrame#loginCard { background: #ffffff; border-radius: 14px; border: 1px solid #e5e7eb; }"
        "QLabel#loginTitle { font-size: 21px; font-weight: 700; color: #111827; }"
        "QLabel#loginSubtitle { font-size: 12px; color: #6b7280; }"
        "QLabel#loginError { color: #dc2626; font-size: 13px; }"
        "QLabel#loginInfo { color: #2563eb; font-size: 12px; }"
        "QLabel#loginHint { color: #9ca3af; font-size: 11px; }"
        "QLineEdit, QComboBox { border: 1px solid #d1d5db; border-radius: 6px;"
        " padding: 6px 8px; background: #ffffff; }"
        "QLineEdit:focus, QComboBox:focus { border-color: #2563eb; }"
        "QPushButton { border: 1px solid #d1d5db; border-radius: 7px; padding: 6px 16px;"
        " background: #ffffff; color: #374151; }"
        "QPushButton:hover { background: #f9fafb; }"
        "QPushButton#connectButton { background: #0e9e7e; border: 1px solid #0e9e7e;"
        " color: #ffffff; font-size: 15px; font-weight: 600; }"
        "QPushButton#connectButton:hover { background: #0b8a6e; }"
        "QPushButton#connectButton:disabled { background: #9ca3af; border-color: #9ca3af; }"
        "QPushButton#sendButton { background: #0e9e7e; border: 1px solid #0e9e7e;"
        " color: #ffffff; font-weight: 600; }"
        "QPushButton#sendButton:hover { background: #0b8a6e; }"
        "QPushButton#logoutButton { color: #dc2626; border-color: #fecaca; }"
        "QPushButton#logoutButton:hover { background: #fef2f2; }"
        "QLabel#currentUserLabel { font-weight: 600; font-size: 14px; }"
        "QLabel#connLabel { color: #059669; font-size: 12px; }"
        "QLabel#sectionTitle { font-weight: 600; color: #374151; }"
        "QTextEdit#chatView { border: 1px solid #e5e7eb; border-radius: 8px;"
        " background: #ffffff; padding: 6px; }"
        "QListWidget { border: 1px solid #e5e7eb; border-radius: 8px; background: #ffffff;"
        " padding: 4px; }"));
}

void ClientWindow::setLoginError(const QString &text, bool error)
{
    m_loginError->setText(text);
    m_loginError->setStyleSheet(error ? QStringLiteral("color: #dc2626;")
                                      : QStringLiteral("color: #059669;"));
    m_loginError->setVisible(!text.isEmpty());
}

void ClientWindow::setLoginInfo(const QString &text)
{
    m_loginInfo->setText(text);
}

void ClientWindow::onConnectClicked()
{
    m_loginError->clear();
    m_loginError->setVisible(false);
    setLoginInfo(QString());

    const QString host = m_hostEdit->text().trimmed();
    if (host.isEmpty()) {
        setLoginError(QStringLiteral("服务器 IP 不能为空"));
        m_hostEdit->setFocus();
        return;
    }

    bool ok = false;
    const int port = m_portEdit->text().toInt(&ok);
    if (!ok || port < 1 || port > 65535) {
        setLoginError(QStringLiteral("端口应为 1～65535 之间的数字"));
        m_portEdit->setFocus();
        return;
    }

    const QString nick = m_nickEdit->text().trimmed();
    if (nick.isEmpty()) {
        setLoginError(QStringLiteral("昵称不能为空"));
        m_nickEdit->setFocus();
        return;
    }
    if (nick.size() > 16) {
        setLoginError(QStringLiteral("昵称不能超过 16 个字符"));
        m_nickEdit->setFocus();
        return;
    }

    m_connectButton->setEnabled(false);
    setLoginInfo(QStringLiteral("正在连接 %1:%2 ...").arg(host).arg(port));
    QMetaObject::invokeMethod(
        m_client,
        [client = m_client, host, port, nick]() {
            client->connectToServer(host, static_cast<quint16>(port), nick);
        },
        Qt::QueuedConnection);
}

void ClientWindow::onLoginSucceeded(const QString &username, const QStringList &users)
{
    m_loggedIn = true;
    m_username = username;

    m_connectButton->setEnabled(true);
    setLoginInfo(QString());
    m_currentUserLabel->setText(QStringLiteral("当前用户：%1").arg(username));
    m_connLabel->setText(QStringLiteral("● 已连接"));
    m_chatView->clear();
    updateUsers(users);
    appendSystem(QStringLiteral("已进入聊天室，当前在线 %1 人").arg(users.size()));
    m_stack->setCurrentIndex(1);
    m_inputEdit->setFocus();
}

void ClientWindow::onLoginFailed(const QString &reason)
{
    m_loggedIn = false;
    m_connectButton->setEnabled(true);
    setLoginInfo(QString());
    setLoginError(QStringLiteral("登录失败：%1").arg(reason));
    m_nickEdit->setFocus();
    m_nickEdit->selectAll();
}

void ClientWindow::onConnectionFailed(const QString &reason)
{
    m_loggedIn = false;
    m_connectButton->setEnabled(true);
    setLoginInfo(QStringLiteral("请确认服务器已启动，并检查 IP 与端口"));
    QString friendly = reason;
    if (reason.contains(QStringLiteral("refused"), Qt::CaseInsensitive)
        || reason.contains(QStringLiteral("拒绝"))) {
        friendly = QStringLiteral("服务器未启动或拒绝连接");
    } else if (reason.contains(QStringLiteral("Host not found"), Qt::CaseInsensitive)
               || reason.contains(QStringLiteral("not found"), Qt::CaseInsensitive)) {
        friendly = QStringLiteral("找不到该服务器地址");
    }
    setLoginError(QStringLiteral("连接失败：%1").arg(friendly));
}

void ClientWindow::onDisconnectedFromServer(const QString &reason)
{
    m_loggedIn = false;
    m_username.clear();
    m_userList->clear();
    m_targetCombo->clear();
    m_targetCombo->addItem(QStringLiteral("所有人（广播）"));
    m_connLabel->setText(QStringLiteral("● 已断开"));
    m_connectButton->setEnabled(true);
    setLoginInfo(QStringLiteral("可以修改昵称或地址后重新登录"));
    setLoginError(QStringLiteral("连接已断开：%1").arg(reason));
    m_stack->setCurrentIndex(0);
    m_nickEdit->setFocus();
}

void ClientWindow::onUserListChanged(const QStringList &users)
{
    if (!m_loggedIn)
        return;
    updateUsers(users);
}

void ClientWindow::updateUsers(const QStringList &users)
{
    const QString previousTarget = m_targetCombo->currentIndex() > 0
                                       ? m_targetCombo->currentText()
                                       : QString();

    m_userList->clear();
    m_targetCombo->clear();
    m_targetCombo->addItem(QStringLiteral("所有人（广播）"));

    for (const QString &user : users) {
        m_userList->addItem(user == m_username ? user + QStringLiteral(" *") : user);
        if (user != m_username)
            m_targetCombo->addItem(user);
    }

    if (!previousTarget.isEmpty()) {
        const int index = m_targetCombo->findText(previousTarget);
        if (index >= 0)
            m_targetCombo->setCurrentIndex(index);
    }
}

void ClientWindow::onSendClicked()
{
    if (!m_loggedIn)
        return;

    const QString text = m_inputEdit->text().trimmed();
    if (text.isEmpty())
        return;

    if (m_targetCombo->currentIndex() <= 0) {
        QMetaObject::invokeMethod(
            m_client,
            [client = m_client, text]() { client->sendObject(Chat::makeMessage(text)); },
            Qt::QueuedConnection);
    } else {
        const QString target = m_targetCombo->currentText();
        QMetaObject::invokeMethod(
            m_client,
            [client = m_client, target, text]() {
                client->sendObject(Chat::makePrivate(target, text));
            },
            Qt::QueuedConnection);
    }

    m_inputEdit->clear();
    m_inputEdit->setFocus();
}

void ClientWindow::onLogoutClicked()
{
    if (!m_loggedIn) {
        m_stack->setCurrentIndex(0);
        return;
    }

    m_loggedIn = false;
    m_username.clear();
    QMetaObject::invokeMethod(
        m_client, [client = m_client]() { client->disconnectFromServer(); },
        Qt::QueuedConnection);

    m_userList->clear();
    m_targetCombo->clear();
    m_targetCombo->addItem(QStringLiteral("所有人（广播）"));
    m_chatView->clear();
    m_connLabel->setText(QStringLiteral("● 未连接"));
    m_connectButton->setEnabled(true);
    setLoginError(QString());
    setLoginInfo(QStringLiteral("已退出聊天室，可重新登录"));
    m_stack->setCurrentIndex(0);
    m_nickEdit->setFocus();
    m_nickEdit->selectAll();
}

void ClientWindow::appendLine(const QString &html)
{
    m_chatView->append(html);
    m_chatView->verticalScrollBar()->setValue(m_chatView->verticalScrollBar()->maximum());
}

void ClientWindow::appendSystem(const QString &text, const QString &color)
{
    const QString timestamp = QTime::currentTime().toString(QStringLiteral("HH:mm:ss"));
    appendLine(QStringLiteral("<span style=\"color:%1;\">[%2] [系统] %3</span>")
                   .arg(color, timestamp, text.toHtmlEscaped()));
}

void ClientWindow::onMessageReceived(const QJsonObject &object)
{
    const QString type = object.value(QStringLiteral("type")).toString();
    const QString timestamp = QTime::currentTime().toString(QStringLiteral("HH:mm:ss"));

    if (type == QStringLiteral("message")) {
        const QString sender = object.value(QStringLiteral("sender")).toString();
        const QString text = object.value(QStringLiteral("text")).toString();
        if (sender == QStringLiteral("系统")) {
            appendSystem(text);
        } else {
            appendLine(QStringLiteral("[%1] <b>%2</b>：%3")
                           .arg(timestamp, sender.toHtmlEscaped(), text.toHtmlEscaped()));
        }
    } else if (type == QStringLiteral("private")) {
        const QString sender = object.value(QStringLiteral("sender")).toString();
        const QString target = object.value(QStringLiteral("target")).toString();
        const QString text = object.value(QStringLiteral("text")).toString();
        if (sender == m_username) {
            appendLine(QStringLiteral("<span style=\"color:#7c3aed;\">[%1] [私聊 → %2] %3</span>")
                           .arg(timestamp, target.toHtmlEscaped(), text.toHtmlEscaped()));
        } else {
            appendLine(QStringLiteral("<span style=\"color:#7c3aed;\">[%1] [私聊 ← %2] %3</span>")
                           .arg(timestamp, sender.toHtmlEscaped(), text.toHtmlEscaped()));
        }
    } else if (type == QStringLiteral("error")) {
        appendSystem(QStringLiteral("提示：%1").arg(object.value(QStringLiteral("text")).toString()),
                     QStringLiteral("#dc2626"));
    } else if (type == QStringLiteral("server_shutdown")) {
        appendSystem(QStringLiteral("服务器即将关闭，连接将被断开"), QStringLiteral("#dc2626"));
    }
}

void ClientWindow::closeEvent(QCloseEvent *event)
{
    if (m_client && m_thread && m_thread->isRunning()) {
        QMetaObject::invokeMethod(m_client, "shutdown", Qt::BlockingQueuedConnection);
        m_thread->quit();
        m_thread->wait(1500);
    }
    QMainWindow::closeEvent(event);
}
