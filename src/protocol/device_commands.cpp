#include "protocol/device_commands.h"

#include "protocol/frame_codec.h"

namespace
{
// 扫转示教相关命令会根据 teachTurnMode 选择不同的串口命令号：
// mode=1 走一组命令，mode=0/2 共用另一组命令。
QByteArray teachTurnCommand(quint8 serialMode1, quint8 serialMode0Or2, quint8 teachTurnMode)
{
    const quint8 serial = teachTurnMode == 1 ? serialMode1 : serialMode0Or2;
    return DeviceCommands::rawCommand(serial, teachTurnMode, 0x00, 0x00);
}

// Purge 通信虽然同样以 0x7E / 0x25 包围，但字段布局和普通示教器命令不同，
// 不能直接复用 FrameCodec::buildFrame 的“三字节参数”封装方式。
constexpr quint8 kPurgeLength = 0x0B;
constexpr quint8 kPurgeLengthInt32 = 0x0D;
constexpr quint8 kPurgeCommand = 0x98;
constexpr quint8 kPurgePage = 0xA0;
constexpr quint8 kPurgeReadLength = 0x07;
constexpr quint8 kPurgeReadCommand = 0xA1;
constexpr quint8 kPurgeEnableLength = 0x08;
constexpr quint8 kPurgeEnableCommand = 0xA3;
constexpr quint8 kPurgeWeighControlLength = 0x08;
constexpr quint8 kPurgeWeighControlCommand = 0xA4;
}

QByteArray DeviceCommands::rawCommand(quint8 serial, quint8 p1, quint8 p2, quint8 p3)
{
    // 大多数示教器命令都是“命令号 + 3 字节参数”的统一格式。
    QByteArray payload;
    payload.append(static_cast<char>(p1));
    payload.append(static_cast<char>(p2));
    payload.append(static_cast<char>(p3));
    return FrameCodec::buildFrame(serial, payload);
}

QByteArray DeviceCommands::requestStatus()
{
    return rawCommand(0x2E, 0x03, 0x01, 0x06);
}

QByteArray DeviceCommands::requestFunctionStatus()
{
    return rawCommand(0x96, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::requestConfigCore()
{
    return rawCommand(0x97, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::requestConfigAdvanced()
{
    return rawCommand(0xB0, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::requestConfigNetwork()
{
    return rawCommand(0xB1, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::requestDebugStrings()
{
    return rawCommand(0x84, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::requestGlobalErrors()
{
    return rawCommand(0x94, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::emergencyStop()
{
    return rawCommand(0xFF, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::robotUpToLimit()
{
    return rawCommand(0x40, 0x03, 0x04, 0x04);
}

QByteArray DeviceCommands::robotDownToLimit()
{
    return rawCommand(0x41, 0x03, 0x04, 0x05);
}

QByteArray DeviceCommands::robotToCst()
{
    return rawCommand(0x34, 0x03, 0x03, 0x02);
}

QByteArray DeviceCommands::robotToHost()
{
    return rawCommand(0x33, 0x03, 0x03, 0x01);
}

QByteArray DeviceCommands::robotHomeHorizontal()
{
    return rawCommand(0x35, 0x03, 0x03, 0x03);
}

QByteArray DeviceCommands::robotHomeVertical()
{
    return rawCommand(0x3F, 0x03, 0x04, 0x03);
}

QByteArray DeviceCommands::robotPause()
{
    // 对齐原示教器 menu.c：机械臂暂停使用 0x44 03 04 08。
    return rawCommand(0x44, 0x03, 0x04, 0x08);
}

QByteArray DeviceCommands::plateHalfUp()
{
    return rawCommand(0x29, 0x03, 0x01, 0x01);
}

QByteArray DeviceCommands::plateHalfDown()
{
    return rawCommand(0x2A, 0x03, 0x01, 0x02);
}

QByteArray DeviceCommands::platePause()
{
    return rawCommand(0x2B, 0x03, 0x01, 0x03);
}

QByteArray DeviceCommands::plateUp()
{
    return rawCommand(0x2C, 0x03, 0x01, 0x04);
}

QByteArray DeviceCommands::plateDown()
{
    return rawCommand(0x2D, 0x03, 0x01, 0x05);
}

QByteArray DeviceCommands::cstLaserOn()
{
    return rawCommand(0x65, 0x06, 0x00, 0x01);
}

QByteArray DeviceCommands::cstLaserOff()
{
    return rawCommand(0x66, 0x06, 0x00, 0x02);
}

QByteArray DeviceCommands::protrusionLaserOn()
{
    return rawCommand(0x67, 0x06, 0x00, 0x03);
}

QByteArray DeviceCommands::protrusionLaserOff()
{
    return rawCommand(0x68, 0x06, 0x00, 0x04);
}

QByteArray DeviceCommands::waferLaserOn()
{
    return rawCommand(0x69, 0x06, 0x00, 0x05);
}

QByteArray DeviceCommands::waferLaserOff()
{
    return rawCommand(0x6A, 0x06, 0x00, 0x06);
}

QByteArray DeviceCommands::armRotatePositive()
{
    return rawCommand(0x47, 0x03, 0x05, 0x01);
}

QByteArray DeviceCommands::armRotateNegative()
{
    return rawCommand(0x48, 0x03, 0x05, 0x02);
}

QByteArray DeviceCommands::gripperOpen()
{
    return rawCommand(0x4B, 0x03, 0x06, 0x01);
}

QByteArray DeviceCommands::gripperClose()
{
    return rawCommand(0x4C, 0x03, 0x06, 0x02);
}

QByteArray DeviceCommands::endToOrigin()
{
    return rawCommand(0x4D, 0x03, 0x06, 0x03);
}

QByteArray DeviceCommands::endToTranslation()
{
    return rawCommand(0x4E, 0x03, 0x06, 0x04);
}

QByteArray DeviceCommands::shellLock()
{
    return rawCommand(0x4F, 0x03, 0x07, 0x01);
}

QByteArray DeviceCommands::shellUnlock()
{
    return rawCommand(0x50, 0x03, 0x07, 0x02);
}

QByteArray DeviceCommands::doorLock()
{
    return rawCommand(0x51, 0x03, 0x07, 0x03);
}

QByteArray DeviceCommands::doorUnlock()
{
    return rawCommand(0x52, 0x03, 0x07, 0x04);
}

QByteArray DeviceCommands::interlockEnable()
{
    return rawCommand(0x5E, 0x05, 0x01, 0x02);
}

QByteArray DeviceCommands::interlockDisable()
{
    return rawCommand(0x5D, 0x05, 0x01, 0x01);
}

QByteArray DeviceCommands::interlockHostSelect()
{
    return rawCommand(0xC8, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::robotLoadUnloadCycle()
{
    return rawCommand(0x20, 0x02, 0x02, 0x01);
}

QByteArray DeviceCommands::loadCycle()
{
    return rawCommand(0x19, 0x02, 0x01, 0x01);
}

QByteArray DeviceCommands::unloadCycle()
{
    return rawCommand(0x1A, 0x02, 0x01, 0x02);
}

QByteArray DeviceCommands::loadUnloadCycle()
{
    return rawCommand(0x21, 0x02, 0x02, 0x02);
}

QByteArray DeviceCommands::processHome()
{
    return rawCommand(0x6E, 0x07, 0x00, 0x04);
}

QByteArray DeviceCommands::processLoad()
{
    return rawCommand(0x6C, 0x07, 0x00, 0x02);
}

QByteArray DeviceCommands::processUnload()
{
    return rawCommand(0x6D, 0x07, 0x00, 0x03);
}

QByteArray DeviceCommands::cycleStart()
{
    return robotLoadUnloadCycle();
}

QByteArray DeviceCommands::cycleStop()
{
    return loadUnloadCycle();
}

QByteArray DeviceCommands::robotLoadOnly()
{
    return rawCommand(0x23, 0x02, 0x02, 0x04);
}

QByteArray DeviceCommands::robotUnloadOnly()
{
    return rawCommand(0x24, 0x02, 0x02, 0x05);
}

QByteArray DeviceCommands::mappingEnable()
{
    return rawCommand(0x31, 0x03, 0x02, 0x03);
}

QByteArray DeviceCommands::mappingStart()
{
    return rawCommand(0x32, 0x03, 0x02, 0x04);
}

QByteArray DeviceCommands::requestMappingResult()
{
    return rawCommand(0x83, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::pioReadyHigh()
{
    // 主板 HandleTeachCommand 中 0x02 表示 TRUE，0x01 表示 FALSE。
    return rawCommand(0x02, 0x01, 0x01, 0x01);
}

QByteArray DeviceCommands::pioReadyLow()
{
    return rawCommand(0x01, 0x01, 0x01, 0x02);
}

QByteArray DeviceCommands::pioUnloadInProgressHigh()
{
    return rawCommand(0x04, 0x01, 0x01, 0x03);
}

QByteArray DeviceCommands::pioUnloadInProgressLow()
{
    return rawCommand(0x03, 0x01, 0x01, 0x04);
}

QByteArray DeviceCommands::pioPodInPlaceHigh()
{
    return rawCommand(0x06, 0x01, 0x01, 0x05);
}

QByteArray DeviceCommands::pioPodInPlaceLow()
{
    return rawCommand(0x05, 0x01, 0x01, 0x06);
}

QByteArray DeviceCommands::pioManualModeHigh()
{
    return rawCommand(0x08, 0x01, 0x01, 0x07);
}

QByteArray DeviceCommands::pioManualModeLow()
{
    return rawCommand(0x07, 0x01, 0x01, 0x08);
}

QByteArray DeviceCommands::pioSO1High()
{
    return rawCommand(0x0A, 0x01, 0x01, 0x09);
}

QByteArray DeviceCommands::pioSO1Low()
{
    return rawCommand(0x09, 0x01, 0x01, 0x0A);
}

QByteArray DeviceCommands::pioSO2High()
{
    return rawCommand(0x0C, 0x01, 0x01, 0x0B);
}

QByteArray DeviceCommands::pioSO2Low()
{
    return rawCommand(0x0B, 0x01, 0x01, 0x0C);
}

QByteArray DeviceCommands::setSensorPolarity(quint8 sensorType, bool pnp)
{
    // 对照原示教器：
    // NPN -> 0x73..0x77
    // PNP -> 0x78..0x7C
    // 负载仍保持原来的 0x08, mode, sensorType 格式。
    const quint8 normalizedType = qBound<quint8>(1, sensorType, 5);
    const quint8 serial = static_cast<quint8>((pnp ? 0x77 : 0x72) + normalizedType);
    const quint8 mode = pnp ? 0x02 : 0x01;
    return rawCommand(serial, 0x08, mode, normalizedType);
}

QByteArray DeviceCommands::setTagRfMode(bool rfMode)
{
    return rawCommand(rfMode ? 0x9A : 0x99, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::setSpecialInt32Parameter(quint8 serial, quint8 parameterId, qint32 value)
{
    QByteArray payload;
    payload.append(static_cast<char>(parameterId));
    payload.append(static_cast<char>((value >> 24) & 0xFF));
    payload.append(static_cast<char>((value >> 16) & 0xFF));
    payload.append(static_cast<char>((value >> 8) & 0xFF));
    payload.append(static_cast<char>(value & 0xFF));
    return FrameCodec::buildFrame(serial, payload);
}

QByteArray DeviceCommands::setSpecialBytesParameter(quint8 serial, quint8 parameterId, const QByteArray &valueBytes)
{
    QByteArray payload;
    payload.append(static_cast<char>(parameterId));
    payload.append(valueBytes);
    return FrameCodec::buildFrame(serial, payload);
}

QByteArray DeviceCommands::setInt32Parameter(quint8 parameterId, qint32 value)
{
    return setSpecialInt32Parameter(0x83, parameterId, value);
}

QByteArray DeviceCommands::setE84Mode(qint32 value)
{
    return setSpecialInt32Parameter(0x98, 0x7B, value);
}

QByteArray DeviceCommands::setPurgeParameter(quint16 parameterId, qint16 value)
{
    // Purge 参数写入走控制器自己的帧格式，校验和字段顺序都与普通命令不同。
    QByteArray frame;
    frame.reserve(kPurgeLength);
    frame.append(static_cast<char>(0x7E));
    frame.append(static_cast<char>(kPurgeLength));
    frame.append(static_cast<char>(kPurgeCommand));
    frame.append(static_cast<char>(kPurgePage));
    frame.append(static_cast<char>((parameterId >> 8) & 0xFF));
    frame.append(static_cast<char>(parameterId & 0xFF));

    const quint16 rawValue = static_cast<quint16>(value);
    frame.append(static_cast<char>((rawValue >> 8) & 0xFF));
    frame.append(static_cast<char>(rawValue & 0xFF));

    quint32 checksum = 0;
    checksum += kPurgeLength;
    checksum += kPurgeCommand;
    checksum += kPurgePage;
    checksum += (parameterId >> 8) & 0xFF;
    checksum += parameterId & 0xFF;
    checksum += (rawValue >> 8) & 0xFF;
    checksum += rawValue & 0xFF;
    checksum &= 0xFFFF;

    frame.append(static_cast<char>((checksum >> 8) & 0xFF));
    frame.append(static_cast<char>(checksum & 0xFF));
    frame.append(static_cast<char>(0x25));
    return frame;
}

QByteArray DeviceCommands::setPurgeParameterInt32(quint16 parameterId, qint32 value)
{
    // FILL_TIME 这类扩展参数需要按 32 位整数写入。
    QByteArray frame;
    frame.reserve(kPurgeLengthInt32);
    frame.append(static_cast<char>(0x7E));
    frame.append(static_cast<char>(kPurgeLengthInt32));
    frame.append(static_cast<char>(kPurgeCommand));
    frame.append(static_cast<char>(kPurgePage));
    frame.append(static_cast<char>((parameterId >> 8) & 0xFF));
    frame.append(static_cast<char>(parameterId & 0xFF));
    frame.append(static_cast<char>((value >> 24) & 0xFF));
    frame.append(static_cast<char>((value >> 16) & 0xFF));
    frame.append(static_cast<char>((value >> 8) & 0xFF));
    frame.append(static_cast<char>(value & 0xFF));

    quint32 checksum = 0;
    checksum += kPurgeLengthInt32;
    checksum += kPurgeCommand;
    checksum += kPurgePage;
    checksum += (parameterId >> 8) & 0xFF;
    checksum += parameterId & 0xFF;
    checksum += (value >> 24) & 0xFF;
    checksum += (value >> 16) & 0xFF;
    checksum += (value >> 8) & 0xFF;
    checksum += value & 0xFF;
    checksum &= 0xFFFF;

    frame.append(static_cast<char>((checksum >> 8) & 0xFF));
    frame.append(static_cast<char>(checksum & 0xFF));
    frame.append(static_cast<char>(0x25));
    return frame;
}

QByteArray DeviceCommands::requestPurgeData(quint8 functionCode)
{
    // FSR 读取：
    // FC=0 状态，FC=1 传感器，FC=2 配置。
    QByteArray frame;
    frame.reserve(kPurgeReadLength);
    frame.append(static_cast<char>(0x7E));
    frame.append(static_cast<char>(kPurgeReadLength));
    frame.append(static_cast<char>(kPurgeReadCommand));
    frame.append(static_cast<char>(functionCode));

    const quint16 checksum = static_cast<quint16>((kPurgeReadLength + kPurgeReadCommand + functionCode) & 0xFFFF);
    frame.append(static_cast<char>((checksum >> 8) & 0xFF));
    frame.append(static_cast<char>(checksum & 0xFF));
    frame.append(static_cast<char>(0x25));
    return frame;
}

QByteArray DeviceCommands::setPurgeEnabled(bool enabled)
{
    const quint8 enableValue = enabled ? 0x01 : 0x00;
    constexpr quint8 reserved = 0x00;

    QByteArray frame;
    frame.reserve(kPurgeEnableLength);
    frame.append(static_cast<char>(0x7E));
    frame.append(static_cast<char>(kPurgeEnableLength));
    frame.append(static_cast<char>(kPurgeEnableCommand));
    frame.append(static_cast<char>(enableValue));
    frame.append(static_cast<char>(reserved));

    const quint16 checksum = static_cast<quint16>((kPurgeEnableLength + kPurgeEnableCommand + enableValue + reserved) & 0xFFFF);
    frame.append(static_cast<char>((checksum >> 8) & 0xFF));
    frame.append(static_cast<char>(checksum & 0xFF));
    frame.append(static_cast<char>(0x25));
    return frame;
}

QByteArray DeviceCommands::purgeWeighControl(quint8 action)
{
    // Purge 称重控制使用独立的 0xA4 帧，action 对应协议里的 6 种动作。
    constexpr quint8 reserved = 0x00;

    QByteArray frame;
    frame.reserve(kPurgeWeighControlLength);
    frame.append(static_cast<char>(0x7E));
    frame.append(static_cast<char>(kPurgeWeighControlLength));
    frame.append(static_cast<char>(kPurgeWeighControlCommand));
    frame.append(static_cast<char>(action));
    frame.append(static_cast<char>(reserved));

    const quint16 checksum = static_cast<quint16>(
        (kPurgeWeighControlLength + kPurgeWeighControlCommand + action + reserved) & 0xFFFF);
    frame.append(static_cast<char>((checksum >> 8) & 0xFF));
    frame.append(static_cast<char>(checksum & 0xFF));
    frame.append(static_cast<char>(0x25));
    return frame;
}

QByteArray DeviceCommands::teachSweepPause(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD1, 0x86, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepLeftContinue(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD0, 0x85, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepLeftStep(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD3, 0x88, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepRightContinue(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD2, 0x87, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepRightStep(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD4, 0x89, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepSaveHostTp(quint8 teachTurnMode)
{
    return rawCommand(0x93, teachTurnMode, 0x00, 0x00);
}

QByteArray DeviceCommands::teachSweepSaveLptTp(quint8 teachTurnMode)
{
    return rawCommand(0x1E, teachTurnMode, 0x01, 0x06);
}

QByteArray DeviceCommands::teachSweepSaveHome(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD8, 0x91, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepSaveTarget(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD9, 0x92, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepFindReferenceZero(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD7, 0x90, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepToHome(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD5, 0x8A, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepToTarget(quint8 teachTurnMode)
{
    return teachTurnCommand(0xD6, 0x8B, teachTurnMode);
}

QByteArray DeviceCommands::teachSweepToLptTp(quint8 teachTurnMode)
{
    return rawCommand(0xDA, teachTurnMode, 0x00, 0x00);
}

QByteArray DeviceCommands::teachSweepToHostTp(quint8 teachTurnMode)
{
    return rawCommand(0xDB, teachTurnMode, 0x00, 0x00);
}

QByteArray DeviceCommands::teachSpA1()
{
    return rawCommand(0x1E, 0x02, 0x01, 0x06);
}

QByteArray DeviceCommands::teachSpA2()
{
    return rawCommand(0x1F, 0x02, 0x01, 0x07);
}

QByteArray DeviceCommands::teachSpB1()
{
    return rawCommand(0x23, 0x02, 0x02, 0x04);
}

QByteArray DeviceCommands::teachSpB2()
{
    return rawCommand(0x24, 0x02, 0x02, 0x05);
}

QByteArray DeviceCommands::teachSpC1()
{
    return rawCommand(0x27, 0x02, 0x03, 0x03);
}

QByteArray DeviceCommands::teachSpC2()
{
    return rawCommand(0x23, 0x02, 0x02, 0x04);
}

QByteArray DeviceCommands::teachSpK1()
{
    return rawCommand(0x71, 0x07, 0x00, 0x07);
}

QByteArray DeviceCommands::teachSpK2()
{
    return rawCommand(0x72, 0x07, 0x00, 0x08);
}

QByteArray DeviceCommands::teachSpN1()
{
    return rawCommand(0x7D, 0x08, 0x03, 0x01);
}

QByteArray DeviceCommands::teachSpN2()
{
    return rawCommand(0x7E, 0x08, 0x03, 0x02);
}

QByteArray DeviceCommands::teachSpN3()
{
    return rawCommand(0x7F, 0x08, 0x03, 0x03);
}

QByteArray DeviceCommands::teachSpN4()
{
    return rawCommand(0x80, 0x08, 0x03, 0x04);
}

QByteArray DeviceCommands::teachSpN5()
{
    return rawCommand(0x81, 0x08, 0x03, 0x05);
}

QByteArray DeviceCommands::teachVcRecord()
{
    return rawCommand(0x1F, 0x02, 0x01, 0x07);
}

QByteArray DeviceCommands::teachHcRecord()
{
    return rawCommand(0x3C, 0x03, 0x03, 0x0A);
}

QByteArray DeviceCommands::teachVhRecord()
{
    return rawCommand(0x45, 0x03, 0x04, 0x09);
}

QByteArray DeviceCommands::teachHhRecord()
{
    return rawCommand(0x3B, 0x03, 0x03, 0x09);
}

QByteArray DeviceCommands::teachArmUpRotate()
{
    return rawCommand(0x49, 0x03, 0x05, 0x03);
}

QByteArray DeviceCommands::teachArmDownRotate()
{
    return rawCommand(0x4A, 0x03, 0x05, 0x04);
}

QByteArray DeviceCommands::teachWeightPoint()
{
    // 称重点位示教走动作命令通道，按说明文档使用 cmdCode=0x22。
    return rawCommand(0x22, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::requestTeachT1Page()
{
    // 按 SJTC-SM-Main_V3.3-P 对齐：
    // 0x99 / 0x9A 在主板中用于切换 TAG / RF，不是请求 T1 页面。
    // 主板真正向 Robot 拉取 T1 参数页的入口是 0x9E。
    return rawCommand(0x9E, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::requestTeachT2Page()
{
    return rawCommand(0x9C, 0x00, 0x00, 0x00);
}

QByteArray DeviceCommands::requestRobotRawPage1()
{
    // 旧示教器用于读取一组 Robot 原始参数页，后续可继续扩展更多点位回填。
    return rawCommand(0x9B, 0x00, 0x00, 0x00);
}
