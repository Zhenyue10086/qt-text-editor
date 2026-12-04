#include "patientpage.h"

#include "database.h"
#include "patientdialog.h"
#include "sexdelegate.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QTableView>
#include <QVBoxLayout>

PatientTableModel::PatientTableModel(QObject *parent, const QSqlDatabase &db)
    : QSqlTableModel(parent, db)
{
}

Qt::ItemFlags PatientTableModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags result = QSqlTableModel::flags(index);
    if (index.column() == PatientPage::ColSex)
        return result | Qt::ItemIsEditable;
    return result & ~Qt::ItemIsEditable;
}

QVariant PatientTableModel::data(const QModelIndex &index, int role) const
{
    if (index.column() == PatientPage::ColSex) {
        if (role == Qt::DisplayRole) {
            const QVariant value = QSqlTableModel::data(index, Qt::EditRole);
            return value.toInt() == 1 ? QStringLiteral("男") : QStringLiteral("女");
        }
        if (role == Qt::TextAlignmentRole)
            return QVariant(Qt::AlignCenter);
    }
    if (role == Qt::TextAlignmentRole
        && (index.column() == PatientPage::ColId || index.column() == PatientPage::ColAge)) {
        return QVariant(Qt::AlignCenter);
    }
    return QSqlTableModel::data(index, role);
}

PatientPage::PatientPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("patientPage"));
    buildUi();
    buildModel();
}

void PatientPage::buildUi()
{
    setStyleSheet(QStringLiteral(
        "QWidget#patientPage { background: #f3f4f6; }"
        "QLineEdit#searchEdit { border: 1px solid #d1d5db; border-radius: 8px;"
        " padding: 7px 12px; background: #ffffff; font-size: 13px; }"
        "QLineEdit#searchEdit:focus { border-color: #2563eb; }"
        "QPushButton { border: 1px solid #d1d5db; border-radius: 7px; padding: 7px 18px;"
        " background: #ffffff; color: #374151; font-size: 13px; }"
        "QPushButton:hover { background: #f9fafb; }"
        "QPushButton#searchButton, QPushButton#addButton { background: #2563eb;"
        " border: 1px solid #2563eb; color: #ffffff; font-weight: 600; }"
        "QPushButton#searchButton:hover, QPushButton#addButton:hover { background: #1d4ed8; }"
        "QPushButton#deleteButton { color: #dc2626; border-color: #fecaca; }"
        "QPushButton#deleteButton:hover { background: #fef2f2; }"
        "QLabel#summaryLabel { color: #6b7280; font-size: 12px; }"
        "QTableView { background: #ffffff; border: 1px solid #e5e7eb;"
        " border-radius: 8px; gridline-color: #f3f4f6;"
        " selection-background-color: #dbeafe; selection-color: #111827; }"
        "QTableView::item { padding: 4px 6px; }"
        "QHeaderView::section { background: #f9fafb; border: 0;"
        " border-bottom: 1px solid #e5e7eb; padding: 9px 6px; color: #6b7280;"
        " font-weight: 600; font-size: 12px; }"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 16);
    root->setSpacing(12);

    auto *bar = new QHBoxLayout;
    bar->setSpacing(8);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("输入姓名 / 身份证号 / 手机号"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumWidth(240);
    m_searchEdit->setMaximumWidth(320);
    m_searchEdit->setFixedHeight(34);
    bar->addWidget(m_searchEdit);

    auto *searchButton = new QPushButton(QStringLiteral("查找"), this);
    searchButton->setObjectName(QStringLiteral("searchButton"));
    searchButton->setCursor(Qt::PointingHandCursor);
    searchButton->setFixedHeight(34);
    bar->addWidget(searchButton);

    auto *resetButton = new QPushButton(QStringLiteral("重置"), this);
    resetButton->setObjectName(QStringLiteral("resetButton"));
    resetButton->setCursor(Qt::PointingHandCursor);
    resetButton->setFixedHeight(34);
    bar->addWidget(resetButton);

    bar->addStretch(1);

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setObjectName(QStringLiteral("summaryLabel"));
    bar->addWidget(m_summaryLabel);
    bar->addSpacing(6);

    auto *addButton = new QPushButton(QStringLiteral("添加"), this);
    addButton->setObjectName(QStringLiteral("addButton"));
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setFixedHeight(34);
    bar->addWidget(addButton);

    auto *editButton = new QPushButton(QStringLiteral("修改"), this);
    editButton->setObjectName(QStringLiteral("editButton"));
    editButton->setCursor(Qt::PointingHandCursor);
    editButton->setFixedHeight(34);
    bar->addWidget(editButton);

    auto *deleteButton = new QPushButton(QStringLiteral("删除"), this);
    deleteButton->setObjectName(QStringLiteral("deleteButton"));
    deleteButton->setCursor(Qt::PointingHandCursor);
    deleteButton->setFixedHeight(34);
    bar->addWidget(deleteButton);

    root->addLayout(bar);

    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("patientTable"));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed
                            | QAbstractItemView::SelectedClicked);
    m_view->setAlternatingRowColors(true);
    m_view->setSortingEnabled(true);
    m_view->setWordWrap(false);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(36);
    m_view->setCornerButtonEnabled(false);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setSectionsMovable(false);
    m_view->horizontalHeader()->setSortIndicatorShown(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->setStyleSheet(QStringLiteral(
        "QTableView { alternate-background-color: #fafbfc; }"));
    root->addWidget(m_view, 1);

    m_emptyHint = new QLabel(QStringLiteral("没有符合条件的记录"), m_view->viewport());
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setStyleSheet(
        QStringLiteral("color: #9ca3af; font-size: 14px; background: transparent;"));
    m_emptyHint->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_emptyHint->hide();
    m_view->viewport()->installEventFilter(this);

    connect(searchButton, &QPushButton::clicked, this, &PatientPage::search);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientPage::search);
    connect(resetButton, &QPushButton::clicked, this, &PatientPage::clearSearch);
    connect(addButton, &QPushButton::clicked, this, &PatientPage::addPatient);
    connect(editButton, &QPushButton::clicked, this, &PatientPage::editPatient);
    connect(deleteButton, &QPushButton::clicked, this, &PatientPage::deletePatient);
    connect(m_view, &QTableView::doubleClicked, this, &PatientPage::editPatient);
}

void PatientPage::buildModel()
{
    m_model = new PatientTableModel(this, Database::instance().connection());
    m_model->setTable(QStringLiteral("Patient"));
    m_model->setEditStrategy(QSqlTableModel::OnFieldChange);
    m_model->setSort(ColId, Qt::AscendingOrder);

    const QStringList headers = {
        QStringLiteral("ID"),      QStringLiteral("身份证号"),
        QStringLiteral("姓名"),    QStringLiteral("性别"),
        QStringLiteral("出生日期"), QStringLiteral("身高(cm)"),
        QStringLiteral("体重(kg)"), QStringLiteral("手机号"),
        QStringLiteral("年龄"),    QStringLiteral("建档时间")};
    for (int i = 0; i < headers.size(); ++i)
        m_model->setHeaderData(i, Qt::Horizontal, headers.at(i));

    m_view->setModel(m_model);
    m_view->setItemDelegateForColumn(ColSex, new SexDelegate(this));
    m_view->setColumnWidth(ColId, 60);
    m_view->setColumnWidth(ColIdCard, 170);
    m_view->setColumnWidth(ColName, 90);
    m_view->setColumnWidth(ColSex, 74);
    m_view->setColumnWidth(ColDob, 110);
    m_view->setColumnWidth(ColHeight, 84);
    m_view->setColumnWidth(ColWeight, 84);
    m_view->setColumnWidth(ColPhone, 120);
    m_view->setColumnWidth(ColAge, 64);

    if (!m_model->select()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"),
                              QStringLiteral("读取患者列表失败：%1")
                                  .arg(m_model->lastError().text()));
        return;
    }
    updateSummary();
    placeEmptyHint();
}

void PatientPage::refresh()
{
    if (!m_model)
        return;
    if (!m_model->select()) {
        QMessageBox::warning(this, QStringLiteral("刷新失败"),
                             QStringLiteral("重新读取患者列表失败：%1")
                                 .arg(m_model->lastError().text()));
        return;
    }
    updateSummary();
    placeEmptyHint();
}

int PatientPage::currentPatientId() const
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    const int row = rows.isEmpty() ? m_view->currentIndex().row() : rows.first().row();
    if (row < 0)
        return -1;
    return m_model->data(m_model->index(row, ColId), Qt::EditRole).toInt();
}

QString PatientPage::currentPatientName() const
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    const int row = rows.isEmpty() ? m_view->currentIndex().row() : rows.first().row();
    if (row < 0)
        return QString();
    return m_model->data(m_model->index(row, ColName), Qt::EditRole).toString();
}

void PatientPage::search()
{
    const QString keyword = m_searchEdit->text().trimmed();

    if (keyword.isEmpty()) {
        clearSearch();
        return;
    }

    // 使用 QSqlTableModel 的过滤条件完成模糊查询，单引号转义防止拼接注入
    QString escaped = keyword;
    escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
    const QString pattern = QLatin1Char('%') + escaped + QLatin1Char('%');
    m_model->setFilter(
        QStringLiteral("NAME LIKE '%1' OR ID_CARD LIKE '%1' OR MOBILEPHONE LIKE '%1'")
            .arg(pattern));

    if (!m_model->select()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"),
                             QStringLiteral("查询出错：%1").arg(m_model->lastError().text()));
        return;
    }

    updateSummary();
    placeEmptyHint();

    const int count = m_model->rowCount();
    if (count == 0) {
        emit statusMessage(QStringLiteral("没有找到与“%1”匹配的患者记录").arg(keyword));
    } else {
        emit statusMessage(QStringLiteral("查询到 %1 条记录").arg(count));
    }
    Database::instance().logEvent(
        m_userId, QStringLiteral("查询患者：%1（%2 条）").arg(keyword).arg(count));
}

void PatientPage::clearSearch()
{
    m_searchEdit->clear();
    m_model->setFilter(QString());   // 清除过滤条件，显示全部记录
    if (!m_model->select()) {
        QMessageBox::warning(this, QStringLiteral("刷新失败"),
                             QStringLiteral("恢复患者列表失败：%1")
                                 .arg(m_model->lastError().text()));
        return;
    }
    updateSummary();
    placeEmptyHint();
    emit statusMessage(QStringLiteral("已显示全部患者记录"));
}

void PatientPage::addPatient()
{
    PatientDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QVariantMap values = dialog.values();
    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral(
        "INSERT INTO Patient(ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE)"
        " VALUES(?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(values.value(QStringLiteral("ID_CARD")));
    query.addBindValue(values.value(QStringLiteral("NAME")));
    query.addBindValue(values.value(QStringLiteral("SEX")));
    query.addBindValue(values.value(QStringLiteral("DOB")));
    query.addBindValue(values.value(QStringLiteral("HEIGHT")));
    query.addBindValue(values.value(QStringLiteral("WEIGHT")));
    query.addBindValue(values.value(QStringLiteral("MOBILEPHONE")));
    query.addBindValue(values.value(QStringLiteral("AGE")));

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"),
                              QStringLiteral("写入数据库失败：%1")
                                  .arg(query.lastError().text()));
        return;
    }

    const int newId = query.lastInsertId().toInt();
    Database::instance().logEvent(
        m_userId, QStringLiteral("新增患者：%1（ID=%2）")
                      .arg(values.value(QStringLiteral("NAME")).toString())
                      .arg(newId));

    m_searchEdit->clear();
    m_model->setFilter(QString());
    refresh();
    selectPatientById(newId);
    emit statusMessage(QStringLiteral("新增患者成功：%1（ID=%2）")
                           .arg(values.value(QStringLiteral("NAME")).toString())
                           .arg(newId));
}

void PatientPage::editPatient()
{
    const int id = currentPatientId();
    if (id < 0) {
        emit statusMessage(QStringLiteral("请先选择要修改的患者记录"));
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择一条患者记录。"));
        return;
    }

    const QString oldName = currentPatientName();
    PatientDialog dialog(this, id);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QVariantMap values = dialog.values();
    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral(
        "UPDATE Patient SET ID_CARD = ?, NAME = ?, SEX = ?, DOB = ?, HEIGHT = ?,"
        " WEIGHT = ?, MOBILEPHONE = ?, AGE = ? WHERE ID = ?"));
    query.addBindValue(values.value(QStringLiteral("ID_CARD")));
    query.addBindValue(values.value(QStringLiteral("NAME")));
    query.addBindValue(values.value(QStringLiteral("SEX")));
    query.addBindValue(values.value(QStringLiteral("DOB")));
    query.addBindValue(values.value(QStringLiteral("HEIGHT")));
    query.addBindValue(values.value(QStringLiteral("WEIGHT")));
    query.addBindValue(values.value(QStringLiteral("MOBILEPHONE")));
    query.addBindValue(values.value(QStringLiteral("AGE")));
    query.addBindValue(id);

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("修改失败"),
                              QStringLiteral("更新数据库失败：%1")
                                  .arg(query.lastError().text()));
        return;
    }
    if (query.numRowsAffected() == 0) {
        QMessageBox::warning(this, QStringLiteral("修改失败"),
                             QStringLiteral("记录不存在，可能已被其他操作删除。"));
        refresh();
        return;
    }

    Database::instance().logEvent(
        m_userId, QStringLiteral("修改患者：%1 -> %2（ID=%3）")
                      .arg(oldName, values.value(QStringLiteral("NAME")).toString())
                      .arg(id));

    refresh();
    selectPatientById(id);
    emit statusMessage(QStringLiteral("患者信息已更新（ID=%1）").arg(id));
}

void PatientPage::deletePatient()
{
    const int id = currentPatientId();
    if (id < 0) {
        emit statusMessage(QStringLiteral("请先选择要删除的患者记录"));
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选择一条患者记录。"));
        return;
    }
    const QString name = currentPatientName();

    QMessageBox confirm(this);
    confirm.setWindowTitle(QStringLiteral("删除确认"));
    confirm.setIcon(QMessageBox::Question);
    confirm.setText(QStringLiteral("确定要删除患者“%1”（ID=%2）吗？\n删除后无法恢复。")
                        .arg(name)
                        .arg(id));
    QPushButton *deleteButton = confirm.addButton(QStringLiteral("删除"),
                                                  QMessageBox::DestructiveRole);
    QPushButton *cancelButton = confirm.addButton(QStringLiteral("取消"),
                                                  QMessageBox::RejectRole);
    confirm.setDefaultButton(cancelButton);
    confirm.exec();
    if (confirm.clickedButton() != deleteButton)
        return;

    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              QStringLiteral("删除记录失败：%1")
                                  .arg(query.lastError().text()));
        return;
    }
    if (query.numRowsAffected() == 0) {
        QMessageBox::warning(this, QStringLiteral("删除失败"),
                             QStringLiteral("记录不存在，可能已被删除。"));
        refresh();
        return;
    }

    Database::instance().logEvent(
        m_userId, QStringLiteral("删除患者：%1（ID=%2）").arg(name).arg(id));
    refresh();
    emit statusMessage(QStringLiteral("已删除患者：%1").arg(name));
}

void PatientPage::updateSummary()
{
    const QVariantMap stats = Database::instance().patientStatistics();
    const bool filtered = !m_model->filter().isEmpty();
    if (filtered) {
        m_summaryLabel->setText(QStringLiteral("查询到 %1 条 / 全部 %2 条")
                                    .arg(m_model->rowCount())
                                    .arg(stats.value(QStringLiteral("total")).toInt()));
    } else {
        m_summaryLabel->setText(QStringLiteral("共 %1 条记录 · 男 %2 · 女 %3")
                                    .arg(stats.value(QStringLiteral("total")).toInt())
                                    .arg(stats.value(QStringLiteral("male")).toInt())
                                    .arg(stats.value(QStringLiteral("female")).toInt()));
    }
}

void PatientPage::placeEmptyHint()
{
    if (!m_emptyHint || !m_view)
        return;
    m_emptyHint->setGeometry(m_view->viewport()->rect());
    m_emptyHint->setVisible(m_model && m_model->rowCount() == 0);
}

void PatientPage::selectPatientById(int id)
{
    for (int row = 0; row < m_model->rowCount(); ++row) {
        const int value = m_model->data(m_model->index(row, ColId), Qt::EditRole).toInt();
        if (value == id) {
            const QModelIndex index = m_model->index(row, ColName);
            m_view->selectRow(row);
            m_view->setCurrentIndex(index);
            m_view->scrollTo(index, QAbstractItemView::PositionAtCenter);
            return;
        }
    }
}

bool PatientPage::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_view->viewport() && event->type() == QEvent::Resize)
        placeEmptyHint();
    return QWidget::eventFilter(watched, event);
}
