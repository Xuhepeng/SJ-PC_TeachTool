#pragma once

#include <QWidget>

#include "models/device_state.h"

class QLabel;
class QTextEdit;

class DashboardPage : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardPage(QWidget *parent = nullptr);
    void applyLanguage();
    void setState(const DeviceState &state);

private:
    void refreshState();

    DeviceState m_state;
    QLabel *m_connectionTitleLabel = nullptr;
    QLabel *m_countersTitleLabel = nullptr;
    QLabel *m_errorTitleLabel = nullptr;
    QLabel *m_summaryTitleLabel = nullptr;
    QLabel *m_metricsTitleLabel = nullptr;
    QLabel *m_lastFrameTitleLabel = nullptr;
    QLabel *m_connectionLabel = nullptr;
    QLabel *m_countersLabel = nullptr;
    QLabel *m_errorLabel = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QLabel *m_metricsLabel = nullptr;
    QTextEdit *m_lastFrameEdit = nullptr;
};
