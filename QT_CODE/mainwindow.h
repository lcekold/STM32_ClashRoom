#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTabWidget>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include "serialmanager.h"
#include "datamodel.h"
#include "dashboardwidget.h"
#include "controlwidget.h"
#include "chartwidget.h"
#include "schedulewidget.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onConnectSerial();
    void onSerialData(const QByteArray &jsonData);
    void onConnectionChanged(bool connected);

private:
    /* 核心组件 */
    SerialManager *m_serial;
    DataModel *m_dataModel;

    /* UI */
    QTabWidget *m_tabWidget;
    DashboardWidget *m_dashboard;
    ControlWidget *m_control;
    ChartWidget *m_chart;
    ScheduleWidget *m_schedule;

    /* 连接工具栏 */
    QComboBox *m_portCombo;
    QPushButton *m_connectBtn;
    QLabel *m_statusLabel;

    void setupUI();
    void setupToolbar();
    void parseJsonData(const QByteArray &json);
};

#endif // MAINWINDOW_H
