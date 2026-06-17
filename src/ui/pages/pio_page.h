#pragma once

#include <QVector>
#include <QWidget>

#include "models/device_state.h"

class QGridLayout;
class QGroupBox;
class QLabel;
class QPushButton;

class PioPage : public QWidget
{
    Q_OBJECT

public:
    explicit PioPage(QWidget *parent = nullptr);
    void applyLanguage();
    void setState(const DeviceState &state);

signals:
    void pioManualModeHighClicked();
    void pioManualModeLowClicked();
    void pioPodInPlaceHighClicked();
    void pioPodInPlaceLowClicked();
    void pioReadyHighClicked();
    void pioReadyLowClicked();
    void pioSO1HighClicked();
    void pioSO1LowClicked();
    void pioSO2HighClicked();
    void pioSO2LowClicked();
    void pioUnloadInProgressHighClicked();
    void pioUnloadInProgressLowClicked();

private:
    struct StatusIndicator
    {
        QString key;
        QString chinese;
        QString english;
        QLabel *nameLabel = nullptr;
        QLabel *valueLabel = nullptr;
    };

    void registerStatusItem(
        QGridLayout *layout,
        int row,
        int column,
        const QString &key,
        const QString &chinese,
        const QString &english);
    bool tryFindStatusValue(const QString &key, bool *value) const;
    QString resolveE84ModeText() const;
    void refreshState();

    DeviceState m_state;
    QLabel *m_descriptionLabel = nullptr;
    QGroupBox *m_inputGroup = nullptr;
    QGroupBox *m_outputGroup = nullptr;
    QGroupBox *m_statusOverviewGroup = nullptr;
    QGroupBox *m_statusOutputGroup = nullptr;
    QGroupBox *m_statusInputGroup = nullptr;
    QGroupBox *m_processGroup = nullptr;
    QGroupBox *m_interlockGroup = nullptr;
    QGroupBox *m_robotGroup = nullptr;
    QGroupBox *m_eventGroup = nullptr;
    QLabel *m_statusHintLabel = nullptr;
    QLabel *m_e84ModeTitleLabel = nullptr;
    QLabel *m_e84ModeValueLabel = nullptr;
    QLabel *m_manualModeLabel = nullptr;
    QLabel *m_podInPlaceLabel = nullptr;
    QLabel *m_readyLabel = nullptr;
    QLabel *m_so1Label = nullptr;
    QLabel *m_so2Label = nullptr;
    QLabel *m_unloadInProgressLabel = nullptr;
    QPushButton *m_manualHighButton = nullptr;
    QPushButton *m_manualLowButton = nullptr;
    QPushButton *m_podHighButton = nullptr;
    QPushButton *m_podLowButton = nullptr;
    QPushButton *m_readyHighButton = nullptr;
    QPushButton *m_readyLowButton = nullptr;
    QPushButton *m_so1HighButton = nullptr;
    QPushButton *m_so1LowButton = nullptr;
    QPushButton *m_so2HighButton = nullptr;
    QPushButton *m_so2LowButton = nullptr;
    QPushButton *m_unloadHighButton = nullptr;
    QPushButton *m_unloadLowButton = nullptr;
    QVector<StatusIndicator> m_statusIndicators;
};
