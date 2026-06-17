#include "ui/pages/teach_sp_page.h"

#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QList>
#include <QPushButton>
#include <QScrollArea>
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

TeachSpPage::TeachSpPage(QWidget *parent)
    : QWidget(parent)
{
    // SP 示教内容较多，使用滚动区域避免窗口拉伸时布局过挤。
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
    m_operationHintLabel = new QLabel(m_statusGroup);
    m_lastActionValueLabel = new QLabel(m_statusGroup);
    m_armUpStageValueLabel = new QLabel(m_statusGroup);
    m_armDownStageValueLabel = new QLabel(m_statusGroup);
    m_recordSummaryValueLabel = new QLabel(m_statusGroup);
    m_flowHintValueLabel = new QLabel(m_statusGroup);
    m_operationHintLabel->setWordWrap(true);
    m_recordSummaryValueLabel->setWordWrap(true);
    m_flowHintValueLabel->setWordWrap(true);
    statusLayout->addRow(QString(), m_connectionValueLabel);
    statusLayout->addRow(QString(), m_operationHintLabel);
    statusLayout->addRow(QString(), m_lastActionValueLabel);
    statusLayout->addRow(QString(), m_armUpStageValueLabel);
    statusLayout->addRow(QString(), m_armDownStageValueLabel);
    statusLayout->addRow(QString(), m_recordSummaryValueLabel);
    statusLayout->addRow(QString(), m_flowHintValueLabel);

    m_abcGroup = new QGroupBox(contentWidget);
    auto *abcLayout = new QGridLayout(m_abcGroup);
    abcLayout->setContentsMargins(14, 16, 14, 14);
    abcLayout->setHorizontalSpacing(12);
    abcLayout->setVerticalSpacing(12);
    m_a1Button = new QPushButton(m_abcGroup);
    m_a2Button = new QPushButton(m_abcGroup);
    m_b1Button = new QPushButton(m_abcGroup);
    m_b2Button = new QPushButton(m_abcGroup);
    m_c1Button = new QPushButton(m_abcGroup);
    m_c2Button = new QPushButton(m_abcGroup);
    abcLayout->addWidget(m_a1Button, 0, 0);
    abcLayout->addWidget(m_a2Button, 0, 1);
    abcLayout->addWidget(m_b1Button, 1, 0);
    abcLayout->addWidget(m_b2Button, 1, 1);
    abcLayout->addWidget(m_c1Button, 2, 0);
    abcLayout->addWidget(m_c2Button, 2, 1);

    m_kGroup = new QGroupBox(contentWidget);
    auto *kLayout = new QGridLayout(m_kGroup);
    kLayout->setContentsMargins(14, 16, 14, 14);
    kLayout->setHorizontalSpacing(12);
    kLayout->setVerticalSpacing(12);
    m_k1Button = new QPushButton(m_kGroup);
    m_k2Button = new QPushButton(m_kGroup);
    kLayout->addWidget(m_k1Button, 0, 0);
    kLayout->addWidget(m_k2Button, 0, 1);

    m_nGroup = new QGroupBox(contentWidget);
    auto *nLayout = new QGridLayout(m_nGroup);
    nLayout->setContentsMargins(14, 16, 14, 14);
    nLayout->setHorizontalSpacing(12);
    nLayout->setVerticalSpacing(12);
    m_n1Button = new QPushButton(m_nGroup);
    m_n2Button = new QPushButton(m_nGroup);
    m_n3Button = new QPushButton(m_nGroup);
    m_n4Button = new QPushButton(m_nGroup);
    m_n5Button = new QPushButton(m_nGroup);
    nLayout->addWidget(m_n1Button, 0, 0);
    nLayout->addWidget(m_n2Button, 0, 1);
    nLayout->addWidget(m_n3Button, 1, 0);
    nLayout->addWidget(m_n4Button, 1, 1);
    nLayout->addWidget(m_n5Button, 2, 0, 1, 2);

    m_recordGroup = new QGroupBox(contentWidget);
    auto *recordLayout = new QGridLayout(m_recordGroup);
    recordLayout->setContentsMargins(14, 16, 14, 14);
    recordLayout->setHorizontalSpacing(12);
    recordLayout->setVerticalSpacing(12);
    m_vcButton = new QPushButton(m_recordGroup);
    m_hcButton = new QPushButton(m_recordGroup);
    m_vhButton = new QPushButton(m_recordGroup);
    m_hhButton = new QPushButton(m_recordGroup);
    recordLayout->addWidget(m_vcButton, 0, 0);
    recordLayout->addWidget(m_hcButton, 0, 1);
    recordLayout->addWidget(m_vhButton, 1, 0);
    recordLayout->addWidget(m_hhButton, 1, 1);

    m_rotateGroup = new QGroupBox(contentWidget);
    auto *rotateLayout = new QGridLayout(m_rotateGroup);
    rotateLayout->setContentsMargins(14, 16, 14, 14);
    rotateLayout->setHorizontalSpacing(12);
    rotateLayout->setVerticalSpacing(12);
    m_armUpRotateButton = new QPushButton(m_rotateGroup);
    m_armDownRotateButton = new QPushButton(m_rotateGroup);
    rotateLayout->addWidget(m_armUpRotateButton, 0, 0);
    rotateLayout->addWidget(m_armDownRotateButton, 0, 1);

    m_weightTeachGroup = new QGroupBox(contentWidget);
    auto *weightLayout = new QFormLayout(m_weightTeachGroup);
    weightLayout->setContentsMargins(14, 16, 14, 14);
    weightLayout->setSpacing(10);
    m_weightTeachButton = new QPushButton(m_weightTeachGroup);
    m_weightHValueLabel = new QLabel(m_weightTeachGroup);
    m_weightVValueLabel = new QLabel(m_weightTeachGroup);
    m_weightL1ValueLabel = new QLabel(m_weightTeachGroup);
    m_weightL2ValueLabel = new QLabel(m_weightTeachGroup);
    m_weightL3ValueLabel = new QLabel(m_weightTeachGroup);
    m_weightRValueLabel = new QLabel(m_weightTeachGroup);
    m_weightHValueLabel->setWordWrap(true);
    m_weightVValueLabel->setWordWrap(true);
    m_weightL1ValueLabel->setWordWrap(true);
    m_weightL2ValueLabel->setWordWrap(true);
    m_weightL3ValueLabel->setWordWrap(true);
    m_weightRValueLabel->setWordWrap(true);
    weightLayout->addRow(QString(), m_weightTeachButton);
    weightLayout->addRow(QString(), m_weightHValueLabel);
    weightLayout->addRow(QString(), m_weightVValueLabel);
    weightLayout->addRow(QString(), m_weightL1ValueLabel);
    weightLayout->addRow(QString(), m_weightL2ValueLabel);
    weightLayout->addRow(QString(), m_weightL3ValueLabel);
    weightLayout->addRow(QString(), m_weightRValueLabel);

    grid->addWidget(m_statusGroup, 0, 0, 1, 2);
    grid->addWidget(m_abcGroup, 1, 0);
    grid->addWidget(m_kGroup, 1, 1);
    grid->addWidget(m_nGroup, 2, 0, 1, 2);
    grid->addWidget(m_recordGroup, 3, 0);
    grid->addWidget(m_rotateGroup, 3, 1);
    grid->addWidget(m_weightTeachGroup, 4, 0, 1, 2);

    contentLayout->addLayout(grid);
    contentLayout->addStretch();

    const QList<QPushButton *> allButtons = {
        m_a1Button, m_a2Button, m_b1Button, m_b2Button, m_c1Button, m_c2Button,
        m_k1Button, m_k2Button, m_n1Button, m_n2Button, m_n3Button, m_n4Button,
        m_n5Button, m_vcButton, m_hcButton, m_vhButton, m_hhButton,
        m_armUpRotateButton, m_armDownRotateButton, m_weightTeachButton
    };
    for (QPushButton *button : allButtons) {
        if (button != nullptr) {
            button->setMinimumHeight(42);
        }
    }

    // 对照 SJTC-SM-Main_V3.3-P 的示教串口处理：
    // SP-C/K/N 以及手臂上/下旋转示教命令当前主板未接收，先隐藏这些入口。
    const QList<QPushButton *> unsupportedByMainBoard = {
        m_b2Button,
        m_c1Button,
        m_c2Button,
        m_k1Button,
        m_k2Button,
        m_n1Button,
        m_n2Button,
        m_n3Button,
        m_n4Button,
        m_n5Button,
        m_armUpRotateButton,
        m_armDownRotateButton,
    };
    for (QPushButton *button : unsupportedByMainBoard) {
        if (button != nullptr) {
            button->setEnabled(false);
            button->setVisible(false);
        }
    }

    connect(m_a1Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-A1"));
        emit teachSpA1Clicked();
    });
    connect(m_a2Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-A2"));
        emit teachSpA2Clicked();
    });
    connect(m_b1Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-B1"));
        emit teachSpB1Clicked();
    });
    connect(m_b2Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-B2"));
        emit teachSpB2Clicked();
    });
    connect(m_c1Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-C1"));
        emit teachSpC1Clicked();
    });
    connect(m_c2Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-C2"));
        emit teachSpC2Clicked();
    });
    connect(m_k1Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-K1"));
        emit teachSpK1Clicked();
    });
    connect(m_k2Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-K2"));
        emit teachSpK2Clicked();
    });
    connect(m_n1Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-N1"));
        emit teachSpN1Clicked();
    });
    connect(m_n2Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-N2"));
        emit teachSpN2Clicked();
    });
    connect(m_n3Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-N3"));
        emit teachSpN3Clicked();
    });
    connect(m_n4Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-N4"));
        emit teachSpN4Clicked();
    });
    connect(m_n5Button, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("SP-N5"));
        emit teachSpN5Clicked();
    });
    connect(m_vcButton, &QPushButton::clicked, this, [this]() {
        markRecordPoint(QStringLiteral("VC"));
        emit teachVcRecordClicked();
    });
    connect(m_hcButton, &QPushButton::clicked, this, [this]() {
        markRecordPoint(QStringLiteral("HC"));
        emit teachHcRecordClicked();
    });
    connect(m_vhButton, &QPushButton::clicked, this, [this]() {
        markRecordPoint(QStringLiteral("VH"));
        emit teachVhRecordClicked();
    });
    connect(m_hhButton, &QPushButton::clicked, this, [this]() {
        markRecordPoint(QStringLiteral("HH"));
        emit teachHhRecordClicked();
    });
    connect(m_armUpRotateButton, &QPushButton::clicked, this, [this]() {
        advanceArmUpRotateStage();
        emit teachArmUpRotateClicked();
    });
    connect(m_armDownRotateButton, &QPushButton::clicked, this, [this]() {
        advanceArmDownRotateStage();
        emit teachArmDownRotateClicked();
    });
    connect(m_weightTeachButton, &QPushButton::clicked, this, [this]() {
        setLastTeachAction(QStringLiteral("WEIGHT_TEACH"));
        emit teachWeightPointClicked();
    });

    applyLanguage();
    refreshStatusPanel();
    updateButtonStates();
}

void TeachSpPage::applyLanguage()
{
    auto &lang = LanguageManager::instance();
    m_statusGroup->setTitle(lang.choose(zh(u8"示教状态"), QStringLiteral("Teach Status")));
    m_abcGroup->setTitle(lang.choose(zh(u8"SP 快捷点 A/B/C"), QStringLiteral("SP Quick Points A/B/C")));
    m_kGroup->setTitle(lang.choose(zh(u8"SP 快捷点 K"), QStringLiteral("SP Quick Points K")));
    m_nGroup->setTitle(lang.choose(zh(u8"SP 快捷点 N"), QStringLiteral("SP Quick Points N")));
    m_recordGroup->setTitle(lang.choose(zh(u8"示教记录点"), QStringLiteral("Teach Record Points")));
    m_rotateGroup->setTitle(lang.choose(zh(u8"手臂旋转示教"), QStringLiteral("Arm Rotate Teach")));
    m_weightTeachGroup->setTitle(lang.choose(zh(u8"称重点位示教"), QStringLiteral("Weight Point Teach")));

    m_a1Button->setText(QStringLiteral("SP-A1"));
    m_a2Button->setText(QStringLiteral("SP-A2"));
    m_b1Button->setText(QStringLiteral("SP-B1"));
    m_b2Button->setText(QStringLiteral("SP-B2"));
    m_c1Button->setText(QStringLiteral("SP-C1"));
    m_c2Button->setText(QStringLiteral("SP-C2"));
    m_k1Button->setText(QStringLiteral("SP-K1"));
    m_k2Button->setText(QStringLiteral("SP-K2"));
    m_n1Button->setText(QStringLiteral("SP-N1"));
    m_n2Button->setText(QStringLiteral("SP-N2"));
    m_n3Button->setText(QStringLiteral("SP-N3"));
    m_n4Button->setText(QStringLiteral("SP-N4"));
    m_n5Button->setText(QStringLiteral("SP-N5"));
    m_vcButton->setText(QStringLiteral("VC"));
    m_hcButton->setText(QStringLiteral("HC"));
    m_vhButton->setText(QStringLiteral("VH"));
    m_hhButton->setText(QStringLiteral("HH"));
    m_armUpRotateButton->setText(lang.choose(zh(u8"手臂上旋转"), QStringLiteral("Arm Up Rotate")));
    m_armDownRotateButton->setText(lang.choose(zh(u8"手臂下旋转"), QStringLiteral("Arm Down Rotate")));
    m_weightTeachButton->setText(lang.choose(zh(u8"Robot 称重点位示教"), QStringLiteral("Robot Weight Teach")));

    refreshStatusPanel();
}

void TeachSpPage::setState(const DeviceState &state)
{
    const bool wasConnected = m_state.connected;
    m_state = state;

    if (wasConnected && !m_state.connected) {
        resetTeachProgress();
    }

    refreshStatusPanel();
    updateButtonStates();
}

void TeachSpPage::refreshStatusPanel()
{
    auto &lang = LanguageManager::instance();

    const QString connectionText =
        m_state.connected
            ? lang.choose(zh(u8"连接状态：已连接 %1"), QStringLiteral("Connection: Connected %1")).arg(m_state.connectionName)
            : lang.choose(zh(u8"连接状态：未连接"), QStringLiteral("Connection: Disconnected"));
    const QString operationHintText =
        m_state.connected
            ? lang.choose(
                  zh(u8"操作提示：已连接，可以使用下方按钮执行 SP 示教。"),
                  QStringLiteral("Operation: Connected. You can use the buttons below for SP teach."))
            : lang.choose(
                  zh(u8"操作提示：当前未连接串口，下方示教按钮会被禁用。"),
                  QStringLiteral("Operation: Serial port is disconnected, so teach buttons below are disabled."));
    const QString lastActionText =
        lang.choose(zh(u8"最近动作：%1"), QStringLiteral("Last Action: %1")).arg(actionText(m_lastTeachActionKey));
    const QString armUpText =
        lang.choose(zh(u8"上旋转阶段：%1"), QStringLiteral("Arm Up Stage: %1")).arg(rotateStageText(m_armUpRotateStage));
    const QString armDownText =
        lang.choose(zh(u8"下旋转阶段：%1"), QStringLiteral("Arm Down Stage: %1")).arg(rotateStageText(m_armDownRotateStage));
    const QString recordText =
        lang.choose(zh(u8"记录点状态：%1"), QStringLiteral("Record Status: %1")).arg(recordSummaryText());
    const QString flowHint =
        lang.choose(zh(u8"流程提示：%1"), QStringLiteral("Flow Hint: %1")).arg(flowHintText());
    const QString weightHText =
        lang.choose(zh(u8"称重水平点位：%1"), QStringLiteral("Weight H Point: %1"))
            .arg(weightPointValue(QStringLiteral("robot_weight_h_encode")));
    const QString weightVText =
        lang.choose(zh(u8"称重垂直点位：%1"), QStringLiteral("Weight V Point: %1"))
            .arg(weightPointValue(QStringLiteral("robot_weight_v_encode")));
    // 主板新增 L1/L2/L3 三个称重点位，和 H/V 一起回显，方便现场确认示教结果。
    const QString weightL1Text =
        lang.choose(zh(u8"称重 L1 点位：%1"), QStringLiteral("Weight L1 Point: %1"))
            .arg(weightPointValue(QStringLiteral("robot_weight_l1_encode")));
    const QString weightL2Text =
        lang.choose(zh(u8"称重 L2 点位：%1"), QStringLiteral("Weight L2 Point: %1"))
            .arg(weightPointValue(QStringLiteral("robot_weight_l2_encode")));
    const QString weightL3Text =
        lang.choose(zh(u8"称重 L3 点位：%1"), QStringLiteral("Weight L3 Point: %1"))
            .arg(weightPointValue(QStringLiteral("robot_weight_l3_encode")));
    // R 点位对应主板新增的称重翻转/旋转电机示教保存值。
    const QString weightRText =
        lang.choose(zh(u8"称重翻转点位：%1"), QStringLiteral("Weight Rotation Point: %1"))
            .arg(weightPointValue(QStringLiteral("robot_weight_r_encode")));

    m_connectionValueLabel->setText(connectionText);
    m_operationHintLabel->setText(operationHintText);
    m_lastActionValueLabel->setText(lastActionText);
    m_armUpStageValueLabel->setText(armUpText);
    m_armDownStageValueLabel->setText(armDownText);
    m_recordSummaryValueLabel->setText(recordText);
    m_flowHintValueLabel->setText(flowHint);
    m_weightHValueLabel->setText(weightHText);
    m_weightVValueLabel->setText(weightVText);
    m_weightL1ValueLabel->setText(weightL1Text);
    m_weightL2ValueLabel->setText(weightL2Text);
    m_weightL3ValueLabel->setText(weightL3Text);
    m_weightRValueLabel->setText(weightRText);
}

void TeachSpPage::updateButtonStates()
{
    const bool enabled = m_state.connected;
    const bool weightEnabled = enabled && isWeightEquipment();
    const QList<QPushButton *> allButtons = {
        m_a1Button, m_a2Button, m_b1Button,
        m_vcButton, m_hcButton, m_vhButton, m_hhButton
    };

    for (QPushButton *button : allButtons) {
        if (button != nullptr) {
            button->setEnabled(enabled);
        }
    }

    if (m_weightTeachButton != nullptr) {
        m_weightTeachButton->setEnabled(weightEnabled);
    }
}

void TeachSpPage::resetTeachProgress()
{
    m_lastTeachActionKey.clear();
    m_armUpRotateStage = RotateStage::Standby;
    m_armDownRotateStage = RotateStage::Standby;
    m_vcRecorded = false;
    m_hcRecorded = false;
    m_vhRecorded = false;
    m_hhRecorded = false;
}

void TeachSpPage::setLastTeachAction(const QString &actionKey)
{
    m_lastTeachActionKey = actionKey;
    refreshStatusPanel();
}

void TeachSpPage::markRecordPoint(const QString &pointKey)
{
    if (pointKey == QStringLiteral("VC")) {
        m_vcRecorded = true;
    } else if (pointKey == QStringLiteral("HC")) {
        m_hcRecorded = true;
    } else if (pointKey == QStringLiteral("VH")) {
        m_vhRecorded = true;
    } else if (pointKey == QStringLiteral("HH")) {
        m_hhRecorded = true;
    }

    m_lastTeachActionKey = pointKey;
    refreshStatusPanel();
}

void TeachSpPage::advanceArmUpRotateStage()
{
    switch (m_armUpRotateStage) {
    case RotateStage::Standby:
        m_armUpRotateStage = RotateStage::Move;
        break;
    case RotateStage::Move:
        m_armUpRotateStage = RotateStage::Record;
        break;
    case RotateStage::Record:
        m_armUpRotateStage = RotateStage::Standby;
        break;
    }

    m_lastTeachActionKey = QStringLiteral("ARM_UP_ROTATE");
    refreshStatusPanel();
}

void TeachSpPage::advanceArmDownRotateStage()
{
    switch (m_armDownRotateStage) {
    case RotateStage::Standby:
        m_armDownRotateStage = RotateStage::Move;
        break;
    case RotateStage::Move:
        m_armDownRotateStage = RotateStage::Record;
        break;
    case RotateStage::Record:
        m_armDownRotateStage = RotateStage::Standby;
        break;
    }

    m_lastTeachActionKey = QStringLiteral("ARM_DOWN_ROTATE");
    refreshStatusPanel();
}

QString TeachSpPage::rotateStageText(RotateStage stage) const
{
    auto &lang = LanguageManager::instance();
    switch (stage) {
    case RotateStage::Standby:
        return lang.choose(zh(u8"待机"), QStringLiteral("Standby"));
    case RotateStage::Move:
        return lang.choose(zh(u8"移动"), QStringLiteral("Move"));
    case RotateStage::Record:
        return lang.choose(zh(u8"记录"), QStringLiteral("Record"));
    }
    return QStringLiteral("-");
}

QString TeachSpPage::actionText(const QString &actionKey) const
{
    auto &lang = LanguageManager::instance();
    if (actionKey.isEmpty()) {
        return lang.choose(zh(u8"暂无"), QStringLiteral("None"));
    }
    if (actionKey == QStringLiteral("ARM_UP_ROTATE")) {
        return lang.choose(zh(u8"手臂上旋转"), QStringLiteral("Arm Up Rotate"));
    }
    if (actionKey == QStringLiteral("ARM_DOWN_ROTATE")) {
        return lang.choose(zh(u8"手臂下旋转"), QStringLiteral("Arm Down Rotate"));
    }
    if (actionKey == QStringLiteral("WEIGHT_TEACH")) {
        return lang.choose(zh(u8"称重点位示教"), QStringLiteral("Weight Point Teach"));
    }
    return actionKey;
}

QString TeachSpPage::recordSummaryText() const
{
    auto &lang = LanguageManager::instance();
    QStringList states;
    const QString recorded = lang.choose(zh(u8"已记录"), QStringLiteral("Recorded"));
    const QString ready = lang.choose(zh(u8"未记录"), QStringLiteral("Ready"));
    states.append(QStringLiteral("VC=%1").arg(m_vcRecorded ? recorded : ready));
    states.append(QStringLiteral("HC=%1").arg(m_hcRecorded ? recorded : ready));
    states.append(QStringLiteral("VH=%1").arg(m_vhRecorded ? recorded : ready));
    states.append(QStringLiteral("HH=%1").arg(m_hhRecorded ? recorded : ready));
    states.append(teachCounterText());
    return states.join(QStringLiteral(" | "));
}

QString TeachSpPage::flowHintText() const
{
    auto &lang = LanguageManager::instance();
    if (!m_state.connected) {
        return lang.choose(
            zh(u8"请先连接串口，再执行快捷点位或记录动作。"),
            QStringLiteral("Connect the serial port before teaching points or recording."));
    }
    if (!isWeightEquipment()) {
        return lang.choose(
            zh(u8"当前机型不是称重机型，称重点位示教按钮会保持禁用。"),
            QStringLiteral("Current equipment type is not a weight model, so weight teach stays disabled."));
    }
    if (m_armUpRotateStage == RotateStage::Move || m_armDownRotateStage == RotateStage::Move) {
        return lang.choose(
            zh(u8"当前旋转示教处于移动阶段，确认位置后可再次点击进入记录阶段。"),
            QStringLiteral("Rotate teach is in Move stage. Click again after positioning to enter Record."));
    }
    if (m_armUpRotateStage == RotateStage::Record || m_armDownRotateStage == RotateStage::Record) {
        return lang.choose(
            zh(u8"当前旋转示教处于记录阶段，再点击一次可回到待机阶段。"),
            QStringLiteral("Rotate teach is in Record stage. Click once more to return to Standby."));
    }
    if (!m_vcRecorded || !m_hcRecorded || !m_vhRecorded || !m_hhRecorded) {
        return lang.choose(
            zh(u8"VC/HC/VH/HH 记录点尚未全部完成，可按实际流程逐个记录。"),
            QStringLiteral("VC/HC/VH/HH are not all recorded yet. Record them step by step."));
    }
    return lang.choose(
        zh(u8"基础示教流程已完成，可继续微调点位或执行称重点位示教。"),
        QStringLiteral("Basic teach loop is ready. You can fine-tune points or run weight teach."));
}

QString TeachSpPage::teachCounterText() const
{
    return QStringLiteral("TR=%1 | TW=%2 | ANG=%3 | STEP=%4")
        .arg(m_state.teachRobotCycleCount)
        .arg(m_state.teachWholeCycleCount)
        .arg(m_state.teachCurrentAngle)
        .arg(m_state.teachGlobalStep);
}

bool TeachSpPage::isWeightEquipment() const
{
    return m_state.configValues.value(QStringLiteral("type_of_equipment")) == QStringLiteral("13");
}

QString TeachSpPage::weightPointValue(const QString &key) const
{
    const QString value = m_state.configValues.value(key);
    return value.isEmpty() ? QStringLiteral("--") : value;
}
