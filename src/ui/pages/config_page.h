#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QTimer>
#include <QtGlobal>
#include <QWidget>

#include "models/device_state.h"

class QComboBox;
class QCheckBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QVBoxLayout;

class ConfigPage : public QWidget
{
    Q_OBJECT

public:
    explicit ConfigPage(QWidget *parent = nullptr);
    void applyLanguage();
    void setState(const DeviceState &state);

signals:
    void writeInt32ParameterClicked(qint32 serial, qint32 parameterId, qint32 value, const QString &summary);
    void writeBytesParameterClicked(qint32 serial, qint32 parameterId, const QByteArray &valueBytes, const QString &summary);
    void writePurgeParameterClicked(qint32 parameterId, qint32 value, const QString &summary);
    void requestPurgeDataClicked(qint32 functionCode);
    void setPurgeEnabledClicked(bool enabled);
    void controlPurgeWeighClicked(qint32 actionCode, const QString &summary);
    void setE84ModeClicked(qint32 value);
    void setSensorPolarityClicked(qint32 sensorType, bool pnp);
    void setTagRfModeClicked(bool rfMode);

private:
    enum class NumericValueMode
    {
        Integer,
        UnsignedDecimal2,
        SignedDecimal2,
        UnsignedDecimal4,
        UnsignedWeightGram
    };

    struct NumericConfigEntry
    {
        QString key;
        QString label;
        QString summary;
        qint32 serial = 0;
        qint32 parameterId = 0;
        NumericValueMode valueMode = NumericValueMode::Integer;
        QLabel *labelWidget = nullptr;
        QLineEdit *editWidget = nullptr;
        QPushButton *writeButton = nullptr;
    };

    struct BytesConfigEntry
    {
        QString key;
        QString label;
        QString summary;
        qint32 serial = 0;
        qint32 parameterId = 0;
        QLabel *labelWidget = nullptr;
        QLineEdit *editWidget = nullptr;
        QPushButton *writeButton = nullptr;
    };

    struct ReadOnlyConfigEntry
    {
        QString key;
        QString label;
        QLabel *labelWidget = nullptr;
        QLineEdit *valueWidget = nullptr;
    };

    static qint32 readValue(QLineEdit *edit, NumericValueMode valueMode, bool *ok);
    static QByteArray parseByteSequence(const QString &text, bool *ok);
    void applyDeviceValues(const DeviceState &state);
    void requestAllPurgeData();
    void updatePurgeAutoReadTimer();
    void addNumericConfigRow(
        QVBoxLayout *layout,
        const QString &key,
        const QString &label,
        qint32 serial,
        qint32 parameterId,
        const QString &summary,
        NumericValueMode valueMode = NumericValueMode::Integer);
    void addBytesConfigRow(
        QVBoxLayout *layout,
        const QString &key,
        const QString &label,
        qint32 serial,
        qint32 parameterId,
        const QString &summary,
        const QString &placeholder);
    void addReadOnlyConfigRow(
        QVBoxLayout *layout,
        const QString &key,
        const QString &label,
        const QString &placeholder = QString());
    void loadLocalPreset();
    void saveLocalPreset() const;
    void importPresetFile();
    void exportPresetFile();

    QList<NumericConfigEntry> m_numericEntries;
    QList<BytesConfigEntry> m_bytesEntries;
    QList<ReadOnlyConfigEntry> m_readOnlyEntries;

    QGroupBox *m_coreGroup = nullptr;
    QGroupBox *m_thresholdGroup = nullptr;
    QGroupBox *m_advancedGroup = nullptr;
    QGroupBox *m_sensorPolarityGroup = nullptr;
    QGroupBox *m_motorTuningGroup = nullptr;
    QGroupBox *m_purgeGroup = nullptr;
    QGroupBox *m_networkGroup = nullptr;
    QGroupBox *m_presetGroup = nullptr;

    QLabel *m_e84ModeLabel = nullptr;
    QLabel *m_purgeHintLabel = nullptr;
    QLabel *m_purgeGasTypeLabel = nullptr;
    QLabel *m_purgeAutoReadLabel = nullptr;
    QLabel *m_localPresetLabel = nullptr;
    QLabel *m_sensorHintLabel = nullptr;
    QLabel *m_tagRfLabel = nullptr;
    QComboBox *m_e84ModeCombo = nullptr;
    QComboBox *m_purgeGasTypeCombo = nullptr;
    QComboBox *m_tagRfCombo = nullptr;
    QLineEdit *m_purgeAutoReadIntervalEdit = nullptr;
    QCheckBox *m_purgeEnableCheck = nullptr;
    QPushButton *m_purgeAutoReadToggleButton = nullptr;
    QPushButton *m_e84ModeWriteButton = nullptr;
    QPushButton *m_purgeGasTypeWriteButton = nullptr;
    QPushButton *m_purgeEnableWriteButton = nullptr;
    QPushButton *m_tagRfWriteButton = nullptr;
    QPushButton *m_purgeReadFc0Button = nullptr;
    QPushButton *m_purgeReadFc1Button = nullptr;
    QPushButton *m_purgeReadFc2Button = nullptr;
    QPushButton *m_purgeReadFc3Button = nullptr;
    QPushButton *m_purgeWeighTareStableButton = nullptr;
    QPushButton *m_purgeWeighTareImmediateButton = nullptr;
    QPushButton *m_purgeWeighTareClearButton = nullptr;
    QPushButton *m_purgeWeighZeroStableButton = nullptr;
    QPushButton *m_purgeWeighZeroImmediateButton = nullptr;
    QPushButton *m_purgeWeighCalStartButton = nullptr;
    QPushButton *m_savePresetButton = nullptr;
    QPushButton *m_loadPresetButton = nullptr;
    QPushButton *m_exportPresetButton = nullptr;
    QPushButton *m_importPresetButton = nullptr;
    QByteArray m_lastConfigCorePayload;
    QByteArray m_lastConfigAdvancedPayload;
    QByteArray m_lastConfigNetworkPayload;
    QByteArray m_lastPurgeReadPayload;
    bool m_lastE84ModeKnown = false;
    qint32 m_lastE84Mode = 0;
    bool m_lastPurgeEnableKnown = false;
    bool m_lastPurgeEnabled = false;
    QTimer m_purgeAutoReadTimer;
};
