#include "ui/pages/teach_sweep_page.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStringList>
#include <QVBoxLayout>

#include "ui/language_manager.h"

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}
}

TeachSweepPage::TeachSweepPage(QWidget *parent)
    : QWidget(parent)
{
    // 扫转示教页改为滚动布局，避免内容高度超出时状态区和按钮区被压缩。
    auto *pageLayout = new QVBoxLayout(this);
    auto *scrollArea = new QScrollArea(this);
    auto *contentWidget = new QWidget(scrollArea);
    auto *contentLayout = new QVBoxLayout(contentWidget);
    auto *grid = new QGridLayout;

    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(0);

    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidget(contentWidget);
    pageLayout->addWidget(scrollArea);

    contentLayout->setContentsMargins(20, 18, 20, 18);
    contentLayout->setSpacing(16);

    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(16);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);

    m_statusGroup = new QGroupBox(contentWidget);
    auto *statusLayout = new QFormLayout(m_statusGroup);
    statusLayout->setContentsMargins(16, 16, 16, 14);
    statusLayout->setSpacing(10);
    m_connectionValueLabel = new QLabel(m_statusGroup);
    m_operationHintValueLabel = new QLabel(m_statusGroup);
    m_lastActionValueLabel = new QLabel(m_statusGroup);
    m_motionValueLabel = new QLabel(m_statusGroup);
    m_saveSummaryValueLabel = new QLabel(m_statusGroup);
    m_flowHintValueLabel = new QLabel(m_statusGroup);
    m_operationHintValueLabel->setWordWrap(true);
    m_saveSummaryValueLabel->setWordWrap(true);
    m_flowHintValueLabel->setWordWrap(true);
    statusLayout->addRow(QString(), m_connectionValueLabel);
    statusLayout->addRow(QString(), m_operationHintValueLabel);
    statusLayout->addRow(QString(), m_lastActionValueLabel);
    statusLayout->addRow(QString(), m_motionValueLabel);
    statusLayout->addRow(QString(), m_saveSummaryValueLabel);
    statusLayout->addRow(QString(), m_flowHintValueLabel);

    m_modeGroup = new QGroupBox(contentWidget);
    auto *modeLayout = new QVBoxLayout(m_modeGroup);
    modeLayout->setContentsMargins(14, 16, 14, 14);
    modeLayout->setSpacing(10);
    auto *modeRow = new QHBoxLayout;
    modeRow->setContentsMargins(0, 0, 0, 0);
    modeRow->setSpacing(10);
    m_modeLabel = new QLabel(m_modeGroup);
    m_modeCombo = new QComboBox(m_modeGroup);
    m_modeSummaryLabel = new QLabel(m_modeGroup);
    m_modeSummaryLabel->setWordWrap(true);
    m_modeCombo->addItem(QString(), 0);
    m_modeCombo->addItem(QString(), 1);
    m_modeCombo->addItem(QString(), 2);
    modeRow->addWidget(m_modeLabel);
    modeRow->addWidget(m_modeCombo, 1);
    modeLayout->addLayout(modeRow);
    modeLayout->addWidget(m_modeSummaryLabel);

    m_motionGroup = new QGroupBox(contentWidget);
    auto *motionLayout = new QGridLayout(m_motionGroup);
    motionLayout->setContentsMargins(14, 16, 14, 14);
    motionLayout->setHorizontalSpacing(12);
    motionLayout->setVerticalSpacing(12);
    m_pauseButton = new QPushButton(m_motionGroup);
    m_leftContinueButton = new QPushButton(m_motionGroup);
    m_leftStepButton = new QPushButton(m_motionGroup);
    m_rightContinueButton = new QPushButton(m_motionGroup);
    m_rightStepButton = new QPushButton(m_motionGroup);
    motionLayout->addWidget(m_pauseButton, 0, 0, 1, 2);
    motionLayout->addWidget(m_leftContinueButton, 1, 0);
    motionLayout->addWidget(m_leftStepButton, 1, 1);
    motionLayout->addWidget(m_rightContinueButton, 2, 0);
    motionLayout->addWidget(m_rightStepButton, 2, 1);

    m_navigationGroup = new QGroupBox(contentWidget);
    auto *navigationLayout = new QGridLayout(m_navigationGroup);
    navigationLayout->setContentsMargins(14, 16, 14, 14);
    navigationLayout->setHorizontalSpacing(12);
    navigationLayout->setVerticalSpacing(12);
    m_findReferenceButton = new QPushButton(m_navigationGroup);
    m_toHomeButton = new QPushButton(m_navigationGroup);
    m_toTargetButton = new QPushButton(m_navigationGroup);
    m_toLptTpButton = new QPushButton(m_navigationGroup);
    m_toHostTpButton = new QPushButton(m_navigationGroup);
    navigationLayout->addWidget(m_findReferenceButton, 0, 0, 1, 2);
    navigationLayout->addWidget(m_toHomeButton, 1, 0);
    navigationLayout->addWidget(m_toTargetButton, 1, 1);
    navigationLayout->addWidget(m_toLptTpButton, 2, 0);
    navigationLayout->addWidget(m_toHostTpButton, 2, 1);

    m_teachGroup = new QGroupBox(contentWidget);
    auto *teachLayout = new QGridLayout(m_teachGroup);
    teachLayout->setContentsMargins(14, 16, 14, 14);
    teachLayout->setHorizontalSpacing(12);
    teachLayout->setVerticalSpacing(12);
    m_saveHomeButton = new QPushButton(m_teachGroup);
    m_saveTargetButton = new QPushButton(m_teachGroup);
    m_saveLptTpButton = new QPushButton(m_teachGroup);
    m_saveHostTpButton = new QPushButton(m_teachGroup);
    teachLayout->addWidget(m_saveHomeButton, 0, 0);
    teachLayout->addWidget(m_saveTargetButton, 0, 1);
    teachLayout->addWidget(m_saveLptTpButton, 1, 0);
    teachLayout->addWidget(m_saveHostTpButton, 1, 1);

    m_stopButton = new QPushButton(contentWidget);
    m_stopButton->setObjectName(QStringLiteral("dangerButton"));

    grid->addWidget(m_statusGroup, 0, 0, 1, 2);
    grid->addWidget(m_modeGroup, 1, 0);
    grid->addWidget(m_motionGroup, 1, 1);
    grid->addWidget(m_navigationGroup, 2, 0);
    grid->addWidget(m_teachGroup, 2, 1);

    contentLayout->addLayout(grid);
    contentLayout->addWidget(m_stopButton);
    contentLayout->addStretch();

    const QList<QPushButton *> buttons = {
        m_pauseButton, m_leftContinueButton, m_leftStepButton, m_rightContinueButton,
        m_rightStepButton, m_findReferenceButton, m_toHomeButton, m_toTargetButton,
        m_toLptTpButton, m_toHostTpButton, m_saveHomeButton, m_saveTargetButton,
        m_saveLptTpButton, m_saveHostTpButton, m_stopButton
    };
    for (QPushButton *button : buttons) {
        if (button != nullptr) {
            button->setMinimumHeight(42);
        }
    }

    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        updateModeSummary();
        refreshStatusPanel();
    });

    connect(m_pauseButton, &QPushButton::clicked, this, [this]() {
        m_motionStateKey = QStringLiteral("PAUSE");
        setLastAction(QStringLiteral("PAUSE"));
        emit teachSweepPauseClicked(currentTeachTurnMode());
    });
    connect(m_leftContinueButton, &QPushButton::clicked, this, [this]() {
        m_motionStateKey = QStringLiteral("LEFT_CONTINUE");
        setLastAction(QStringLiteral("LEFT_CONTINUE"));
        emit teachSweepLeftContinueClicked(currentTeachTurnMode());
    });
    connect(m_leftStepButton, &QPushButton::clicked, this, [this]() {
        m_motionStateKey = QStringLiteral("LEFT_STEP");
        setLastAction(QStringLiteral("LEFT_STEP"));
        emit teachSweepLeftStepClicked(currentTeachTurnMode());
    });
    connect(m_rightContinueButton, &QPushButton::clicked, this, [this]() {
        m_motionStateKey = QStringLiteral("RIGHT_CONTINUE");
        setLastAction(QStringLiteral("RIGHT_CONTINUE"));
        emit teachSweepRightContinueClicked(currentTeachTurnMode());
    });
    connect(m_rightStepButton, &QPushButton::clicked, this, [this]() {
        m_motionStateKey = QStringLiteral("RIGHT_STEP");
        setLastAction(QStringLiteral("RIGHT_STEP"));
        emit teachSweepRightStepClicked(currentTeachTurnMode());
    });
    connect(m_findReferenceButton, &QPushButton::clicked, this, [this]() {
        m_referenceZeroDone = true;
        setLastAction(QStringLiteral("FIND_REFERENCE_ZERO"));
        emit teachSweepFindReferenceZeroClicked(currentTeachTurnMode());
    });
    connect(m_toHomeButton, &QPushButton::clicked, this, [this]() {
        setLastAction(QStringLiteral("TO_HOME"));
        emit teachSweepToHomeClicked(currentTeachTurnMode());
    });
    connect(m_toTargetButton, &QPushButton::clicked, this, [this]() {
        setLastAction(QStringLiteral("TO_TARGET"));
        emit teachSweepToTargetClicked(currentTeachTurnMode());
    });
    connect(m_toLptTpButton, &QPushButton::clicked, this, [this]() {
        setLastAction(QStringLiteral("TO_LPT_TP"));
        emit teachSweepToLptTpClicked(currentTeachTurnMode());
    });
    connect(m_toHostTpButton, &QPushButton::clicked, this, [this]() {
        setLastAction(QStringLiteral("TO_HOST_TP"));
        emit teachSweepToHostTpClicked(currentTeachTurnMode());
    });
    connect(m_saveHomeButton, &QPushButton::clicked, this, [this]() {
        markSavedPoint(QStringLiteral("HOME"));
        emit teachSweepSaveHomeClicked(currentTeachTurnMode());
    });
    connect(m_saveTargetButton, &QPushButton::clicked, this, [this]() {
        markSavedPoint(QStringLiteral("TARGET"));
        emit teachSweepSaveTargetClicked(currentTeachTurnMode());
    });
    connect(m_saveLptTpButton, &QPushButton::clicked, this, [this]() {
        markSavedPoint(QStringLiteral("LPT_TP"));
        emit teachSweepSaveLptTpClicked(currentTeachTurnMode());
    });
    connect(m_saveHostTpButton, &QPushButton::clicked, this, [this]() {
        markSavedPoint(QStringLiteral("HOST_TP"));
        emit teachSweepSaveHostTpClicked(currentTeachTurnMode());
    });
    connect(m_stopButton, &QPushButton::clicked, this, [this]() {
        m_motionStateKey = QStringLiteral("EMERGENCY_STOP");
        setLastAction(QStringLiteral("EMERGENCY_STOP"));
        emit emergencyStopClicked();
    });

    applyLanguage();
    refreshStatusPanel();
    updateButtonStates();
}

void TeachSweepPage::applyLanguage()
{
    auto &lang = LanguageManager::instance();
    m_statusGroup->setTitle(lang.choose(zh(u8"扫转示教状态"), QStringLiteral("Teach Sweep Status")));
    m_modeGroup->setTitle(lang.choose(zh(u8"扫转模式"), QStringLiteral("Teach Turn Mode")));
    m_motionGroup->setTitle(lang.choose(zh(u8"扫转动作"), QStringLiteral("Sweep Motion")));
    m_navigationGroup->setTitle(lang.choose(zh(u8"位置动作"), QStringLiteral("Position Actions")));
    m_teachGroup->setTitle(lang.choose(zh(u8"示教保存"), QStringLiteral("Teach Save")));

    m_modeLabel->setText(lang.choose(zh(u8"模式"), QStringLiteral("Mode")));
    {
        QSignalBlocker blocker(m_modeCombo);
        m_modeCombo->setItemText(0, lang.choose(zh(u8"模式 0"), QStringLiteral("Mode 0")));
        m_modeCombo->setItemText(1, lang.choose(zh(u8"模式 1"), QStringLiteral("Mode 1")));
        m_modeCombo->setItemText(2, lang.choose(zh(u8"模式 2"), QStringLiteral("Mode 2")));
    }

    m_pauseButton->setText(lang.choose(zh(u8"暂停"), QStringLiteral("Pause")));
    m_leftContinueButton->setText(lang.choose(zh(u8"左转连续"), QStringLiteral("Left Continue")));
    m_leftStepButton->setText(lang.choose(zh(u8"左转步进"), QStringLiteral("Left Step")));
    m_rightContinueButton->setText(lang.choose(zh(u8"右转连续"), QStringLiteral("Right Continue")));
    m_rightStepButton->setText(lang.choose(zh(u8"右转步进"), QStringLiteral("Right Step")));
    m_findReferenceButton->setText(lang.choose(zh(u8"寻找参考零位"), QStringLiteral("Find Reference Zero")));
    m_toHomeButton->setText(lang.choose(zh(u8"到 Home"), QStringLiteral("To Home")));
    m_toTargetButton->setText(lang.choose(zh(u8"到 Target"), QStringLiteral("To Target")));
    m_toLptTpButton->setText(lang.choose(zh(u8"到 LPT TP"), QStringLiteral("To LPT TP")));
    m_toHostTpButton->setText(lang.choose(zh(u8"到 HOST TP"), QStringLiteral("To HOST TP")));
    m_saveHomeButton->setText(lang.choose(zh(u8"保存 Home"), QStringLiteral("Save Home")));
    m_saveTargetButton->setText(lang.choose(zh(u8"保存 Target"), QStringLiteral("Save Target")));
    m_saveLptTpButton->setText(lang.choose(zh(u8"保存 LPT TP"), QStringLiteral("Save LPT TP")));
    m_saveHostTpButton->setText(lang.choose(zh(u8"保存 HOST TP"), QStringLiteral("Save HOST TP")));
    m_stopButton->setText(lang.choose(zh(u8"急停 / 停止"), QStringLiteral("EMO / Stop")));

    updateModeSummary();
    refreshStatusPanel();
}

void TeachSweepPage::setState(const DeviceState &state)
{
    const bool wasConnected = m_state.connected;
    m_state = state;

    if (wasConnected && !m_state.connected) {
        resetTeachProgress();
    }

    refreshStatusPanel();
    updateButtonStates();
}

qint32 TeachSweepPage::currentTeachTurnMode() const
{
    return m_modeCombo->currentData().toInt();
}

void TeachSweepPage::updateModeSummary()
{
    auto &lang = LanguageManager::instance();
    const int mode = currentTeachTurnMode();
    if (mode == 1) {
        m_modeSummaryLabel->setText(
            lang.choose(
                zh(u8"当前使用模式 1 指令分支，动作命令会映射到 0xD0~0xD9。"),
                QStringLiteral("Mode 1 is active. Motion commands use the 0xD0~0xD9 branch.")));
        return;
    }

    m_modeSummaryLabel->setText(
        lang.choose(
            zh(u8"当前使用模式 0/2 指令分支，动作命令会映射到 0x85~0x93、0xDA、0xDB。"),
            QStringLiteral("Mode 0/2 is active. Motion commands use 0x85~0x93, 0xDA and 0xDB.")));
}

void TeachSweepPage::refreshStatusPanel()
{
    auto &lang = LanguageManager::instance();

    const QString connectionText =
        m_state.connected
            ? lang.choose(zh(u8"连接状态：已连接 %1"), QStringLiteral("Connection: Connected %1")).arg(m_state.connectionName)
            : lang.choose(zh(u8"连接状态：未连接"), QStringLiteral("Connection: Disconnected"));
    const QString operationHintText =
        m_state.connected
            ? lang.choose(
                  zh(u8"操作提示：已连接，可以执行扫转、回点和示教保存操作。"),
                  QStringLiteral("Operation: Connected. Sweep, navigation and save actions are available."))
            : lang.choose(
                  zh(u8"操作提示：当前未连接串口，本页按钮会被禁用。"),
                  QStringLiteral("Operation: Serial port is disconnected, so this page is temporarily disabled."));
    const QString lastActionText =
        lang.choose(zh(u8"最近动作：%1"), QStringLiteral("Last Action: %1")).arg(actionText(m_lastActionKey));
    const QString motionText =
        lang.choose(zh(u8"当前运动：%1"), QStringLiteral("Current Motion: %1")).arg(motionSummaryText());
    const QString saveText =
        lang.choose(zh(u8"保存状态：%1"), QStringLiteral("Save Status: %1")).arg(saveSummaryText());
    const QString flowText =
        lang.choose(zh(u8"流程提示：%1"), QStringLiteral("Flow Hint: %1")).arg(flowHintText());

    m_connectionValueLabel->setText(connectionText);
    m_operationHintValueLabel->setText(operationHintText);
    m_lastActionValueLabel->setText(lastActionText);
    m_motionValueLabel->setText(motionText);
    m_saveSummaryValueLabel->setText(saveText);
    m_flowHintValueLabel->setText(flowText);
}

void TeachSweepPage::updateButtonStates()
{
    const bool enabled = m_state.connected;
    const QList<QWidget *> controls = {
        m_modeCombo, m_pauseButton, m_leftContinueButton, m_leftStepButton,
        m_rightContinueButton, m_rightStepButton, m_findReferenceButton,
        m_toHomeButton, m_toTargetButton, m_toLptTpButton, m_toHostTpButton,
        m_saveHomeButton, m_saveTargetButton, m_saveLptTpButton,
        m_saveHostTpButton, m_stopButton
    };

    for (QWidget *control : controls) {
        if (control != nullptr) {
            control->setEnabled(enabled);
        }
    }
}

void TeachSweepPage::resetTeachProgress()
{
    m_lastActionKey.clear();
    m_motionStateKey.clear();
    m_referenceZeroDone = false;
    m_homeSaved = false;
    m_targetSaved = false;
    m_lptTpSaved = false;
    m_hostTpSaved = false;
}

void TeachSweepPage::setLastAction(const QString &actionKey)
{
    m_lastActionKey = actionKey;
    refreshStatusPanel();
}

void TeachSweepPage::markSavedPoint(const QString &pointKey)
{
    if (pointKey == QStringLiteral("HOME")) {
        m_homeSaved = true;
    } else if (pointKey == QStringLiteral("TARGET")) {
        m_targetSaved = true;
    } else if (pointKey == QStringLiteral("LPT_TP")) {
        m_lptTpSaved = true;
    } else if (pointKey == QStringLiteral("HOST_TP")) {
        m_hostTpSaved = true;
    }

    m_lastActionKey = pointKey;
    refreshStatusPanel();
}

QString TeachSweepPage::actionText(const QString &actionKey) const
{
    auto &lang = LanguageManager::instance();
    if (actionKey.isEmpty()) {
        return lang.choose(zh(u8"暂无"), QStringLiteral("None"));
    }
    if (actionKey == QStringLiteral("PAUSE")) {
        return lang.choose(zh(u8"暂停"), QStringLiteral("Pause"));
    }
    if (actionKey == QStringLiteral("LEFT_CONTINUE")) {
        return lang.choose(zh(u8"左转连续"), QStringLiteral("Left Continue"));
    }
    if (actionKey == QStringLiteral("LEFT_STEP")) {
        return lang.choose(zh(u8"左转步进"), QStringLiteral("Left Step"));
    }
    if (actionKey == QStringLiteral("RIGHT_CONTINUE")) {
        return lang.choose(zh(u8"右转连续"), QStringLiteral("Right Continue"));
    }
    if (actionKey == QStringLiteral("RIGHT_STEP")) {
        return lang.choose(zh(u8"右转步进"), QStringLiteral("Right Step"));
    }
    if (actionKey == QStringLiteral("FIND_REFERENCE_ZERO")) {
        return lang.choose(zh(u8"寻找参考零位"), QStringLiteral("Find Reference Zero"));
    }
    if (actionKey == QStringLiteral("TO_HOME")) {
        return lang.choose(zh(u8"到 Home"), QStringLiteral("To Home"));
    }
    if (actionKey == QStringLiteral("TO_TARGET")) {
        return lang.choose(zh(u8"到 Target"), QStringLiteral("To Target"));
    }
    if (actionKey == QStringLiteral("TO_LPT_TP")) {
        return lang.choose(zh(u8"到 LPT TP"), QStringLiteral("To LPT TP"));
    }
    if (actionKey == QStringLiteral("TO_HOST_TP")) {
        return lang.choose(zh(u8"到 HOST TP"), QStringLiteral("To HOST TP"));
    }
    if (actionKey == QStringLiteral("HOME")) {
        return lang.choose(zh(u8"保存 Home"), QStringLiteral("Save Home"));
    }
    if (actionKey == QStringLiteral("TARGET")) {
        return lang.choose(zh(u8"保存 Target"), QStringLiteral("Save Target"));
    }
    if (actionKey == QStringLiteral("LPT_TP")) {
        return lang.choose(zh(u8"保存 LPT TP"), QStringLiteral("Save LPT TP"));
    }
    if (actionKey == QStringLiteral("HOST_TP")) {
        return lang.choose(zh(u8"保存 HOST TP"), QStringLiteral("Save HOST TP"));
    }
    if (actionKey == QStringLiteral("EMERGENCY_STOP")) {
        return lang.choose(zh(u8"急停"), QStringLiteral("Emergency Stop"));
    }
    return actionKey;
}

QString TeachSweepPage::motionSummaryText() const
{
    auto &lang = LanguageManager::instance();
    if (m_motionStateKey.isEmpty()) {
        return lang.choose(zh(u8"待机"), QStringLiteral("Standby"));
    }
    if (m_motionStateKey == QStringLiteral("PAUSE")) {
        return lang.choose(zh(u8"暂停中"), QStringLiteral("Paused"));
    }
    if (m_motionStateKey == QStringLiteral("LEFT_CONTINUE")) {
        return lang.choose(zh(u8"左转连续中"), QStringLiteral("Left Continue Active"));
    }
    if (m_motionStateKey == QStringLiteral("LEFT_STEP")) {
        return lang.choose(zh(u8"左转步进中"), QStringLiteral("Left Step Active"));
    }
    if (m_motionStateKey == QStringLiteral("RIGHT_CONTINUE")) {
        return lang.choose(zh(u8"右转连续中"), QStringLiteral("Right Continue Active"));
    }
    if (m_motionStateKey == QStringLiteral("RIGHT_STEP")) {
        return lang.choose(zh(u8"右转步进中"), QStringLiteral("Right Step Active"));
    }
    if (m_motionStateKey == QStringLiteral("EMERGENCY_STOP")) {
        return lang.choose(zh(u8"已急停"), QStringLiteral("Emergency Stopped"));
    }
    return m_motionStateKey;
}

QString TeachSweepPage::saveSummaryText() const
{
    auto &lang = LanguageManager::instance();
    const QString done = lang.choose(zh(u8"已保存"), QStringLiteral("Saved"));
    const QString todo = lang.choose(zh(u8"未保存"), QStringLiteral("Pending"));
    const QString ref = m_referenceZeroDone
        ? lang.choose(zh(u8"已完成"), QStringLiteral("Done"))
        : lang.choose(zh(u8"未完成"), QStringLiteral("Pending"));

    QStringList parts;
    parts.append(QStringLiteral("Ref=%1").arg(ref));
    parts.append(QStringLiteral("Home=%1").arg(m_homeSaved ? done : todo));
    parts.append(QStringLiteral("Target=%1").arg(m_targetSaved ? done : todo));
    parts.append(QStringLiteral("LPT TP=%1").arg(m_lptTpSaved ? done : todo));
    parts.append(QStringLiteral("HOST TP=%1").arg(m_hostTpSaved ? done : todo));
    parts.append(QStringLiteral("AtHome=%1").arg(
        m_state.teachAtHomeKnown
            ? (m_state.teachAtHome ? QStringLiteral("1") : QStringLiteral("0"))
            : QStringLiteral("-")));
    parts.append(QStringLiteral("Step=%1").arg(m_state.teachGlobalStep));
    parts.append(teachCounterText());
    return parts.join(QStringLiteral(" | "));
}

QString TeachSweepPage::flowHintText() const
{
    auto &lang = LanguageManager::instance();
    if (!m_state.connected) {
        return lang.choose(
            zh(u8"请先连接串口，再执行扫转示教动作。"),
            QStringLiteral("Connect the serial port before using teach sweep actions."));
    }
    if (!m_referenceZeroDone) {
        return lang.choose(
            zh(u8"建议先执行“寻找参考零位”，再做扫转和保存动作。"),
            QStringLiteral("Find the reference zero first before sweep motion and save actions."));
    }
    if (!m_homeSaved || !m_targetSaved || !m_lptTpSaved || !m_hostTpSaved) {
        return lang.choose(
            zh(u8"参考零位已完成，可继续移动到目标位置并保存 Home/Target/LPT TP/HOST TP。"),
            QStringLiteral("Reference zero is ready. Move to targets and save Home/Target/LPT TP/HOST TP."));
    }
    return lang.choose(
        zh(u8"扫转示教关键点已保存完成，可继续回点验证或重新微调。"),
        QStringLiteral("Teach sweep key points are saved. You can verify positions or fine-tune again."));
}

QString TeachSweepPage::teachCounterText() const
{
    return QStringLiteral("TR=%1 | TW=%2 | ANG=%3 | TP1V=%4 | TP1H=%5")
        .arg(m_state.teachRobotCycleCount)
        .arg(m_state.teachWholeCycleCount)
        .arg(m_state.teachCurrentAngle)
        .arg(m_state.teachTp1VCapture)
        .arg(m_state.teachTp1HCapture);
}
