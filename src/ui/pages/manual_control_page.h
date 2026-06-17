#pragma once

#include <QWidget>

class QGroupBox;
class QAbstractButton;
class QPushButton;

class ManualControlPage : public QWidget
{
    Q_OBJECT

public:
    explicit ManualControlPage(QWidget *parent = nullptr);
    void applyLanguage();

signals:
    void robotUpClicked();
    void robotDownClicked();
    void robotToCstClicked();
    void robotToHostClicked();
    void robotHomeHClicked();
    void robotHomeVClicked();
    void robotPauseClicked();
    void plateHalfUpClicked();
    void plateHalfDownClicked();
    void platePauseClicked();
    void plateUpClicked();
    void cstLaserOnClicked();
    void cstLaserOffClicked();
    void protrusionLaserOnClicked();
    void protrusionLaserOffClicked();
    void waferLaserOnClicked();
    void waferLaserOffClicked();
    void armRotatePositiveClicked();
    void armRotateNegativeClicked();
    void gripperOpenClicked();
    void gripperCloseClicked();
    void endToOriginClicked();
    void endToTranslationClicked();
    void shellLockClicked();
    void shellUnlockClicked();
    void doorLockClicked();
    void doorUnlockClicked();
    void interlockEnableClicked();
    void interlockDisableClicked();
    void interlockHostSelectClicked();
    void robotLoadUnloadCycleClicked();
    void loadCycleClicked();
    void unloadCycleClicked();
    void loadUnloadCycleClicked();
    void processHomeClicked();
    void processLoadClicked();
    void processUnloadClicked();
    void robotLoadOnlyClicked();
    void robotUnloadOnlyClicked();
    void mappingEnableClicked();
    void mappingStartClicked();
    void emergencyStopClicked();

private:
    QGroupBox *m_robotGroup = nullptr;
    QGroupBox *m_plateGroup = nullptr;
    QGroupBox *m_laserGroup = nullptr;
    QGroupBox *m_toolGroup = nullptr;
    QGroupBox *m_processGroup = nullptr;

    QAbstractButton *m_upButton = nullptr;
    QAbstractButton *m_downButton = nullptr;
    QAbstractButton *m_toCstButton = nullptr;
    QAbstractButton *m_toHostButton = nullptr;
    QAbstractButton *m_homeHButton = nullptr;
    QAbstractButton *m_homeVButton = nullptr;
    QAbstractButton *m_robotPauseButton = nullptr;
    QAbstractButton *m_plateHalfUpButton = nullptr;
    QAbstractButton *m_plateHalfDownButton = nullptr;
    QAbstractButton *m_platePauseButton = nullptr;
    QAbstractButton *m_plateUpButton = nullptr;
    QAbstractButton *m_cstLaserOnButton = nullptr;
    QAbstractButton *m_cstLaserOffButton = nullptr;
    QAbstractButton *m_protrusionLaserOnButton = nullptr;
    QAbstractButton *m_protrusionLaserOffButton = nullptr;
    QAbstractButton *m_waferLaserOnButton = nullptr;
    QAbstractButton *m_waferLaserOffButton = nullptr;
    QAbstractButton *m_armRotatePositiveButton = nullptr;
    QAbstractButton *m_armRotateNegativeButton = nullptr;
    QAbstractButton *m_gripperOpenButton = nullptr;
    QAbstractButton *m_gripperCloseButton = nullptr;
    QAbstractButton *m_endToOriginButton = nullptr;
    QAbstractButton *m_endToTranslationButton = nullptr;
    QAbstractButton *m_shellLockButton = nullptr;
    QAbstractButton *m_shellUnlockButton = nullptr;
    QAbstractButton *m_doorLockButton = nullptr;
    QAbstractButton *m_doorUnlockButton = nullptr;
    QAbstractButton *m_interlockEnableButton = nullptr;
    QAbstractButton *m_interlockDisableButton = nullptr;
    QAbstractButton *m_interlockHostSelectButton = nullptr;
    QAbstractButton *m_robotCycleButton = nullptr;
    QAbstractButton *m_loadCycleButton = nullptr;
    QAbstractButton *m_unloadCycleButton = nullptr;
    QAbstractButton *m_loadUnloadCycleButton = nullptr;
    QAbstractButton *m_processHomeButton = nullptr;
    QAbstractButton *m_processLoadButton = nullptr;
    QAbstractButton *m_processUnloadButton = nullptr;
    QAbstractButton *m_loadOnlyButton = nullptr;
    QAbstractButton *m_unloadOnlyButton = nullptr;
    QAbstractButton *m_mappingEnableButton = nullptr;
    QAbstractButton *m_mappingStartButton = nullptr;
    QPushButton *m_stopButton = nullptr;
};
