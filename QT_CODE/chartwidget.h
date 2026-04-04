#ifndef CHARTWIDGET_H
#define CHARTWIDGET_H

#include <QWidget>
#include <QtCharts>
#include <QDateEdit>
#include <QComboBox>
#include <QPushButton>
#include "datamodel.h"

/* 能耗图表面板 —— 日/月能耗折线图 */
class ChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ChartWidget(DataModel *model, QWidget *parent = nullptr);

private slots:
    void onQueryDaily();
    void onQueryMonthly();

private:
    DataModel *m_model;
    QChartView *m_chartView;
    QChart *m_chart;
    QDateEdit *m_dateEdit;
    QComboBox *m_modeCombo;

    void showDailyChart(const QDate &date);
    void showMonthlyChart(int year, int month);
};

#endif // CHARTWIDGET_H
