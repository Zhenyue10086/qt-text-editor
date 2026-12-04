#include "historypage.h"

#include "database.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("historyPage"));
    buildUi();
}

void HistoryPage::buildUi()
{
    setStyleSheet(QStringLiteral(
        "QWidget#historyPage { background: #f3f4f6; }"
        "QLabel#historySummary { color: #6b7280; font-size: 12px; }"
        "QPushButton { border: 1px solid #d1d5db; border-radius: 7px; padding: 7px 18px;"
        " background: #ffffff; color: #374151; font-size: 13px; }"
        "QPushButton:hover { background: #f9fafb; }"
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
    auto *info = new QLabel(QStringLiteral("记录最近 200 条登录与数据变更操作"), this);
    info->setObjectName(QStringLiteral("historySummary"));
    bar->addWidget(info);
    bar->addStretch(1);

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setObjectName(QStringLiteral("historySummary"));
    bar->addWidget(m_summaryLabel);
    bar->addSpacing(6);

    auto *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    refreshButton->setObjectName(QStringLiteral("historyRefresh"));
    refreshButton->setCursor(Qt::PointingHandCursor);
    refreshButton->setFixedHeight(34);
    bar->addWidget(refreshButton);

    root->addLayout(bar);

    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("historyTable"));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(34);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(m_view, 1);

    m_model = new QSqlQueryModel(this);
    m_view->setModel(m_model);
    m_view->horizontalHeader()->setStretchLastSection(false);

    connect(refreshButton, &QPushButton::clicked, this, &HistoryPage::refresh);

    refresh();
}

void HistoryPage::refresh()
{
    if (!m_model)
        return;

    // 多表连接查询：把 History.USER_ID 关联到 User.FULLNAME
    m_model->setQuery(
        QStringLiteral("SELECT h.ID AS \"编号\", IFNULL(u.FULLNAME, '-') AS \"操作人\","
                       " h.EVENT AS \"操作内容\", h.TIMESTAMP AS \"时间\""
                       " FROM History h LEFT JOIN \"User\" u ON u.ID = h.USER_ID"
                       " ORDER BY h.ID DESC LIMIT 200"),
        Database::instance().connection());

    if (m_model->lastError().isValid()) {
        m_summaryLabel->setText(QStringLiteral("加载失败：%1")
                                    .arg(m_model->lastError().text()));
        return;
    }

    m_summaryLabel->setText(QStringLiteral("共 %1 条记录").arg(m_model->rowCount()));

    // 列宽在查询结果列数确定后再设置，避免首次查询前设置无效
    m_view->setColumnWidth(0, 70);
    m_view->setColumnWidth(1, 120);
    m_view->setColumnWidth(3, 170);
    m_view->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
}
