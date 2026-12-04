#include "homepage.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("homePage"));
    setStyleSheet(QStringLiteral(
        "QWidget#homePage { background: #f3f4f6; }"
        "QLabel#homeTitle { font-size: 26px; font-weight: 700; color: #111827; }"
        "QLabel#homeSubtitle { font-size: 13px; color: #6b7280; }"
        "QToolButton { background: #ffffff; border: 1px solid #e5e7eb;"
        " border-radius: 12px; padding: 18px 12px; color: #1f2937;"
        " font-size: 15px; font-weight: 600; }"
        "QToolButton:hover { border: 1px solid #2563eb; background: #f8fbff; }"
        "QToolButton:pressed { background: #eff6ff; }"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(48, 30, 48, 30);
    layout->setSpacing(10);
    layout->addStretch(1);

    auto *title = new QLabel(QStringLiteral("欢迎使用诊疗测试系统"), this);
    title->setObjectName(QStringLiteral("homeTitle"));
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *subtitle = new QLabel(
        QStringLiteral("今天是 %1，请选择要管理的业务模块")
            .arg(QDate::currentDate().toString(QStringLiteral("yyyy 年 M 月 d 日"))),
        this);
    subtitle->setObjectName(QStringLiteral("homeSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(subtitle);
    layout->addSpacing(26);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(22);
    cards->addStretch(1);

    QToolButton *patient = createEntry(QStringLiteral("患者管理"),
                                       QStringLiteral("患者信息增删改查"),
                                       QStringLiteral("homePatient"),
                                       style()->standardIcon(QStyle::SP_FileDialogListView));
    QToolButton *doctor = createEntry(QStringLiteral("医生管理"),
                                      QStringLiteral("医生与科室关联"),
                                      QStringLiteral("homeDoctor"),
                                      style()->standardIcon(QStyle::SP_FileDialogInfoView));
    QToolButton *department = createEntry(QStringLiteral("科室管理"),
                                          QStringLiteral("科室信息维护"),
                                          QStringLiteral("homeDepartment"),
                                          style()->standardIcon(QStyle::SP_DirIcon));
    QToolButton *history = createEntry(QStringLiteral("操作记录"),
                                       QStringLiteral("登录与数据变更日志"),
                                       QStringLiteral("homeHistory"),
                                       style()->standardIcon(QStyle::SP_FileDialogContentsView));

    cards->addWidget(patient);
    cards->addWidget(doctor);
    cards->addWidget(department);
    cards->addWidget(history);
    cards->addStretch(1);

    layout->addLayout(cards);
    layout->addStretch(1);

    auto *footer = new QLabel(
        QStringLiteral("开发者：陈文灏    学号：2024414290304    数据存储：SQLite"),
        this);
    footer->setObjectName(QStringLiteral("homeSubtitle"));
    footer->setAlignment(Qt::AlignCenter);
    layout->addWidget(footer);

    connect(patient, &QToolButton::clicked, this, &HomePage::patientRequested);
    connect(doctor, &QToolButton::clicked, this, &HomePage::doctorRequested);
    connect(department, &QToolButton::clicked, this, &HomePage::departmentRequested);
    connect(history, &QToolButton::clicked, this, &HomePage::historyRequested);
}

QToolButton *HomePage::createEntry(const QString &text, const QString &subtitle,
                                   const QString &objectName, const QIcon &icon)
{
    auto *button = new QToolButton(this);
    button->setObjectName(objectName);
    button->setText(text + QLatin1Char('\n') + subtitle);
    button->setIcon(icon);
    button->setIconSize(QSize(30, 30));
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setCursor(Qt::PointingHandCursor);
    button->setFixedSize(190, 140);
    return button;
}
