#ifndef SCHEDULEWIDGET_H
#define SCHEDULEWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>

/* 课表管理面板 —— 导入CSV课表并显示 */
class ScheduleWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ScheduleWidget(QWidget *parent = nullptr);

private slots:
    void onImportCSV();

private:
    QTableWidget *m_table;
    QPushButton *m_importBtn;
    QLabel *m_statusLabel;

    void loadCSV(const QString &filePath);
};

#endif // SCHEDULEWIDGET_H
