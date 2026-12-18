#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QMainWindow>

class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class ChatServer;
class LogThread;

/**
 * 服务器界面：启动/停止、监听端口、在线用户列表、服务器日志。
 */
class ServerWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ServerWindow(QWidget *parent = nullptr);
    ~ServerWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onStartStopClicked();
    void onRunningChanged(bool running);
    void onUsersChanged(const QStringList &users);
    void onClientCountChanged(int count);
    void onLogLine(const QString &timestamp, const QString &line);
    void onLogFileError(const QString &message);

private:
    void buildUi();
    void applyStyle();

    QLineEdit *m_portEdit = nullptr;
    QPushButton *m_startButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_countLabel = nullptr;
    QLabel *m_threadLabel = nullptr;
    QListWidget *m_userList = nullptr;
    QPlainTextEdit *m_logView = nullptr;

    ChatServer *m_server = nullptr;
    LogThread *m_logThread = nullptr;
};

#endif // SERVERWINDOW_H
