#pragma once

#include <QWidget>

#include "models/device_state.h"

class QGroupBox;
class QLabel;
class QPushButton;

class TeachSpPage : public QWidget
{
    Q_OBJECT

public:
    explicit TeachSpPage(QWidget *parent = nullptr);
    void applyLanguage();
    void setState(const DeviceState &state);

signals:
    void teachSpA1Clicked();
    void teachSpA2Clicked();
    void teachSpB1Clicked();
    void teachSpB2Clicked();
    void teachSpC1Clicked();
    void teachSpC2Clicked();
    void teachSpK1Clicked();
    void teachSpK2Clicked();
    void teachSpN1Clicked();
    void teachSpN2Clicked();
    void teachSpN3Clicked();
    void teachSpN4Clicked();
    void teachSpN5Clicked();
    void teachVcRecordClicked();
    void teachHcRecordClicked();
    void teachVhRecordClicked();
    void teachHhRecordClicked();
    void teachArmUpRotateClicked();
    void teachArmDownRotateClicked();
    void teachWeightPointClicked();

private:
    enum class RotateStage
    {
        Standby,
        Move,
        Record
    };

    void refreshStatusPanel();
    void updateButtonStates();
    void resetTeachProgress();
    void setLastTeachAction(const QString &actionKey);
    void markRecordPoint(const QString &pointKey);
    void advanceArmUpRotateStage();
    void advanceArmDownRotateStage();
    QString rotateStageText(RotateStage stage) const;
    QString actionText(const QString &actionKey) const;
    QString recordSummaryText() const;
    QString flowHintText() const;
    QString teachCounterText() const;
    bool isWeightEquipment() const;
    QString weightPointValue(const QString &key) const;

    DeviceState m_state;
    QString m_lastTeachActionKey;
    RotateStage m_armUpRotateStage = RotateStage::Standby;
    RotateStage m_armDownRotateStage = RotateStage::Standby;
    bool m_vcRecorded = false;
    bool m_hcRecorded = false;
    bool m_vhRecorded = false;
    bool m_hhRecorded = false;

    QGroupBox *m_statusGroup = nullptr;
    QGroupBox *m_abcGroup = nullptr;
    QGroupBox *m_kGroup = nullptr;
    QGroupBox *m_nGroup = nullptr;
    QGroupBox *m_recordGroup = nullptr;
    QGroupBox *m_rotateGroup = nullptr;
    QGroupBox *m_weightTeachGroup = nullptr;

    QLabel *m_connectionValueLabel = nullptr;
    QLabel *m_operationHintLabel = nullptr;
    QLabel *m_lastActionValueLabel = nullptr;
    QLabel *m_armUpStageValueLabel = nullptr;
    QLabel *m_armDownStageValueLabel = nullptr;
    QLabel *m_recordSummaryValueLabel = nullptr;
    QLabel *m_flowHintValueLabel = nullptr;
    QLabel *m_weightHValueLabel = nullptr;
    QLabel *m_weightVValueLabel = nullptr;
    QLabel *m_weightL1ValueLabel = nullptr;
    QLabel *m_weightL2ValueLabel = nullptr;
    QLabel *m_weightL3ValueLabel = nullptr;
    QLabel *m_weightRValueLabel = nullptr;

    QPushButton *m_a1Button = nullptr;
    QPushButton *m_a2Button = nullptr;
    QPushButton *m_b1Button = nullptr;
    QPushButton *m_b2Button = nullptr;
    QPushButton *m_c1Button = nullptr;
    QPushButton *m_c2Button = nullptr;
    QPushButton *m_k1Button = nullptr;
    QPushButton *m_k2Button = nullptr;
    QPushButton *m_n1Button = nullptr;
    QPushButton *m_n2Button = nullptr;
    QPushButton *m_n3Button = nullptr;
    QPushButton *m_n4Button = nullptr;
    QPushButton *m_n5Button = nullptr;
    QPushButton *m_vcButton = nullptr;
    QPushButton *m_hcButton = nullptr;
    QPushButton *m_vhButton = nullptr;
    QPushButton *m_hhButton = nullptr;
    QPushButton *m_armUpRotateButton = nullptr;
    QPushButton *m_armDownRotateButton = nullptr;
    QPushButton *m_weightTeachButton = nullptr;
};
