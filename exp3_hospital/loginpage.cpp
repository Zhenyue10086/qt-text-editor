#include "loginpage.h"

#include "database.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

/// 注册账号对话框
class RegisterDialog : public QDialog
{
public:
    explicit RegisterDialog(QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("注册新用户"));
        setModal(true);
        setMinimumWidth(360);

        m_name = new QLineEdit(this);
        m_name->setPlaceholderText(QStringLiteral("例如：张三"));
        m_user = new QLineEdit(this);
        m_user->setPlaceholderText(QStringLiteral("登录用户名"));
        m_password = new QLineEdit(this);
        m_password->setEchoMode(QLineEdit::Password);
        m_password->setPlaceholderText(QStringLiteral("至少 6 位"));
        m_confirm = new QLineEdit(this);
        m_confirm->setEchoMode(QLineEdit::Password);

        auto *form = new QFormLayout;
        form->addRow(QStringLiteral("姓名："), m_name);
        form->addRow(QStringLiteral("用户名："), m_user);
        form->addRow(QStringLiteral("密码："), m_password);
        form->addRow(QStringLiteral("确认密码："), m_confirm);

        auto *buttons = new QDialogButtonBox(this);
        auto *ok = buttons->addButton(QStringLiteral("注册"), QDialogButtonBox::AcceptRole);
        buttons->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
        ok->setDefault(true);
        connect(buttons, &QDialogButtonBox::accepted, this, &RegisterDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &RegisterDialog::reject);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(20, 20, 20, 16);
        layout->setSpacing(12);
        layout->addLayout(form);
        layout->addWidget(buttons);
    }

    QString fullName() const { return m_name->text().trimmed(); }
    QString username() const { return m_user->text().trimmed(); }
    QString password() const { return m_password->text(); }

protected:
    void accept() override
    {
        if (fullName().isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请填写姓名"));
            return;
        }
        if (username().length() < 3) {
            QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("用户名至少 3 个字符"));
            return;
        }
        if (password().length() < 6) {
            QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("密码至少 6 位"));
            return;
        }
        if (password() != m_confirm->text()) {
            QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("两次输入的密码不一致"));
            return;
        }
        QDialog::accept();
    }

private:
    QLineEdit *m_name = nullptr;
    QLineEdit *m_user = nullptr;
    QLineEdit *m_password = nullptr;
    QLineEdit *m_confirm = nullptr;
};

} // namespace

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void LoginPage::buildUi()
{
    setObjectName(QStringLiteral("loginPage"));
    setAttribute(Qt::WA_StyledBackground, true);   // 让 QSS 渐变背景对自定义 QWidget 生效
    setStyleSheet(QStringLiteral(
        "QWidget#loginPage {"
        " background: qlineargradient(x1:0, y1:0, x2:1, y2:1,"
        " stop:0 #eef2ff, stop:0.55 #f8fafc, stop:1 #e0f2fe); }"
        "QFrame#loginCard { background: #ffffff; border-radius: 14px;"
        " border: 1px solid #e5e7eb; }"
        "QLabel#loginTitle { font-size: 24px; font-weight: 700; color: #1f2937; }"
        "QLabel#loginSubtitle { font-size: 12px; color: #9ca3af; letter-spacing: 1px; }"
        "QLineEdit { border: 1px solid #d1d5db; border-radius: 8px; padding: 9px 12px;"
        " font-size: 14px; background: #ffffff; }"
        "QLineEdit:focus { border: 1px solid #2563eb; }"
        "QPushButton#loginButton { background: #2563eb; color: #ffffff; border: none;"
        " border-radius: 8px; padding: 11px 0; font-size: 15px; font-weight: 600; }"
        "QPushButton#loginButton:hover { background: #1d4ed8; }"
        "QPushButton#loginButton:pressed { background: #1e40af; }"
        "QPushButton#registerButton { background: #ffffff; color: #2563eb;"
        " border: 1px solid #bfdbfe; border-radius: 8px; padding: 10px 0;"
        " font-size: 14px; }"
        "QPushButton#registerButton:hover { background: #eff6ff; }"
        "QLabel#errorLabel { color: #dc2626; font-size: 13px; }"
        "QLabel#hintLabel { color: #6b7280; font-size: 12px; }"
        "QLabel#footerLabel { color: #6b7280; font-size: 12px; }"));

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addStretch(1);

    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setFixedWidth(430);

    auto *shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(36);
    shadow->setOffset(0, 10);
    shadow->setColor(QColor(15, 23, 42, 45));
    card->setGraphicsEffect(shadow);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(38, 34, 38, 30);
    cardLayout->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("医院诊疗信息管理系统"), card);
    title->setObjectName(QStringLiteral("loginTitle"));
    title->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(title);

    auto *subtitle = new QLabel(QStringLiteral("HOSPITAL  INFORMATION  MANAGEMENT"), card);
    subtitle->setObjectName(QStringLiteral("loginSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(subtitle);
    cardLayout->addSpacing(18);

    auto *userCaption = new QLabel(QStringLiteral("用户名"), card);
    cardLayout->addWidget(userCaption);
    m_userEdit = new QLineEdit(card);
    m_userEdit->setObjectName(QStringLiteral("loginUser"));
    m_userEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_userEdit->setClearButtonEnabled(true);
    cardLayout->addWidget(m_userEdit);

    auto *passwordCaption = new QLabel(QStringLiteral("密码"), card);
    cardLayout->addWidget(passwordCaption);
    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setObjectName(QStringLiteral("loginPassword"));
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    cardLayout->addWidget(m_passwordEdit);

    m_errorLabel = new QLabel(card);
    m_errorLabel->setObjectName(QStringLiteral("errorLabel"));
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setVisible(false);
    cardLayout->addWidget(m_errorLabel);

    cardLayout->addSpacing(4);
    m_loginButton = new QPushButton(QStringLiteral("登  录"), card);
    m_loginButton->setObjectName(QStringLiteral("loginButton"));
    m_loginButton->setCursor(Qt::PointingHandCursor);
    m_loginButton->setDefault(true);
    cardLayout->addWidget(m_loginButton);

    auto *registerButton = new QPushButton(QStringLiteral("注册新用户"), card);
    registerButton->setObjectName(QStringLiteral("registerButton"));
    registerButton->setCursor(Qt::PointingHandCursor);
    cardLayout->addWidget(registerButton);

    m_hintLabel = new QLabel(QStringLiteral("测试账号：admin    密码：123456"), card);
    m_hintLabel->setObjectName(QStringLiteral("hintLabel"));
    m_hintLabel->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(m_hintLabel);

    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch(1);

    auto *footer = new QLabel(QStringLiteral("东莞理工学院 · Qt 应用程序开发 · 开发者：陈文灏 2024414290304"), this);
    footer->setObjectName(QStringLiteral("footerLabel"));
    footer->setAlignment(Qt::AlignCenter);
    outer->addWidget(footer);
    outer->addSpacing(14);

    connect(m_loginButton, &QPushButton::clicked, this, &LoginPage::doLogin);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginPage::doLogin);
    connect(m_userEdit, &QLineEdit::returnPressed, this, &LoginPage::doLogin);
    connect(registerButton, &QPushButton::clicked, this, &LoginPage::openRegisterDialog);

    clearError();
}

void LoginPage::reset()
{
    m_userEdit->clear();
    m_passwordEdit->clear();
    clearError();
    m_userEdit->setFocus();
}

void LoginPage::setError(const QString &message)
{
    m_errorLabel->setText(message);
    m_errorLabel->setVisible(!message.isEmpty());
}

void LoginPage::clearError()
{
    m_errorLabel->clear();
    m_errorLabel->setVisible(false);
}

void LoginPage::doLogin()
{
    clearError();
    const QString user = m_userEdit->text().trimmed();
    if (user.isEmpty() || m_passwordEdit->text().isEmpty()) {
        setError(QStringLiteral("请输入用户名和密码"));
        return;
    }

    int userId = 0;
    QString fullName;
    QString error;
    if (!Database::instance().login(user, m_passwordEdit->text(), &userId, &fullName, &error)) {
        setError(error);
        Database::instance().logEvent(0, QStringLiteral("登录失败：%1").arg(user));
        emit statusMessage(QStringLiteral("登录失败：%1").arg(error));
        m_passwordEdit->selectAll();
        m_passwordEdit->setFocus();
        return;
    }

    clearError();
    m_passwordEdit->clear();
    emit loggedIn(userId, fullName);
}

void LoginPage::openRegisterDialog()
{
    RegisterDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!Database::instance().registerUser(dialog.fullName(), dialog.username(),
                                           dialog.password(), &error)) {
        QMessageBox::warning(this, QStringLiteral("注册失败"), error);
        return;
    }

    QMessageBox::information(this, QStringLiteral("注册成功"),
                             QStringLiteral("账号“%1”创建成功，请使用新账号登录。")
                                 .arg(dialog.username()));
    m_userEdit->setText(dialog.username());
    m_passwordEdit->clear();
    m_passwordEdit->setFocus();
    emit statusMessage(QStringLiteral("注册成功：%1").arg(dialog.username()));
}
