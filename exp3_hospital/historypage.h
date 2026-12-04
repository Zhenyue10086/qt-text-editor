#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>

class QLabel;
class QSqlQueryModel;
class QTableView;

/**
 * 操作记录页：通过 QSqlQueryModel 展示用户登录、增删改查等历史操作，
 * 演示只读视图模型与多表连接查询。
 */
class HistoryPage : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryPage(QWidget *parent = nullptr);

    void setCurrentUser(int userId) { m_userId = userId; }
    void refresh();

signals:
    void statusMessage(const QString &message);

private:
    void buildUi();

    QTableView *m_view = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QSqlQueryModel *m_model = nullptr;
    int m_userId = 0;
};

#endif // HISTORYPAGE_H
