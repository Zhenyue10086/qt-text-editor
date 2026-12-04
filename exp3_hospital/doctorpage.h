#ifndef DOCTORPAGE_H
#define DOCTORPAGE_H

#include <QWidget>

class QLabel;
class QSqlRelationalTableModel;
class QTableView;

/**
 * 医生管理页：QSqlRelationalTableModel + QSqlRelationalDelegate 演示
 * 外键（科室）在表格中自动显示为科室名称，并以下拉框方式编辑。
 */
class DoctorPage : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorPage(QWidget *parent = nullptr);

    void setCurrentUser(int userId) { m_userId = userId; }
    void refresh();

signals:
    void statusMessage(const QString &message);

private slots:
    void addDoctor();
    void deleteDoctor();

private:
    void buildUi();
    void updateSummary();
    int currentDoctorId() const;

    QTableView *m_view = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QSqlRelationalTableModel *m_model = nullptr;
    int m_userId = 0;
};

#endif // DOCTORPAGE_H
