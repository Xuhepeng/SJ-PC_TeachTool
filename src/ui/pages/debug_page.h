#pragma once

#include <QWidget>

#include "models/device_state.h"

class QLabel;
class QCheckBox;
class QPushButton;
class QTableWidget;
class QTabWidget;
class QTextEdit;

class DebugPage : public QWidget
{
    Q_OBJECT

public:
    explicit DebugPage(QWidget *parent = nullptr);

    void applyLanguage();
    void setState(const DeviceState &state);

signals:
    void requestStatusClicked();
    void requestDebugStringsClicked();
    void requestGlobalErrorsClicked();
    void clearSerialTraceClicked();

private:
    void refreshState();
    void refreshSerialTrace();

    DeviceState m_state;
    QPushButton *m_statusButton = nullptr;
    QPushButton *m_stringButton = nullptr;
    QPushButton *m_errorButton = nullptr;
    QPushButton *m_clearTraceButton = nullptr;
    QCheckBox *m_autoScrollCheck = nullptr;
    QCheckBox *m_lockScrollCheck = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QLabel *m_statusSectionLabel = nullptr;
    QLabel *m_metricsSectionLabel = nullptr;
    QTableWidget *m_statusTable = nullptr;
    QTableWidget *m_metricsTable = nullptr;
    QTextEdit *m_serialTraceEdit = nullptr;
    QTextEdit *m_errorDecodeEdit = nullptr;
    QTextEdit *m_debugStringsEdit = nullptr;
    QTextEdit *m_payloadInspectorEdit = nullptr;
    QTabWidget *m_textTabs = nullptr;
};
