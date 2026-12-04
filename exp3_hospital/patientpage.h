#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QSqlTableModel>
#include <QWidget>

class QLabel;
class QLineEdit;
class QTableView;

/**
 * 患者表模型：基于 QSqlTableModel，只允许“性别”列在表格中直接编辑，
 * 其余列必须通过编辑对话框修改，保证身份证、手机号等字段经过校验。
 */
class PatientTableModel : public QSqlTableModel
{
public:
    explicit PatientTableModel(QObject *parent, const QSqlDatabase &db);

    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant data(const QModelIndex &index, int role) const override;
};

/**
 * 患者信息管理页：列表显示、条件查询、新增、修改、删除。
 */
class PatientPage : public QWidget
{
    Q_OBJECT

public:
    enum Column {
        ColId = 0,
        ColIdCard,
        ColName,
        ColSex,
        ColDob,
        ColHeight,
        ColWeight,
        ColPhone,
        ColAge,
        ColCreated
    };

    explicit PatientPage(QWidget *parent = nullptr);

    void setCurrentUser(int userId) { m_userId = userId; }
    int currentPatientId() const;
    QString currentPatientName() const;
    void refresh();

signals:
    void statusMessage(const QString &message);

public slots:
    void search();
    void clearSearch();
    void addPatient();
    void editPatient();
    void deletePatient();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildUi();
    void buildModel();
    void updateSummary();
    void placeEmptyHint();
    void selectPatientById(int id);

    QLineEdit *m_searchEdit = nullptr;
    QTableView *m_view = nullptr;
    QLabel *m_emptyHint = nullptr;
    QLabel *m_summaryLabel = nullptr;
    PatientTableModel *m_model = nullptr;
    int m_userId = 0;
};

#endif // PATIENTPAGE_H
