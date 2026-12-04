#include "sexdelegate.h"

#include <QApplication>
#include <QComboBox>
#include <QPainter>

SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void SexDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                        const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    const QString text = opt.text;
    opt.text.clear();

    const QWidget *widget = opt.widget;
    QStyle *style = widget ? widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, widget);

    const bool male = (text == QStringLiteral("男"));
    const QColor foreground = male ? QColor(0x1d, 0x4e, 0xd8) : QColor(0xbe, 0x18, 0x5d);
    const QColor background = male ? QColor(0xdb, 0xea, 0xfe) : QColor(0xfc, 0xe7, 0xf3);

    const int width = 40;
    QRect pill(opt.rect.center().x() - width / 2, opt.rect.center().y() - 10,
               width, 20);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(background);
    painter->drawRoundedRect(pill, 10, 10);
    painter->setPen(foreground);
    QFont font = opt.font;
    font.setPointSizeF(9.5);
    font.setBold(true);
    painter->setFont(font);
    painter->drawText(pill, Qt::AlignCenter, text);
    painter->restore();
}

QSize SexDelegate::sizeHint(const QStyleOptionViewItem &option,
                            const QModelIndex &index) const
{
    QSize size = QStyledItemDelegate::sizeHint(option, index);
    size.setWidth(qMax(size.width(), 60));
    return size;
}

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                   const QModelIndex &) const
{
    auto *combo = new QComboBox(parent);
    combo->addItem(QStringLiteral("男"), 1);
    combo->addItem(QStringLiteral("女"), 0);
    combo->setFrame(false);
    return combo;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;
    const int sex = index.data(Qt::EditRole).toInt();
    const int position = combo->findData(sex);
    combo->setCurrentIndex(position >= 0 ? position : 0);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    auto *combo = qobject_cast<QComboBox *>(editor);
    if (!combo)
        return;
    model->setData(index, combo->currentData().toInt(), Qt::EditRole);
}

void SexDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                       const QModelIndex &) const
{
    editor->setGeometry(option.rect);
}
