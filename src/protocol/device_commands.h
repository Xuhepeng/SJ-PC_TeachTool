#pragma once

#include <QByteArray>
#include <QtGlobal>

class DeviceCommands
{
public:
    static QByteArray rawCommand(quint8 serial, quint8 p1, quint8 p2, quint8 p3);

    static QByteArray requestStatus();
    static QByteArray requestFunctionStatus();
    static QByteArray requestConfigCore();
    static QByteArray requestConfigAdvanced();
    static QByteArray requestConfigNetwork();
    static QByteArray requestDebugStrings();
    static QByteArray requestGlobalErrors();
    static QByteArray emergencyStop();

    static QByteArray robotUpToLimit();
    static QByteArray robotDownToLimit();
    static QByteArray robotToCst();
    static QByteArray robotToHost();
    static QByteArray robotHomeHorizontal();
    static QByteArray robotHomeVertical();
    static QByteArray robotPause();
    static QByteArray plateHalfUp();
    static QByteArray plateHalfDown();
    static QByteArray platePause();
    static QByteArray plateUp();
    static QByteArray plateDown();
    static QByteArray cstLaserOn();
    static QByteArray cstLaserOff();
    static QByteArray protrusionLaserOn();
    static QByteArray protrusionLaserOff();
    static QByteArray waferLaserOn();
    static QByteArray waferLaserOff();
    static QByteArray armRotatePositive();
    static QByteArray armRotateNegative();
    static QByteArray gripperOpen();
    static QByteArray gripperClose();
    static QByteArray endToOrigin();
    static QByteArray endToTranslation();
    static QByteArray shellLock();
    static QByteArray shellUnlock();
    static QByteArray doorLock();
    static QByteArray doorUnlock();
    static QByteArray interlockEnable();
    static QByteArray interlockDisable();
    static QByteArray interlockHostSelect();
    static QByteArray robotLoadUnloadCycle();
    static QByteArray loadCycle();
    static QByteArray unloadCycle();
    static QByteArray loadUnloadCycle();
    static QByteArray processHome();
    static QByteArray processLoad();
    static QByteArray processUnload();
    static QByteArray cycleStart();
    static QByteArray cycleStop();
    static QByteArray robotLoadOnly();
    static QByteArray robotUnloadOnly();
    static QByteArray mappingEnable();
    static QByteArray mappingStart();
    static QByteArray requestMappingResult();
    static QByteArray pioReadyHigh();
    static QByteArray pioReadyLow();
    static QByteArray pioUnloadInProgressHigh();
    static QByteArray pioUnloadInProgressLow();
    static QByteArray pioPodInPlaceHigh();
    static QByteArray pioPodInPlaceLow();
    static QByteArray pioManualModeHigh();
    static QByteArray pioManualModeLow();
    static QByteArray pioSO1High();
    static QByteArray pioSO1Low();
    static QByteArray pioSO2High();
    static QByteArray pioSO2Low();
    static QByteArray setSensorPolarity(quint8 sensorType, bool pnp);
    static QByteArray setTagRfMode(bool rfMode);

    static QByteArray setSpecialInt32Parameter(quint8 serial, quint8 parameterId, qint32 value);
    static QByteArray setSpecialBytesParameter(quint8 serial, quint8 parameterId, const QByteArray &valueBytes);
    static QByteArray setInt32Parameter(quint8 parameterId, qint32 value);
    static QByteArray setE84Mode(qint32 value);
    static QByteArray setPurgeParameter(quint16 parameterId, qint16 value);
    static QByteArray setPurgeParameterInt32(quint16 parameterId, qint32 value);
    static QByteArray requestPurgeData(quint8 functionCode);
    static QByteArray setPurgeEnabled(bool enabled);
    static QByteArray purgeWeighControl(quint8 action);

    static QByteArray teachSweepPause(quint8 teachTurnMode);
    static QByteArray teachSweepLeftContinue(quint8 teachTurnMode);
    static QByteArray teachSweepLeftStep(quint8 teachTurnMode);
    static QByteArray teachSweepRightContinue(quint8 teachTurnMode);
    static QByteArray teachSweepRightStep(quint8 teachTurnMode);
    static QByteArray teachSweepSaveHostTp(quint8 teachTurnMode);
    static QByteArray teachSweepSaveLptTp(quint8 teachTurnMode);
    static QByteArray teachSweepSaveHome(quint8 teachTurnMode);
    static QByteArray teachSweepSaveTarget(quint8 teachTurnMode);
    static QByteArray teachSweepFindReferenceZero(quint8 teachTurnMode);
    static QByteArray teachSweepToHome(quint8 teachTurnMode);
    static QByteArray teachSweepToTarget(quint8 teachTurnMode);
    static QByteArray teachSweepToLptTp(quint8 teachTurnMode);
    static QByteArray teachSweepToHostTp(quint8 teachTurnMode);

    static QByteArray teachSpA1();
    static QByteArray teachSpA2();
    static QByteArray teachSpB1();
    static QByteArray teachSpB2();
    static QByteArray teachSpC1();
    static QByteArray teachSpC2();
    static QByteArray teachSpK1();
    static QByteArray teachSpK2();
    static QByteArray teachSpN1();
    static QByteArray teachSpN2();
    static QByteArray teachSpN3();
    static QByteArray teachSpN4();
    static QByteArray teachSpN5();
    static QByteArray teachVcRecord();
    static QByteArray teachHcRecord();
    static QByteArray teachVhRecord();
    static QByteArray teachHhRecord();
    static QByteArray teachArmUpRotate();
    static QByteArray teachArmDownRotate();
    static QByteArray teachWeightPoint();
    static QByteArray requestTeachT1Page();
    static QByteArray requestTeachT2Page();
    static QByteArray requestRobotRawPage1();
};
