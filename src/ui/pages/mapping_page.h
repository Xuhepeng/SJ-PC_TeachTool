#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QWidget>

#include "models/device_state.h"

class QGroupBox;
class QLabel;
class QPushButton;
class QTableWidget;

class MappingPage : public QWidget
{
    Q_OBJECT

public:
    explicit MappingPage(QWidget *parent = nullptr);
    void applyLanguage();
    void setState(const DeviceState &state);

signals:
    void mappingEnableClicked();
    void mappingStartClicked();
    void requestMappingResultClicked();

private:
    static QString statusText(int status);
    static QString statusDescription(int status);
    void updateSlotTable(const QList<QString> &rawValues, const QList<int> &slotStatuses);
    void updateSummary(const DeviceState &state);

    QPushButton *m_mappingEnableButton = nullptr;
    QPushButton *m_mappingStartButton = nullptr;
    QPushButton *m_readMappingResultButton = nullptr;
    QGroupBox *m_controlGroup = nullptr;
    QGroupBox *m_resultGroup = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QLabel *m_hintLabel = nullptr;
    QLabel *m_payloadLabel = nullptr;
    QTableWidget *m_slotTable = nullptr;
    QByteArray m_lastMappingPayload;
    QList<QString> m_lastMappingRawValues;
    QList<int> m_lastMappingSlots;
};
