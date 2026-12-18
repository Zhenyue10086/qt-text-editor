#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QJsonObject>
#include <QMainWindow>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QTextEdit;
class QThread;
class ChatClient;

/**
 * 客户端界面：登录页（服务器地址/端口/昵称）+ 聊天页（消息、在线用户、私聊）。
 * 网络收发由 ChatClient 在独立线程完成，界面线程只负责显示。
 */
class ClientWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ClientWindow(QWidget *parent = nullptr);
    ~ClientWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onConnectClicked();
    void onSendClicked();
    void onLogoutClicked();
    void onLoginSucceeded(const QString &username, const QStringList &users);
    void onLoginFailed(const QString &reason);
    void onConnectionFailed(const QString &reason);
    void onDisconnectedFromServer(const QString &reason);
    void onUserListChanged(const QStringList &users);
    void onMessageReceived(const QJsonObject &object);

private:
    void buildUi();
    void applyStyle();
    void setLoginError(const QString &text, bool error = true);
    void setLoginInfo(const QString &text);
    void updateUsers(const QStringList &users);
    void appendLine(const QString &html);
    void appendSystem(const QString &text, const QString &color = QStringLiteral("#6b7280"));

    QStackedWidget *m_stack = nullptr;

    // 登录页
    QLineEdit *m_hostEdit = nullptr;
    QLineEdit *m_portEdit = nullptr;
    QLineEdit *m_nickEdit = nullptr;
    QPushButton *m_connectButton = nullptr;
    QLabel *m_loginError = nullptr;
    QLabel *m_loginInfo = nullptr;

    // 聊天页
    QLabel *m_currentUserLabel = nullptr;
    QLabel *m_connLabel = nullptr;
    QTextEdit *m_chatView = nullptr;
    QListWidget *m_userList = nullptr;
    QComboBox *m_targetCombo = nullptr;
    QLineEdit *m_inputEdit = nullptr;
    QPushButton *m_sendButton = nullptr;
    QPushButton *m_logoutButton = nullptr;

    QThread *m_thread = nullptr;
    ChatClient *m_client = nullptr;
    QString m_username;
    bool m_loggedIn = false;
};

#endif // CLIENTWINDOW_H
