#ifndef DEPARTMENTPAGE_H
#define DEPARTMENTPAGE_H

#include <QWidget>

class QLabel;
class QSqlTableModel;
class QTableView;

/**
 * 科室管理页：科室的新增与删除。
 * 删除时依赖数据库外键约束，仍有医生所属的科室会被拒绝删除。
 */
class DepartmentPage : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentPage(QWidget *parent = nullptr);

    void setCurrentUser(int userId) { m_userId = userId; }
    void refresh();

signals:
    void statusMessage(const QString &message);

private slots:
    void addDepartment();
    void deleteDepartment();

private:
    void buildUi();

    QTableView *m_view = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QSqlTableModel *m_model = nullptr;
    int m_userId = 0;
};

#endif // DEPARTMENTPAGE_H
