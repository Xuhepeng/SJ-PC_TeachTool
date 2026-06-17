#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QtGlobal>

struct DeviceFrame
{
    quint8 serial = 0;
    QByteArray payload;
    QByteArray raw;
};

class FrameCodec
{
public:
    static QByteArray buildFrame(quint8 serial, const QByteArray &payload);
    static quint16 checksumForFrame(quint8 length, quint8 serial, const QByteArray &payload);
    static QString toHex(const QByteArray &data);

    void appendBytes(const QByteArray &bytes);
    QList<DeviceFrame> takeFrames();

private:
    QByteArray m_buffer;
};
