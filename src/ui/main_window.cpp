#include "ui/main_window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSize>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QToolBar>

#include "services/device_service.h"
#include "ui/language_manager.h"
#include "ui/pages/config_page.h"
#include "ui/pages/dashboard_page.h"
#include "ui/pages/debug_page.h"
#include "ui/pages/mapping_page.h"
#include "ui/pages/manual_control_page.h"
#include "ui/pages/pio_page.h"
#include "ui/pages/teach_sp_page.h"
#include "ui/pages/teach_sweep_page.h"

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}
}

MainWindow::MainWindow(DeviceService *deviceService, QWidget *parent)
    : QMainWindow(parent)
    , m_deviceService(deviceService)
{
    // 主窗口负责把各页面和 DeviceService 串起来，本身尽量不放协议细节。
    buildUi();
    applyVisualChrome();
    bindSignals();
    refreshPorts();
    applyLanguage();
    onStateChanged(m_deviceService->state());
}

void MainWindow::refreshPorts()
{
    const QString currentPort = m_portCombo->currentData().toString();

    m_portCombo->clear();
    const auto ports = m_deviceService->availablePorts();
    for (const auto &info : ports) {
        const QString displayName =
            info.description().isEmpty()
                ? info.portName()
                : QStringLiteral("%1 (%2)").arg(info.portName(), info.description());
        m_portCombo->addItem(displayName, info.portName());
    }

    const int index = m_portCombo->findData(currentPort);
    if (index >= 0) {
        m_portCombo->setCurrentIndex(index);
    }
}

void MainWindow::connectOrDisconnect()
{
    auto &lang = LanguageManager::instance();

    if (m_deviceService->isConnected()) {
        m_deviceService->disconnectPort();
        return;
    }

    const QString portName = m_portCombo->currentData().toString();
    if (portName.isEmpty()) {
        QMessageBox::warning(
            this,
            lang.choose(zh(u8"\u63d0\u793a"), QStringLiteral("Notice")),
            lang.choose(zh(u8"\u8bf7\u5148\u9009\u62e9\u4e32\u53e3\u3002"), QStringLiteral("Please select a serial port first.")));
        return;
    }

    const qint32 baudRate = m_baudCombo->currentText().toInt();
    m_deviceService->connectPort(portName, baudRate);
    m_deviceService->setPollingEnabled(m_pollingCheck->isChecked());
}

void MainWindow::onLanguageIndexChanged(int index)
{
    const AppLanguage language = index == 0 ? AppLanguage::Chinese : AppLanguage::English;
    LanguageManager::instance().setLanguage(language);
    applyLanguage();
    onStateChanged(m_deviceService->state());
}

void MainWindow::onStateChanged(const DeviceState &state)
{
    updateConnectionUi(state);
    m_dashboardPage->setState(state);
    m_debugPage->setState(state);
    m_pioPage->setState(state);
    m_mappingPage->setState(state);
    m_teachSweepPage->setState(state);
    m_teachSpPage->setState(state);
    m_configPage->setState(state);
}

void MainWindow::onErrorRaised(const QString &message)
{
    statusBar()->showMessage(message, 5000);
}

void MainWindow::onTabChanged(int index)
{
    // 进入参数页时主动拉一次配置快照，避免用户看到的是旧值。
    if (index < 0 || m_tabs->widget(index) != m_configPage) {
        return;
    }

    if (m_deviceService->isConnected()) {
        m_deviceService->requestConfigSnapshot();
    }
}

void MainWindow::buildUi()
{
    // 顶部工具栏放连接、串口、语言和轮询开关；主体用 Tab 分不同功能页。
    resize(1200, 780);

    m_toolbar = addToolBar(QString());
    m_toolbar->setMovable(false);
    m_toolbar->setIconSize(QSize(18, 18));

    m_refreshButton = new QPushButton(this);
    m_connectButton = new QPushButton(this);

    m_portCombo = new QComboBox(this);
    m_baudCombo = new QComboBox(this);
    m_languageCombo = new QComboBox(this);
    m_pollingCheck = new QCheckBox(this);
    m_portLabel = new QLabel(this);
    m_baudLabel = new QLabel(this);
    m_languageLabel = new QLabel(this);
    m_statusLabel = new QLabel(this);

    m_languageCombo->addItem(zh(u8"\u4e2d\u6587"));
    m_languageCombo->addItem(QStringLiteral("English"));

    m_baudCombo->addItems({
        QStringLiteral("9600"),
        QStringLiteral("19200"),
        QStringLiteral("38400"),
        QStringLiteral("57600"),
        QStringLiteral("115200")
    });
    m_baudCombo->setCurrentText(QStringLiteral("115200"));
    m_pollingCheck->setChecked(true);

    auto *toolbarPanel = new QWidget(m_toolbar);
    toolbarPanel->setObjectName(QStringLiteral("topBarPanel"));
    auto *toolbarLayout = new QHBoxLayout(toolbarPanel);
    toolbarLayout->setContentsMargins(4, 4, 4, 4);
    toolbarLayout->setSpacing(10);

    m_portLabel->setObjectName(QStringLiteral("toolbarLabel"));
    m_baudLabel->setObjectName(QStringLiteral("toolbarLabel"));
    m_languageLabel->setObjectName(QStringLiteral("toolbarLabel"));

    m_portCombo->setMinimumWidth(380);
    m_baudCombo->setMinimumWidth(120);
    m_languageCombo->setMinimumWidth(110);
    m_connectButton->setMinimumWidth(190);
    m_statusLabel->setMinimumWidth(170);

    toolbarLayout->addWidget(m_refreshButton);
    toolbarLayout->addSpacing(10);
    toolbarLayout->addWidget(m_portLabel);
    toolbarLayout->addWidget(m_portCombo, 1);
    toolbarLayout->addWidget(m_baudLabel);
    toolbarLayout->addWidget(m_baudCombo);
    toolbarLayout->addWidget(m_languageLabel);
    toolbarLayout->addWidget(m_languageCombo);
    toolbarLayout->addWidget(m_pollingCheck);
    toolbarLayout->addWidget(m_connectButton);
    toolbarLayout->addWidget(m_statusLabel);

    m_toolbar->addWidget(toolbarPanel);

    m_dashboardPage = new DashboardPage(this);
    m_debugPage = new DebugPage(this);
    m_manualPage = new ManualControlPage(this);
    m_mappingPage = new MappingPage(this);
    m_teachSweepPage = new TeachSweepPage(this);
    m_teachSpPage = new TeachSpPage(this);
    m_pioPage = new PioPage(this);
    m_configPage = new ConfigPage(this);

    m_tabs = new QTabWidget(this);
    m_tabs->addTab(m_dashboardPage, QString());
    m_tabs->addTab(m_debugPage, QString());
    m_tabs->addTab(m_manualPage, QString());
    m_tabs->addTab(m_mappingPage, QString());
    m_tabs->addTab(m_teachSweepPage, QString());
    m_tabs->addTab(m_teachSpPage, QString());
    m_tabs->addTab(m_pioPage, QString());
    m_tabs->addTab(m_configPage, QString());
    setCentralWidget(m_tabs);
}

void MainWindow::applyVisualChrome()
{
    setWindowIcon(QIcon(QStringLiteral(":/icons/overview.svg")));
    m_connectButton->setObjectName(QStringLiteral("accentButton"));
    m_statusLabel->setObjectName(QStringLiteral("connectionChip"));
    m_statusLabel->setAlignment(Qt::AlignCenter);

    m_refreshButton->setIcon(QIcon(QStringLiteral(":/icons/refresh.svg")));
    m_connectButton->setIcon(QIcon(QStringLiteral(":/icons/connect.svg")));

    m_tabs->setDocumentMode(true);
    m_tabs->setMovable(false);
    m_tabs->tabBar()->setIconSize(QSize(16, 16));
    m_tabs->setTabIcon(0, QIcon(QStringLiteral(":/icons/overview.svg")));
    m_tabs->setTabIcon(1, QIcon(QStringLiteral(":/icons/debug.svg")));
    m_tabs->setTabIcon(2, QIcon(QStringLiteral(":/icons/manual.svg")));
    m_tabs->setTabIcon(3, QIcon(QStringLiteral(":/icons/sweep.svg")));
    m_tabs->setTabIcon(4, QIcon(QStringLiteral(":/icons/sweep.svg")));
    m_tabs->setTabIcon(5, QIcon(QStringLiteral(":/icons/teach.svg")));
    m_tabs->setTabIcon(6, QIcon(QStringLiteral(":/icons/pio.svg")));
    m_tabs->setTabIcon(7, QIcon(QStringLiteral(":/icons/parameters.svg")));
}

void MainWindow::bindSignals()
{
    // 所有页面都只发“用户意图”，真正发送命令统一交给 DeviceService。
    connect(m_deviceService, &DeviceService::stateChanged, this, &MainWindow::onStateChanged);
    connect(m_deviceService, &DeviceService::errorRaised, this, &MainWindow::onErrorRaised);

    connect(m_refreshButton, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(m_connectButton, &QPushButton::clicked, this, &MainWindow::connectOrDisconnect);
    connect(m_pollingCheck, &QCheckBox::toggled, m_deviceService, &DeviceService::setPollingEnabled);
    connect(m_languageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onLanguageIndexChanged);
    connect(m_tabs, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);

    connect(m_debugPage, &DebugPage::requestStatusClicked, m_deviceService, &DeviceService::requestStatus);
    connect(m_debugPage, &DebugPage::requestDebugStringsClicked, m_deviceService, &DeviceService::requestDebugStrings);
    connect(m_debugPage, &DebugPage::requestGlobalErrorsClicked, m_deviceService, &DeviceService::requestGlobalErrors);
    connect(m_debugPage, &DebugPage::clearSerialTraceClicked, m_deviceService, &DeviceService::clearSerialTrace);

    connect(m_manualPage, &ManualControlPage::robotUpClicked, m_deviceService, &DeviceService::robotUpToLimit);
    connect(m_manualPage, &ManualControlPage::robotDownClicked, m_deviceService, &DeviceService::robotDownToLimit);
    connect(m_manualPage, &ManualControlPage::robotToCstClicked, m_deviceService, &DeviceService::robotToCst);
    connect(m_manualPage, &ManualControlPage::robotToHostClicked, m_deviceService, &DeviceService::robotToHost);
    connect(m_manualPage, &ManualControlPage::robotHomeHClicked, m_deviceService, &DeviceService::robotHomeHorizontal);
    connect(m_manualPage, &ManualControlPage::robotHomeVClicked, m_deviceService, &DeviceService::robotHomeVertical);
    connect(m_manualPage, &ManualControlPage::robotPauseClicked, m_deviceService, &DeviceService::robotPause);
    connect(m_manualPage, &ManualControlPage::plateHalfUpClicked, m_deviceService, &DeviceService::plateHalfUp);
    connect(m_manualPage, &ManualControlPage::plateHalfDownClicked, m_deviceService, &DeviceService::plateHalfDown);
    connect(m_manualPage, &ManualControlPage::platePauseClicked, m_deviceService, &DeviceService::platePause);
    connect(m_manualPage, &ManualControlPage::plateUpClicked, m_deviceService, &DeviceService::plateUp);
    connect(m_manualPage, &ManualControlPage::cstLaserOnClicked, m_deviceService, &DeviceService::cstLaserOn);
    connect(m_manualPage, &ManualControlPage::cstLaserOffClicked, m_deviceService, &DeviceService::cstLaserOff);
    connect(m_manualPage, &ManualControlPage::protrusionLaserOnClicked, m_deviceService, &DeviceService::protrusionLaserOn);
    connect(m_manualPage, &ManualControlPage::protrusionLaserOffClicked, m_deviceService, &DeviceService::protrusionLaserOff);
    connect(m_manualPage, &ManualControlPage::waferLaserOnClicked, m_deviceService, &DeviceService::waferLaserOn);
    connect(m_manualPage, &ManualControlPage::waferLaserOffClicked, m_deviceService, &DeviceService::waferLaserOff);
    connect(m_manualPage, &ManualControlPage::gripperOpenClicked, m_deviceService, &DeviceService::gripperOpen);
    connect(m_manualPage, &ManualControlPage::gripperCloseClicked, m_deviceService, &DeviceService::gripperClose);
    connect(m_manualPage, &ManualControlPage::endToOriginClicked, m_deviceService, &DeviceService::endToOrigin);
    connect(m_manualPage, &ManualControlPage::shellLockClicked, m_deviceService, &DeviceService::shellLock);
    connect(m_manualPage, &ManualControlPage::shellUnlockClicked, m_deviceService, &DeviceService::shellUnlock);
    connect(m_manualPage, &ManualControlPage::doorLockClicked, m_deviceService, &DeviceService::doorLock);
    connect(m_manualPage, &ManualControlPage::doorUnlockClicked, m_deviceService, &DeviceService::doorUnlock);
    connect(m_manualPage, &ManualControlPage::interlockEnableClicked, m_deviceService, &DeviceService::interlockEnable);
    connect(m_manualPage, &ManualControlPage::interlockDisableClicked, m_deviceService, &DeviceService::interlockDisable);
    connect(m_manualPage, &ManualControlPage::interlockHostSelectClicked, m_deviceService, &DeviceService::interlockHostSelect);
    connect(m_manualPage, &ManualControlPage::robotLoadUnloadCycleClicked, m_deviceService, &DeviceService::robotLoadUnloadCycle);
    connect(m_manualPage, &ManualControlPage::loadUnloadCycleClicked, m_deviceService, &DeviceService::loadUnloadCycle);
    connect(m_manualPage, &ManualControlPage::processHomeClicked, m_deviceService, &DeviceService::processHome);
    connect(m_manualPage, &ManualControlPage::processLoadClicked, m_deviceService, &DeviceService::processLoad);
    connect(m_manualPage, &ManualControlPage::processUnloadClicked, m_deviceService, &DeviceService::processUnload);
    connect(m_manualPage, &ManualControlPage::mappingStartClicked, m_deviceService, &DeviceService::mappingStart);
    connect(m_manualPage, &ManualControlPage::emergencyStopClicked, m_deviceService, &DeviceService::emergencyStop);

    connect(m_mappingPage, &MappingPage::mappingStartClicked, m_deviceService, &DeviceService::mappingStart);
    connect(m_mappingPage, &MappingPage::requestMappingResultClicked, m_deviceService, &DeviceService::requestMappingResult);

    connect(m_teachSweepPage, &TeachSweepPage::teachSweepPauseClicked, m_deviceService, &DeviceService::teachSweepPause);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepLeftContinueClicked, m_deviceService, &DeviceService::teachSweepLeftContinue);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepLeftStepClicked, m_deviceService, &DeviceService::teachSweepLeftStep);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepRightContinueClicked, m_deviceService, &DeviceService::teachSweepRightContinue);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepRightStepClicked, m_deviceService, &DeviceService::teachSweepRightStep);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepSaveHostTpClicked, m_deviceService, &DeviceService::teachSweepSaveHostTp);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepSaveLptTpClicked, m_deviceService, &DeviceService::teachSweepSaveLptTp);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepSaveHomeClicked, m_deviceService, &DeviceService::teachSweepSaveHome);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepSaveTargetClicked, m_deviceService, &DeviceService::teachSweepSaveTarget);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepFindReferenceZeroClicked, m_deviceService, &DeviceService::teachSweepFindReferenceZero);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepToHomeClicked, m_deviceService, &DeviceService::teachSweepToHome);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepToTargetClicked, m_deviceService, &DeviceService::teachSweepToTarget);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepToLptTpClicked, m_deviceService, &DeviceService::teachSweepToLptTp);
    connect(m_teachSweepPage, &TeachSweepPage::teachSweepToHostTpClicked, m_deviceService, &DeviceService::teachSweepToHostTp);
    connect(m_teachSweepPage, &TeachSweepPage::emergencyStopClicked, m_deviceService, &DeviceService::emergencyStop);

    connect(m_teachSpPage, &TeachSpPage::teachSpA1Clicked, m_deviceService, &DeviceService::teachSpA1);
    connect(m_teachSpPage, &TeachSpPage::teachSpA2Clicked, m_deviceService, &DeviceService::teachSpA2);
    connect(m_teachSpPage, &TeachSpPage::teachSpB1Clicked, m_deviceService, &DeviceService::teachSpB1);
    connect(m_teachSpPage, &TeachSpPage::teachVcRecordClicked, m_deviceService, &DeviceService::teachVcRecord);
    connect(m_teachSpPage, &TeachSpPage::teachHcRecordClicked, m_deviceService, &DeviceService::teachHcRecord);
    connect(m_teachSpPage, &TeachSpPage::teachVhRecordClicked, m_deviceService, &DeviceService::teachVhRecord);
    connect(m_teachSpPage, &TeachSpPage::teachHhRecordClicked, m_deviceService, &DeviceService::teachHhRecord);
    connect(m_teachSpPage, &TeachSpPage::teachWeightPointClicked, m_deviceService, &DeviceService::teachWeightPoint);

    connect(m_pioPage, &PioPage::pioManualModeHighClicked, m_deviceService, &DeviceService::pioManualModeHigh);
    connect(m_pioPage, &PioPage::pioManualModeLowClicked, m_deviceService, &DeviceService::pioManualModeLow);
    connect(m_pioPage, &PioPage::pioPodInPlaceHighClicked, m_deviceService, &DeviceService::pioPodInPlaceHigh);
    connect(m_pioPage, &PioPage::pioPodInPlaceLowClicked, m_deviceService, &DeviceService::pioPodInPlaceLow);
    connect(m_pioPage, &PioPage::pioReadyHighClicked, m_deviceService, &DeviceService::pioReadyHigh);
    connect(m_pioPage, &PioPage::pioReadyLowClicked, m_deviceService, &DeviceService::pioReadyLow);
    connect(m_pioPage, &PioPage::pioSO1HighClicked, m_deviceService, &DeviceService::pioSO1High);
    connect(m_pioPage, &PioPage::pioSO1LowClicked, m_deviceService, &DeviceService::pioSO1Low);
    connect(m_pioPage, &PioPage::pioSO2HighClicked, m_deviceService, &DeviceService::pioSO2High);
    connect(m_pioPage, &PioPage::pioSO2LowClicked, m_deviceService, &DeviceService::pioSO2Low);
    connect(m_pioPage, &PioPage::pioUnloadInProgressHighClicked, m_deviceService, &DeviceService::pioUnloadInProgressHigh);
    connect(m_pioPage, &PioPage::pioUnloadInProgressLowClicked, m_deviceService, &DeviceService::pioUnloadInProgressLow);

    connect(m_configPage, &ConfigPage::writeInt32ParameterClicked, m_deviceService, &DeviceService::writeInt32Parameter);
    connect(m_configPage, &ConfigPage::writeBytesParameterClicked, m_deviceService, &DeviceService::writeBytesParameter);
    connect(m_configPage, &ConfigPage::writePurgeParameterClicked, m_deviceService, &DeviceService::writePurgeParameter);
    connect(m_configPage, &ConfigPage::requestPurgeDataClicked, m_deviceService, &DeviceService::requestPurgeData);
    connect(m_configPage, &ConfigPage::setPurgeEnabledClicked, m_deviceService, &DeviceService::setPurgeEnabled);
    connect(m_configPage, &ConfigPage::controlPurgeWeighClicked, m_deviceService, &DeviceService::controlPurgeWeigh);
    connect(m_configPage, &ConfigPage::setE84ModeClicked, m_deviceService, &DeviceService::setE84Mode);
    connect(m_configPage, &ConfigPage::setSensorPolarityClicked, m_deviceService, &DeviceService::setSensorPolarity);
    connect(m_configPage, &ConfigPage::setTagRfModeClicked, m_deviceService, &DeviceService::setTagRfMode);
}

void MainWindow::applyLanguage()
{
    auto &lang = LanguageManager::instance();
    setWindowTitle(lang.choose(zh(u8"TeachMachine \u4e0a\u4f4d\u673a\u8c03\u8bd5\u8f6f\u4ef6"), QStringLiteral("TeachMachine PC Debug Tool")));
    m_toolbar->setWindowTitle(lang.choose(zh(u8"\u8fde\u63a5"), QStringLiteral("Connection")));
    m_refreshButton->setText(lang.choose(zh(u8"\u5237\u65b0\u4e32\u53e3"), QStringLiteral("Refresh Ports")));
    m_connectButton->setText(lang.choose(zh(u8"\u8fde\u63a5 / \u65ad\u5f00"), QStringLiteral("Connect / Disconnect")));
    m_portLabel->setText(lang.choose(zh(u8"\u4e32\u53e3"), QStringLiteral("Port")));
    m_baudLabel->setText(lang.choose(zh(u8"\u6ce2\u7279\u7387"), QStringLiteral("Baud")));
    m_languageLabel->setText(lang.choose(zh(u8"\u8bed\u8a00"), QStringLiteral("Language")));
    m_pollingCheck->setText(lang.choose(zh(u8"\u81ea\u52a8\u8f6e\u8be2\u72b6\u6001"), QStringLiteral("Auto Poll Status")));

    {
        QSignalBlocker blocker(m_languageCombo);
        m_languageCombo->setCurrentIndex(lang.language() == AppLanguage::Chinese ? 0 : 1);
        m_languageCombo->setItemText(0, zh(u8"\u4e2d\u6587"));
        m_languageCombo->setItemText(1, QStringLiteral("English"));
    }

    m_tabs->setTabText(0, lang.choose(zh(u8"\u6982\u89c8"), QStringLiteral("Overview")));
    m_tabs->setTabText(1, lang.choose(zh(u8"\u8c03\u8bd5"), QStringLiteral("Debug")));
    m_tabs->setTabText(2, lang.choose(zh(u8"\u624b\u52a8\u63a7\u5236"), QStringLiteral("Manual Control")));
    m_tabs->setTabText(3, QStringLiteral("Mapping"));
    m_tabs->setTabText(4, lang.choose(zh(u8"\u626b\u8f6c\u793a\u6559"), QStringLiteral("Teach Sweep")));
    m_tabs->setTabText(5, lang.choose(zh(u8"SP \u5feb\u6377\u793a\u6559"), QStringLiteral("Teach SP")));
    m_tabs->setTabText(6, lang.choose(zh(u8"PIO / \u63e1\u624b"), QStringLiteral("PIO / Handshake")));
    m_tabs->setTabText(7, lang.choose(zh(u8"\u53c2\u6570"), QStringLiteral("Parameters")));

    m_dashboardPage->applyLanguage();
    m_debugPage->applyLanguage();
    m_manualPage->applyLanguage();
    m_mappingPage->applyLanguage();
    m_teachSweepPage->applyLanguage();
    m_teachSpPage->applyLanguage();
    m_pioPage->applyLanguage();
    m_configPage->applyLanguage();

    statusBar()->showMessage(lang.choose(zh(u8"\u754c\u9762\u8bed\u8a00\u5df2\u5207\u6362\u3002"), QStringLiteral("Interface language updated.")), 2000);
}

void MainWindow::updateConnectionUi(const DeviceState &state)
{
    auto &lang = LanguageManager::instance();
    m_statusLabel->setProperty("connectionState", state.connected ? "connected" : "disconnected");
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
    m_connectButton->setIcon(
        QIcon(state.connected
                  ? QStringLiteral(":/icons/disconnect.svg")
                  : QStringLiteral(":/icons/connect.svg")));
    m_statusLabel->setText(
        state.connected
            ? lang.choose(zh(u8"\u5df2\u8fde\u63a5\uff1a%1"), QStringLiteral("Connected: %1")).arg(state.connectionName)
            : lang.choose(zh(u8"\u672a\u8fde\u63a5"), QStringLiteral("Disconnected")));
}
