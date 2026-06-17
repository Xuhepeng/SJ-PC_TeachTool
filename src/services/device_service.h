#pragma once

#include <QObject>
#include <QByteArray>
#include <QSerialPortInfo>
#include <QTimer>

#include "models/device_state.h"
#include "protocol/frame_codec.h"
#include "serial/serial_port_manager.h"

class DeviceService : public QObject
{
    Q_OBJECT

public:
    explicit DeviceService(QObject *parent = nullptr);

    const DeviceState &state() const;
    QList<QSerialPortInfo> availablePorts() const;

    bool connectPort(const QString &portName, qint32 baudRate);
    void disconnectPort();
    bool isConnected() const;

    bool sendFrame(const QByteArray &frame, const QString &summary = QString());

public slots:
    void clearSerialTrace();
    void requestStatus();
    void requestFunctionStatus();
    void requestConfigCore();
    void requestConfigAdvanced();
    void requestConfigNetwork();
    void requestConfigSnapshot();
    void requestTeachT1Page();
    void requestDebugStrings();
    void requestGlobalErrors();
    void emergencyStop();

    void robotUpToLimit();
    void robotDownToLimit();
    void robotToCst();
    void robotToHost();
    void robotHomeHorizontal();
    void robotHomeVertical();
    void robotPause();
    void plateHalfUp();
    void plateHalfDown();
    void platePause();
    void plateUp();
    void plateDown();
    void cstLaserOn();
    void cstLaserOff();
    void protrusionLaserOn();
    void protrusionLaserOff();
    void waferLaserOn();
    void waferLaserOff();
    void armRotatePositive();
    void armRotateNegative();
    void gripperOpen();
    void gripperClose();
    void endToOrigin();
    void endToTranslation();
    void shellLock();
    void shellUnlock();
    void doorLock();
    void doorUnlock();
    void interlockEnable();
    void interlockDisable();
    void interlockHostSelect();
    void robotLoadUnloadCycle();
    void loadCycle();
    void unloadCycle();
    void loadUnloadCycle();
    void processHome();
    void processLoad();
    void processUnload();
    void cycleStart();
    void cycleStop();
    void robotLoadOnly();
    void robotUnloadOnly();
    void mappingEnable();
    void mappingStart();
    void requestMappingResult();
    void pioReadyHigh();
    void pioReadyLow();
    void pioUnloadInProgressHigh();
    void pioUnloadInProgressLow();
    void pioPodInPlaceHigh();
    void pioPodInPlaceLow();
    void pioManualModeHigh();
    void pioManualModeLow();
    void pioSO1High();
    void pioSO1Low();
    void pioSO2High();
    void pioSO2Low();
    void setSensorPolarity(qint32 sensorType, bool pnp);
    void setTagRfMode(bool rfMode);

    void writeInt32Parameter(qint32 serial, qint32 parameterId, qint32 value, const QString &summary);
    void writeBytesParameter(qint32 serial, qint32 parameterId, const QByteArray &valueBytes, const QString &summary);
    void writePurgeParameter(qint32 parameterId, qint32 value, const QString &summary);
    void requestPurgeData(qint32 functionCode);
    void setPurgeEnabled(bool enabled);
    void controlPurgeWeigh(qint32 actionCode, const QString &summary);
    void setBaseHeightDifference(qint32 value);
    void setDoorLockAngle(qint32 value);
    void setDoorUnlockAngle(qint32 value);
    void setRSteeringV(qint32 value);
    void setRSteeringH(qint32 value);
    void setE84Mode(qint32 value);
    void teachSweepPause(qint32 teachTurnMode);
    void teachSweepLeftContinue(qint32 teachTurnMode);
    void teachSweepLeftStep(qint32 teachTurnMode);
    void teachSweepRightContinue(qint32 teachTurnMode);
    void teachSweepRightStep(qint32 teachTurnMode);
    void teachSweepSaveHostTp(qint32 teachTurnMode);
    void teachSweepSaveLptTp(qint32 teachTurnMode);
    void teachSweepSaveHome(qint32 teachTurnMode);
    void teachSweepSaveTarget(qint32 teachTurnMode);
    void teachSweepFindReferenceZero(qint32 teachTurnMode);
    void teachSweepToHome(qint32 teachTurnMode);
    void teachSweepToTarget(qint32 teachTurnMode);
    void teachSweepToLptTp(qint32 teachTurnMode);
    void teachSweepToHostTp(qint32 teachTurnMode);
    void teachSpA1();
    void teachSpA2();
    void teachSpB1();
    void teachSpB2();
    void teachSpC1();
    void teachSpC2();
    void teachSpK1();
    void teachSpK2();
    void teachSpN1();
    void teachSpN2();
    void teachSpN3();
    void teachSpN4();
    void teachSpN5();
    void teachVcRecord();
    void teachHcRecord();
    void teachVhRecord();
    void teachHhRecord();
    void teachArmUpRotate();
    void teachArmDownRotate();
    void teachWeightPoint();

    void setPollingEnabled(bool enabled);

signals:
    void stateChanged(const DeviceState &state);
    void errorRaised(const QString &message);

private slots:
    void onBytesReceived(const QByteArray &bytes);
    void onPortConnectionChanged(bool connected);
    void onPortError(const QString &message);

private:
    void appendSerialTrace(const QString &line);
    void emitState();
    void processFrame(const DeviceFrame &frame);
    void parseStatusFrame(const DeviceFrame &frame);
    void parseFunctionStatusFrame(const DeviceFrame &frame);
    void parseConfigCoreFrame(const DeviceFrame &frame);
    void parseTeachT1Frame(const DeviceFrame &frame);
    void parseTeachT2Frame(const DeviceFrame &frame);
    void parseConfigAdvancedFrame(const DeviceFrame &frame);
    void parseConfigNetworkFrame(const DeviceFrame &frame);
    void parsePurgeParameterAck(const DeviceFrame &frame);
    void parsePurgeReadFrame(const DeviceFrame &frame);
    void parsePurgeEnableAck(const DeviceFrame &frame);
    void parsePurgeWeighControlAck(const DeviceFrame &frame);
    void parseMappingFrame(const DeviceFrame &frame);
    void parseRobotRawPage1Frame(const DeviceFrame &frame);
    void parseDebugStringFrame(const DeviceFrame &frame);
    void parseFlashStatusFrame(const DeviceFrame &frame);
    void parseGlobalErrorFrame(const DeviceFrame &frame);
    bool sendTeachTurnCommand(qint32 teachTurnMode, QByteArray (*builder)(quint8), const QString &summary);

    SerialPortManager m_serialManager;
    FrameCodec m_frameCodec;
    DeviceState m_state;
    QTimer m_pollTimer;
};
