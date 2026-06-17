#include "protocol/frame_codec.h"

#include <QStringList>

namespace
{
constexpr char kFrameHead = static_cast<char>(0x7E);
constexpr char kFrameTail = static_cast<char>(0x25);
}

QByteArray FrameCodec::buildFrame(quint8 serial, const QByteArray &payload)
{
    // 普通示教器协议帧格式：
    // 0x7E | 长度 | 命令号 | 负载... | 校验和(2字节) | 0x25
    const quint8 length = static_cast<quint8>(payload.size() + 6);
    QByteArray frame;
    frame.reserve(length);

    frame.append(kFrameHead);
    frame.append(static_cast<char>(length));
    frame.append(static_cast<char>(serial));
    frame.append(payload);

    const quint16 sum = checksumForFrame(length, serial, payload);
    frame.append(static_cast<char>((sum >> 8) & 0xFF));
    frame.append(static_cast<char>(sum & 0xFF));
    frame.append(kFrameTail);

    return frame;
}

quint16 FrameCodec::checksumForFrame(quint8 length, quint8 serial, const QByteArray &payload)
{
    // 校验规则：长度 + 命令号 + 负载各字节求和，取低 16 位。
    quint32 sum = 0;
    sum += length;
    sum += serial;

    for (const char byte : payload) {
        sum += static_cast<quint8>(byte);
    }

    return static_cast<quint16>(sum & 0xFFFF);
}

QString FrameCodec::toHex(const QByteArray &data)
{
    QStringList parts;
    parts.reserve(data.size());
    for (const char byte : data) {
        parts << QStringLiteral("%1").arg(static_cast<quint8>(byte), 2, 16, QLatin1Char('0')).toUpper();
    }
    return parts.join(' ');
}

void FrameCodec::appendBytes(const QByteArray &bytes)
{
    m_buffer.append(bytes);
}

QList<DeviceFrame> FrameCodec::takeFrames()
{
    QList<DeviceFrame> frames;

    while (!m_buffer.isEmpty()) {
        // 先找到下一帧帧头，前面的杂散字节直接丢弃。
        // 这样即使串口出现半包、错位或噪声，也能逐步恢复同步。
        const int headIndex = m_buffer.indexOf(kFrameHead);
        if (headIndex < 0) {
            m_buffer.clear();
            break;
        }

        if (headIndex > 0) {
            m_buffer.remove(0, headIndex);
        }

        if (m_buffer.size() < 2) {
            break;
        }

        const quint8 length = static_cast<quint8>(m_buffer.at(1));
        if (length < 6) {
            m_buffer.remove(0, 1);
            continue;
        }

        if (m_buffer.size() < length) {
            break;
        }

        const QByteArray candidate = m_buffer.left(length);
        if (candidate.back() != kFrameTail) {
            // 帧尾不对通常说明当前缓冲已经错位，向前滑动 1 字节继续找下一帧。
            m_buffer.remove(0, 1);
            continue;
        }

        const quint8 serial = static_cast<quint8>(candidate.at(2));
        const QByteArray payload = candidate.mid(3, length - 6);
        const quint16 expected = checksumForFrame(length, serial, payload);
        const quint16 actual =
            (static_cast<quint8>(candidate.at(length - 3)) << 8) |
            static_cast<quint8>(candidate.at(length - 2));

        if (expected != actual) {
            // 校验失败也按错位处理，前移 1 字节后继续尝试恢复。
            m_buffer.remove(0, 1);
            continue;
        }

        DeviceFrame frame;
        frame.serial = serial;
        frame.payload = payload;
        frame.raw = candidate;
        frames.append(frame);

        m_buffer.remove(0, length);
    }

    return frames;
}
