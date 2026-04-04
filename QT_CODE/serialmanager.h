#ifndef SERIALMANAGER_H
#define SERIALMANAGER_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTimer>

/* 串口管理器 —— 封装与STM32的通信 */
class SerialManager : public QObject
{
    Q_OBJECT
public:
    explicit SerialManager(QObject *parent = nullptr);
    ~SerialManager();

    /* 获取可用串口列表 */
    QStringList availablePorts();

    /* 连接/断开串口 */
    bool connectPort(const QString &portName, int baudRate = 115200);
    void disconnectPort();
    bool isConnected() const;

    /* 发送控制指令JSON */
    void sendControlCommand(const QString &cmd, int val);

signals:
    /* 收到完整一行JSON数据 */
    void dataReceived(const QByteArray &jsonData);
    /* 连接状态变化 */
    void connectionChanged(bool connected);

private slots:
    void onReadyRead();
    void onAutoReconnect();

private:
    QSerialPort *m_serial;
    QByteArray m_buffer;
    QTimer *m_reconnectTimer;
    QString m_lastPortName;
    int m_lastBaudRate;
};

#endif // SERIALMANAGER_H
