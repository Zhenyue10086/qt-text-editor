#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>

class QLabel;
class QStackedWidget;
class QToolBar;
class QToolButton;
class QAction;

class LoginPage;
class HomePage;
class PatientPage;
class DoctorPage;
class DepartmentPage;
class HistoryPage;

/**
 * 主窗口：顶部工具栏（代码化添加控件） + QStackedWidget 多页面切换。
 *
 * 页面顺序：登录 -> 欢迎 -> 患者管理 / 医生管理 / 科室管理 / 操作记录，
 * 返回按钮依赖页面访问历史栈，实现“上一页”语义。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum Page {
        PageLogin = 0,
        PageHome,
        PagePatient,
        PageDoctor,
        PageDepartment,
        PageHistory
    };

    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void showLogin();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onLoggedIn(int userId, const QString &fullName);
    void onLogout();
    void goBack();

private:
    void buildToolBar();
    void buildPages();
    void applyStyle();
    void showPage(int page, const QString &title, bool recordHistory = true);
    void refreshPage(int page);
    void updateUserLabel();

    QToolBar *m_toolBar = nullptr;
    QToolButton *m_backButton = nullptr;
    QToolButton *m_logoutButton = nullptr;
    QAction *m_backAction = nullptr;
    QAction *m_logoutAction = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_userLabel = nullptr;
    QLabel *m_studentLabel = nullptr;
    QLabel *m_dbLabel = nullptr;
    QStackedWidget *m_stack = nullptr;

    LoginPage *m_loginPage = nullptr;
    HomePage *m_homePage = nullptr;
    PatientPage *m_patientPage = nullptr;
    DoctorPage *m_doctorPage = nullptr;
    DepartmentPage *m_departmentPage = nullptr;
    HistoryPage *m_historyPage = nullptr;

    QVector<int> m_backStack;
    int m_userId = 0;
    QString m_userName;
};

#endif // MAINWINDOW_H
