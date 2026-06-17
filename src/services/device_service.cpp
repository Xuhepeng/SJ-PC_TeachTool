#include "services/device_service.h"

#include <QDateTime>
#include <QRegularExpression>

#include "protocol/device_commands.h"

namespace
{
struct StatusFlagDefinition
{
    int offset;
    const char *key;
    const char *label;
};

quint32 readBe32(const QByteArray &payload, int offset)
{
    if (payload.size() < offset + 4) {
        return 0;
    }

    return
        (static_cast<quint8>(payload.at(offset)) << 24) |
        (static_cast<quint8>(payload.at(offset + 1)) << 16) |
        (static_cast<quint8>(payload.at(offset + 2)) << 8) |
        static_cast<quint8>(payload.at(offset + 3));
}

quint32 readLe32(const QByteArray &payload, int offset)
{
    if (payload.size() < offset + 4) {
        return 0;
    }

    return
        static_cast<quint8>(payload.at(offset)) |
        (static_cast<quint8>(payload.at(offset + 1)) << 8) |
        (static_cast<quint8>(payload.at(offset + 2)) << 16) |
        (static_cast<quint8>(payload.at(offset + 3)) << 24);
}

bool readBool(const QByteArray &payload, int offset)
{
    return payload.size() > offset && static_cast<quint8>(payload.at(offset)) != 0;
}

qint32 readU8(const QByteArray &payload, int offset)
{
    return payload.size() > offset ? static_cast<quint8>(payload.at(offset)) : 0;
}

quint16 readBe16(const QByteArray &payload, int offset)
{
    if (payload.size() < offset + 2) {
        return 0;
    }

    return
        (static_cast<quint8>(payload.at(offset)) << 8) |
        static_cast<quint8>(payload.at(offset + 1));
}

QString formatIpv4(const QByteArray &payload, int offset)
{
    if (payload.size() < offset + 4) {
        return QString();
    }

    return QStringLiteral("%1.%2.%3.%4")
        .arg(static_cast<quint8>(payload.at(offset)))
        .arg(static_cast<quint8>(payload.at(offset + 1)))
        .arg(static_cast<quint8>(payload.at(offset + 2)))
        .arg(static_cast<quint8>(payload.at(offset + 3)));
}

QString formatMac(const QByteArray &payload, int offset)
{
    if (payload.size() < offset + 6) {
        return QString();
    }

    QStringList parts;
    parts.reserve(6);
    for (int i = 0; i < 6; ++i) {
        parts.append(QStringLiteral("%1").arg(static_cast<quint8>(payload.at(offset + i)), 2, 16, QLatin1Char('0')).toUpper());
    }
    return parts.join(QLatin1Char('-'));
}

QString readVersionDate(const QByteArray &payload, int offset)
{
    if (payload.size() < offset + 3) {
        return QStringLiteral("-");
    }

    return QStringLiteral("%1-%2-%3")
        .arg(static_cast<quint8>(payload.at(offset)), 2, 10, QLatin1Char('0'))
        .arg(static_cast<quint8>(payload.at(offset + 1)), 2, 10, QLatin1Char('0'))
        .arg(static_cast<quint8>(payload.at(offset + 2)), 2, 10, QLatin1Char('0'));
}

QString decodeRobotType(quint8 value)
{
    switch (value) {
    case 'M':
        return QStringLiteral("DM");
    case 'D':
        return QStringLiteral("D");
    case 'Z':
        return QStringLiteral("Z");
    case 'L':
        return QStringLiteral("L");
    case '0':
        return QStringLiteral("D-Z");
    case '6':
        return QStringLiteral("D-Z-M");
    case 'P':
        return QStringLiteral("POD_Opener");
    default:
        return QStringLiteral("Unknown(%1)").arg(value);
    }
}

QString decodeInterlockType(quint8 value)
{
    switch (value) {
    case 1:
        return QStringLiteral("PNC");
    case 2:
        return QStringLiteral("FUSION");
    case 3:
        return QStringLiteral("YUQIAN");
    case 4:
        return QStringLiteral("TEL");
    case 5:
        return QStringLiteral("SPTS");
    case 6:
        return QStringLiteral("LAM");
    case 7:
        return QStringLiteral("SHANGJI");
    case 8:
        return QStringLiteral("SGS");
    case 9:
        return QStringLiteral("ZKFC");
    case 10:
        return QStringLiteral("CHUANGWEI");
    case 11:
        return QStringLiteral("JET");
    default:
        return QStringLiteral("---");
    }
}

QString decodeManualMode(quint8 value)
{
    switch (value) {
    case 1:
        return QStringLiteral("Auto");
    case 2:
        return QStringLiteral("Manual");
    default:
        return QStringLiteral("Unknown(%1)").arg(value);
    }
}

QString decodePortStatus(quint8 value)
{
    switch (value) {
    case 0:
        return QStringLiteral("Unlock");
    case 1:
        return QStringLiteral("Lock");
    case 2:
        return QStringLiteral("Other");
    default:
        return QStringLiteral("Unknown(%1)").arg(value);
    }
}

QString decodeGripperStatus(quint8 value)
{
    switch (value) {
    case 0:
        return QStringLiteral("Open");
    case 1:
        return QStringLiteral("Close");
    case 2:
        return QStringLiteral("Other");
    default:
        return QStringLiteral("Unknown(%1)").arg(value);
    }
}

QString decodeCycleTimes(quint32 value)
{
    if (value >= 12000000 && value < 13000000) {
        return QStringLiteral("A_V2 %1").arg(value - 12000000);
    }
    if (value >= 13000000 && value < 20000000) {
        return QStringLiteral("A_V3 %1").arg(value - 13000000);
    }
    if (value >= 22000000 && value < 23000000) {
        return QStringLiteral("AH_V2 %1").arg(value - 22000000);
    }
    if (value >= 23000000) {
        return QStringLiteral("AH_V3 %1").arg(value - 23000000);
    }
    return QString::number(value);
}

QString decodePurgeParameterName(quint16 parameterId)
{
    switch (parameterId) {
    case 0x0001:
        return QStringLiteral("FILLFLOW");
    case 0x0002:
        return QStringLiteral("RUNFLOW");
    case 0x0003:
        return QStringLiteral("TARGETO2");
    case 0x0004:
        return QStringLiteral("TARGETHUMI");
    case 0x0005:
        return QStringLiteral("POS_PRESS_MAX");
    case 0x0006:
        return QStringLiteral("POS_PRESS_MIN");
    case 0x0007:
        return QStringLiteral("NEG_PRESS_MAX");
    case 0x0008:
        return QStringLiteral("NEG_PRESS_MIN");
    case 0x0009:
        return QStringLiteral("EXTERNAL_OUTPUT");
    case 0x000A:
        return QStringLiteral("GAS_TYPE");
    case 0x000B:
        return QStringLiteral("FILL_TIME");
    case 0x000C:
        return QStringLiteral("WEIGH_ENABLE");
    case 0x000D:
        return QStringLiteral("WEIGH_CAL_WEIGHT");
    case 0x000E:
        return QStringLiteral("WEIGH_DISPLAY_WEIGHT");
    default:
        return QStringLiteral("0x%1").arg(parameterId, 4, 16, QLatin1Char('0')).toUpper();
    }
}

QString decodePurgeResult(quint8 result)
{
    switch (result) {
    case 0x00:
        return QStringLiteral("OK");
    case 0x01:
        return QStringLiteral("Invalid parameter or value");
    case 0x02:
        return QStringLiteral("Controller busy / enqueue failed");
    case 0x03:
        return QStringLiteral("HCA BUSY");
    case 0x04:
        return QStringLiteral("HCA ALARM");
    case 0x05:
        return QStringLiteral("HCA DENIED");
    case 0x06:
        return QStringLiteral("Unknown HCA content");
    case 0x07:
        return QStringLiteral("Timeout");
    default:
        return QStringLiteral("Unknown(%1)").arg(result);
    }
}

QString decodePurgeWeighActionName(quint8 action)
{
    switch (action) {
    case 0x01:
        return QStringLiteral("WEIGH_TARE STABLE");
    case 0x02:
        return QStringLiteral("WEIGH_TARE IMMEDIATE");
    case 0x03:
        return QStringLiteral("WEIGH_TARE CLEAR");
    case 0x04:
        return QStringLiteral("WEIGH_ZERO STABLE");
    case 0x05:
        return QStringLiteral("WEIGH_ZERO IMMEDIATE");
    case 0x06:
        return QStringLiteral("WEIGH_CAL START");
    default:
        return QStringLiteral("UNKNOWN_ACTION(%1)").arg(action);
    }
}

QString purgeReadKey(quint8 functionCode)
{
    return QStringLiteral("purge_fsd_fc%1").arg(functionCode);
}

QString sensorPolarityKey(quint8 sensorType)
{
    switch (sensorType) {
    case 1:
        return QStringLiteral("sensor_protrusion_polarity");
    case 2:
        return QStringLiteral("sensor_mapping_polarity");
    case 3:
        return QStringLiteral("sensor_cst_polarity");
    case 4:
        return QStringLiteral("sensor_pip_polarity");
    case 5:
        return QStringLiteral("sensor_limposi_polarity");
    default:
        return QString();
    }
}

QString sensorPolarityLabel(quint8 sensorType)
{
    switch (sensorType) {
    case 1:
        return QStringLiteral("Protrusion");
    case 2:
        return QStringLiteral("Mapping");
    case 3:
        return QStringLiteral("CST");
    case 4:
        return QStringLiteral("PIP");
    case 5:
        return QStringLiteral("LimPosi");
    default:
        return QStringLiteral("Sensor");
    }
}

QString configKeyForParameter(quint8 serial, quint8 parameterId)
{
    // 这里把“写参数命令”里的 serial/parameterId 映射回界面使用的 key，
    // 这样本地写入成功后可以立即回填到对应输入框，不必等下一次设备上报。
    if (serial == 0x83) {
        // 兼容旧工程保留的本地回填逻辑；当前主板参数写入已切到 0x98。
        switch (parameterId) {
        case 0x01:
            return QStringLiteral("base_height");
        case 0x02:
            return QStringLiteral("door_lock");
        case 0x03:
            return QStringLiteral("door_unlock");
        case 0x04:
            return QStringLiteral("r_steering_v");
        case 0x05:
            return QStringLiteral("r_steering_h");
        default:
            break;
        }
    } else if (serial == 0x98) {
        switch (parameterId) {
        case 0x01:
            return QStringLiteral("base_height");
        case 0x02:
            return QStringLiteral("door_lock");
        case 0x03:
            return QStringLiteral("door_unlock");
        case 0x06:
            return QStringLiteral("wafer_cross_threshold");
        case 0x07:
            return QStringLiteral("wafer_pile_threshold");
        case 0x08:
            return QStringLiteral("griper_force_th");
        case 0x09:
            return QStringLiteral("type_of_cst");
        case 0x0A:
            return QStringLiteral("type_of_equipment");
        case 0x20:
            return QStringLiteral("plate_with_cst_max_speed");
        case 0x21:
            return QStringLiteral("plate_with_cst_acc_time");
        case 0x22:
            return QStringLiteral("plate_with_cst_dec_time");
        case 0x23:
            return QStringLiteral("plate_with_cst_stuck");
        case 0x24:
            return QStringLiteral("plate_with_cst_brake");
        case 0x25:
            return QStringLiteral("pusher_angle");
        case 0x26:
            return QStringLiteral("pod_push_distance");
        case 0x27:
            return QStringLiteral("dm_horizontal_speed");
        case 0x30:
            return QStringLiteral("rh_with_cst_max_speed");
        case 0x31:
            return QStringLiteral("rh_without_cst_max_speed");
        case 0x32:
            return QStringLiteral("rh_with_cst_acc_time");
        case 0x33:
            return QStringLiteral("rh_without_cst_acc_time");
        case 0x34:
            return QStringLiteral("rh_with_cst_dec_time");
        case 0x35:
            return QStringLiteral("rh_without_cst_dec_time");
        case 0x36:
            return QStringLiteral("rh_with_cst_stuck");
        case 0x40:
            return QStringLiteral("rv_with_cst_max_speed");
        case 0x41:
            return QStringLiteral("rv_without_cst_max_speed");
        case 0x42:
            return QStringLiteral("rv_with_cst_acc_time");
        case 0x43:
            return QStringLiteral("rv_without_cst_acc_time");
        case 0x44:
            return QStringLiteral("rv_with_cst_dec_time");
        case 0x45:
            return QStringLiteral("rv_without_cst_dec_time");
        case 0x46:
            return QStringLiteral("rv_with_cst_stuck");
        case 0x60:
            return QStringLiteral("motor_type");
        case 0x70:
            return QStringLiteral("cia_switch");
        case 0x78:
            return QStringLiteral("port_id");
        case 0x7C:
            return QStringLiteral("slot");
        case 0x7D:
            return QStringLiteral("manufacturer");
        case 0x7E:
            return QStringLiteral("eap");
        case 0x81:
            return QStringLiteral("mnat_bistage");
        default:
            break;
        }
    }

    return QString();
}

QHash<QString, QString> parseAsciiKeyValues(const QString &line)
{
    QHash<QString, QString> values;
    const QStringList tokens = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString &token : tokens) {
        const int equalsIndex = token.indexOf(QLatin1Char('='));
        if (equalsIndex <= 0 || equalsIndex >= token.size() - 1) {
            continue;
        }

        values.insert(token.left(equalsIndex).toUpper(), token.mid(equalsIndex + 1));
    }
    return values;
}

QString extractAsciiTailValue(const QString &line, const QString &key)
{
    const QString pattern = key + QLatin1Char('=');
    const int startIndex = line.indexOf(pattern, 0, Qt::CaseInsensitive);
    if (startIndex < 0) {
        return QString();
    }

    return line.mid(startIndex + pattern.size()).trimmed();
}

QString decimalToIntegerText(const QString &value)
{
    bool ok = false;
    const double numeric = value.toDouble(&ok);
    if (!ok) {
        return value;
    }
    return QString::number(qRound(numeric));
}

QString normalizeDecimal4Text(const QString &value)
{
    bool ok = false;
    const double numeric = value.toDouble(&ok);
    if (!ok) {
        return value;
    }
    return QString::number(numeric, 'f', 4);
}

QString kgTextToGramText(const QString &value)
{
    bool ok = false;
    const double kg = value.toDouble(&ok);
    if (!ok) {
        return value;
    }

    // Purge 协议返回单位是 kg，界面改为按 g 展示和填写。
    const double gram = kg * 1000.0;
    return QString::number(gram, 'f', 1).remove(QRegularExpression(QStringLiteral("\\.?0+$")));
}

QString decimalToCentiText(const QString &value)
{
    bool ok = false;
    const double numeric = value.toDouble(&ok);
    if (!ok) {
        return value;
    }
    return QString::number(qRound(numeric * 100.0));
}

QString normalizeDecimalText(const QString &value)
{
    bool ok = false;
    const double numeric = value.toDouble(&ok);
    if (!ok) {
        return value;
    }
    return QString::number(numeric, 'f', 2);
}

void copyAsciiValue(
    const QHash<QString, QString> &values,
    QHash<QString, QString> &configValues,
    const QString &sourceKey,
    const QString &targetKey)
{
    const auto it = values.constFind(sourceKey);
    if (it != values.cend()) {
        configValues.insert(targetKey, *it);
    }
}

void applyPurgeStatusText(QHash<QString, QString> &configValues, const QString &line)
{
    const QHash<QString, QString> values = parseAsciiKeyValues(line);
    copyAsciiValue(values, configValues, QStringLiteral("STATUS"), QStringLiteral("purge_status"));
    copyAsciiValue(values, configValues, QStringLiteral("MODE"), QStringLiteral("purge_mode"));
    copyAsciiValue(values, configValues, QStringLiteral("FAULT"), QStringLiteral("purge_fault"));
    copyAsciiValue(values, configValues, QStringLiteral("CYCLE"), QStringLiteral("purge_cycle"));

    const QString versionText = extractAsciiTailValue(line, QStringLiteral("VER"));
    if (!versionText.isEmpty()) {
        configValues.insert(QStringLiteral("purge_version"), versionText);
    }
}

void applyPurgeSensorText(QHash<QString, QString> &configValues, const QString &line)
{
    const QHash<QString, QString> values = parseAsciiKeyValues(line);
    copyAsciiValue(values, configValues, QStringLiteral("O2"), QStringLiteral("purge_o2"));
    copyAsciiValue(values, configValues, QStringLiteral("FLOW"), QStringLiteral("purge_flow"));
    copyAsciiValue(values, configValues, QStringLiteral("AFLOW"), QStringLiteral("purge_aflow"));
    copyAsciiValue(values, configValues, QStringLiteral("INP"), QStringLiteral("purge_inp"));
    copyAsciiValue(values, configValues, QStringLiteral("OUTP"), QStringLiteral("purge_outp"));
    copyAsciiValue(values, configValues, QStringLiteral("T"), QStringLiteral("purge_temperature"));
    copyAsciiValue(values, configValues, QStringLiteral("H"), QStringLiteral("purge_humidity"));
}

void applyPurgeConfigText(QHash<QString, QString> &configValues, const QString &line)
{
    // FC=2 返回的是 ASCII 配置串，这里统一拆成界面字段。
    const QHash<QString, QString> values = parseAsciiKeyValues(line);

    const auto copyDecimal = [&values, &configValues](const QString &sourceKey, const QString &targetKey) {
        const auto it = values.constFind(sourceKey);
        if (it != values.cend()) {
            configValues.insert(targetKey, normalizeDecimalText(*it));
        }
    };

    copyDecimal(QStringLiteral("FILLFLOW"), QStringLiteral("purge_fillflow"));
    copyDecimal(QStringLiteral("RUNFLOW"), QStringLiteral("purge_runflow"));
    copyDecimal(QStringLiteral("TARGETO2"), QStringLiteral("purge_target_o2"));
    copyDecimal(QStringLiteral("TARGETHUMI"), QStringLiteral("purge_target_humi"));
    copyDecimal(QStringLiteral("POS_PRESS_MAX"), QStringLiteral("purge_pos_press_max"));
    copyDecimal(QStringLiteral("POS_PRESS_MIN"), QStringLiteral("purge_pos_press_min"));

    const auto negMaxIt = values.constFind(QStringLiteral("NEG_PRESS_MAX"));
    if (negMaxIt != values.cend()) {
        configValues.insert(QStringLiteral("purge_neg_press_max"), normalizeDecimalText(*negMaxIt));
    }

    const auto negMinIt = values.constFind(QStringLiteral("NEG_PRESS_MIN"));
    if (negMinIt != values.cend()) {
        configValues.insert(QStringLiteral("purge_neg_press_min"), normalizeDecimalText(*negMinIt));
    }

    const auto externalIt = values.constFind(QStringLiteral("EXTERNAL_OUTPUT"));
    if (externalIt != values.cend()) {
        configValues.insert(QStringLiteral("purge_external_output"), *externalIt);
    }

    const auto gasTypeIt = values.constFind(QStringLiteral("GAS_TYPE"));
    if (gasTypeIt != values.cend()) {
        configValues.insert(
            QStringLiteral("purge_gas_type"),
            gasTypeIt->compare(QStringLiteral("XCDA"), Qt::CaseInsensitive) == 0 ? QStringLiteral("1") : QStringLiteral("0"));
    }

    const auto fillTimeIt = values.constFind(QStringLiteral("FILL_TIME"));
    if (fillTimeIt != values.cend()) {
        configValues.insert(QStringLiteral("purge_fill_time"), decimalToIntegerText(*fillTimeIt));
    }

    const auto weighEnableIt = values.constFind(QStringLiteral("WEIGH_ENABLE"));
    if (weighEnableIt != values.cend()) {
        configValues.insert(QStringLiteral("purge_weigh_enable"), decimalToIntegerText(*weighEnableIt));
    }

    const auto weighCalIt = values.constFind(QStringLiteral("WEIGH_CAL_WEIGHT"));
    if (weighCalIt != values.cend()) {
        configValues.insert(QStringLiteral("purge_weigh_cal_weight"), kgTextToGramText(*weighCalIt));
    }

    const auto weighDisplayIt = values.constFind(QStringLiteral("WEIGH_DISPLAY_WEIGHT"));
    if (weighDisplayIt != values.cend()) {
        configValues.insert(QStringLiteral("purge_weigh_display_weight"), kgTextToGramText(*weighDisplayIt));
    }
}

void applyPurgeWeighText(QHash<QString, QString> &configValues, const QString &line)
{
    const QHash<QString, QString> values = parseAsciiKeyValues(line);
    copyAsciiValue(values, configValues, QStringLiteral("WEIGHT"), QStringLiteral("purge_weight"));
    copyAsciiValue(values, configValues, QStringLiteral("UNIT"), QStringLiteral("purge_weight_unit"));
    copyAsciiValue(values, configValues, QStringLiteral("VALID"), QStringLiteral("purge_weight_valid"));
    copyAsciiValue(values, configValues, QStringLiteral("DYN"), QStringLiteral("purge_weight_dynamic"));
    copyAsciiValue(values, configValues, QStringLiteral("WMODE"), QStringLiteral("purge_weight_mode"));
    copyAsciiValue(values, configValues, QStringLiteral("WST"), QStringLiteral("purge_weight_status"));
    copyAsciiValue(values, configValues, QStringLiteral("OP"), QStringLiteral("purge_weight_op"));
    copyAsciiValue(values, configValues, QStringLiteral("ZERO_CENTER"), QStringLiteral("purge_weight_zero_center"));
    copyAsciiValue(values, configValues, QStringLiteral("TARE_OK"), QStringLiteral("purge_weight_tare_ok"));
    copyAsciiValue(values, configValues, QStringLiteral("ZERO_OK"), QStringLiteral("purge_weight_zero_ok"));
    copyAsciiValue(values, configValues, QStringLiteral("CAL_OK"), QStringLiteral("purge_weight_cal_ok"));

    const auto enableIt = values.constFind(QStringLiteral("ENABLE"));
    if (enableIt != values.cend()) {
        configValues.insert(QStringLiteral("purge_weigh_enable"), decimalToIntegerText(*enableIt));
    }
}

void appendActiveErrorCodes(QList<int> &codes, quint32 word, int base)
{
    for (int bit = 0; bit < 32; ++bit) {
        if (word & (static_cast<quint32>(1) << bit)) {
            codes.append(base + bit + 1);
        }
    }
}

int decodeMappingSlotValue(quint8 value)
{
    // Teach 0x83 回包中主板把结果转成 ASCII '1'~'4'：
    // '1'=有片，'2'=空，'3'=叠片，'4'=斜片/跨槽。
    // ASCII FSD2 侧也可能使用 E/F/C/D，这里一并兼容。
    switch (value) {
    case '1':
    case 'F':
    case 0x01:
        return 1;
    case '2':
    case 'E':
    case 0x00:
        return 2;
    case '3':
    case 'D':
    case 0x03:
        return 3;
    case '4':
    case 'C':
    case 0x02:
        return 4;
    default:
        return 0;
    }
}

QString mappingSlotRawText(quint8 value)
{
    if (value >= 0x20 && value <= 0x7E) {
        return QStringLiteral("%1 (0x%2)")
            .arg(QChar(static_cast<char>(value)))
            .arg(value, 2, 16, QLatin1Char('0'))
            .toUpper();
    }

    return QStringLiteral("0x%1")
        .arg(value, 2, 16, QLatin1Char('0'))
        .toUpper();
}

QList<int> decodeMappingSlots(const QByteArray &payload)
{
    // Mapping 回包每个槽位保留一个字符/数值，这里统一归一化成界面状态码。
    QList<int> slotStatuses;
    slotStatuses.reserve(25);
    for (int i = 0; i < payload.size() && i < 25; ++i) {
        const quint8 value = static_cast<quint8>(payload.at(i));
        slotStatuses.append(decodeMappingSlotValue(value));
    }
    return slotStatuses;
}

QList<QString> decodeMappingSlotRawValues(const QByteArray &payload)
{
    QList<QString> rawValues;
    rawValues.reserve(25);
    for (int i = 0; i < payload.size() && i < 25; ++i) {
        rawValues.append(mappingSlotRawText(static_cast<quint8>(payload.at(i))));
    }
    return rawValues;
}

quint8 normalizeTeachTurnMode(qint32 value)
{
    switch (value) {
    case 1:
        return 1;
    case 2:
        return 2;
    default:
        return 0;
    }
}

QList<DeviceStatusFlag> buildStatusFlags(const QByteArray &payload)
{
    static const StatusFlagDefinition definitions[] = {
        {4, "S_PODInPlace", "POD In Place"},
        {5, "S_PODInPlaceLeft", "POD In Place Left"},
        {6, "S_PODInPlaceRight", "POD In Place Right"},
        {7, "S_BodyPosLim", "Body Positive Limit"},
        {8, "S_BodyNegLim", "Body Negative Limit"},
        {9, "S_RobotH", "Robot Horizontal Ready"},
        {10, "S_RobotV", "Robot Vertical Ready"},
        {11, "S_GripperOpen", "Gripper Open Sensor"},
        {12, "S_GripperClose", "Gripper Close Sensor"},
        {13, "K_Home", "Home Key"},
        {14, "K_Load", "Load Key"},
        {15, "K_Unload", "Unload Key"},
        {16, "FrontKeyLevel", "Front Key Level"},
        {17, "BackKeyLevel", "Back Key Level"},
        {18, "LockKeyLevel", "Lock Key Level"},
        {19, "UnlockKeyLevel", "Unlock Key Level"},
        {20, "K_RSteeringV", "R Steering V"},
        {21, "K_RSteeringH", "R Steering H"},
        {22, "K_GripperCSTIn", "Gripper CST In"},
        {23, "K_RYHome", "RY Home"},
        {24, "K_RYTerminal", "RY Terminal"},
        {25, "L_Mapping", "Mapping Laser"},
        {26, "L_Protrusion", "Protrusion Laser"},
        {27, "L_CSTinPlace", "CST In Place Laser"},
        {28, "Flag_PODinPlace", "Flag POD In Place"},
        {29, "Flag_CSTinPlace", "Flag CST In Place"},
        {30, "Flag_LimPosi", "Flag Positive Limit"},
        {31, "Flag_LimNega", "Flag Negative Limit"},
        {32, "Flag_Protrusion", "Flag Protrusion"},
        {33, "Flag_FirstUp", "Flag First Up"},
        {34, "Flag_OverTop", "Flag Over Top"},
        {35, "Flag_OverBottom", "Flag Over Bottom"},
        {36, "Flag_LimNega_ENABLE", "Negative Limit Enable"},
        {37, "Flag_LimPosi_ENABLE", "Positive Limit Enable"},
        {38, "Flag_Protrusion_ENABLE", "Protrusion Enable"},
        {39, "Flag_Mapping_ENABLE", "Mapping Enable"},
        {40, "PIO_O_Ready", "PIO Output Ready"},
        {41, "PIO_O_UnloadinProgress", "PIO Output Unload In Progress"},
        {42, "PIO_O_PODinPlace", "PIO Output POD In Place"},
        {43, "PIO_O_ManualMode", "PIO Output Manual Mode"},
        {44, "PIO_O_SpareOutput1", "PIO Output Spare 1"},
        {45, "PIO_O_SpareOutput2", "PIO Output Spare 2"},
        {46, "PIO_ReadytoLoad", "PIO Ready To Load"},
        {47, "PIO_PortLock", "PIO Port Lock"},
        {48, "PIO_ReadytoUnload", "PIO Ready To Unload"},
        {49, "PIO_LoadUnload", "PIO Load/Unload"},
        {50, "PIO_SpareInput1", "PIO Spare Input 1"},
        {51, "PIO_SpareInput2", "PIO Spare Input 2"},
        {52, "SECS_Home_In_Pro", "SECS Home In Process"},
        {53, "SECS_Load_In_Pro", "SECS Load In Process"},
        {54, "SECS_Unload_In_Pro", "SECS Unload In Process"},
        {55, "PIO_Load_in_Process", "PIO Load In Process"},
        {56, "PIO_Unload_in_Process", "PIO Unload In Process"},
        {57, "Flag_HOME_Key_Ready", "HOME Key Ready"},
        {58, "Flag_LOAD_Key_Ready", "LOAD Key Ready"},
        {59, "Flag_UNLOAD_Key_Ready", "UNLOAD Key Ready"},
        {60, "Flag_Interlock_Enabled", "Interlock Enabled"},
        {61, "HOME_Switch_Enabled", "HOME Switch Enabled"},
        {62, "LOAD_Switch_Enabled", "LOAD Switch Enabled"},
        {63, "UNLOAD_Switch_Enabled", "UNLOAD Switch Enabled"},
        {64, "Flag_ROBOT_LOAD_FINISH", "Robot Load Finish"},
        {65, "Flag_ROBOT_UNLOAD_FINISH", "Robot Unload Finish"},
        {66, "Flag_ROBOT_HOME_FINISH", "Robot Home Finish"},
        {67, "Flag_ROBOT_LOAD_READY", "Robot Load Ready"},
        {68, "Flag_ROBOT_UNLOAD_READY", "Robot Unload Ready"},
        {69, "MappingWFlashRDY", "Mapping Write Flash Ready"},
        {70, "LPT_TAG_RF_EVENT", "Tag RF Event"},
        {71, "MAPPING_EVENT", "Mapping Event"},
        {72, "CST_EVENT", "CST Event"},
        {73, "PIP_EVENT", "PIP Event"},
        {74, "LimPosi_EVENT", "Limit Positive Event"},
        {76, "AtHome_Status", "At Home Status"},
    };

    QList<DeviceStatusFlag> flags;
    flags.reserve(static_cast<int>(sizeof(definitions) / sizeof(definitions[0])));
    for (const auto &definition : definitions) {
        if (payload.size() <= definition.offset) {
            break;
        }

        DeviceStatusFlag flag;
        flag.key = QString::fromLatin1(definition.key);
        flag.label = QString::fromLatin1(definition.label);
        flag.value = readBool(payload, definition.offset);
        flags.append(flag);
    }

    return flags;
}

const DeviceStatusFlag *findStatusFlag(const QList<DeviceStatusFlag> &flags, const QString &key)
{
    for (const DeviceStatusFlag &flag : flags) {
        if (flag.key == key) {
            return &flag;
        }
    }
    return nullptr;
}

bool statusFlagValue(const QList<DeviceStatusFlag> &flags, const QString &key)
{
    const DeviceStatusFlag *flag = findStatusFlag(flags, key);
    return flag != nullptr ? flag->value : false;
}

void appendMetric(QList<DeviceMetric> &metrics, const QString &key, const QString &label, const QString &value)
{
    DeviceMetric metric;
    metric.key = key;
    metric.label = label;
    metric.value = value;
    metrics.append(metric);
}

QList<DeviceMetric> buildMetrics(const QByteArray &payload)
{
    QList<DeviceMetric> metrics;

    appendMetric(metrics, QStringLiteral("ManualorAuto_Mode"), QStringLiteral("Manual / Auto Mode"), decodeManualMode(payload.size() > 75 ? static_cast<quint8>(payload.at(75)) : 0));
    appendMetric(metrics, QStringLiteral("AtHome_Status"), QStringLiteral("At Home Status"), payload.size() > 76 ? (readBool(payload, 76) ? QStringLiteral("True") : QStringLiteral("False")) : QStringLiteral("-"));
    appendMetric(metrics, QStringLiteral("Port_Status"), QStringLiteral("Port Status"), decodePortStatus(payload.size() > 77 ? static_cast<quint8>(payload.at(77)) : 0));
    appendMetric(metrics, QStringLiteral("Gripper_Sta"), QStringLiteral("Gripper Status"), decodeGripperStatus(payload.size() > 78 ? static_cast<quint8>(payload.at(78)) : 0));
    appendMetric(metrics, QStringLiteral("Count_KeyDPress"), QStringLiteral("Count KeyDPress"), QString::number(payload.size() > 79 ? static_cast<quint8>(payload.at(79)) : 0));
    appendMetric(metrics, QStringLiteral("CycleProcess"), QStringLiteral("Cycle Process"), QString::number(payload.size() > 80 ? static_cast<quint8>(payload.at(80)) : 0));
    appendMetric(metrics, QStringLiteral("CycleStart"), QStringLiteral("Cycle Start"), QString::number(payload.size() > 81 ? static_cast<quint8>(payload.at(81)) : 0));
    appendMetric(metrics, QStringLiteral("PlateCurrentEncode"), QStringLiteral("Plate Current Encode"), QString::number(readBe32(payload, 82)));
    appendMetric(metrics, QStringLiteral("RobotVCurrentEncode"), QStringLiteral("Robot V Current Encode"), QString::number(readBe32(payload, 86)));
    appendMetric(metrics, QStringLiteral("RobotHCurrentEncode"), QStringLiteral("Robot H Current Encode"), QString::number(readBe32(payload, 90)));
    appendMetric(metrics, QStringLiteral("CurrentAngle"), QStringLiteral("Current Angle"), QString::number(readBe16(payload, 94)));
    appendMetric(metrics, QStringLiteral("ROBOT_ROTATE_H_PULSE"), QStringLiteral("Robot Rotate H Pulse"), QString::number(readBe16(payload, 96)));
    appendMetric(metrics, QStringLiteral("Slot0_CST6"), QStringLiteral("Slot0 CST6"), QString::number(readBe32(payload, 98)));
    appendMetric(metrics, QStringLiteral("Slot24_CST6"), QStringLiteral("Slot24 CST6"), QString::number(readBe32(payload, 102)));
    appendMetric(metrics, QStringLiteral("GlobalStep"), QStringLiteral("Global Step"), QString::number(payload.size() > 106 ? static_cast<quint8>(payload.at(106)) : 0));
    appendMetric(metrics, QStringLiteral("VersionDate"), QStringLiteral("Version Date"), readVersionDate(payload, 107));
    appendMetric(metrics, QStringLiteral("RobotType"), QStringLiteral("Robot Type"), decodeRobotType(payload.size() > 110 ? static_cast<quint8>(payload.at(110)) : 0));
    appendMetric(metrics, QStringLiteral("TeachRobotCycleCount"), QStringLiteral("Teach Robot Cycle Count"), QString::number(payload.size() > 111 ? static_cast<quint8>(payload.at(111)) : 0));
    appendMetric(metrics, QStringLiteral("TeachWholeCycleCount"), QStringLiteral("Teach Whole Cycle Count"), QString::number(payload.size() > 112 ? static_cast<quint8>(payload.at(112)) : 0));
    appendMetric(metrics, QStringLiteral("InterLockType"), QStringLiteral("Interlock Type"), decodeInterlockType(payload.size() > 113 ? static_cast<quint8>(payload.at(113)) : 0));
    appendMetric(metrics, QStringLiteral("LPT_V_Target_Capture"), QStringLiteral("LPT V Target Capture"), QString::number(readBe32(payload, 114)));
    appendMetric(metrics, QStringLiteral("HOST_V_Target_Capture"), QStringLiteral("HOST V Target Capture"), QString::number(readBe32(payload, 118)));
    appendMetric(metrics, QStringLiteral("LPT_H_Target_Capture"), QStringLiteral("LPT H Target Capture"), QString::number(readBe32(payload, 122)));
    appendMetric(metrics, QStringLiteral("HOST_H_Target_Capture"), QStringLiteral("HOST H Target Capture"), QString::number(readBe32(payload, 126)));
    appendMetric(metrics, QStringLiteral("Main_Ver"), QStringLiteral("Main Version"), QString::number(readLe32(payload, 130)));
    appendMetric(metrics, QStringLiteral("Robot_Ver"), QStringLiteral("Robot Version"), QString::number(readLe32(payload, 134)));
    appendMetric(metrics, QStringLiteral("UD_Ver"), QStringLiteral("UD Version"), QString::number(readLe32(payload, 138)));
    appendMetric(metrics, QStringLiteral("Arm_Ver"), QStringLiteral("Arm Version"), QString::number(readLe32(payload, 142)));
    appendMetric(metrics, QStringLiteral("Gripper_Ver"), QStringLiteral("Gripper Version"), QString::number(readLe32(payload, 146)));
    appendMetric(metrics, QStringLiteral("DM_Ver"), QStringLiteral("DM Version"), QString::number(readLe32(payload, 150)));
    appendMetric(metrics, QStringLiteral("TP1_V_Cap"), QStringLiteral("TP1 V Capture"), QString::number(readBe32(payload, 154)));
    appendMetric(metrics, QStringLiteral("TP1_H_Cap"), QStringLiteral("TP1 H Capture"), QString::number(readBe32(payload, 158)));

    appendMetric(metrics, QStringLiteral("Platform_Ver"), QStringLiteral("Platform Version"), QString::number(readBe32(payload, 162)));
    appendMetric(metrics, QStringLiteral("RFID_Ver"), QStringLiteral("RFID Version"), QString::number(readBe32(payload, 166)));
    appendMetric(metrics, QStringLiteral("Shell_Ver"), QStringLiteral("Shell Version"), QString::number(readBe32(payload, 170)));
    appendMetric(metrics, QStringLiteral("RobotWeightHEncode"), QStringLiteral("Robot Weight H Encode"), QString::number(readBe32(payload, 174)));
    appendMetric(metrics, QStringLiteral("RobotWeightVEncode"), QStringLiteral("Robot Weight V Encode"), QString::number(readBe32(payload, 178)));
    // 主板新增称重 L1/L2/L3 点位，状态页按 4 字节大端连续上报。
    appendMetric(metrics, QStringLiteral("RobotWeightL1Encode"), QStringLiteral("Robot Weight L1 Encode"), QString::number(readBe32(payload, 182)));
    appendMetric(metrics, QStringLiteral("RobotWeightL2Encode"), QStringLiteral("Robot Weight L2 Encode"), QString::number(readBe32(payload, 186)));
    appendMetric(metrics, QStringLiteral("RobotWeightL3Encode"), QStringLiteral("Robot Weight L3 Encode"), QString::number(readBe32(payload, 190)));

    return metrics;
}

void updateTeachProtocolState(DeviceState &state, const QByteArray &payload)
{
    // 0x82 主状态帧里包含了示教页真正可依赖的一部分运行数据。
    // 这里只拆协议中已经明确确认的字段，不把原示教器里的本地 UI 流程状态误当成回包状态。
    state.teachAtHomeKnown = payload.size() > 76;
    state.teachAtHomeKnown = payload.size() > 76;
    state.teachAtHome = readBool(payload, 76);
    state.teachCurrentAngle = static_cast<qint32>(readBe16(payload, 94));
    state.teachGlobalStep = readU8(payload, 106);
    state.teachLptVTargetCapture = static_cast<qint32>(readBe32(payload, 114));
    state.teachHostVTargetCapture = static_cast<qint32>(readBe32(payload, 118));
    state.teachLptHTargetCapture = static_cast<qint32>(readBe32(payload, 122));
    state.teachHostHTargetCapture = static_cast<qint32>(readBe32(payload, 126));
    state.teachTp1VCapture = static_cast<qint32>(readBe32(payload, 154));
    state.teachTp1HCapture = static_cast<qint32>(readBe32(payload, 158));
    // 0x82 主状态帧里明确包含示教计数。
    // 先只提取协议中可以稳定确认的字段，避免把本地 UI 标志误判成设备回包语义。
    state.teachRobotCycleCount = readU8(payload, 111);
    state.teachWholeCycleCount = readU8(payload, 112);
    state.teachRobotCycleCount = readU8(payload, 111);
}

void updateTeachProtocolStateClean(DeviceState &state, const QByteArray &payload)
{
    // 0x82 主状态帧里包含了示教页真正可依赖的一部分运行数据。
    // 这里只拆协议中已经明确确认的字段，不把原示教器里的本地 UI 流程状态误当成回包状态。
    state.teachAtHomeKnown = payload.size() > 76;
    state.teachAtHome = readBool(payload, 76);
    state.teachCurrentAngle = static_cast<qint32>(readBe16(payload, 94));
    state.teachGlobalStep = readU8(payload, 106);
    state.teachRobotCycleCount = readU8(payload, 111);
    state.teachWholeCycleCount = readU8(payload, 112);
    state.teachLptVTargetCapture = static_cast<qint32>(readBe32(payload, 114));
    state.teachHostVTargetCapture = static_cast<qint32>(readBe32(payload, 118));
    state.teachLptHTargetCapture = static_cast<qint32>(readBe32(payload, 122));
    state.teachHostHTargetCapture = static_cast<qint32>(readBe32(payload, 126));
    state.teachTp1VCapture = static_cast<qint32>(readBe32(payload, 154));
    state.teachTp1HCapture = static_cast<qint32>(readBe32(payload, 158));
    state.configValues.insert(QStringLiteral("plate_current_encode"), QString::number(readBe32(payload, 82)));
    state.configValues.insert(QStringLiteral("robot_v_current_encode"), QString::number(readBe32(payload, 86)));
    state.configValues.insert(QStringLiteral("robot_h_current_encode"), QString::number(readBe32(payload, 90)));
    state.configValues.insert(QStringLiteral("robot_lpt_v_encode"), QString::number(readBe32(payload, 114)));
    state.configValues.insert(QStringLiteral("robot_host_v_encode"), QString::number(readBe32(payload, 118)));
    state.configValues.insert(QStringLiteral("robot_lpt_h_encode"), QString::number(readBe32(payload, 122)));
    state.configValues.insert(QStringLiteral("robot_host_h_encode"), QString::number(readBe32(payload, 126)));
    state.configValues.insert(QStringLiteral("main_version"), QString::number(readLe32(payload, 130)));
    state.configValues.insert(QStringLiteral("robot_version"), QString::number(readLe32(payload, 134)));
    state.configValues.insert(QStringLiteral("ud_version"), QString::number(readLe32(payload, 138)));
    state.configValues.insert(QStringLiteral("arm_version"), QString::number(readLe32(payload, 142)));
    state.configValues.insert(QStringLiteral("gripper_version"), QString::number(readLe32(payload, 146)));
    state.configValues.insert(QStringLiteral("dm_version"), QString::number(readLe32(payload, 150)));
    state.configValues.insert(QStringLiteral("robot_tp_v_encode"), QString::number(readBe32(payload, 154)));
    state.configValues.insert(QStringLiteral("robot_tp_h_encode"), QString::number(readBe32(payload, 158)));
    state.configValues.insert(QStringLiteral("platform_version"), QString::number(readBe32(payload, 162)));
    state.configValues.insert(QStringLiteral("rfid_version"), QString::number(readBe32(payload, 166)));
    state.configValues.insert(QStringLiteral("shell_version"), QString::number(readBe32(payload, 170)));
    // 主板源码里的 177/181 是整帧下标，这里 readBe32 读的是 payload，
    // 需要减去帧头的 3 个字节，因此实际 payload 偏移是 174/178。
    state.configValues.insert(QStringLiteral("robot_weight_h_encode"), QString::number(readBe32(payload, 174)));
    state.configValues.insert(QStringLiteral("robot_weight_v_encode"), QString::number(readBe32(payload, 178)));
    // 与主板 app_Teach.c 的 gArray_StatusReportToTeachMachine[185..196] 对齐。
    state.configValues.insert(QStringLiteral("robot_weight_l1_encode"), QString::number(readBe32(payload, 182)));
    state.configValues.insert(QStringLiteral("robot_weight_l2_encode"), QString::number(readBe32(payload, 186)));
    state.configValues.insert(QStringLiteral("robot_weight_l3_encode"), QString::number(readBe32(payload, 190)));
}
}

DeviceService::DeviceService(QObject *parent)
    : QObject(parent)
{
    connect(&m_serialManager, &SerialPortManager::bytesReceived, this, &DeviceService::onBytesReceived);
    connect(&m_serialManager, &SerialPortManager::connectionChanged, this, &DeviceService::onPortConnectionChanged);
    connect(&m_serialManager, &SerialPortManager::errorOccurred, this, &DeviceService::onPortError);

    m_pollTimer.setInterval(500);
    connect(&m_pollTimer, &QTimer::timeout, this, &DeviceService::requestStatus);
}

const DeviceState &DeviceService::state() const
{
    return m_state;
}

QList<QSerialPortInfo> DeviceService::availablePorts() const
{
    return m_serialManager.availablePorts();
}

bool DeviceService::connectPort(const QString &portName, qint32 baudRate)
{
    const bool ok = m_serialManager.open(portName, baudRate);
    if (ok) {
        m_state.connectionName = portName;
        m_state.connected = true;
        m_state.lastUpdated = QDateTime::currentDateTime();
        emitState();
        QTimer::singleShot(150, this, [this]() {
            if (isConnected()) {
                requestConfigSnapshot();
            }
        });
    }
    return ok;
}

void DeviceService::disconnectPort()
{
    setPollingEnabled(false);
    m_serialManager.close();
}

bool DeviceService::isConnected() const
{
    return m_serialManager.isOpen();
}

bool DeviceService::sendFrame(const QByteArray &frame, const QString &summary)
{
    const bool ok = m_serialManager.writeFrame(frame);
    if (ok) {
        ++m_state.framesSent;
        m_state.lastUpdated = QDateTime::currentDateTime();
        QString traceLine = QStringLiteral("[TX] %1").arg(FrameCodec::toHex(frame));
        if (!summary.isEmpty()) {
            m_state.lastFrameSummary = summary;
            traceLine.append(QStringLiteral(" | %1").arg(summary));
        }
        appendSerialTrace(traceLine);
        emitState();
    }
    return ok;
}

void DeviceService::clearSerialTrace()
{
    m_state.serialTraceLines.clear();
    m_state.lastUpdated = QDateTime::currentDateTime();
    emitState();
}

void DeviceService::requestStatus()
{
    sendFrame(DeviceCommands::requestStatus(), QStringLiteral("Request status"));
}

void DeviceService::requestFunctionStatus()
{
    sendFrame(DeviceCommands::requestFunctionStatus(), QStringLiteral("Request function status"));
}

void DeviceService::requestConfigCore()
{
    sendFrame(DeviceCommands::requestConfigCore(), QStringLiteral("Request config core"));
}

void DeviceService::requestConfigAdvanced()
{
    sendFrame(DeviceCommands::requestConfigAdvanced(), QStringLiteral("Request config advanced"));
}

void DeviceService::requestConfigNetwork()
{
    sendFrame(DeviceCommands::requestConfigNetwork(), QStringLiteral("Request config network"));
}

void DeviceService::requestConfigSnapshot()
{
    if (!isConnected()) {
        return;
    }

    requestConfigCore();
    QTimer::singleShot(80, this, [this]() {
        if (isConnected()) {
            requestConfigAdvanced();
        }
    });
    QTimer::singleShot(120, this, [this]() {
        if (isConnected()) {
            requestFunctionStatus();
        }
    });
    QTimer::singleShot(160, this, [this]() {
        if (isConnected()) {
            requestConfigNetwork();
        }
    });
    QTimer::singleShot(200, this, [this]() {
        if (isConnected()) {
            requestTeachT1Page();
        }
    });
    QTimer::singleShot(240, this, [this]() {
        if (isConnected()) {
            sendFrame(DeviceCommands::requestTeachT2Page(), QStringLiteral("Request teach T2 page"));
        }
    });
}

void DeviceService::requestTeachT1Page()
{
    sendFrame(DeviceCommands::requestTeachT1Page(), QStringLiteral("Request robot T1 snapshot"));
}

void DeviceService::requestDebugStrings()
{
    sendFrame(DeviceCommands::requestDebugStrings(), QStringLiteral("Request debug strings"));
}

void DeviceService::requestGlobalErrors()
{
    sendFrame(DeviceCommands::requestGlobalErrors(), QStringLiteral("Request global errors"));
}

void DeviceService::emergencyStop()
{
    sendFrame(DeviceCommands::emergencyStop(), QStringLiteral("Emergency stop"));
}

void DeviceService::robotUpToLimit()
{
    sendFrame(DeviceCommands::robotUpToLimit(), QStringLiteral("Robot Up ToLimit"));
}

void DeviceService::robotDownToLimit()
{
    sendFrame(DeviceCommands::robotDownToLimit(), QStringLiteral("Robot Down ToLimit"));
}

void DeviceService::robotToCst()
{
    sendFrame(DeviceCommands::robotToCst(), QStringLiteral("Robot To CST"));
}

void DeviceService::robotToHost()
{
    sendFrame(DeviceCommands::robotToHost(), QStringLiteral("Robot To Host"));
}

void DeviceService::robotHomeHorizontal()
{
    sendFrame(DeviceCommands::robotHomeHorizontal(), QStringLiteral("Robot Home Horizontal"));
}

void DeviceService::robotHomeVertical()
{
    sendFrame(DeviceCommands::robotHomeVertical(), QStringLiteral("Robot Home Vertical"));
}

void DeviceService::robotPause()
{
    // 机械臂暂停只停止当前自由模式动作，不等同于整机急停。
    sendFrame(DeviceCommands::robotPause(), QStringLiteral("Robot Pause"));
}

void DeviceService::plateHalfUp()
{
    sendFrame(DeviceCommands::plateHalfUp(), QStringLiteral("Plate Half Up"));
}

void DeviceService::plateHalfDown()
{
    sendFrame(DeviceCommands::plateHalfDown(), QStringLiteral("Plate Half Down"));
}

void DeviceService::platePause()
{
    sendFrame(DeviceCommands::platePause(), QStringLiteral("Plate Pause"));
}

void DeviceService::plateUp()
{
    sendFrame(DeviceCommands::plateUp(), QStringLiteral("Plate Up"));
}

void DeviceService::plateDown()
{
    sendFrame(DeviceCommands::plateDown(), QStringLiteral("Plate Down"));
}

void DeviceService::cstLaserOn()
{
    sendFrame(DeviceCommands::cstLaserOn(), QStringLiteral("CST Laser On"));
}

void DeviceService::cstLaserOff()
{
    sendFrame(DeviceCommands::cstLaserOff(), QStringLiteral("CST Laser Off"));
}

void DeviceService::protrusionLaserOn()
{
    sendFrame(DeviceCommands::protrusionLaserOn(), QStringLiteral("Protrusion Laser On"));
}

void DeviceService::protrusionLaserOff()
{
    sendFrame(DeviceCommands::protrusionLaserOff(), QStringLiteral("Protrusion Laser Off"));
}

void DeviceService::waferLaserOn()
{
    sendFrame(DeviceCommands::waferLaserOn(), QStringLiteral("Wafer Laser On"));
}

void DeviceService::waferLaserOff()
{
    sendFrame(DeviceCommands::waferLaserOff(), QStringLiteral("Wafer Laser Off"));
}

void DeviceService::armRotatePositive()
{
    sendFrame(DeviceCommands::armRotatePositive(), QStringLiteral("Arm Rotate Positive"));
}

void DeviceService::armRotateNegative()
{
    sendFrame(DeviceCommands::armRotateNegative(), QStringLiteral("Arm Rotate Negative"));
}

void DeviceService::gripperOpen()
{
    sendFrame(DeviceCommands::gripperOpen(), QStringLiteral("Gripper Open"));
}

void DeviceService::gripperClose()
{
    sendFrame(DeviceCommands::gripperClose(), QStringLiteral("Gripper Close"));
}

void DeviceService::endToOrigin()
{
    sendFrame(DeviceCommands::endToOrigin(), QStringLiteral("End To Origin"));
}

void DeviceService::endToTranslation()
{
    sendFrame(DeviceCommands::endToTranslation(), QStringLiteral("End To Translation"));
}

void DeviceService::shellLock()
{
    sendFrame(DeviceCommands::shellLock(), QStringLiteral("Shell Lock"));
}

void DeviceService::shellUnlock()
{
    sendFrame(DeviceCommands::shellUnlock(), QStringLiteral("Shell Unlock"));
}

void DeviceService::doorLock()
{
    sendFrame(DeviceCommands::doorLock(), QStringLiteral("Door Lock"));
}

void DeviceService::doorUnlock()
{
    sendFrame(DeviceCommands::doorUnlock(), QStringLiteral("Door Unlock"));
}

void DeviceService::interlockEnable()
{
    sendFrame(DeviceCommands::interlockEnable(), QStringLiteral("Interlock Enable"));
}

void DeviceService::interlockDisable()
{
    sendFrame(DeviceCommands::interlockDisable(), QStringLiteral("Interlock Disable"));
}

void DeviceService::interlockHostSelect()
{
    sendFrame(DeviceCommands::interlockHostSelect(), QStringLiteral("Interlock Host Select"));
}

void DeviceService::robotLoadUnloadCycle()
{
    sendFrame(DeviceCommands::robotLoadUnloadCycle(), QStringLiteral("Robot Load Unload Cycle"));
}

void DeviceService::loadCycle()
{
    sendFrame(DeviceCommands::loadCycle(), QStringLiteral("Load Cycle"));
}

void DeviceService::unloadCycle()
{
    sendFrame(DeviceCommands::unloadCycle(), QStringLiteral("Unload Cycle"));
}

void DeviceService::loadUnloadCycle()
{
    sendFrame(DeviceCommands::loadUnloadCycle(), QStringLiteral("Load Unload Cycle"));
}

void DeviceService::processHome()
{
    sendFrame(DeviceCommands::processHome(), QStringLiteral("Process Home"));
}

void DeviceService::processLoad()
{
    sendFrame(DeviceCommands::processLoad(), QStringLiteral("Process Load"));
}

void DeviceService::processUnload()
{
    sendFrame(DeviceCommands::processUnload(), QStringLiteral("Process Unload"));
}

void DeviceService::cycleStart()
{
    robotLoadUnloadCycle();
}

void DeviceService::cycleStop()
{
    loadUnloadCycle();
}

void DeviceService::robotLoadOnly()
{
    sendFrame(DeviceCommands::robotLoadOnly(), QStringLiteral("Robot Load Only"));
}

void DeviceService::robotUnloadOnly()
{
    sendFrame(DeviceCommands::robotUnloadOnly(), QStringLiteral("Robot Unload Only"));
}

void DeviceService::mappingEnable()
{
    sendFrame(DeviceCommands::mappingEnable(), QStringLiteral("Mapping Enable"));
}

void DeviceService::mappingStart()
{
    if (sendFrame(DeviceCommands::mappingStart(), QStringLiteral("Mapping Start"))) {
        QTimer::singleShot(3000, this, [this]() {
            if (isConnected()) {
                requestMappingResult();
            }
        });
    }
}

void DeviceService::requestMappingResult()
{
    sendFrame(DeviceCommands::requestMappingResult(), QStringLiteral("Read Mapping Result"));
}

void DeviceService::pioReadyHigh()
{
    sendFrame(DeviceCommands::pioReadyHigh(), QStringLiteral("PIO Ready High"));
}

void DeviceService::pioReadyLow()
{
    sendFrame(DeviceCommands::pioReadyLow(), QStringLiteral("PIO Ready Low"));
}

void DeviceService::pioUnloadInProgressHigh()
{
    sendFrame(DeviceCommands::pioUnloadInProgressHigh(), QStringLiteral("PIO Unload In Progress High"));
}

void DeviceService::pioUnloadInProgressLow()
{
    sendFrame(DeviceCommands::pioUnloadInProgressLow(), QStringLiteral("PIO Unload In Progress Low"));
}

void DeviceService::pioPodInPlaceHigh()
{
    sendFrame(DeviceCommands::pioPodInPlaceHigh(), QStringLiteral("PIO POD In Place High"));
}

void DeviceService::pioPodInPlaceLow()
{
    sendFrame(DeviceCommands::pioPodInPlaceLow(), QStringLiteral("PIO POD In Place Low"));
}

void DeviceService::pioManualModeHigh()
{
    sendFrame(DeviceCommands::pioManualModeHigh(), QStringLiteral("PIO Manual Mode High"));
}

void DeviceService::pioManualModeLow()
{
    sendFrame(DeviceCommands::pioManualModeLow(), QStringLiteral("PIO Manual Mode Low"));
}

void DeviceService::pioSO1High()
{
    sendFrame(DeviceCommands::pioSO1High(), QStringLiteral("PIO S_O_1 High"));
}

void DeviceService::pioSO1Low()
{
    sendFrame(DeviceCommands::pioSO1Low(), QStringLiteral("PIO S_O_1 Low"));
}

void DeviceService::pioSO2High()
{
    sendFrame(DeviceCommands::pioSO2High(), QStringLiteral("PIO S_O_2 High"));
}

void DeviceService::pioSO2Low()
{
    sendFrame(DeviceCommands::pioSO2Low(), QStringLiteral("PIO S_O_2 Low"));
}

void DeviceService::setSensorPolarity(qint32 sensorType, bool pnp)
{
    const quint8 normalizedType = static_cast<quint8>(qBound<qint32>(1, sensorType, 5));
    const QString key = sensorPolarityKey(normalizedType);
    const QString label = sensorPolarityLabel(normalizedType);
    const QString modeText = pnp ? QStringLiteral("PNP") : QStringLiteral("NPN");

    if (sendFrame(DeviceCommands::setSensorPolarity(normalizedType, pnp),
                  QStringLiteral("Set %1 Sensor Polarity %2").arg(label, modeText))) {
        if (!key.isEmpty()) {
            m_state.configValues.insert(key, modeText);
        }
        m_state.lastFrameSummary = QStringLiteral("%1 sensor polarity set to %2").arg(label, modeText);
        emitState();
    }
}

void DeviceService::setTagRfMode(bool rfMode)
{
    const QString modeText = rfMode ? QStringLiteral("RF") : QStringLiteral("TAG");
    if (sendFrame(DeviceCommands::setTagRfMode(rfMode),
                  QStringLiteral("Set Communication Mode %1").arg(modeText))) {
        m_state.configValues.insert(QStringLiteral("sensor_tag_rf_mode"), modeText);
        m_state.lastFrameSummary = QStringLiteral("Communication mode set to %1").arg(modeText);
        emitState();
    }
}

void DeviceService::writeInt32Parameter(qint32 serial, qint32 parameterId, qint32 value, const QString &summary)
{
    const quint8 normalizedSerial = static_cast<quint8>(qBound<qint32>(0, serial, 0xFF));
    const quint8 normalizedParameterId = static_cast<quint8>(qBound<qint32>(0, parameterId, 0xFF));

    QString effectiveSummary = summary;
    if (effectiveSummary.isEmpty()) {
        effectiveSummary = QStringLiteral("Write Int32 Parameter 0x%1/0x%2")
                               .arg(normalizedSerial, 2, 16, QLatin1Char('0'))
                               .arg(normalizedParameterId, 2, 16, QLatin1Char('0'));
    }

    if (sendFrame(DeviceCommands::setSpecialInt32Parameter(normalizedSerial, normalizedParameterId, value), effectiveSummary)) {
        const QString key = configKeyForParameter(normalizedSerial, normalizedParameterId);
        if (!key.isEmpty()) {
            m_state.configValues.insert(key, QString::number(value));
            emitState();
        }
    }
}

void DeviceService::writeBytesParameter(qint32 serial, qint32 parameterId, const QByteArray &valueBytes, const QString &summary)
{
    const quint8 normalizedSerial = static_cast<quint8>(qBound<qint32>(0, serial, 0xFF));
    const quint8 normalizedParameterId = static_cast<quint8>(qBound<qint32>(0, parameterId, 0xFF));
    QByteArray normalizedBytes = valueBytes.left(4);
    while (normalizedBytes.size() < 4) {
        normalizedBytes.append('\0');
    }

    QString effectiveSummary = summary;
    if (effectiveSummary.isEmpty()) {
        effectiveSummary = QStringLiteral("Write Bytes Parameter 0x%1/0x%2")
                               .arg(normalizedSerial, 2, 16, QLatin1Char('0'))
                               .arg(normalizedParameterId, 2, 16, QLatin1Char('0'));
    }

    sendFrame(DeviceCommands::setSpecialBytesParameter(normalizedSerial, normalizedParameterId, normalizedBytes), effectiveSummary);
}

void DeviceService::writePurgeParameter(qint32 parameterId, qint32 value, const QString &summary)
{
    const quint16 normalizedParameterId = static_cast<quint16>(qBound<qint32>(0, parameterId, 0xFFFF));

    QString effectiveSummary = summary;
    if (effectiveSummary.isEmpty()) {
        effectiveSummary = QStringLiteral("Set Purge %1").arg(decodePurgeParameterName(normalizedParameterId));
    }

    if (normalizedParameterId == 0x000B ||
        normalizedParameterId == 0x000C ||
        normalizedParameterId == 0x000D ||
        normalizedParameterId == 0x000E) {
        sendFrame(DeviceCommands::setPurgeParameterInt32(normalizedParameterId, value), effectiveSummary);
        return;
    }

    const qint16 normalizedValue = static_cast<qint16>(qBound<qint32>(-32768, value, 32767));
    sendFrame(DeviceCommands::setPurgeParameter(normalizedParameterId, normalizedValue), effectiveSummary);
}

void DeviceService::requestPurgeData(qint32 functionCode)
{
    const quint8 normalizedFunctionCode = static_cast<quint8>(qBound<qint32>(0, functionCode, 3));
    sendFrame(
        DeviceCommands::requestPurgeData(normalizedFunctionCode),
        QStringLiteral("Request Purge FSR FC=%1").arg(normalizedFunctionCode));
}

void DeviceService::setPurgeEnabled(bool enabled)
{
    sendFrame(
        DeviceCommands::setPurgeEnabled(enabled),
        enabled ? QStringLiteral("Enable Purge") : QStringLiteral("Disable Purge"));
}

void DeviceService::controlPurgeWeigh(qint32 actionCode, const QString &summary)
{
    // 界面层只传动作码，这里统一收口成 0xA4 二进制协议。
    const quint8 normalizedAction = static_cast<quint8>(qBound<qint32>(1, actionCode, 6));
    QString effectiveSummary = summary;
    if (effectiveSummary.isEmpty()) {
        effectiveSummary = QStringLiteral("Purge Weigh %1").arg(decodePurgeWeighActionName(normalizedAction));
    }

    sendFrame(DeviceCommands::purgeWeighControl(normalizedAction), effectiveSummary);
}

void DeviceService::setBaseHeightDifference(qint32 value)
{
    writeInt32Parameter(0x98, 0x01, value, QStringLiteral("Set BaseHeightDifference"));
}

void DeviceService::setDoorLockAngle(qint32 value)
{
    writeInt32Parameter(0x98, 0x02, value, QStringLiteral("Set DoorLockAngle"));
}

void DeviceService::setDoorUnlockAngle(qint32 value)
{
    writeInt32Parameter(0x98, 0x03, value, QStringLiteral("Set DoorUnlockAngle"));
}

void DeviceService::setRSteeringV(qint32 value)
{
    // 当前主板 ParameterSetHandle 没有 0x04 分支，函数仅保留兼容旧调用。
    writeInt32Parameter(0x83, 0x04, value, QStringLiteral("Set RSteering_V_Angle"));
}

void DeviceService::setRSteeringH(qint32 value)
{
    // 当前主板 ParameterSetHandle 没有 0x05 分支，函数仅保留兼容旧调用。
    writeInt32Parameter(0x83, 0x05, value, QStringLiteral("Set RSteering_H_Angle"));
}

void DeviceService::setE84Mode(qint32 value)
{
    const qint32 normalizedValue = value == 0 ? 0 : 1;
    if (sendFrame(DeviceCommands::setE84Mode(normalizedValue), QStringLiteral("Set E84 Mode"))) {
        m_state.e84ModeKnown = true;
        m_state.e84Mode = normalizedValue;
        m_state.lastFrameSummary = QStringLiteral("E84 mode set to %1")
                                       .arg(normalizedValue == 0 ? QStringLiteral("Manual") : QStringLiteral("Auto"));
        emitState();
    }
}

void DeviceService::teachSweepPause(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepPause, QStringLiteral("Teach Sweep Pause"));
}

void DeviceService::teachSweepLeftContinue(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepLeftContinue, QStringLiteral("Teach Sweep Left Continue"));
}

void DeviceService::teachSweepLeftStep(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepLeftStep, QStringLiteral("Teach Sweep Left Step"));
}

void DeviceService::teachSweepRightContinue(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepRightContinue, QStringLiteral("Teach Sweep Right Continue"));
}

void DeviceService::teachSweepRightStep(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepRightStep, QStringLiteral("Teach Sweep Right Step"));
}

void DeviceService::teachSweepSaveHostTp(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepSaveHostTp, QStringLiteral("Teach Sweep Save HOST TP"));
}

void DeviceService::teachSweepSaveLptTp(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepSaveLptTp, QStringLiteral("Teach Sweep Save LPT TP"));
}

void DeviceService::teachSweepSaveHome(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepSaveHome, QStringLiteral("Teach Sweep Save Home"));
}

void DeviceService::teachSweepSaveTarget(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepSaveTarget, QStringLiteral("Teach Sweep Save Target"));
}

void DeviceService::teachSweepFindReferenceZero(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepFindReferenceZero, QStringLiteral("Teach Sweep Find Reference Zero"));
}

void DeviceService::teachSweepToHome(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepToHome, QStringLiteral("Teach Sweep To Home"));
}

void DeviceService::teachSweepToTarget(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepToTarget, QStringLiteral("Teach Sweep To Target"));
}

void DeviceService::teachSweepToLptTp(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepToLptTp, QStringLiteral("Teach Sweep To LPT TP"));
}

void DeviceService::teachSweepToHostTp(qint32 teachTurnMode)
{
    sendTeachTurnCommand(teachTurnMode, &DeviceCommands::teachSweepToHostTp, QStringLiteral("Teach Sweep To HOST TP"));
}

void DeviceService::teachSpA1()
{
    sendFrame(DeviceCommands::teachSpA1(), QStringLiteral("Teach SP A1"));
}

void DeviceService::teachSpA2()
{
    sendFrame(DeviceCommands::teachSpA2(), QStringLiteral("Teach SP A2"));
}

void DeviceService::teachSpB1()
{
    sendFrame(DeviceCommands::teachSpB1(), QStringLiteral("Teach SP B1"));
}

void DeviceService::teachSpB2()
{
    sendFrame(DeviceCommands::teachSpB2(), QStringLiteral("Teach SP B2"));
}

void DeviceService::teachSpC1()
{
    sendFrame(DeviceCommands::teachSpC1(), QStringLiteral("Teach SP C1"));
}

void DeviceService::teachSpC2()
{
    sendFrame(DeviceCommands::teachSpC2(), QStringLiteral("Teach SP C2"));
}

void DeviceService::teachSpK1()
{
    sendFrame(DeviceCommands::teachSpK1(), QStringLiteral("Teach SP K1"));
}

void DeviceService::teachSpK2()
{
    sendFrame(DeviceCommands::teachSpK2(), QStringLiteral("Teach SP K2"));
}

void DeviceService::teachSpN1()
{
    sendFrame(DeviceCommands::teachSpN1(), QStringLiteral("Teach SP N1"));
}

void DeviceService::teachSpN2()
{
    sendFrame(DeviceCommands::teachSpN2(), QStringLiteral("Teach SP N2"));
}

void DeviceService::teachSpN3()
{
    sendFrame(DeviceCommands::teachSpN3(), QStringLiteral("Teach SP N3"));
}

void DeviceService::teachSpN4()
{
    sendFrame(DeviceCommands::teachSpN4(), QStringLiteral("Teach SP N4"));
}

void DeviceService::teachSpN5()
{
    sendFrame(DeviceCommands::teachSpN5(), QStringLiteral("Teach SP N5"));
}

void DeviceService::teachVcRecord()
{
    sendFrame(DeviceCommands::teachVcRecord(), QStringLiteral("Teach VC Record"));
}

void DeviceService::teachHcRecord()
{
    sendFrame(DeviceCommands::teachHcRecord(), QStringLiteral("Teach HC Record"));
}

void DeviceService::teachVhRecord()
{
    sendFrame(DeviceCommands::teachVhRecord(), QStringLiteral("Teach VH Record"));
}

void DeviceService::teachHhRecord()
{
    sendFrame(DeviceCommands::teachHhRecord(), QStringLiteral("Teach HH Record"));
}

void DeviceService::teachArmUpRotate()
{
    sendFrame(DeviceCommands::teachArmUpRotate(), QStringLiteral("Teach Arm Up Rotate"));
}

void DeviceService::teachArmDownRotate()
{
    sendFrame(DeviceCommands::teachArmDownRotate(), QStringLiteral("Teach Arm Down Rotate"));
}

void DeviceService::teachWeightPoint()
{
    // 称重点位示教只负责触发主控进入对应流程，完成后再主动补一次状态和原始页读取。
    if (sendFrame(DeviceCommands::teachWeightPoint(), QStringLiteral("Teach Weight Point"))) {
        m_state.lastFrameSummary = QStringLiteral("Weight teach command sent");
        emitState();

        const QList<int> retryDelaysMs = {400, 1000, 1800, 2600};
        for (const int delayMs : retryDelaysMs) {
            QTimer::singleShot(delayMs, this, [this, delayMs]() {
                if (!isConnected()) {
                    return;
                }

                requestStatus();

                QTimer::singleShot(120, this, [this, delayMs]() {
                    if (!isConnected()) {
                        return;
                    }

                    requestTeachT1Page();
                    m_state.lastFrameSummary =
                        QStringLiteral("Weight teach follow-up read at %1 ms").arg(delayMs);
                    emitState();
                });
            });
        }
    }
}

void DeviceService::setPollingEnabled(bool enabled)
{
    if (enabled && isConnected()) {
        m_pollTimer.start();
    } else {
        m_pollTimer.stop();
    }
}

void DeviceService::onBytesReceived(const QByteArray &bytes)
{
    // 串口层只负责把原始字节往上抛，这里统一做组帧、记录 RX 日志和分发解析。
    m_frameCodec.appendBytes(bytes);
    const QList<DeviceFrame> frames = m_frameCodec.takeFrames();
    for (const DeviceFrame &frame : frames) {
        ++m_state.framesReceived;
        m_state.lastRawFrame = frame.raw;
        m_state.lastUpdated = QDateTime::currentDateTime();
        appendSerialTrace(
            QStringLiteral("[RX] serial=0x%1 len=%2 | %3")
                .arg(frame.serial, 2, 16, QLatin1Char('0'))
                .arg(frame.raw.size())
                .arg(FrameCodec::toHex(frame.raw))
                .toUpper());
        processFrame(frame);
    }
    emitState();
}

void DeviceService::onPortConnectionChanged(bool connected)
{
    m_state.connected = connected;
    if (!connected) {
        m_state.connectionName.clear();
    }
    m_state.lastUpdated = QDateTime::currentDateTime();
    emitState();
}

void DeviceService::onPortError(const QString &message)
{
    appendSerialTrace(QStringLiteral("[ERR] %1").arg(message));
    emit errorRaised(message);
}

void DeviceService::appendSerialTrace(const QString &line)
{
    constexpr int kMaxTraceLines = 500;
    m_state.serialTraceLines.append(line);
    while (m_state.serialTraceLines.size() > kMaxTraceLines) {
        m_state.serialTraceLines.removeFirst();
    }
}

void DeviceService::emitState()
{
    emit stateChanged(m_state);
}

void DeviceService::processFrame(const DeviceFrame &frame)
{
    // 串口命令号就是回包类型，统一在这里做总分发。
    switch (frame.serial) {
    case 0x82:
        parseStatusFrame(frame);
        break;
    case 0x96:
        parseFunctionStatusFrame(frame);
        break;
    case 0x97:
        parseConfigCoreFrame(frame);
        break;
    case 0x99:
        parseTeachT1Frame(frame);
        break;
    case 0x9C:
        parseTeachT2Frame(frame);
        break;
    case 0x9E:
        parseConfigAdvancedFrame(frame);
        break;
    case 0x9F:
        parseConfigNetworkFrame(frame);
        break;
    case 0x98:
        parsePurgeParameterAck(frame);
        break;
    case 0xA1:
        parsePurgeReadFrame(frame);
        break;
    case 0xA3:
        parsePurgeEnableAck(frame);
        break;
    case 0xA4:
        parsePurgeWeighControlAck(frame);
        break;
    case 0x83:
        parseMappingFrame(frame);
        break;
    case 0x9B:
        parseRobotRawPage1Frame(frame);
        break;
    case 0x84:
        parseDebugStringFrame(frame);
        break;
    case 0x93:
        parseFlashStatusFrame(frame);
        break;
    case 0x94:
        parseGlobalErrorFrame(frame);
        break;
    default:
        m_state.lastFrameSummary = QStringLiteral("Unhandled frame 0x%1")
                                       .arg(frame.serial, 2, 16, QLatin1Char('0'))
                                       .toUpper();
        break;
    }
}

void DeviceService::parseStatusFrame(const DeviceFrame &frame)
{
    // 0x82 是主状态帧，包含大量布尔状态和关键运行指标。
    m_state.lastStatusPayload = frame.payload;
    m_state.globalCounter = readLe32(frame.payload, 0);
    m_state.statusFlags = buildStatusFlags(frame.payload);
    m_state.metrics = buildMetrics(frame.payload);
    updateTeachProtocolStateClean(m_state, frame.payload);
    m_state.lastFrameSummary =
        QStringLiteral("Status updated: counter=%1, flags=%2, metrics=%3, WeightH=%4, WeightV=%5, WeightL1=%6, WeightL2=%7, WeightL3=%8")
            .arg(m_state.globalCounter)
            .arg(m_state.statusFlags.size())
            .arg(m_state.metrics.size())
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_h_encode")))
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_v_encode")))
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_l1_encode")))
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_l2_encode")))
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_l3_encode")));
}

void DeviceService::parseFunctionStatusFrame(const DeviceFrame &frame)
{
    const QByteArray &payload = frame.payload;

    if (payload.size() > 0) {
        m_state.configValues.insert(QStringLiteral("disable_side_sensor"), static_cast<quint8>(payload.at(0)) == 0 ? QStringLiteral("0") : QStringLiteral("1"));
    }
    if (payload.size() > 1) {
        m_state.configValues.insert(QStringLiteral("disable_mapping_alarm"), static_cast<quint8>(payload.at(1)) == 0 ? QStringLiteral("0") : QStringLiteral("1"));
    }
    if (payload.size() > 4) {
        m_state.configValues.insert(QStringLiteral("pio_enabled"), static_cast<quint8>(payload.at(4)) == 0 ? QStringLiteral("0") : QStringLiteral("1"));
    }
    if (payload.size() > 5) {
        m_state.configValues.insert(QStringLiteral("gta_load_mapping_enabled"), static_cast<quint8>(payload.at(5)) == 0 ? QStringLiteral("0") : QStringLiteral("1"));
    }
    if (payload.size() > 6) {
        m_state.configValues.insert(QStringLiteral("single_run_mode"), static_cast<quint8>(payload.at(6)) == 0 ? QStringLiteral("0") : QStringLiteral("1"));
    }
    if (payload.size() > 8) {
        const bool rfMode = static_cast<quint8>(payload.at(8)) != 0;
        m_state.configValues.insert(QStringLiteral("sensor_tag_rf_mode"), rfMode ? QStringLiteral("RF") : QStringLiteral("TAG"));
    }
    if (payload.size() > 9) {
        m_state.configValues.insert(QStringLiteral("e87_mode_enabled"), static_cast<quint8>(payload.at(9)) == 0 ? QStringLiteral("0") : QStringLiteral("1"));
    }

    m_state.lastFrameSummary = QStringLiteral("Function status updated");
}

void DeviceService::parseConfigCoreFrame(const DeviceFrame &frame)
{
    // 0x97 对应基础参数区，偏移与原示教器读取布局保持一致。
    const QByteArray &payload = frame.payload;
    m_state.lastConfigCorePayload = payload;

    m_state.configValues.insert(QStringLiteral("base_height"), QString::number(readBe32(payload, 0)));
    m_state.configValues.insert(QStringLiteral("door_lock"), QString::number(readBe32(payload, 4)));
    m_state.configValues.insert(QStringLiteral("door_unlock"), QString::number(readBe32(payload, 8)));
    m_state.configValues.insert(QStringLiteral("r_steering_v"), QString::number(readBe32(payload, 12)));
    m_state.configValues.insert(QStringLiteral("r_steering_h"), QString::number(readBe32(payload, 16)));
    m_state.configValues.insert(QStringLiteral("wafer_cross_threshold"), QString::number(readBe32(payload, 20)));
    m_state.configValues.insert(QStringLiteral("wafer_pile_threshold"), QString::number(readBe32(payload, 24)));
    m_state.configValues.insert(QStringLiteral("griper_force_th"), QString::number(readBe32(payload, 28)));

    if (payload.size() > 32) {
        m_state.configValues.insert(
            QStringLiteral("type_of_equipment"),
            QString::number(static_cast<quint8>(payload.at(32))));
    }
    if (payload.size() > 33) {
        m_state.configValues.insert(
            QStringLiteral("type_of_cst"),
            QString::number(static_cast<quint8>(payload.at(33))));
    }

    if (payload.size() >= 54) {
        m_state.configValues.insert(QStringLiteral("plate_with_cst_max_speed"), QString::number(readBe32(payload, 48)));
    }
    if (payload.size() >= 58) {
        m_state.configValues.insert(QStringLiteral("plate_with_cst_acc_time"), QString::number(readBe32(payload, 52)));
    }
    if (payload.size() >= 62) {
        m_state.configValues.insert(QStringLiteral("plate_with_cst_dec_time"), QString::number(readBe32(payload, 56)));
    }
    if (payload.size() >= 66) {
        m_state.configValues.insert(QStringLiteral("plate_with_cst_stuck"), QString::number(readBe32(payload, 60)));
    }
    if (payload.size() >= 70) {
        m_state.configValues.insert(QStringLiteral("plate_with_cst_brake"), QString::number(readBe32(payload, 64)));
    }
    if (payload.size() >= 94) {
        m_state.configValues.insert(QStringLiteral("rh_with_cst_max_speed"), QString::number(readBe32(payload, 88)));
    }
    if (payload.size() >= 98) {
        m_state.configValues.insert(QStringLiteral("rh_without_cst_max_speed"), QString::number(readBe32(payload, 92)));
    }
    if (payload.size() >= 102) {
        m_state.configValues.insert(QStringLiteral("rh_with_cst_acc_time"), QString::number(readBe32(payload, 96)));
    }
    if (payload.size() >= 106) {
        m_state.configValues.insert(QStringLiteral("rh_without_cst_acc_time"), QString::number(readBe32(payload, 100)));
    }
    if (payload.size() >= 110) {
        m_state.configValues.insert(QStringLiteral("rh_with_cst_dec_time"), QString::number(readBe32(payload, 104)));
    }
    if (payload.size() >= 114) {
        m_state.configValues.insert(QStringLiteral("rh_without_cst_dec_time"), QString::number(readBe32(payload, 108)));
    }
    if (payload.size() >= 118) {
        m_state.configValues.insert(QStringLiteral("rh_with_cst_stuck"), QString::number(readBe32(payload, 112)));
    }
    if (payload.size() >= 144) {
        m_state.configValues.insert(QStringLiteral("rv_with_cst_max_speed"), QString::number(readBe32(payload, 138)));
    }
    if (payload.size() >= 148) {
        m_state.configValues.insert(QStringLiteral("rv_without_cst_max_speed"), QString::number(readBe32(payload, 142)));
    }
    if (payload.size() >= 152) {
        m_state.configValues.insert(QStringLiteral("rv_with_cst_acc_time"), QString::number(readBe32(payload, 146)));
    }
    if (payload.size() >= 156) {
        m_state.configValues.insert(QStringLiteral("rv_without_cst_acc_time"), QString::number(readBe32(payload, 150)));
    }
    if (payload.size() >= 160) {
        m_state.configValues.insert(QStringLiteral("rv_with_cst_dec_time"), QString::number(readBe32(payload, 154)));
    }
    if (payload.size() >= 164) {
        m_state.configValues.insert(QStringLiteral("rv_without_cst_dec_time"), QString::number(readBe32(payload, 158)));
    }
    if (payload.size() >= 168) {
        m_state.configValues.insert(QStringLiteral("rv_with_cst_stuck"), QString::number(readBe32(payload, 162)));
    }
    if (payload.size() > 176) {
        m_state.configValues.insert(QStringLiteral("motor_type_main"), QString::number((static_cast<quint8>(payload.at(176)) >> 4) & 0x0F));
        m_state.configValues.insert(QStringLiteral("motor_type_rh"), QString::number(static_cast<quint8>(payload.at(176)) & 0x0F));
    }
    if (payload.size() > 177) {
        m_state.configValues.insert(QStringLiteral("motor_type_rv"), QString::number((static_cast<quint8>(payload.at(177)) >> 4) & 0x0F));
        m_state.configValues.insert(QStringLiteral("motor_type_grip"), QString::number(static_cast<quint8>(payload.at(177)) & 0x0F));
    }
    if (payload.size() > 178) {
        m_state.configValues.insert(QStringLiteral("motor_type_planar_rotation"), QString::number((static_cast<quint8>(payload.at(178)) >> 4) & 0x0F));
        m_state.configValues.insert(QStringLiteral("motor_type_flipper"), QString::number(static_cast<quint8>(payload.at(178)) & 0x0F));
    }
    if (payload.size() > 179) {
        m_state.configValues.insert(QStringLiteral("motor_type_translation"), QString::number((static_cast<quint8>(payload.at(179)) >> 4) & 0x0F));
    }
    if (payload.size() >= 184) {
        m_state.configValues.insert(QStringLiteral("dm_speed"), QString::number(readBe32(payload, 178)));
    }
    if (payload.size() >= 188) {
        m_state.configValues.insert(QStringLiteral("gripper_pull_strength"), QString::number(readBe32(payload, 182)));
    }

    m_state.lastFrameSummary = QStringLiteral("Config core updated");
}

void DeviceService::parseTeachT1Frame(const DeviceFrame &frame)
{
    // 0x99 是主板主动上报的 T1 页面，里面包含当前示教界面最需要的手臂点位和称重点位。
    const QByteArray &payload = frame.payload;

    m_state.configValues.insert(QStringLiteral("robot_lpt_v_encode"), QString::number(readBe32(payload, 4)));
    m_state.configValues.insert(QStringLiteral("robot_host_v_encode"), QString::number(readBe32(payload, 8)));
    m_state.configValues.insert(QStringLiteral("robot_lpt_h_encode"), QString::number(readBe32(payload, 12)));
    m_state.configValues.insert(QStringLiteral("robot_host_h_encode"), QString::number(readBe32(payload, 16)));
    m_state.configValues.insert(QStringLiteral("robot_tp_h_encode"), QString::number(readBe32(payload, 20)));
    m_state.configValues.insert(QStringLiteral("robot_tp_v_encode"), QString::number(readBe32(payload, 24)));
    m_state.configValues.insert(QStringLiteral("pro_top_cst6"), QString::number(readBe32(payload, 68)));
    m_state.configValues.insert(QStringLiteral("pro_bottom_cst6"), QString::number(readBe32(payload, 72)));
    m_state.configValues.insert(QStringLiteral("plate_current_encode"), QString::number(readBe32(payload, 76)));
    m_state.configValues.insert(QStringLiteral("robot_h_current_encode"), QString::number(readBe32(payload, 80)));
    m_state.configValues.insert(QStringLiteral("robot_v_current_encode"), QString::number(readBe32(payload, 84)));
    m_state.configValues.insert(QStringLiteral("pro_top_cst8"), QString::number(readBe32(payload, 94)));
    m_state.configValues.insert(QStringLiteral("pro_bottom_cst8"), QString::number(readBe32(payload, 110)));
    m_state.configValues.insert(QStringLiteral("ud_top_encode"), QString::number(readBe32(payload, 114)));
    m_state.configValues.insert(QStringLiteral("ud_current_encode"), QString::number(readBe32(payload, 118)));
    m_state.configValues.insert(QStringLiteral("robot_home_h_encode"), QString::number(readBe32(payload, 122)));
    m_state.configValues.insert(QStringLiteral("robot_home_v_encode"), QString::number(readBe32(payload, 126)));
    m_state.configValues.insert(QStringLiteral("rotation_home_encode"), QString::number(readBe32(payload, 130)));
    m_state.configValues.insert(QStringLiteral("rotation_target_encode"), QString::number(readBe32(payload, 134)));
    m_state.configValues.insert(QStringLiteral("rotation_tp_lpt_encode"), QString::number(readBe32(payload, 138)));
    m_state.configValues.insert(QStringLiteral("rotation_tp_host_encode"), QString::number(readBe32(payload, 142)));
    m_state.configValues.insert(QStringLiteral("m_home_encode"), QString::number(readBe32(payload, 146)));
    m_state.configValues.insert(QStringLiteral("m_target_encode"), QString::number(readBe32(payload, 150)));
    // T1 页里主板定义的是整帧 157/161，这里同样要换算成 payload 154/158。
    m_state.configValues.insert(QStringLiteral("robot_weight_h_encode"), QString::number(readBe32(payload, 154)));
    m_state.configValues.insert(QStringLiteral("robot_weight_v_encode"), QString::number(readBe32(payload, 158)));
    // T1 页面新增称重 L1/L2/L3 点位，对应主板 gArray_ParameterReportTo_T1_page[165..176]。
    m_state.configValues.insert(QStringLiteral("robot_weight_l1_encode"), QString::number(readBe32(payload, 162)));
    m_state.configValues.insert(QStringLiteral("robot_weight_l2_encode"), QString::number(readBe32(payload, 166)));
    m_state.configValues.insert(QStringLiteral("robot_weight_l3_encode"), QString::number(readBe32(payload, 170)));
    // 称重翻转/旋转电机示教点位，主板只在 T1 页 gArray_ParameterReportTo_T1_page[177..180] 上报。
    m_state.configValues.insert(QStringLiteral("robot_weight_r_encode"), QString::number(readBe32(payload, 174)));

    m_state.teachLptVTargetCapture = static_cast<qint32>(readBe32(payload, 4));
    m_state.teachHostVTargetCapture = static_cast<qint32>(readBe32(payload, 8));
    m_state.teachLptHTargetCapture = static_cast<qint32>(readBe32(payload, 12));
    m_state.teachHostHTargetCapture = static_cast<qint32>(readBe32(payload, 16));
    m_state.teachTp1HCapture = static_cast<qint32>(readBe32(payload, 20));
    m_state.teachTp1VCapture = static_cast<qint32>(readBe32(payload, 24));
    m_state.lastFrameSummary =
        QStringLiteral("Robot T1 snapshot updated, WeightH=%1, WeightV=%2, WeightL1=%3, WeightL2=%4, WeightL3=%5, WeightR=%6")
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_h_encode")))
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_v_encode")))
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_l1_encode")))
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_l2_encode")))
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_l3_encode")))
            .arg(m_state.configValues.value(QStringLiteral("robot_weight_r_encode")));
}

void DeviceService::parseTeachT2Frame(const DeviceFrame &frame)
{
    // 0x9C 是主板示教 T2 页面，主要承载 Mapping / Unmapping 相关点位。
    const QByteArray &payload = frame.payload;

    m_state.configValues.insert(QStringLiteral("o_map_top_cst6"), QString::number(readBe32(payload, 0)));
    m_state.configValues.insert(QStringLiteral("o_map_slot0_cst6"), QString::number(readBe32(payload, 4)));
    m_state.configValues.insert(QStringLiteral("o_map_slot24_cst6"), QString::number(readBe32(payload, 8)));
    m_state.configValues.insert(QStringLiteral("o_map_podbase_cst6"), QString::number(readBe32(payload, 12)));
    m_state.configValues.insert(QStringLiteral("o_unmap_slot0_cst6"), QString::number(readBe32(payload, 16)));
    m_state.configValues.insert(QStringLiteral("o_unmap_slot24_cst6"), QString::number(readBe32(payload, 20)));
    m_state.configValues.insert(QStringLiteral("o_unmap_podbase_cst6"), QString::number(readBe32(payload, 24)));
    m_state.configValues.insert(QStringLiteral("o_map_top_cst8"), QString::number(readBe32(payload, 28)));
    m_state.configValues.insert(QStringLiteral("o_map_slot0_cst8"), QString::number(readBe32(payload, 32)));
    m_state.configValues.insert(QStringLiteral("o_map_slot24_cst8"), QString::number(readBe32(payload, 36)));
    m_state.configValues.insert(QStringLiteral("o_map_podbase_cst8"), QString::number(readBe32(payload, 40)));
    m_state.configValues.insert(QStringLiteral("o_map_unload_slot0_cst8"), QString::number(readBe32(payload, 44)));
    m_state.configValues.insert(QStringLiteral("o_map_unload_slot24_cst8"), QString::number(readBe32(payload, 48)));
    m_state.configValues.insert(QStringLiteral("l_map_top_cst6"), QString::number(readBe32(payload, 52)));
    m_state.configValues.insert(QStringLiteral("l_map_slot0_cst6"), QString::number(readBe32(payload, 56)));
    m_state.configValues.insert(QStringLiteral("l_map_slot24_cst6"), QString::number(readBe32(payload, 60)));
    m_state.configValues.insert(QStringLiteral("l_map_podbase_cst6"), QString::number(readBe32(payload, 64)));
    m_state.configValues.insert(QStringLiteral("l_map_unload_slot0_cst6"), QString::number(readBe32(payload, 68)));
    m_state.configValues.insert(QStringLiteral("l_map_unload_slot24_cst6"), QString::number(readBe32(payload, 72)));
    m_state.configValues.insert(QStringLiteral("l_map_unload_podbase_cst6"), QString::number(readBe32(payload, 76)));
    m_state.configValues.insert(QStringLiteral("l_map_top_cst8"), QString::number(readBe32(payload, 80)));
    m_state.configValues.insert(QStringLiteral("l_map_slot0_cst8"), QString::number(readBe32(payload, 84)));
    m_state.configValues.insert(QStringLiteral("l_map_slot24_cst8"), QString::number(readBe32(payload, 88)));
    m_state.configValues.insert(QStringLiteral("l_map_podbase_cst8"), QString::number(readBe32(payload, 92)));
    m_state.configValues.insert(QStringLiteral("l_map_unload_slot0_cst8"), QString::number(readBe32(payload, 96)));
    m_state.configValues.insert(QStringLiteral("l_map_unload_slot24_cst8"), QString::number(readBe32(payload, 100)));

    m_state.lastFrameSummary = QStringLiteral("Teach T2 updated");
}

void DeviceService::parseConfigAdvancedFrame(const DeviceFrame &frame)
{
    // 0x9E 对应扩展/工艺参数区，电机调参字段也在这里按固定偏移回填。
    const QByteArray &payload = frame.payload;
    m_state.lastConfigAdvancedPayload = payload;

    if (payload.size() > 8) {
        m_state.configValues.insert(
            QStringLiteral("cia_switch"),
            QString::number(static_cast<quint8>(payload.at(8))));
    }
    if (payload.size() > 9) {
        m_state.e84ModeKnown = true;
        m_state.e84Mode = static_cast<quint8>(payload.at(9)) == 0 ? 0 : 1;
    }
    if (payload.size() > 10) {
        m_state.configValues.insert(
            QStringLiteral("slot"),
            QString::number(static_cast<quint8>(payload.at(10))));
    }
    if (payload.size() > 11) {
        m_state.configValues.insert(
            QStringLiteral("manufacturer"),
            QString::number(static_cast<quint8>(payload.at(11))));
    }
    if (payload.size() > 12) {
        m_state.configValues.insert(
            QStringLiteral("eap"),
            QString::number(static_cast<quint8>(payload.at(12))));
    }
    if (payload.size() > 13) {
        m_state.configValues.insert(
            QStringLiteral("mnat_bistage"),
            QString::number(static_cast<quint8>(payload.at(13))));
    }

    m_state.lastFrameSummary = QStringLiteral("Config advanced updated");
}

void DeviceService::parseRobotRawPage1Frame(const DeviceFrame &frame)
{
    // 旧示教器的 RAW 第 1 页会把 4 字节整数组按顺序展开。
    // 这里先把需要的称重 H/V 点位提取出来，其余索引后续如有需要可继续扩展。
    const QByteArray &payload = frame.payload;
    constexpr int kRawItemCount = 60;
    if (payload.size() < kRawItemCount * 4) {
        m_state.lastFrameSummary = QStringLiteral("Robot raw page 1 payload too short");
        return;
    }

    auto rawValueAt = [&payload](int index) -> qint32 {
        return static_cast<qint32>(readBe32(payload, index * 4));
    };

    // 按文档约定，21/22 对应 Robot_WEIGHT_H_EncodeValue / Robot_WEIGHT_V_EncodeValue。
    const qint32 weightH = rawValueAt(20);
    const qint32 weightV = rawValueAt(21);
    Q_UNUSED(weightH);
    Q_UNUSED(weightV);
    m_state.lastFrameSummary = QStringLiteral("Robot raw page 1 updated");
}

void DeviceService::parseConfigNetworkFrame(const DeviceFrame &frame)
{
    const QByteArray &payload = frame.payload;
    m_state.lastConfigNetworkPayload = payload;

    const QString mac = formatMac(payload, 0);

    const QString passiveIp = formatIpv4(payload, 6);
    const QString sn = formatIpv4(payload, 10);
    const QString gw = formatIpv4(payload, 14);
    const QString dns = formatIpv4(payload, 18);
    const QString activeIp = formatIpv4(payload, 22);

    if (!passiveIp.isEmpty()) {
        m_state.configValues.insert(QStringLiteral("passive_ip"), passiveIp);
    }
    if (!sn.isEmpty()) {
        m_state.configValues.insert(QStringLiteral("sn"), sn);
    }
    if (!gw.isEmpty()) {
        m_state.configValues.insert(QStringLiteral("gw"), gw);
    }
    if (!dns.isEmpty()) {
        m_state.configValues.insert(QStringLiteral("dns"), dns);
    }
    if (!activeIp.isEmpty()) {
        m_state.configValues.insert(QStringLiteral("active_ip"), activeIp);
    }
    if (!mac.isEmpty()) {
        m_state.configValues.insert(QStringLiteral("mac"), mac);
    }

    if (payload.size() >= 30) {
        m_state.configValues.insert(QStringLiteral("port_id"), QString::number(readBe32(payload, 26)));
    }

    m_state.lastFrameSummary = QStringLiteral("Config network updated");
}

void DeviceService::parsePurgeParameterAck(const DeviceFrame &frame)
{
    const QByteArray &payload = frame.payload;
    if (payload.size() < 4 || static_cast<quint8>(payload.at(0)) != 0xA0) {
        m_state.lastFrameSummary = QStringLiteral("Unhandled 0x98 frame");
        return;
    }

    const quint16 parameterId =
        (static_cast<quint8>(payload.at(1)) << 8) |
        static_cast<quint8>(payload.at(2));
    const quint8 result = static_cast<quint8>(payload.at(3));

    m_state.lastFrameSummary = QStringLiteral("Purge %1 result: %2")
                                   .arg(decodePurgeParameterName(parameterId), decodePurgeResult(result));
}

void DeviceService::parsePurgeReadFrame(const DeviceFrame &frame)
{
    const QByteArray &payload = frame.payload;
    m_state.lastPurgeReadPayload = payload;
    if (payload.size() < 2) {
        m_state.lastFrameSummary = QStringLiteral("Invalid Purge read frame");
        return;
    }

    const quint8 functionCode = static_cast<quint8>(payload.at(0));
    const quint8 result = static_cast<quint8>(payload.at(1));
    const QString key = purgeReadKey(functionCode);

    if (result != 0x00) {
        m_state.configValues.insert(key, QStringLiteral("Read failed"));
        m_state.lastFrameSummary = QStringLiteral("Purge FSR FC=%1 read failed").arg(functionCode);
        return;
    }

    const QString asciiText = QString::fromLatin1(payload.mid(2)).trimmed();
    m_state.configValues.insert(key, asciiText);

    // 不同 FC 对应不同 ASCII 内容，再拆到更细的界面字段中。
    if (functionCode == 0) {
        applyPurgeStatusText(m_state.configValues, asciiText);
    } else if (functionCode == 1) {
        applyPurgeSensorText(m_state.configValues, asciiText);
    } else if (functionCode == 2) {
        applyPurgeConfigText(m_state.configValues, asciiText);
    } else if (functionCode == 3) {
        applyPurgeWeighText(m_state.configValues, asciiText);
    }

    m_state.lastFrameSummary = QStringLiteral("Purge FSR FC=%1 updated").arg(functionCode);
}

void DeviceService::parsePurgeEnableAck(const DeviceFrame &frame)
{
    const QByteArray &payload = frame.payload;
    if (payload.size() < 2) {
        m_state.lastFrameSummary = QStringLiteral("Invalid Purge enable frame");
        return;
    }

    const bool enabled = static_cast<quint8>(payload.at(0)) != 0;
    const quint8 result = static_cast<quint8>(payload.at(1));
    if (result == 0x00) {
        m_state.purgeEnableKnown = true;
        m_state.purgeEnabled = enabled;
        m_state.configValues.insert(QStringLiteral("purge_enable"), enabled ? QStringLiteral("Enabled") : QStringLiteral("Disabled"));
        m_state.lastFrameSummary = enabled ? QStringLiteral("Purge enabled") : QStringLiteral("Purge disabled");
        return;
    }

    m_state.lastFrameSummary = enabled
        ? QStringLiteral("Enable Purge failed")
        : QStringLiteral("Disable Purge failed");
}

void DeviceService::parsePurgeWeighControlAck(const DeviceFrame &frame)
{
    const QByteArray &payload = frame.payload;
    if (payload.size() < 2) {
        m_state.lastFrameSummary = QStringLiteral("Invalid Purge weigh control frame");
        return;
    }

    // 0xA4 回包固定只有动作码和结果码，适合直接显示在摘要栏。
    const quint8 action = static_cast<quint8>(payload.at(0));
    const quint8 result = static_cast<quint8>(payload.at(1));
    m_state.lastFrameSummary = QStringLiteral("Purge %1 result: %2")
                                   .arg(decodePurgeWeighActionName(action), decodePurgeResult(result));
}

void DeviceService::parseMappingFrame(const DeviceFrame &frame)
{
    // 0x83 回包是 Mapping 结果，payload 前 25 字节对应 25 个槽位。
    m_state.lastMappingPayload = frame.payload;
    m_state.mappingSlotRawValues = decodeMappingSlotRawValues(frame.payload);
    m_state.mappingSlotStatuses = decodeMappingSlots(frame.payload);
    m_state.lastFrameSummary = QStringLiteral("Mapping payload updated: slots=%1")
                                   .arg(m_state.mappingSlotStatuses.size());
}

void DeviceService::parseDebugStringFrame(const DeviceFrame &frame)
{
    const QString text = QString::fromLatin1(frame.payload);
    const QStringList parts = text.split('\n', Qt::SkipEmptyParts);
    if (!parts.isEmpty()) {
        m_state.debugLines = parts;
    }
    m_state.lastFrameSummary = QStringLiteral("Debug strings updated");
}

void DeviceService::parseFlashStatusFrame(const DeviceFrame &frame)
{
    if (!frame.payload.isEmpty()) {
        m_state.flashWriteStatus = static_cast<quint8>(frame.payload.at(0));
    }
    m_state.lastFrameSummary = QStringLiteral("Flash status updated");
}

void DeviceService::parseGlobalErrorFrame(const DeviceFrame &frame)
{
    m_state.lastGlobalErrorPayload = frame.payload;
    m_state.errorWord1 = readBe32(frame.payload, 0);
    m_state.errorWord2 = readBe32(frame.payload, 4);
    m_state.activeErrorCodes.clear();
    m_state.historyErrorCodes.clear();
    m_state.errorTotalCount = 0;
    m_state.errorLastCycleCount = 0;
    m_state.errorCurrentCycleCount = 0;
    m_state.errorLastCode = 0;
    m_state.errorCurrentCode = 0;

    appendActiveErrorCodes(m_state.activeErrorCodes, m_state.errorWord1, 0);
    appendActiveErrorCodes(m_state.activeErrorCodes, m_state.errorWord2, 32);

    const QByteArray detail = frame.payload.mid(8);
    if (detail.size() >= 2) {
        m_state.errorTotalCount =
            (static_cast<quint8>(detail.at(0)) << 8) |
            static_cast<quint8>(detail.at(1));
    }
    if (detail.size() >= 3) {
        m_state.errorLastCycleCount = static_cast<quint8>(detail.at(2));
    }
    if (detail.size() >= 4) {
        m_state.errorCurrentCycleCount = static_cast<quint8>(detail.at(3));
    }
    if (detail.size() >= 6) {
        m_state.errorLastCode =
            (static_cast<quint8>(detail.at(4)) << 8) |
            static_cast<quint8>(detail.at(5));
    }
    if (detail.size() >= 8) {
        m_state.errorCurrentCode =
            (static_cast<quint8>(detail.at(6)) << 8) |
            static_cast<quint8>(detail.at(7));
    }

    for (int i = 8; i < detail.size() && i < 68; ++i) {
        const int code = static_cast<quint8>(detail.at(i));
        if (code != 0) {
            m_state.historyErrorCodes.append(code);
        }
    }

    m_state.lastFrameSummary = QStringLiteral("Global errors updated: active=%1, total=%2, current=%3")
                                   .arg(m_state.activeErrorCodes.size())
                                   .arg(m_state.errorTotalCount)
                                   .arg(m_state.errorCurrentCode);
}

bool DeviceService::sendTeachTurnCommand(
    qint32 teachTurnMode,
    QByteArray (*builder)(quint8),
    const QString &summary)
{
    return sendFrame(builder(normalizeTeachTurnMode(teachTurnMode)), summary);
}
