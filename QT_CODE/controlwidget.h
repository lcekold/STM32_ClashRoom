#ifndef CONTROLWIDGET_H
#define CONTROLWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include "serialmanager.h"

/* 设备控制面板 —— 风扇/蜂鸣器开关控制 */
class ControlWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ControlWidget(SerialManager *serial, QWidget *parent = nullptr);

public slots:
    void updateDeviceState(int fanState, int buzzerState);

private slots:
    void onFanToggle();
    void onBuzzerToggle();

private:
    SerialManager *m_serial;
    QPushButton *m_fanBtn;
    QPushButton *m_buzzerBtn;
    QLabel *m_fanStatus;
    QLabel *m_buzzerStatus;
    bool m_fanOn;
    bool m_buzzerOn;
};

#endif // CONTROLWIDGET_H
