#include "mainwindow.h"
#include <QToolBar>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    /* 初始化核心组件 */
    m_serial = new SerialManager(this);
    m_dataModel = new DataModel(this);

    setupUI();
    setupToolbar();

    /* 信号连接 */
    connect(m_serial, &SerialManager::dataReceived, this, &MainWindow::onSerialData);
    connect(m_serial, &SerialManager::connectionChanged, this, &MainWindow::onConnectionChanged);
    connect(m_dataModel, &DataModel::dataUpdated, m_dashboard, &DashboardWidget::updateData);

    setWindowTitle("智慧教室管理系统 - QT客户端");
    resize(1000, 700);
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    m_tabWidget = new QTabWidget(this);

    m_dashboard = new DashboardWidget();
    m_control   = new ControlWidget(m_serial);
    m_chart     = new ChartWidget(m_dataModel);
    m_schedule  = new ScheduleWidget();

    m_tabWidget->addTab(m_dashboard, "实时数据");
    m_tabWidget->addTab(m_control,   "设备控制");
    m_tabWidget->addTab(m_chart,     "能耗分析");
    m_tabWidget->addTab(m_schedule,  "课表管理");

    setCentralWidget(m_tabWidget);

    /* 状态栏 */
    m_statusLabel = new QLabel("未连接");
    statusBar()->addPermanentWidget(m_statusLabel);
}

void MainWindow::setupToolbar()
{
    QToolBar *toolbar = addToolBar("连接");
    toolbar->setMovable(false);

    toolbar->addWidget(new QLabel(" 串口: "));

    m_portCombo = new QComboBox();
    m_portCombo->setMinimumWidth(200);
    /* 填充可用串口 */
    QStringList ports = m_serial->availablePorts();
    for(const QString &port : ports) {
        m_portCombo->addItem(port);
    }
    toolbar->addWidget(m_portCombo);

    /* 刷新串口列表按钮 */
    QPushButton *refreshBtn = new QPushButton("刷新");
    connect(refreshBtn, &QPushButton::clicked, [this]() {
        m_portCombo->clear();
        QStringList ports = m_serial->availablePorts();
        for(const QString &port : ports) {
            m_portCombo->addItem(port);
        }
    });
    toolbar->addWidget(refreshBtn);

    m_connectBtn = new QPushButton("连接");
    m_connectBtn->setStyleSheet("QPushButton { padding: 5px 15px; background-color: #4CAF50; color: white; border-radius: 4px; }");
    toolbar->addWidget(m_connectBtn);

    connect(m_connectBtn, &QPushButton::clicked, this, &MainWindow::onConnectSerial);
}

void MainWindow::onConnectSerial()
{
    if(m_serial->isConnected()) {
        m_serial->disconnectPort();
        return;
    }

    QString portText = m_portCombo->currentText();
    QString portName = portText.split(" - ").first().trimmed();
    m_serial->connectPort(portName, 115200);
}

void MainWindow::onConnectionChanged(bool connected)
{
    if(connected) {
        m_connectBtn->setText("断开");
        m_connectBtn->setStyleSheet("QPushButton { padding: 5px 15px; background-color: #f44336; color: white; border-radius: 4px; }");
        m_statusLabel->setText("已连接: " + m_portCombo->currentText());
    } else {
        m_connectBtn->setText("连接");
        m_connectBtn->setStyleSheet("QPushButton { padding: 5px 15px; background-color: #4CAF50; color: white; border-radius: 4px; }");
        m_statusLabel->setText("未连接");
    }
}

void MainWindow::onSerialData(const QByteArray &jsonData)
{
    parseJsonData(jsonData);
}

void MainWindow::parseJsonData(const QByteArray &json)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(json, &error);
    if(error.error != QJsonParseError::NoError) {
        qWarning() << "JSON解析错误:" << error.errorString();
        return;
    }

    QJsonObject obj = doc.object();
    SensorData data;
    data.temp   = obj["temp"].toDouble();
    data.humi   = obj["humi"].toDouble();
    data.smoke  = obj["smoke"].toDouble();
    data.vrms   = obj["vrms"].toDouble();
    data.irms   = obj["irms"].toDouble();
    data.power  = obj["power"].toDouble();
    data.pf     = obj["pf"].toDouble();
    data.freq   = obj["freq"].toDouble();
    data.kwh    = obj["kwh"].toDouble();
    data.fan    = obj["fan"].toInt();
    data.buzzer = obj["buzzer"].toInt();

    /* 更新数据模型（会自动存入数据库并通知界面刷新） */
    m_dataModel->setCurrentData(data);

    /* 同步设备状态到控制面板 */
    m_control->updateDeviceState(data.fan, data.buzzer);
}
