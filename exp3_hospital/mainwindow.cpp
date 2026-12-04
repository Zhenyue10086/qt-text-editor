#include "mainwindow.h"

#include "database.h"
#include "departmentpage.h"
#include "doctorpage.h"
#include "historypage.h"
#include "homepage.h"
#include "loginpage.h"
#include "patientpage.h"

#include <QApplication>
#include <QCloseEvent>
#include <QLabel>
#include <QScreen>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>
#include <QToolButton>
#include <QWidget>

namespace {

QString titleForPage(int page)
{
    switch (page) {
    case 1:  return QStringLiteral("欢迎");
    case 2:  return QStringLiteral("患者信息管理");
    case 3:  return QStringLiteral("医生信息管理");
    case 4:  return QStringLiteral("科室信息管理");
    case 5:  return QStringLiteral("操作记录");
    default: return QStringLiteral("登录");
    }
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("医院诊疗信息管理系统"));
    setMinimumSize(1000, 680);
    resize(1120, 760);

    buildToolBar();
    buildPages();
    applyStyle();

    statusBar()->showMessage(QStringLiteral("就绪"));
    m_dbLabel = new QLabel(QStringLiteral("SQLite 已连接"), this);
    m_dbLabel->setObjectName(QStringLiteral("dbInfo"));
    statusBar()->addPermanentWidget(m_dbLabel);

    showLogin();

    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        move(available.center() - rect().center());
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::buildToolBar()
{
    m_toolBar = new QToolBar(this);
    m_toolBar->setObjectName(QStringLiteral("mainToolBar"));
    m_toolBar->setMovable(false);
    m_toolBar->setFloatable(false);
    m_toolBar->setIconSize(QSize(18, 18));
    m_toolBar->setContextMenuPolicy(Qt::PreventContextMenu);
    addToolBar(Qt::TopToolBarArea, m_toolBar);

    // 返回按钮：代码方式添加到工具栏
    m_backButton = new QToolButton(this);
    m_backButton->setObjectName(QStringLiteral("backButton"));
    m_backButton->setText(QStringLiteral("←"));
    m_backButton->setToolTip(QStringLiteral("返回上一页"));
    m_backButton->setCursor(Qt::PointingHandCursor);
    m_backButton->setAutoRaise(true);
    connect(m_backButton, &QToolButton::clicked, this, &MainWindow::goBack);
    m_toolBar->addWidget(m_backButton);
    m_backAction = m_toolBar->actions().constLast();   // 用 QAction 控制显隐，避免工具栏重排时被强制显示

    auto *leftSpacer = new QWidget(this);
    leftSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(leftSpacer);

    m_titleLabel = new QLabel(QStringLiteral("登录"), this);
    m_titleLabel->setObjectName(QStringLiteral("pageTitle"));
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_toolBar->addWidget(m_titleLabel);

    auto *rightSpacer = new QWidget(this);
    rightSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(rightSpacer);

    // 开发者信息：学号 + 姓名（实验要求）
    m_studentLabel = new QLabel(QStringLiteral("陈文灏  2024414290304"), this);
    m_studentLabel->setObjectName(QStringLiteral("studentInfo"));
    m_studentLabel->setToolTip(QStringLiteral("开发者：陈文灏  2024414290304"));
    m_toolBar->addWidget(m_studentLabel);

    auto *separator = new QLabel(QStringLiteral("|"), this);
    separator->setObjectName(QStringLiteral("separator"));
    m_toolBar->addWidget(separator);

    m_userLabel = new QLabel(this);
    m_userLabel->setObjectName(QStringLiteral("userInfo"));
    m_toolBar->addWidget(m_userLabel);

    m_logoutButton = new QToolButton(this);
    m_logoutButton->setObjectName(QStringLiteral("logoutButton"));
    m_logoutButton->setText(QStringLiteral("退出登录"));
    m_logoutButton->setCursor(Qt::PointingHandCursor);
    m_logoutButton->setAutoRaise(true);
    connect(m_logoutButton, &QToolButton::clicked, this, &MainWindow::onLogout);
    m_toolBar->addWidget(m_logoutButton);
    m_logoutAction = m_toolBar->actions().constLast();

    updateUserLabel();
}

void MainWindow::buildPages()
{
    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    m_loginPage = new LoginPage(this);
    m_homePage = new HomePage(this);
    m_patientPage = new PatientPage(this);
    m_doctorPage = new DoctorPage(this);
    m_departmentPage = new DepartmentPage(this);
    m_historyPage = new HistoryPage(this);

    m_stack->addWidget(m_loginPage);      // PageLogin
    m_stack->addWidget(m_homePage);       // PageHome
    m_stack->addWidget(m_patientPage);    // PagePatient
    m_stack->addWidget(m_doctorPage);     // PageDoctor
    m_stack->addWidget(m_departmentPage); // PageDepartment
    m_stack->addWidget(m_historyPage);    // PageHistory

    connect(m_loginPage, &LoginPage::loggedIn, this, &MainWindow::onLoggedIn);
    connect(m_loginPage, &LoginPage::statusMessage, this,
            [this](const QString &text) { statusBar()->showMessage(text, 6000); });

    connect(m_homePage, &HomePage::patientRequested, this,
            [this] { showPage(PagePatient, QStringLiteral("患者信息管理")); });
    connect(m_homePage, &HomePage::doctorRequested, this,
            [this] { showPage(PageDoctor, QStringLiteral("医生信息管理")); });
    connect(m_homePage, &HomePage::departmentRequested, this,
            [this] { showPage(PageDepartment, QStringLiteral("科室信息管理")); });
    connect(m_homePage, &HomePage::historyRequested, this,
            [this] { showPage(PageHistory, QStringLiteral("操作记录")); });

    connect(m_patientPage, &PatientPage::statusMessage, this,
            [this](const QString &text) { statusBar()->showMessage(text, 8000); });
    connect(m_doctorPage, &DoctorPage::statusMessage, this,
            [this](const QString &text) { statusBar()->showMessage(text, 8000); });
    connect(m_departmentPage, &DepartmentPage::statusMessage, this,
            [this](const QString &text) { statusBar()->showMessage(text, 8000); });
    connect(m_historyPage, &HistoryPage::statusMessage, this,
            [this](const QString &text) { statusBar()->showMessage(text, 8000); });
}

void MainWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(
        "QMainWindow { background: #f3f4f6; }"
        "QToolBar#mainToolBar { background: #ffffff; border: 0;"
        " border-bottom: 1px solid #e5e7eb; spacing: 6px; padding: 6px 12px; }"
        "QLabel#pageTitle { font-size: 16px; font-weight: 600; color: #111827;"
        " padding: 0 8px; }"
        "QLabel#userInfo, QLabel#dbInfo { color: #6b7280; font-size: 12px; }"
        "QLabel#studentInfo { color: #2563eb; font-size: 12px; font-weight: 600;"
        " padding-right: 4px; }"
        "QLabel#separator { color: #d1d5db; }"
        "QToolButton#backButton { border: none; color: #374151; font-size: 20px;"
        " padding: 0 10px; border-radius: 6px; }"
        "QToolButton#backButton:hover { background: #f3f4f6; }"
        "QToolButton#logoutButton { border: 1px solid #d1d5db; border-radius: 6px;"
        " padding: 4px 12px; color: #374151; background: #ffffff; }"
        "QToolButton#logoutButton:hover { background: #f9fafb; border-color: #9ca3af; }"
        "QStatusBar { background: #ffffff; border-top: 1px solid #e5e7eb;"
        " color: #6b7280; }"
        "QStatusBar::item { border: none; }"));
}

void MainWindow::showPage(int page, const QString &title, bool recordHistory)
{
    if (page < 0 || page >= m_stack->count())
        return;

    if (recordHistory && m_stack->currentIndex() != page && m_stack->currentIndex() >= 0)
        m_backStack.push_back(m_stack->currentIndex());

    m_stack->setCurrentIndex(page);
    m_titleLabel->setText(title);
    if (m_backAction)
        m_backAction->setVisible(page != PageLogin && page != PageHome);
    if (m_logoutAction)
        m_logoutAction->setVisible(page != PageLogin);
    statusBar()->clearMessage();
    refreshPage(page);
}

void MainWindow::refreshPage(int page)
{
    switch (page) {
    case PagePatient:
        m_patientPage->refresh();
        break;
    case PageDoctor:
        m_doctorPage->refresh();
        break;
    case PageDepartment:
        m_departmentPage->refresh();
        break;
    case PageHistory:
        m_historyPage->refresh();
        break;
    default:
        break;
    }
}

void MainWindow::goBack()
{
    if (m_backStack.isEmpty()) {
        showPage(PageHome, QStringLiteral("欢迎"), false);
        return;
    }
    const int previous = m_backStack.takeLast();
    showPage(previous, titleForPage(previous), false);
}

void MainWindow::onLoggedIn(int userId, const QString &fullName)
{
    m_userId = userId;
    m_userName = fullName;
    m_backStack.clear();
    updateUserLabel();

    m_patientPage->setCurrentUser(userId);
    m_doctorPage->setCurrentUser(userId);
    m_departmentPage->setCurrentUser(userId);
    m_historyPage->setCurrentUser(userId);

    Database::instance().logEvent(userId, QStringLiteral("登录系统"));
    showPage(PageHome, QStringLiteral("欢迎"), false);
    statusBar()->showMessage(QStringLiteral("登录成功，欢迎 %1").arg(fullName), 6000);
}

void MainWindow::onLogout()
{
    if (m_userId > 0)
        Database::instance().logEvent(m_userId, QStringLiteral("退出登录"));

    m_userId = 0;
    m_userName.clear();
    m_backStack.clear();
    updateUserLabel();
    m_loginPage->reset();
    showPage(PageLogin, QStringLiteral("登录"), false);
    statusBar()->showMessage(QStringLiteral("已退出登录"), 4000);
}

void MainWindow::showLogin()
{
    showPage(PageLogin, QStringLiteral("登录"), false);
    m_loginPage->reset();
}

void MainWindow::updateUserLabel()
{
    if (m_userId > 0)
        m_userLabel->setText(QStringLiteral("当前用户：%1").arg(m_userName));
    else
        m_userLabel->setText(QStringLiteral("未登录"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_userId > 0)
        Database::instance().logEvent(m_userId, QStringLiteral("关闭程序"));
    QMainWindow::closeEvent(event);
}
