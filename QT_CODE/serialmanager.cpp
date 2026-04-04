#include "serialmanager.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

SerialManager::SerialManager(QObject *parent) : QObject(parent)
{
    m_serial = new QSerialPort(this);
    m_reconnectTimer = new QTimer(this);
    m_reconnectTimer->setInterval(3000);
    m_lastBaudRate = 115200;

    connect(m_serial, &QSerialPort::readyRead, this, &SerialManager::onReadyRead);
    connect(m_reconnectTimer, &QTimer::timeout, this, &SerialManager::onAutoReconnect);
}

SerialManager::~SerialManager()
{
    disconnectPort();
}

QStringList SerialManager::availablePorts()
{
    QStringList ports;
    for(const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        ports << info.portName() + " - " + info.description();
    }
    return ports;
}

bool SerialManager::connectPort(const QString &portName, int baudRate)
{
    if(m_serial->isOpen())
        m_serial->close();

    m_serial->setPortName(portName);
    m_serial->setBaudRate(baudRate);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setParity(QSerialPort::NoParity);

    m_lastPortName = portName;
    m_lastBaudRate = baudRate;

    if(m_serial->open(QIODevice::ReadWrite)) {
        m_reconnectTimer->stop();
        emit connectionChanged(true);
        qDebug() << "串口连接成功:" << portName;
        return true;
    }

    qWarning() << "串口连接失败:" << m_serial->errorString();
    m_reconnectTimer->start();
    return false;
}

void SerialManager::disconnectPort()
{
    m_reconnectTimer->stop();
    if(m_serial->isOpen()) {
        m_serial->close();
        emit connectionChanged(false);
    }
}

bool SerialManager::isConnected() const
{
    return m_serial->isOpen();
}

void SerialManager::sendControlCommand(const QString &cmd, int val)
{
    if(!m_serial->isOpen()) return;

    QJsonObject obj;
    obj["cmd"] = cmd;
    obj["val"] = val;
    QJsonDocument doc(obj);
    QByteArray data = doc.toJson(QJsonDocument::Compact) + "\n";
    m_serial->write(data);
}

void SerialManager::onReadyRead()
{
    m_buffer.append(m_serial->readAll());

    /* 按行分割，每收到完整一行JSON就发出信号 */
    while(m_buffer.contains('\n')) {
        int idx = m_buffer.indexOf('\n');
        QByteArray line = m_buffer.left(idx).trimmed();
        m_buffer.remove(0, idx + 1);

        if(!line.isEmpty()) {
            emit dataReceived(line);
        }
    }
}

void SerialManager::onAutoReconnect()
{
    if(!m_serial->isOpen() && !m_lastPortName.isEmpty()) {
        connectPort(m_lastPortName, m_lastBaudRate);
    }
}
