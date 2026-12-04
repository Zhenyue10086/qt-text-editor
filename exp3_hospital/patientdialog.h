#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>
#include <QVariantMap>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLineEdit;
class QSpinBox;

/**
 * 患者信息编辑对话框：新增（patientId = -1）或修改（patientId > 0）。
 * 所有字段在 accept() 中统一校验，校验通过后由 PatientPage 写库。
 */
class PatientDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PatientDialog(QWidget *parent = nullptr, int patientId = -1);

    int patientId() const { return m_patientId; }
    QVariantMap values() const { return m_values; }

    /// 18 位身份证校验（含校验码）；15 位旧号码只校验日期
    static bool isValidIdCard(const QString &idCard);

protected:
    void accept() override;

private:
    void buildUi();
    bool loadPatient();
    void updateAge();
    bool validate(QString *error, QWidget **focusWidget);

    int m_patientId = -1;
    QVariantMap m_values;

    QLineEdit *m_idEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_idCardEdit = nullptr;
    QComboBox *m_sexCombo = nullptr;
    QDateEdit *m_dobEdit = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QLineEdit *m_phoneEdit = nullptr;
    QSpinBox *m_ageSpin = nullptr;
};

#endif // PATIENTDIALOG_H
