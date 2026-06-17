#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QtGlobal>

struct DeviceStatusFlag
{
    QString key;
    QString label;
    bool value = false;
};

struct DeviceMetric
{
    QString key;
    QString label;
    QString value;
};

struct DeviceState
{
    bool connected = false;
    bool e84ModeKnown = false;
    bool purgeEnableKnown = false;
    bool purgeEnabled = false;
    qint64 framesReceived = 0;
    qint64 framesSent = 0;
    quint32 globalCounter = 0;
    quint32 errorWord1 = 0;
    quint32 errorWord2 = 0;
    quint16 errorTotalCount = 0;
    quint8 errorLastCycleCount = 0;
    quint8 errorCurrentCycleCount = 0;
    quint16 errorLastCode = 0;
    quint16 errorCurrentCode = 0;
    qint32 e84Mode = 0;
    bool teachAtHomeKnown = false;
    bool teachAtHome = false;
    qint32 teachRobotCycleCount = 0;
    qint32 teachWholeCycleCount = 0;
    qint32 teachGlobalStep = 0;
    qint32 teachCurrentAngle = 0;
    qint32 teachLptVTargetCapture = 0;
    qint32 teachHostVTargetCapture = 0;
    qint32 teachLptHTargetCapture = 0;
    qint32 teachHostHTargetCapture = 0;
    qint32 teachTp1VCapture = 0;
    qint32 teachTp1HCapture = 0;
    quint8 flashWriteStatus = 0;
    QByteArray lastConfigCorePayload;
    QByteArray lastConfigAdvancedPayload;
    QByteArray lastConfigNetworkPayload;
    QByteArray lastPurgeReadPayload;
    QByteArray lastStatusPayload;
    QByteArray lastMappingPayload;
    QByteArray lastGlobalErrorPayload;
    QByteArray lastRawFrame;
    QString lastFrameSummary;
    QString connectionName;
    QStringList debugLines;
    QStringList serialTraceLines;
    QHash<QString, QString> configValues;
    QList<int> activeErrorCodes;
    QList<int> historyErrorCodes;
    QList<QString> mappingSlotRawValues;
    QList<int> mappingSlotStatuses;
    QList<DeviceStatusFlag> statusFlags;
    QList<DeviceMetric> metrics;
    QDateTime lastUpdated;
};
