#include "patientdialog.h"

#include "database.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>


PatientDialog::PatientDialog(QWidget *parent, int patientId)
    : QDialog(parent)
    , m_patientId(patientId)
{
    setWindowTitle(patientId > 0 ? QStringLiteral("编辑患者信息")
                                 : QStringLiteral("添加患者信息"));
    setModal(true);
    buildUi();
    if (patientId > 0 && !loadPatient()) {
        QMessageBox::critical(this, QStringLiteral("加载失败"),
                              QStringLiteral("无法读取患者记录（ID=%1）。").arg(patientId));
    }
}

void PatientDialog::buildUi()
{
    setStyleSheet(QStringLiteral(
        "QDialog { background: #f9fafb; }"
        "QLabel { color: #374151; font-size: 13px; }"
        "QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox {"
        " border: 1px solid #d1d5db; border-radius: 6px; padding: 6px 8px;"
        " background: #ffffff; min-height: 20px; }"
        "QLineEdit:focus, QComboBox:focus, QDateEdit:focus { border-color: #2563eb; }"
        "QPushButton#saveButton { background: #2563eb; color: #ffffff; border: none;"
        " border-radius: 6px; padding: 8px 22px; font-weight: 600; }"
        "QPushButton#saveButton:hover { background: #1d4ed8; }"
        "QPushButton#cancelButton { background: #ffffff; color: #374151;"
        " border: 1px solid #d1d5db; border-radius: 6px; padding: 8px 22px; }"));

    setMinimumWidth(430);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 18);
    root->setSpacing(10);

    auto *title = new QLabel(m_patientId > 0 ? QStringLiteral("编辑患者信息")
                                             : QStringLiteral("添加患者信息"),
                             this);
    title->setStyleSheet(QStringLiteral("font-size: 17px; font-weight: 700; color: #111827;"));
    root->addWidget(title);

    auto *tip = new QLabel(QStringLiteral("带 * 的字段为必填项，身份证号用于唯一标识患者。"), this);
    tip->setStyleSheet(QStringLiteral("color: #6b7280; font-size: 12px;"));
    root->addWidget(tip);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setObjectName(QStringLiteral("idEdit"));
    m_idEdit->setReadOnly(true);
    m_idEdit->setText(m_patientId > 0 ? QString::number(m_patientId)
                                      : QStringLiteral("保存后自动生成"));
    m_idEdit->setStyleSheet(QStringLiteral("QLineEdit { background: #f3f4f6; color: #6b7280; }"));
    form->addRow(QStringLiteral("ID："), m_idEdit);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("nameEdit"));
    m_nameEdit->setPlaceholderText(QStringLiteral("请输入患者姓名"));
    m_nameEdit->setMaxLength(20);
    form->addRow(QStringLiteral("姓名 *："), m_nameEdit);

    m_idCardEdit = new QLineEdit(this);
    m_idCardEdit->setObjectName(QStringLiteral("idCardEdit"));
    m_idCardEdit->setPlaceholderText(QStringLiteral("18 位身份证号"));
    m_idCardEdit->setMaxLength(18);
    form->addRow(QStringLiteral("身份证 *："), m_idCardEdit);

    m_sexCombo = new QComboBox(this);
    m_sexCombo->setObjectName(QStringLiteral("sexCombo"));
    m_sexCombo->addItem(QStringLiteral("男"), 1);
    m_sexCombo->addItem(QStringLiteral("女"), 0);
    form->addRow(QStringLiteral("性别："), m_sexCombo);

    m_dobEdit = new QDateEdit(this);
    m_dobEdit->setObjectName(QStringLiteral("dobEdit"));
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setDate(QDate(2000, 1, 1));
    m_dobEdit->setMaximumDate(QDate::currentDate());
    m_dobEdit->setMinimumDate(QDate(1900, 1, 1));
    form->addRow(QStringLiteral("出生日期："), m_dobEdit);

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setObjectName(QStringLiteral("heightSpin"));
    m_heightSpin->setRange(30.0, 250.0);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSingleStep(0.5);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));
    m_heightSpin->setValue(170.0);
    form->addRow(QStringLiteral("身高："), m_heightSpin);

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("weightSpin"));
    m_weightSpin->setRange(2.0, 300.0);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSingleStep(0.5);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));
    m_weightSpin->setValue(60.0);
    form->addRow(QStringLiteral("体重："), m_weightSpin);

    m_phoneEdit = new QLineEdit(this);
    m_phoneEdit->setObjectName(QStringLiteral("phoneEdit"));
    m_phoneEdit->setPlaceholderText(QStringLiteral("11 位手机号"));
    m_phoneEdit->setMaxLength(11);
    form->addRow(QStringLiteral("手机号："), m_phoneEdit);

    m_ageSpin = new QSpinBox(this);
    m_ageSpin->setObjectName(QStringLiteral("ageSpin"));
    m_ageSpin->setRange(0, 130);
    m_ageSpin->setReadOnly(true);
    m_ageSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_ageSpin->setStyleSheet(QStringLiteral("QSpinBox { background: #f3f4f6; color: #374151; }"));
    form->addRow(QStringLiteral("年龄："), m_ageSpin);

    root->addLayout(form);
    root->addSpacing(6);

    auto *buttons = new QDialogButtonBox(this);
    auto *save = buttons->addButton(QStringLiteral("保存"), QDialogButtonBox::AcceptRole);
    save->setObjectName(QStringLiteral("saveButton"));
    save->setCursor(Qt::PointingHandCursor);
    auto *cancel = buttons->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
    cancel->setObjectName(QStringLiteral("cancelButton"));
    cancel->setCursor(Qt::PointingHandCursor);
    connect(buttons, &QDialogButtonBox::accepted, this, &PatientDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &PatientDialog::reject);
    root->addWidget(buttons);

    connect(m_dobEdit, &QDateEdit::dateChanged, this, &PatientDialog::updateAge);
    updateAge();
}

bool PatientDialog::loadPatient()
{
    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral("SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT,"
                                 " MOBILEPHONE, AGE FROM Patient WHERE ID = ?"));
    query.addBindValue(m_patientId);
    if (!query.exec() || !query.next())
        return false;

    m_idEdit->setText(QString::number(m_patientId));
    m_idCardEdit->setText(query.value(1).toString());
    m_nameEdit->setText(query.value(2).toString());
    const int sex = query.value(3).toInt();
    m_sexCombo->setCurrentIndex(m_sexCombo->findData(sex));
    m_dobEdit->setDate(QDate::fromString(query.value(4).toString(), QStringLiteral("yyyy-MM-dd")));
    m_heightSpin->setValue(query.value(5).toDouble());
    m_weightSpin->setValue(query.value(6).toDouble());
    m_phoneEdit->setText(query.value(7).toString());
    m_ageSpin->setValue(query.value(8).toInt());
    return true;
}

void PatientDialog::updateAge()
{
    const QDate dob = m_dobEdit->date();
    const QDate today = QDate::currentDate();
    int age = today.year() - dob.year();
    if (today.month() < dob.month()
        || (today.month() == dob.month() && today.day() < dob.day())) {
        --age;
    }
    m_ageSpin->setValue(qBound(0, age, 130));
}

bool PatientDialog::isValidIdCard(const QString &idCard)
{
    const QString value = idCard.trimmed().toUpper();
    if (value.size() == 15) {
        static const QRegularExpression oldPattern(QStringLiteral("^\\d{15}$"));
        if (!oldPattern.match(value).hasMatch())
            return false;
        const QDate birth = QDate::fromString(QStringLiteral("19") + value.mid(6, 6),
                                              QStringLiteral("yyyyMMdd"));
        return birth.isValid();
    }
    if (value.size() != 18)
        return false;

    static const QRegularExpression pattern(QStringLiteral("^\\d{17}[\\dX]$"));
    if (!pattern.match(value).hasMatch())
        return false;

    const QDate birth = QDate::fromString(value.mid(6, 8), QStringLiteral("yyyyMMdd"));
    if (!birth.isValid() || birth > QDate::currentDate())
        return false;

    // GB 11643-1999 校验码
    static const int weights[17] = {7, 9, 10, 5, 8, 4, 2, 1, 6, 3,
                                    7, 9, 10, 5, 8, 4, 2};
    static const char checkChars[] = "10X98765432";
    int sum = 0;
    for (int i = 0; i < 17; ++i)
        sum += (value.at(i).unicode() - '0') * weights[i];
    const QChar expected = QLatin1Char(checkChars[sum % 11]);
    return value.at(17) == expected;
}

bool PatientDialog::validate(QString *error, QWidget **focusWidget)
{
    const auto fail = [error, focusWidget](const QString &text, QWidget *widget) {
        if (error)
            *error = text;
        if (focusWidget)
            *focusWidget = widget;
        return false;
    };

    if (m_nameEdit->text().trimmed().isEmpty())
        return fail(QStringLiteral("患者姓名不能为空"), m_nameEdit);
    if (m_nameEdit->text().trimmed().length() < 2)
        return fail(QStringLiteral("患者姓名至少 2 个字符"), m_nameEdit);

    const QString idCard = m_idCardEdit->text().trimmed().toUpper();
    if (idCard.isEmpty())
        return fail(QStringLiteral("身份证号不能为空"), m_idCardEdit);
    if (!isValidIdCard(idCard))
        return fail(QStringLiteral("身份证号格式或校验码不正确，请检查后重新输入"), m_idCardEdit);

    if (m_phoneEdit->text().trimmed().isEmpty())
        return fail(QStringLiteral("手机号不能为空"), m_phoneEdit);
    static const QRegularExpression phonePattern(QStringLiteral("^1[3-9]\\d{9}$"));
    if (!phonePattern.match(m_phoneEdit->text().trimmed()).hasMatch())
        return fail(QStringLiteral("手机号应为 11 位有效号码（1 开头）"), m_phoneEdit);

    // 身份证唯一性：修改时排除自身记录
    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral("SELECT ID, NAME FROM Patient WHERE ID_CARD = ? AND ID <> ?"));
    query.addBindValue(idCard);
    query.addBindValue(m_patientId);
    if (query.exec() && query.next()) {
        return fail(QStringLiteral("身份证号已被患者“%1”使用").arg(query.value(1).toString()),
                    m_idCardEdit);
    }
    return true;
}

void PatientDialog::accept()
{
    QString error;
    QWidget *focus = nullptr;
    if (!validate(&error, &focus)) {
        QMessageBox::warning(this, QStringLiteral("数据校验"), error);
        if (focus)
            focus->setFocus();
        return;
    }

    m_values.insert(QStringLiteral("ID_CARD"), m_idCardEdit->text().trimmed().toUpper());
    m_values.insert(QStringLiteral("NAME"), m_nameEdit->text().trimmed());
    m_values.insert(QStringLiteral("SEX"), m_sexCombo->currentData().toInt());
    m_values.insert(QStringLiteral("DOB"), m_dobEdit->date().toString(QStringLiteral("yyyy-MM-dd")));
    m_values.insert(QStringLiteral("HEIGHT"), m_heightSpin->value());
    m_values.insert(QStringLiteral("WEIGHT"), m_weightSpin->value());
    m_values.insert(QStringLiteral("MOBILEPHONE"), m_phoneEdit->text().trimmed());
    m_values.insert(QStringLiteral("AGE"), m_ageSpin->value());

    QDialog::accept();
}
