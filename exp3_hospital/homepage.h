#ifndef HOMEPAGE_H
#define HOMEPAGE_H

#include <QWidget>

class QToolButton;

/**
 * 欢迎页（QStackedWidget 第 1 页）：功能入口导航。
 * 使用四个大图标按钮进入患者/医生/科室/操作记录页面。
 */
class HomePage : public QWidget
{
    Q_OBJECT

public:
    explicit HomePage(QWidget *parent = nullptr);

signals:
    void patientRequested();
    void doctorRequested();
    void departmentRequested();
    void historyRequested();

private:
    QToolButton *createEntry(const QString &text, const QString &subtitle,
                             const QString &objectName, const QIcon &icon);
};

#endif // HOMEPAGE_H
