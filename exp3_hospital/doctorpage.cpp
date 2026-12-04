#include "doctorpage.h"

#include "database.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRelationalDelegate>
#include <QSqlRelationalTableModel>
#include <QTableView>
#include <QVBoxLayout>

namespace {

/// 新增医生对话框
class DoctorDialog : public QDialog
{
public:
    explicit DoctorDialog(QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("添加医生"));
        setModal(true);
        setMinimumWidth(360);

        m_employeeNo = new QLineEdit(this);
        m_employeeNo->setObjectName(QStringLiteral("doctorEmployeeNo"));
        m_employeeNo->setPlaceholderText(QStringLiteral("例如：EMP006"));
        m_name = new QLineEdit(this);
        m_name->setObjectName(QStringLiteral("doctorName"));
        m_name->setPlaceholderText(QStringLiteral("医生姓名"));
        m_department = new QComboBox(this);
        m_department->setObjectName(QStringLiteral("doctorDepartment"));

        QSqlQuery query(Database::instance().connection());
        if (query.exec(QStringLiteral("SELECT ID, NAME FROM Department ORDER BY ID"))) {
            while (query.next())
                m_department->addItem(query.value(1).toString(), query.value(0).toInt());
        }

        auto *form = new QFormLayout;
        form->addRow(QStringLiteral("工号 *："), m_employeeNo);
        form->addRow(QStringLiteral("姓名 *："), m_name);
        form->addRow(QStringLiteral("科室："), m_department);

        auto *buttons = new QDialogButtonBox(this);
        auto *ok = buttons->addButton(QStringLiteral("保存"), QDialogButtonBox::AcceptRole);
        ok->setObjectName(QStringLiteral("doctorSave"));
        buttons->addButton(QStringLiteral("取消"), QDialogButtonBox::RejectRole);
        connect(buttons, &QDialogButtonBox::accepted, this, &DoctorDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &DoctorDialog::reject);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(20, 20, 20, 16);
        layout->addLayout(form);
        layout->addWidget(buttons);
    }

    QString employeeNo() const { return m_employeeNo->text().trimmed(); }
    QString name() const { return m_name->text().trimmed(); }
    int departmentId() const { return m_department->currentData().toInt(); }

private:
    QLineEdit *m_employeeNo = nullptr;
    QLineEdit *m_name = nullptr;
    QComboBox *m_department = nullptr;
};

} // namespace

DoctorPage::DoctorPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("doctorPage"));
    buildUi();
}

void DoctorPage::buildUi()
{
    setStyleSheet(QStringLiteral(
        "QWidget#doctorPage { background: #f3f4f6; }"
        "QPushButton { border: 1px solid #d1d5db; border-radius: 7px; padding: 7px 18px;"
        " background: #ffffff; color: #374151; font-size: 13px; }"
        "QPushButton:hover { background: #f9fafb; }"
        "QPushButton#doctorAdd { background: #2563eb; border-color: #2563eb;"
        " color: #ffffff; font-weight: 600; }"
        "QPushButton#doctorAdd:hover { background: #1d4ed8; }"
        "QPushButton#doctorDelete { color: #dc2626; border-color: #fecaca; }"
        "QPushButton#doctorDelete:hover { background: #fef2f2; }"
        "QLabel#doctorSummary { color: #6b7280; font-size: 12px; }"
        "QTableView { background: #ffffff; border: 1px solid #e5e7eb;"
        " border-radius: 8px; gridline-color: #f3f4f6;"
        " selection-background-color: #dbeafe; selection-color: #111827; }"
        "QHeaderView::section { background: #f9fafb; border: 0;"
        " border-bottom: 1px solid #e5e7eb; padding: 9px 6px; color: #6b7280;"
        " font-weight: 600; font-size: 12px; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 16);
    root->setSpacing(12);

    auto *bar = new QHBoxLayout;
    bar->setSpacing(8);
    auto *info = new QLabel(QStringLiteral("医生与科室通过外键关联，表格中可直接下拉修改科室"), this);
    info->setObjectName(QStringLiteral("doctorSummary"));
    bar->addWidget(info);
    bar->addStretch(1);

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setObjectName(QStringLiteral("doctorSummary"));
    bar->addWidget(m_summaryLabel);
    bar->addSpacing(6);

    auto *addButton = new QPushButton(QStringLiteral("添加医生"), this);
    addButton->setObjectName(QStringLiteral("doctorAdd"));
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setFixedHeight(34);
    bar->addWidget(addButton);

    auto *deleteButton = new QPushButton(QStringLiteral("删除"), this);
    deleteButton->setObjectName(QStringLiteral("doctorDelete"));
    deleteButton->setCursor(Qt::PointingHandCursor);
    deleteButton->setFixedHeight(34);
    bar->addWidget(deleteButton);

    root->addLayout(bar);

    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("doctorTable"));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setAlternatingRowColors(true);
    m_view->setSortingEnabled(false);   // 关联表排序会改变连接查询，交由模型默认顺序
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(38);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setSectionsMovable(false);
    m_view->horizontalHeader()->setSortIndicatorShown(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->setStyleSheet(QStringLiteral(
        "QTableView { alternate-background-color: #fafbfc; }"));
    root->addWidget(m_view, 1);

    m_model = new QSqlRelationalTableModel(this, Database::instance().connection());
    m_model->setTable(QStringLiteral("Doctor"));
    m_model->setRelation(3, QSqlRelation(QStringLiteral("Department"), QStringLiteral("ID"),
                                         QStringLiteral("NAME")));
    m_model->setEditStrategy(QSqlTableModel::OnFieldChange);
    m_model->setSort(1, Qt::AscendingOrder);
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("ID"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("工号"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("科室"));

    m_view->setModel(m_model);
    m_view->setItemDelegate(new QSqlRelationalDelegate(m_view));
    m_view->setColumnWidth(0, 70);
    m_view->setColumnWidth(1, 140);
    m_view->setColumnWidth(2, 160);

    connect(addButton, &QPushButton::clicked, this, &DoctorPage::addDoctor);
    connect(deleteButton, &QPushButton::clicked, this, &DoctorPage::deleteDoctor);

    refresh();
}

void DoctorPage::refresh()
{
    if (!m_model)
        return;
    if (!m_model->select()) {
        QMessageBox::warning(this, QStringLiteral("刷新失败"),
                             QStringLiteral("读取医生列表失败：%1")
                                 .arg(m_model->lastError().text()));
        return;
    }
    updateSummary();
}

void DoctorPage::updateSummary()
{
    m_summaryLabel->setText(QStringLiteral("共 %1 名医生").arg(m_model->rowCount()));
}

int DoctorPage::currentDoctorId() const
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    const int row = rows.isEmpty() ? m_view->currentIndex().row() : rows.first().row();
    if (row < 0)
        return -1;
    return m_model->data(m_model->index(row, 0), Qt::EditRole).toInt();
}

void DoctorPage::addDoctor()
{
    DoctorDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    if (dialog.employeeNo().isEmpty() || dialog.name().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("工号和姓名不能为空"));
        return;
    }

    QSqlQuery exists(Database::instance().connection());
    exists.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE EMPLOYEENO = ?"));
    exists.addBindValue(dialog.employeeNo());
    if (exists.exec() && exists.next() && exists.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("工号重复"),
                             QStringLiteral("工号“%1”已存在。").arg(dialog.employeeNo()));
        return;
    }

    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral(
        "INSERT INTO Doctor(EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES(?, ?, ?)"));
    query.addBindValue(dialog.employeeNo());
    query.addBindValue(dialog.name());
    query.addBindValue(dialog.departmentId());
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"),
                              QStringLiteral("写入医生记录失败：%1")
                                  .arg(query.lastError().text()));
        return;
    }

    Database::instance().logEvent(
        m_userId, QStringLiteral("新增医生：%1（%2）").arg(dialog.name(), dialog.employeeNo()));
    refresh();
    emit statusMessage(QStringLiteral("已添加医生：%1").arg(dialog.name()));
}

void DoctorPage::deleteDoctor()
{
    const int id = currentDoctorId();
    if (id < 0) {
        emit statusMessage(QStringLiteral("请先选择要删除的医生"));
        return;
    }

    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    const int row = rows.isEmpty() ? m_view->currentIndex().row() : rows.first().row();
    const QString name = m_model->data(m_model->index(row, 2), Qt::EditRole).toString();

    if (QMessageBox::question(this, QStringLiteral("删除确认"),
                              QStringLiteral("确定删除医生“%1”吗？").arg(name))
        != QMessageBox::Yes) {
        return;
    }

    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral("DELETE FROM Doctor WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("删除医生失败：%1")
                                  .arg(query.lastError().text()));
        return;
    }

    Database::instance().logEvent(m_userId, QStringLiteral("删除医生：%1").arg(name));
    refresh();
    emit statusMessage(QStringLiteral("已删除医生：%1").arg(name));
}
