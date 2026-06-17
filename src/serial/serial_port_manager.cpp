#include "serial/serial_port_manager.h"

SerialPortManager::SerialPortManager(QObject *parent)
    : QObject(parent)
{
    connect(&m_serialPort, &QSerialPort::readyRead, this, &SerialPortManager::onReadyRead);
    connect(&m_serialPort, &QSerialPort::errorOccurred, this, &SerialPortManager::onErrorOccurred);
}

bool SerialPortManager::open(const QString &portName, qint32 baudRate)
{
    if (m_serialPort.isOpen()) {
        m_serialPort.close();
    }

    // 原示教器与设备之间使用标准 RS232 8N1，这里保持一致。
    m_serialPort.setPortName(portName);
    m_serialPort.setBaudRate(baudRate);
    m_serialPort.setDataBits(QSerialPort::Data8);
    m_serialPort.setParity(QSerialPort::NoParity);
    m_serialPort.setStopBits(QSerialPort::OneStop);
    m_serialPort.setFlowControl(QSerialPort::NoFlowControl);

    const bool ok = m_serialPort.open(QIODevice::ReadWrite);
    emit connectionChanged(ok);

    if (!ok) {
        emit errorOccurred(m_serialPort.errorString());
    }

    return ok;
}

void SerialPortManager::close()
{
    if (!m_serialPort.isOpen()) {
        return;
    }

    m_serialPort.close();
    emit connectionChanged(false);
}

bool SerialPortManager::isOpen() const
{
    return m_serialPort.isOpen();
}

QString SerialPortManager::portName() const
{
    return m_serialPort.portName();
}

QString SerialPortManager::errorString() const
{
    return m_serialPort.errorString();
}

QList<QSerialPortInfo> SerialPortManager::availablePorts() const
{
    return QSerialPortInfo::availablePorts();
}

bool SerialPortManager::writeFrame(const QByteArray &frame)
{
    if (!m_serialPort.isOpen()) {
        emit errorOccurred(QStringLiteral("串口未连接"));
        return false;
    }

    const qint64 written = m_serialPort.write(frame);
    if (written != frame.size()) {
        emit errorOccurred(QStringLiteral("串口写入不完整"));
        return false;
    }

    emit bytesWritten(frame);
    return true;
}

void SerialPortManager::onReadyRead()
{
    // QSerialPort 读到的可能只是一个完整协议帧的一部分，
    // 真正的组帧和校验放在上层 FrameCodec 中处理。
    const QByteArray bytes = m_serialPort.readAll();
    if (!bytes.isEmpty()) {
        emit bytesReceived(bytes);
    }
}

void SerialPortManager::onErrorOccurred(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) {
        return;
    }

    emit errorOccurred(m_serialPort.errorString());
}
