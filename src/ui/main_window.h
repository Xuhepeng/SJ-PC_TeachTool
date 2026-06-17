#pragma once

#include <QMainWindow>

#include "models/device_state.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QTabWidget;
class QToolBar;

class DeviceService;
class ConfigPage;
class DashboardPage;
class DebugPage;
class MappingPage;
class ManualControlPage;
class PioPage;
class TeachSpPage;
class TeachSweepPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(DeviceService *deviceService, QWidget *parent = nullptr);

private slots:
    void refreshPorts();
    void connectOrDisconnect();
    void onLanguageIndexChanged(int index);
    void onStateChanged(const DeviceState &state);
    void onErrorRaised(const QString &message);
    void onTabChanged(int index);

private:
    void applyVisualChrome();
    void buildUi();
    void bindSignals();
    void applyLanguage();
    void updateConnectionUi(const DeviceState &state);

    DeviceService *m_deviceService = nullptr;

    QToolBar *m_toolbar = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QPushButton *m_connectButton = nullptr;
    QComboBox *m_portCombo = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QComboBox *m_languageCombo = nullptr;
    QCheckBox *m_pollingCheck = nullptr;
    QLabel *m_portLabel = nullptr;
    QLabel *m_baudLabel = nullptr;
    QLabel *m_languageLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QTabWidget *m_tabs = nullptr;

    DashboardPage *m_dashboardPage = nullptr;
    DebugPage *m_debugPage = nullptr;
    ManualControlPage *m_manualPage = nullptr;
    MappingPage *m_mappingPage = nullptr;
    TeachSweepPage *m_teachSweepPage = nullptr;
    TeachSpPage *m_teachSpPage = nullptr;
    PioPage *m_pioPage = nullptr;
    ConfigPage *m_configPage = nullptr;
};
