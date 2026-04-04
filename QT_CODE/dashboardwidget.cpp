#include "dashboardwidget.h"
#include <QVBoxLayout>
#include <QGroupBox>
#include <QDateTime>

DashboardWidget::DashboardWidget(QWidget *parent) : QWidget(parent)
{
    QGridLayout *grid = new QGridLayout(this);
    grid->setSpacing(10);

    /* 创建各传感器数据卡片 */
    m_tempLabel   = createValueLabel();
    m_humiLabel   = createValueLabel();
    m_smokeLabel  = createValueLabel();
    m_vrmsLabel   = createValueLabel();
    m_irmsLabel   = createValueLabel();
    m_powerLabel  = createValueLabel();
    m_pfLabel     = createValueLabel();
    m_freqLabel   = createValueLabel();
    m_kwhLabel    = createValueLabel();
    m_fanLabel    = createValueLabel();
    m_buzzerLabel = createValueLabel();
    m_timeLabel   = createValueLabel();

    grid->addWidget(createCard("温度 (°C)",     m_tempLabel,   "#FF6B6B"), 0, 0);
    grid->addWidget(createCard("湿度 (%RH)",    m_humiLabel,   "#4ECDC4"), 0, 1);
    grid->addWidget(createCard("烟雾浓度 (%)",  m_smokeLabel,  "#FFE66D"), 0, 2);
    grid->addWidget(createCard("电压 (V)",      m_vrmsLabel,   "#A8E6CF"), 1, 0);
    grid->addWidget(createCard("电流 (A)",      m_irmsLabel,   "#FFD93D"), 1, 1);
    grid->addWidget(createCard("功率 (W)",      m_powerLabel,  "#6BCB77"), 1, 2);
    grid->addWidget(createCard("功率因数",      m_pfLabel,     "#C4B5FD"), 2, 0);
    grid->addWidget(createCard("频率 (Hz)",     m_freqLabel,   "#93C5FD"), 2, 1);
    grid->addWidget(createCard("累计电能 (kWh)",m_kwhLabel,    "#FCA5A5"), 2, 2);
    grid->addWidget(createCard("风扇状态",      m_fanLabel,    "#A7F3D0"), 3, 0);
    grid->addWidget(createCard("蜂鸣器状态",    m_buzzerLabel, "#FDE68A"), 3, 1);
    grid->addWidget(createCard("更新时间",      m_timeLabel,   "#E5E7EB"), 3, 2);

    /* 初始显示 */
    updateData(SensorData());
}

QLabel* DashboardWidget::createValueLabel()
{
    QLabel *label = new QLabel("--");
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet("font-size: 24px; font-weight: bold;");
    return label;
}

QWidget* DashboardWidget::createCard(const QString &title, QLabel *valueLabel, const QString &color)
{
    QGroupBox *card = new QGroupBox(title);
    card->setStyleSheet(QString("QGroupBox { background-color: %1; border-radius: 8px; "
                                "padding: 10px; font-size: 14px; font-weight: bold; }").arg(color));
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->addWidget(valueLabel);
    return card;
}

void DashboardWidget::updateData(const SensorData &data)
{
    m_tempLabel->setText(QString::number(data.temp, 'f', 1));
    m_humiLabel->setText(QString::number(data.humi, 'f', 1));
    m_smokeLabel->setText(QString::number(data.smoke, 'f', 3));
    m_vrmsLabel->setText(QString::number(data.vrms, 'f', 2));
    m_irmsLabel->setText(QString::number(data.irms, 'f', 3));
    m_powerLabel->setText(QString::number(data.power, 'f', 2));
    m_pfLabel->setText(QString::number(data.pf, 'f', 4));
    m_freqLabel->setText(QString::number(data.freq, 'f', 2));
    m_kwhLabel->setText(QString::number(data.kwh, 'f', 4));
    m_fanLabel->setText(data.fan ? "开启" : "关闭");
    m_buzzerLabel->setText(data.buzzer ? "响铃" : "静音");
    m_timeLabel->setText(QDateTime::currentDateTime().toString("hh:mm:ss"));
}
