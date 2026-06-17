#pragma once

#include <QWidget>

#include "models/device_state.h"

class QComboBox;
class QGroupBox;
class QLabel;
class QPushButton;

class TeachSweepPage : public QWidget
{
    Q_OBJECT

public:
    explicit TeachSweepPage(QWidget *parent = nullptr);
    void applyLanguage();
    void setState(const DeviceState &state);

signals:
    void teachSweepPauseClicked(qint32 teachTurnMode);
    void teachSweepLeftContinueClicked(qint32 teachTurnMode);
    void teachSweepLeftStepClicked(qint32 teachTurnMode);
    void teachSweepRightContinueClicked(qint32 teachTurnMode);
    void teachSweepRightStepClicked(qint32 teachTurnMode);
    void teachSweepSaveHostTpClicked(qint32 teachTurnMode);
    void teachSweepSaveLptTpClicked(qint32 teachTurnMode);
    void teachSweepSaveHomeClicked(qint32 teachTurnMode);
    void teachSweepSaveTargetClicked(qint32 teachTurnMode);
    void teachSweepFindReferenceZeroClicked(qint32 teachTurnMode);
    void teachSweepToHomeClicked(qint32 teachTurnMode);
    void teachSweepToTargetClicked(qint32 teachTurnMode);
    void teachSweepToLptTpClicked(qint32 teachTurnMode);
    void teachSweepToHostTpClicked(qint32 teachTurnMode);
    void emergencyStopClicked();

private:
    qint32 currentTeachTurnMode() const;
    void updateModeSummary();
    void refreshStatusPanel();
    void updateButtonStates();
    void resetTeachProgress();
    void setLastAction(const QString &actionKey);
    void markSavedPoint(const QString &pointKey);
    QString actionText(const QString &actionKey) const;
    QString motionSummaryText() const;
    QString saveSummaryText() const;
    QString flowHintText() const;
    QString teachCounterText() const;

    DeviceState m_state;
    QString m_lastActionKey;
    QString m_motionStateKey;
    bool m_referenceZeroDone = false;
    bool m_homeSaved = false;
    bool m_targetSaved = false;
    bool m_lptTpSaved = false;
    bool m_hostTpSaved = false;

    QGroupBox *m_statusGroup = nullptr;
    QGroupBox *m_modeGroup = nullptr;
    QGroupBox *m_motionGroup = nullptr;
    QGroupBox *m_navigationGroup = nullptr;
    QGroupBox *m_teachGroup = nullptr;

    QLabel *m_connectionValueLabel = nullptr;
    QLabel *m_operationHintValueLabel = nullptr;
    QLabel *m_lastActionValueLabel = nullptr;
    QLabel *m_motionValueLabel = nullptr;
    QLabel *m_saveSummaryValueLabel = nullptr;
    QLabel *m_flowHintValueLabel = nullptr;
    QLabel *m_modeLabel = nullptr;
    QLabel *m_modeSummaryLabel = nullptr;
    QComboBox *m_modeCombo = nullptr;

    QPushButton *m_pauseButton = nullptr;
    QPushButton *m_leftContinueButton = nullptr;
    QPushButton *m_leftStepButton = nullptr;
    QPushButton *m_rightContinueButton = nullptr;
    QPushButton *m_rightStepButton = nullptr;
    QPushButton *m_findReferenceButton = nullptr;
    QPushButton *m_toHomeButton = nullptr;
    QPushButton *m_toTargetButton = nullptr;
    QPushButton *m_toLptTpButton = nullptr;
    QPushButton *m_toHostTpButton = nullptr;
    QPushButton *m_saveHomeButton = nullptr;
    QPushButton *m_saveTargetButton = nullptr;
    QPushButton *m_saveLptTpButton = nullptr;
    QPushButton *m_saveHostTpButton = nullptr;
    QPushButton *m_stopButton = nullptr;
};
