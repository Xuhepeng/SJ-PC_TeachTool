#include "ui/pages/pio_page.h"

#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "ui/language_manager.h"

namespace
{
struct StatusSpec
{
    const char *key;
    const char *chinese;
    const char *english;
};

QString zh(const char *text)
{
    return QString::fromUtf8(text);
}

void addHighLowRow(
    QGridLayout *layout,
    int row,
    QLabel *titleLabel,
    QPushButton *highButton,
    QPushButton *lowButton)
{
    // 手动 PIO 控制统一是“一路信号 + HIGH/LOW 两个按钮”的结构。
    layout->addWidget(titleLabel, row, 0);
    layout->addWidget(highButton, row, 1);
    layout->addWidget(lowButton, row, 2);
}

void configureStatusGrid(QGridLayout *layout)
{
    layout->setColumnStretch(0, 1);
    layout->setColumnStretch(2, 1);
}
}

PioPage::PioPage(QWidget *parent)
    : QWidget(parent)
{
    // PIO 页保留原示教器手动高低电平控制，同时补一个更直观的实时状态面板。
    auto *pageLayout = new QVBoxLayout(this);
    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    pageLayout->addWidget(scrollArea);

    auto *contentWidget = new QWidget(scrollArea);
    auto *rootLayout = new QVBoxLayout(contentWidget);
    rootLayout->setSpacing(12);
    scrollArea->setWidget(contentWidget);

    m_descriptionLabel = new QLabel(contentWidget);
    m_descriptionLabel->setWordWrap(true);

    m_inputGroup = new QGroupBox(contentWidget);
    auto *inputLayout = new QGridLayout(m_inputGroup);

    m_manualModeLabel = new QLabel(this);
    m_podInPlaceLabel = new QLabel(this);
    m_readyLabel = new QLabel(this);
    m_manualHighButton = new QPushButton(m_inputGroup);
    m_manualLowButton = new QPushButton(m_inputGroup);
    m_podHighButton = new QPushButton(m_inputGroup);
    m_podLowButton = new QPushButton(m_inputGroup);
    m_readyHighButton = new QPushButton(m_inputGroup);
    m_readyLowButton = new QPushButton(m_inputGroup);

    addHighLowRow(inputLayout, 0, m_manualModeLabel, m_manualHighButton, m_manualLowButton);
    addHighLowRow(inputLayout, 1, m_podInPlaceLabel, m_podHighButton, m_podLowButton);
    addHighLowRow(inputLayout, 2, m_readyLabel, m_readyHighButton, m_readyLowButton);

    m_outputGroup = new QGroupBox(contentWidget);
    auto *outputLayout = new QGridLayout(m_outputGroup);

    m_so1Label = new QLabel(this);
    m_so2Label = new QLabel(this);
    m_unloadInProgressLabel = new QLabel(this);
    m_so1HighButton = new QPushButton(m_outputGroup);
    m_so1LowButton = new QPushButton(m_outputGroup);
    m_so2HighButton = new QPushButton(m_outputGroup);
    m_so2LowButton = new QPushButton(m_outputGroup);
    m_unloadHighButton = new QPushButton(m_outputGroup);
    m_unloadLowButton = new QPushButton(m_outputGroup);

    addHighLowRow(outputLayout, 0, m_so1Label, m_so1HighButton, m_so1LowButton);
    addHighLowRow(outputLayout, 1, m_so2Label, m_so2HighButton, m_so2LowButton);
    addHighLowRow(outputLayout, 2, m_unloadInProgressLabel, m_unloadHighButton, m_unloadLowButton);

    auto *manualLayout = new QGridLayout;
    manualLayout->addWidget(m_inputGroup, 0, 0);
    manualLayout->addWidget(m_outputGroup, 0, 1);
    manualLayout->setColumnStretch(0, 1);
    manualLayout->setColumnStretch(1, 1);

    m_statusOverviewGroup = new QGroupBox(contentWidget);
    auto *statusOverviewLayout = new QGridLayout(m_statusOverviewGroup);
    m_statusHintLabel = new QLabel(m_statusOverviewGroup);
    m_statusHintLabel->setWordWrap(true);
    m_e84ModeTitleLabel = new QLabel(m_statusOverviewGroup);
    m_e84ModeValueLabel = new QLabel(m_statusOverviewGroup);
    m_e84ModeValueLabel->setMinimumWidth(220);
    m_e84ModeValueLabel->setStyleSheet(QStringLiteral("font-weight: 600;"));
    statusOverviewLayout->addWidget(m_statusHintLabel, 0, 0, 1, 2);
    statusOverviewLayout->addWidget(m_e84ModeTitleLabel, 1, 0);
    statusOverviewLayout->addWidget(m_e84ModeValueLabel, 1, 1);

    auto createStatusGroup =
        [this, contentWidget](QGroupBox *&group, const QList<StatusSpec> &specs) {
            // 各状态组只是展示不同类别的 0x82 状态位，结构完全一致，所以统一封装创建。
            group = new QGroupBox(contentWidget);
            auto *layout = new QGridLayout(group);
            configureStatusGrid(layout);

            const int leftColumnCount = (specs.size() + 1) / 2;
            for (int index = 0; index < specs.size(); ++index) {
                const int column = index < leftColumnCount ? 0 : 1;
                const int row = column == 0 ? index : index - leftColumnCount;
                const auto &spec = specs.at(index);
                registerStatusItem(
                    layout,
                    row,
                    column,
                    QString::fromLatin1(spec.key),
                    zh(spec.chinese),
                    QString::fromLatin1(spec.english));
            }
        };

    createStatusGroup(
        m_statusOutputGroup,
        {
            {"PIO_O_Ready", u8"\u8f93\u51fa Ready", "Output Ready"},
            {"PIO_O_UnloadinProgress", u8"\u8f93\u51fa UnloadInProgress", "Output Unload In Progress"},
            {"PIO_O_PODinPlace", u8"\u8f93\u51fa PODInPlace", "Output POD In Place"},
            {"PIO_O_ManualMode", u8"\u8f93\u51fa ManualMode", "Output Manual Mode"},
            {"PIO_O_SpareOutput1", u8"\u8f93\u51fa SpareOutput1", "Output Spare 1"},
            {"PIO_O_SpareOutput2", u8"\u8f93\u51fa SpareOutput2", "Output Spare 2"},
        });

    createStatusGroup(
        m_statusInputGroup,
        {
            {"PIO_ReadytoLoad", u8"\u8f93\u5165 ReadyToLoad", "Ready To Load"},
            {"PIO_PortLock", u8"\u8f93\u5165 PortLock", "Port Lock"},
            {"PIO_ReadytoUnload", u8"\u8f93\u5165 ReadyToUnload", "Ready To Unload"},
            {"PIO_LoadUnload", u8"\u8f93\u5165 LoadUnload", "Load / Unload"},
            {"PIO_SpareInput1", u8"\u8f93\u5165 SpareInput1", "Spare Input 1"},
            {"PIO_SpareInput2", u8"\u8f93\u5165 SpareInput2", "Spare Input 2"},
        });

    createStatusGroup(
        m_processGroup,
        {
            {"SECS_Home_In_Pro", u8"SECS Home \u8fdb\u884c\u4e2d", "SECS Home In Process"},
            {"SECS_Load_In_Pro", u8"SECS Load \u8fdb\u884c\u4e2d", "SECS Load In Process"},
            {"SECS_Unload_In_Pro", u8"SECS Unload \u8fdb\u884c\u4e2d", "SECS Unload In Process"},
            {"PIO_Load_in_Process", u8"PIO Load \u8fdb\u884c\u4e2d", "PIO Load In Process"},
            {"PIO_Unload_in_Process", u8"PIO Unload \u8fdb\u884c\u4e2d", "PIO Unload In Process"},
        });

    createStatusGroup(
        m_interlockGroup,
        {
            {"Flag_HOME_Key_Ready", u8"HOME \u6309\u952e\u5c31\u7eea", "HOME Key Ready"},
            {"Flag_LOAD_Key_Ready", u8"LOAD \u6309\u952e\u5c31\u7eea", "LOAD Key Ready"},
            {"Flag_UNLOAD_Key_Ready", u8"UNLOAD \u6309\u952e\u5c31\u7eea", "UNLOAD Key Ready"},
            {"Flag_Interlock_Enabled", u8"\u8054\u9501\u4f7f\u80fd", "Interlock Enabled"},
            {"HOME_Switch_Enabled", u8"HOME \u5f00\u5173\u4f7f\u80fd", "HOME Switch Enabled"},
            {"LOAD_Switch_Enabled", u8"LOAD \u5f00\u5173\u4f7f\u80fd", "LOAD Switch Enabled"},
            {"UNLOAD_Switch_Enabled", u8"UNLOAD \u5f00\u5173\u4f7f\u80fd", "UNLOAD Switch Enabled"},
        });

    createStatusGroup(
        m_robotGroup,
        {
            {"Flag_ROBOT_LOAD_FINISH", u8"\u673a\u68b0\u624b Load \u5b8c\u6210", "Robot Load Finish"},
            {"Flag_ROBOT_UNLOAD_FINISH", u8"\u673a\u68b0\u624b Unload \u5b8c\u6210", "Robot Unload Finish"},
            {"Flag_ROBOT_HOME_FINISH", u8"\u673a\u68b0\u624b Home \u5b8c\u6210", "Robot Home Finish"},
            {"Flag_ROBOT_LOAD_READY", u8"\u673a\u68b0\u624b Load \u5c31\u7eea", "Robot Load Ready"},
            {"Flag_ROBOT_UNLOAD_READY", u8"\u673a\u68b0\u624b Unload \u5c31\u7eea", "Robot Unload Ready"},
            {"MappingWFlashRDY", u8"Mapping \u5199 Flash \u5c31\u7eea", "Mapping Write Flash Ready"},
        });

    createStatusGroup(
        m_eventGroup,
        {
            {"LPT_TAG_RF_EVENT", u8"Tag RF \u4e8b\u4ef6", "Tag RF Event"},
            {"MAPPING_EVENT", u8"Mapping \u4e8b\u4ef6", "Mapping Event"},
            {"CST_EVENT", u8"CST \u4e8b\u4ef6", "CST Event"},
            {"PIP_EVENT", u8"PIP \u4e8b\u4ef6", "PIP Event"},
            {"LimPosi_EVENT", u8"\u6b63\u9650\u4f4d\u4e8b\u4ef6", "Limit Positive Event"},
        });

    auto *statusGroupLayout = new QGridLayout;
    statusGroupLayout->addWidget(m_statusOutputGroup, 0, 0);
    statusGroupLayout->addWidget(m_statusInputGroup, 0, 1);
    statusGroupLayout->addWidget(m_processGroup, 1, 0);
    statusGroupLayout->addWidget(m_interlockGroup, 1, 1);
    statusGroupLayout->addWidget(m_robotGroup, 2, 0);
    statusGroupLayout->addWidget(m_eventGroup, 2, 1);
    statusGroupLayout->setColumnStretch(0, 1);
    statusGroupLayout->setColumnStretch(1, 1);

    rootLayout->addWidget(m_descriptionLabel);
    rootLayout->addLayout(manualLayout);
    rootLayout->addWidget(m_statusOverviewGroup);
    rootLayout->addLayout(statusGroupLayout);
    rootLayout->addStretch();

    connect(m_manualHighButton, &QPushButton::clicked, this, &PioPage::pioManualModeHighClicked);
    connect(m_manualLowButton, &QPushButton::clicked, this, &PioPage::pioManualModeLowClicked);
    connect(m_podHighButton, &QPushButton::clicked, this, &PioPage::pioPodInPlaceHighClicked);
    connect(m_podLowButton, &QPushButton::clicked, this, &PioPage::pioPodInPlaceLowClicked);
    connect(m_readyHighButton, &QPushButton::clicked, this, &PioPage::pioReadyHighClicked);
    connect(m_readyLowButton, &QPushButton::clicked, this, &PioPage::pioReadyLowClicked);
    connect(m_so1HighButton, &QPushButton::clicked, this, &PioPage::pioSO1HighClicked);
    connect(m_so1LowButton, &QPushButton::clicked, this, &PioPage::pioSO1LowClicked);
    connect(m_so2HighButton, &QPushButton::clicked, this, &PioPage::pioSO2HighClicked);
    connect(m_so2LowButton, &QPushButton::clicked, this, &PioPage::pioSO2LowClicked);
    connect(m_unloadHighButton, &QPushButton::clicked, this, &PioPage::pioUnloadInProgressHighClicked);
    connect(m_unloadLowButton, &QPushButton::clicked, this, &PioPage::pioUnloadInProgressLowClicked);

    applyLanguage();
}

void PioPage::setState(const DeviceState &state)
{
    m_state = state;
    refreshState();
}

void PioPage::applyLanguage()
{
    auto &lang = LanguageManager::instance();

    m_descriptionLabel->setText(lang.choose(
        zh(u8"\u4fdd\u7559\u539f\u793a\u6559\u5668 PIO \u624b\u52a8\u6307\u4ee4\uff0c\u5e76\u589e\u52a0\u5b9e\u65f6\u72b6\u6001\u533a\uff0c\u4fbf\u4e8e\u89c2\u5bdf RS232 \u63e1\u624b\u8fc7\u7a0b\u3002"),
        QStringLiteral("This page keeps the teach pendant manual PIO high/low commands and adds a categorized live status area so the RS232 handshake can be observed directly on the PC tool.")));
    m_inputGroup->setTitle(lang.choose(zh(u8"\u624b\u52a8\u8f93\u5165\u6a21\u62df"), QStringLiteral("Manual Input Simulation")));
    m_outputGroup->setTitle(lang.choose(zh(u8"\u624b\u52a8\u8f93\u51fa\u6a21\u62df"), QStringLiteral("Manual Output Simulation")));
    m_statusOverviewGroup->setTitle(lang.choose(zh(u8"PIO / E84 \u6982\u89c8"), QStringLiteral("PIO / E84 Overview")));
    m_statusOutputGroup->setTitle(lang.choose(zh(u8"PIO \u8f93\u51fa\u72b6\u6001"), QStringLiteral("PIO Output Status")));
    m_statusInputGroup->setTitle(lang.choose(zh(u8"PIO \u8f93\u5165\u72b6\u6001"), QStringLiteral("PIO Input Status")));
    m_processGroup->setTitle(lang.choose(zh(u8"SECS / PIO \u6d41\u7a0b\u72b6\u6001"), QStringLiteral("SECS / PIO Process Status")));
    m_interlockGroup->setTitle(lang.choose(zh(u8"\u6309\u952e / \u8054\u9501\u72b6\u6001"), QStringLiteral("Key / Interlock Status")));
    m_robotGroup->setTitle(lang.choose(zh(u8"\u673a\u68b0\u624b / Mapping \u72b6\u6001"), QStringLiteral("Robot / Mapping Status")));
    m_eventGroup->setTitle(lang.choose(zh(u8"\u4e8b\u4ef6\u6807\u5fd7"), QStringLiteral("Event Flags")));
    m_statusHintLabel->setText(lang.choose(
        zh(u8"\u4ee5\u4e0b\u4fe1\u53f7\u6765\u81ea\u8bbe\u5907\u5b9e\u65f6 0x82 \u72b6\u6001\u5e27\uff0c\u5bf9\u5e94\u539f\u793a\u6559\u5668\u91cc\u7684 PIO/E84 \u8c03\u8bd5\u663e\u793a\u3002"),
        QStringLiteral("These indicators come from the live 0x82 status frame and mirror the PIO/E84-related items shown on the original teach pendant.")));
    m_e84ModeTitleLabel->setText(lang.choose(zh(u8"E84 \u6a21\u5f0f"), QStringLiteral("E84 Mode")));
    m_manualModeLabel->setText(lang.choose(zh(u8"\u624b\u52a8\u6a21\u5f0f"), QStringLiteral("Manual Mode")));
    m_podInPlaceLabel->setText(lang.choose(zh(u8"POD \u5230\u4f4d"), QStringLiteral("POD In Place")));
    m_readyLabel->setText(lang.choose(QStringLiteral("Ready"), QStringLiteral("Ready")));
    m_so1Label->setText(QStringLiteral("S_O_1"));
    m_so2Label->setText(QStringLiteral("S_O_2"));
    m_unloadInProgressLabel->setText(lang.choose(zh(u8"\u4e0b\u6599\u8fdb\u884c\u4e2d"), QStringLiteral("Unload In Progress")));

    const QString highText = lang.choose(zh(u8"\u9ad8\u7535\u5e73"), QStringLiteral("HIGH"));
    const QString lowText = lang.choose(zh(u8"\u4f4e\u7535\u5e73"), QStringLiteral("LOW"));
    m_manualHighButton->setText(highText);
    m_manualLowButton->setText(lowText);
    m_podHighButton->setText(highText);
    m_podLowButton->setText(lowText);
    m_readyHighButton->setText(highText);
    m_readyLowButton->setText(lowText);
    m_so1HighButton->setText(highText);
    m_so1LowButton->setText(lowText);
    m_so2HighButton->setText(highText);
    m_so2LowButton->setText(lowText);
    m_unloadHighButton->setText(highText);
    m_unloadLowButton->setText(lowText);

    for (auto &indicator : m_statusIndicators) {
        indicator.nameLabel->setText(lang.choose(indicator.chinese, indicator.english));
    }

    refreshState();
}

void PioPage::registerStatusItem(
    QGridLayout *layout,
    int row,
    int column,
    const QString &key,
    const QString &chinese,
    const QString &english)
{
    // 每个状态项在界面里都是“名称 + 当前值”两列。
    const int baseColumn = column * 2;

    auto *nameLabel = new QLabel(this);
    auto *valueLabel = new QLabel(this);
    valueLabel->setAlignment(Qt::AlignCenter);
    valueLabel->setMinimumWidth(78);

    layout->addWidget(nameLabel, row, baseColumn);
    layout->addWidget(valueLabel, row, baseColumn + 1);

    m_statusIndicators.append(StatusIndicator{key, chinese, english, nameLabel, valueLabel});
}

bool PioPage::tryFindStatusValue(const QString &key, bool *value) const
{
    for (const auto &flag : m_state.statusFlags) {
        if (flag.key == key) {
            if (value != nullptr) {
                *value = flag.value;
            }
            return true;
        }
    }
    return false;
}

QString PioPage::resolveE84ModeText() const
{
    // 优先使用明确的 e84Mode 字段；如果协议暂时没单独带回，再尝试从指标/调试字符串里兜底。
    if (m_state.e84ModeKnown) {
        auto &lang = LanguageManager::instance();
        return m_state.e84Mode == 0
                   ? lang.choose(zh(u8"\u624b\u52a8"), QStringLiteral("Manual"))
                   : lang.choose(zh(u8"\u81ea\u52a8"), QStringLiteral("Auto"));
    }

    for (const auto &metric : m_state.metrics) {
        if (metric.key.contains(QStringLiteral("E84"), Qt::CaseInsensitive) ||
            metric.label.contains(QStringLiteral("E84"), Qt::CaseInsensitive)) {
            return metric.value;
        }
    }

    for (const auto &line : m_state.debugLines) {
        if (line.contains(QStringLiteral("E84"), Qt::CaseInsensitive)) {
            return line.trimmed();
        }
    }

    auto &lang = LanguageManager::instance();
    return lang.choose(zh(u8"\u5f53\u524d\u534f\u8bae\u672a\u5355\u72ec\u56de\u4f20"), QStringLiteral("Not currently returned by protocol"));
}

void PioPage::refreshState()
{
    // 所有 PIO / E84 指示灯都从最新 DeviceState 统一刷新，不单独缓存页面状态。
    auto &lang = LanguageManager::instance();
    m_e84ModeValueLabel->setText(resolveE84ModeText());

    const QString onText = lang.choose(zh(u8"\u5f00"), QStringLiteral("ON"));
    const QString offText = lang.choose(zh(u8"\u5173"), QStringLiteral("OFF"));
    const QString unknownText = lang.choose(zh(u8"\u672a\u83b7\u53d6"), QStringLiteral("N/A"));

    for (auto &indicator : m_statusIndicators) {
        bool value = false;
        if (!tryFindStatusValue(indicator.key, &value)) {
            indicator.valueLabel->setText(unknownText);
            indicator.valueLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #7F8C8D;"));
            continue;
        }

        indicator.valueLabel->setText(value ? onText : offText);
        indicator.valueLabel->setStyleSheet(
            value
                ? QStringLiteral("font-weight: 700; color: #1E8449;")
                : QStringLiteral("font-weight: 700; color: #C0392B;"));
    }
}
