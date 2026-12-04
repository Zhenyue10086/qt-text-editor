#include "departmentpage.h"

#include "database.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

DepartmentPage::DepartmentPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("departmentPage"));
    buildUi();
}

void DepartmentPage::buildUi()
{
    setStyleSheet(QStringLiteral(
        "QWidget#departmentPage { background: #f3f4f6; }"
        "QPushButton { border: 1px solid #d1d5db; border-radius: 7px; padding: 7px 18px;"
        " background: #ffffff; color: #374151; font-size: 13px; }"
        "QPushButton:hover { background: #f9fafb; }"
        "QPushButton#departmentAdd { background: #2563eb; border-color: #2563eb;"
        " color: #ffffff; font-weight: 600; }"
        "QPushButton#departmentAdd:hover { background: #1d4ed8; }"
        "QPushButton#departmentDelete { color: #dc2626; border-color: #fecaca; }"
        "QPushButton#departmentDelete:hover { background: #fef2f2; }"
        "QLabel#departmentSummary { color: #6b7280; font-size: 12px; }"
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
    auto *info = new QLabel(QStringLiteral("科室是医生表的外键来源，被引用的科室不允许删除"), this);
    info->setObjectName(QStringLiteral("departmentSummary"));
    bar->addWidget(info);
    bar->addStretch(1);

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setObjectName(QStringLiteral("departmentSummary"));
    bar->addWidget(m_summaryLabel);
    bar->addSpacing(6);

    auto *addButton = new QPushButton(QStringLiteral("添加科室"), this);
    addButton->setObjectName(QStringLiteral("departmentAdd"));
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setFixedHeight(34);
    bar->addWidget(addButton);

    auto *deleteButton = new QPushButton(QStringLiteral("删除"), this);
    deleteButton->setObjectName(QStringLiteral("departmentDelete"));
    deleteButton->setCursor(Qt::PointingHandCursor);
    deleteButton->setFixedHeight(34);
    bar->addWidget(deleteButton);

    root->addLayout(bar);

    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("departmentTable"));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(38);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(m_view, 1);

    m_model = new QSqlTableModel(this, Database::instance().connection());
    m_model->setTable(QStringLiteral("Department"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("科室编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));
    m_view->setModel(m_model);
    m_view->setColumnWidth(0, 120);

    connect(addButton, &QPushButton::clicked, this, &DepartmentPage::addDepartment);
    connect(deleteButton, &QPushButton::clicked, this, &DepartmentPage::deleteDepartment);

    refresh();
}

void DepartmentPage::refresh()
{
    if (!m_model)
        return;
    if (!m_model->select()) {
        QMessageBox::warning(this, QStringLiteral("刷新失败"),
                             QStringLiteral("读取科室列表失败：%1")
                                 .arg(m_model->lastError().text()));
        return;
    }
    m_summaryLabel->setText(QStringLiteral("共 %1 个科室").arg(m_model->rowCount()));
}

void DepartmentPage::addDepartment()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, QStringLiteral("添加科室"),
                                               QStringLiteral("科室名称："), QLineEdit::Normal,
                                               QString(), &ok)
                             .trimmed();
    if (!ok || name.isEmpty())
        return;

    QSqlQuery exists(Database::instance().connection());
    exists.prepare(QStringLiteral("SELECT COUNT(*) FROM Department WHERE NAME = ?"));
    exists.addBindValue(name);
    if (exists.exec() && exists.next() && exists.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("科室重复"),
                             QStringLiteral("科室“%1”已经存在。").arg(name));
        return;
    }

    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral("INSERT INTO Department(NAME) VALUES(?)"));
    query.addBindValue(name);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"),
                              QStringLiteral("新增科室失败：%1")
                                  .arg(query.lastError().text()));
        return;
    }

    Database::instance().logEvent(m_userId, QStringLiteral("新增科室：%1").arg(name));
    refresh();
    emit statusMessage(QStringLiteral("已添加科室：%1").arg(name));
}

void DepartmentPage::deleteDepartment()
{
    const QModelIndexList rows = m_view->selectionModel()->selectedRows();
    const int row = rows.isEmpty() ? m_view->currentIndex().row() : rows.first().row();
    if (row < 0) {
        emit statusMessage(QStringLiteral("请先选择要删除的科室"));
        return;
    }
    const int id = m_model->data(m_model->index(row, 0)).toInt();
    const QString name = m_model->data(m_model->index(row, 1)).toString();

    if (QMessageBox::question(this, QStringLiteral("删除确认"),
                              QStringLiteral("确定删除科室“%1”吗？").arg(name),
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }

    QSqlQuery query(Database::instance().connection());
    query.prepare(QStringLiteral("DELETE FROM Department WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        // 外键约束：仍有医生属于该科室
        QMessageBox::warning(
            this, QStringLiteral("无法删除"),
            QStringLiteral("科室“%1”下仍有医生，请先在【医生管理】中调整或删除这些医生。\n\n"
                           "（数据库外键约束拒绝了本次删除）")
                .arg(name));
        return;
    }

    Database::instance().logEvent(m_userId, QStringLiteral("删除科室：%1").arg(name));
    refresh();
    emit statusMessage(QStringLiteral("已删除科室：%1").arg(name));
}
