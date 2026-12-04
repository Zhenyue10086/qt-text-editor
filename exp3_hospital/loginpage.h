#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

/**
 * 登录页（QStackedWidget 第 0 页）。
 * 负责用户名/密码校验，成功后发出 loggedIn 信号由主窗口切换页面。
 */
class LoginPage : public QWidget
{
    Q_OBJECT

public:
    explicit LoginPage(QWidget *parent = nullptr);

    void reset();
    void setError(const QString &message);
    void clearError();

signals:
    void loggedIn(int userId, const QString &fullName);
    void statusMessage(const QString &message);

private slots:
    void doLogin();
    void openRegisterDialog();

private:
    void buildUi();

    QLineEdit *m_userEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QPushButton *m_loginButton = nullptr;
    QLabel *m_errorLabel = nullptr;
    QLabel *m_hintLabel = nullptr;
};

#endif // LOGINPAGE_H
