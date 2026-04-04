#include "controlwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>

ControlWidget::ControlWidget(SerialManager *serial, QWidget *parent)
    : QWidget(parent), m_serial(serial), m_fanOn(false), m_buzzerOn(false)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    /* 风扇控制 */
    QGroupBox *fanGroup = new QGroupBox("风扇控制");
    QHBoxLayout *fanLayout = new QHBoxLayout(fanGroup);
    m_fanBtn = new QPushButton("打开风扇");
    m_fanBtn->setMinimumSize(120, 50);
    m_fanBtn->setStyleSheet("QPushButton { font-size: 16px; padding: 10px; background-color: #4CAF50; color: white; border-radius: 8px; }"
                            "QPushButton:hover { background-color: #45a049; }");
    m_fanStatus = new QLabel("状态: 关闭");
    m_fanStatus->setStyleSheet("font-size: 16px; color: #666;");
    fanLayout->addWidget(m_fanBtn);
    fanLayout->addWidget(m_fanStatus);
    fanLayout->addStretch();

    /* 蜂鸣器控制 */
    QGroupBox *buzzerGroup = new QGroupBox("蜂鸣器控制");
    QHBoxLayout *buzzerLayout = new QHBoxLayout(buzzerGroup);
    m_buzzerBtn = new QPushButton("打开蜂鸣器");
    m_buzzerBtn->setMinimumSize(120, 50);
    m_buzzerBtn->setStyleSheet("QPushButton { font-size: 16px; padding: 10px; background-color: #2196F3; color: white; border-radius: 8px; }"
                               "QPushButton:hover { background-color: #1976D2; }");
    m_buzzerStatus = new QLabel("状态: 关闭");
    m_buzzerStatus->setStyleSheet("font-size: 16px; color: #666;");
    buzzerLayout->addWidget(m_buzzerBtn);
    buzzerLayout->addWidget(m_buzzerStatus);
    buzzerLayout->addStretch();

    mainLayout->addWidget(fanGroup);
    mainLayout->addWidget(buzzerGroup);
    mainLayout->addStretch();

    connect(m_fanBtn, &QPushButton::clicked, this, &ControlWidget::onFanToggle);
    connect(m_buzzerBtn, &QPushButton::clicked, this, &ControlWidget::onBuzzerToggle);
}

void ControlWidget::onFanToggle()
{
    m_fanOn = !m_fanOn;
    m_serial->sendControlCommand("fan", m_fanOn ? 1 : 0);
    m_fanBtn->setText(m_fanOn ? "关闭风扇" : "打开风扇");
    m_fanStatus->setText(m_fanOn ? "状态: 开启" : "状态: 关闭");
}

void ControlWidget::onBuzzerToggle()
{
    m_buzzerOn = !m_buzzerOn;
    m_serial->sendControlCommand("buzzer", m_buzzerOn ? 1 : 0);
    m_buzzerBtn->setText(m_buzzerOn ? "关闭蜂鸣器" : "打开蜂鸣器");
    m_buzzerStatus->setText(m_buzzerOn ? "状态: 响铃" : "状态: 关闭");
}

void ControlWidget::updateDeviceState(int fanState, int buzzerState)
{
    m_fanOn = (fanState != 0);
    m_buzzerOn = (buzzerState != 0);
    m_fanBtn->setText(m_fanOn ? "关闭风扇" : "打开风扇");
    m_fanStatus->setText(m_fanOn ? "状态: 开启" : "状态: 关闭");
    m_buzzerBtn->setText(m_buzzerOn ? "关闭蜂鸣器" : "打开蜂鸣器");
    m_buzzerStatus->setText(m_buzzerOn ? "状态: 响铃" : "状态: 关闭");
}
