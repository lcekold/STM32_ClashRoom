#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QGridLayout>
#include "datamodel.h"

/* 仪表盘面板 —— 实时显示传感器数据 */
class DashboardWidget : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardWidget(QWidget *parent = nullptr);

public slots:
    void updateData(const SensorData &data);

private:
    QLabel *m_tempLabel;
    QLabel *m_humiLabel;
    QLabel *m_smokeLabel;
    QLabel *m_vrmsLabel;
    QLabel *m_irmsLabel;
    QLabel *m_powerLabel;
    QLabel *m_pfLabel;
    QLabel *m_freqLabel;
    QLabel *m_kwhLabel;
    QLabel *m_fanLabel;
    QLabel *m_buzzerLabel;
    QLabel *m_timeLabel;

    QLabel* createValueLabel();
    QWidget* createCard(const QString &title, QLabel *valueLabel, const QString &color);
};

#endif // DASHBOARDWIDGET_H
