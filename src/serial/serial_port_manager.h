#pragma once

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>

class SerialPortManager : public QObject
{
    Q_OBJECT

public:
    explicit SerialPortManager(QObject *parent = nullptr);

    bool open(const QString &portName, qint32 baudRate);
    void close();
    bool isOpen() const;
    QString portName() const;
    QString errorString() const;
    QList<QSerialPortInfo> availablePorts() const;
    bool writeFrame(const QByteArray &frame);

signals:
    void bytesReceived(const QByteArray &bytes);
    void connectionChanged(bool connected);
    void errorOccurred(const QString &message);
    void bytesWritten(const QByteArray &bytes);

private slots:
    void onReadyRead();
    void onErrorOccurred(QSerialPort::SerialPortError error);

private:
    QSerialPort m_serialPort;
};
