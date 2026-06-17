#include "ui/pages/mapping_page.h"

#include <QAbstractItemView>
#include <QColor>
#include <QBrush>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "ui/language_manager.h"

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}

bool statusFlagValue(const DeviceState &state, const QString &key)
{
    for (const auto &flag : state.statusFlags) {
        if (flag.key == key) {
            return flag.value;
        }
    }
    return false;
}

QColor mappingStatusColor(int status)
{
    // Mapping 结果颜色与状态一一对应，方便快速扫表查看异常槽位。
    switch (status) {
    case 1:
        return QColor(QStringLiteral("#14c784"));
    case 2:
        return QColor(QStringLiteral("#2aa8ff"));
    case 3:
        return QColor(QStringLiteral("#f1c84b"));
    case 4:
        return QColor(QStringLiteral("#ff5a5f"));
    case 0:
    default:
        return QColor(QStringLiteral("#6f7f8f"));
    }
}

QString mappingPayloadPreview(const QByteArray &payload)
{
    // 页面只展示前 32 字节预览，既能看回包是否来了，也避免标签过长。
    if (payload.isEmpty()) {
        return QStringLiteral("-");
    }

    QString preview = QString::fromLatin1(payload.left(32).toHex(' ').toUpper());
    if (payload.size() > 32) {
        preview.append(QStringLiteral(" ..."));
    }
    return preview;
}
}

MappingPage::MappingPage(QWidget *parent)
    : QWidget(parent)
{
    // Mapping 页分成“控制区”和“结果区”两部分：
    // 上半部分负责发命令，下半部分负责展示 0x83 的结果表。
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(12);

    m_controlGroup = new QGroupBox(this);
    auto *controlLayout = new QGridLayout(m_controlGroup);
    m_mappingEnableButton = new QPushButton(m_controlGroup);
    m_mappingStartButton = new QPushButton(m_controlGroup);
    m_readMappingResultButton = new QPushButton(m_controlGroup);
    m_summaryLabel = new QLabel(m_controlGroup);
    m_summaryLabel->setWordWrap(true);
    m_payloadLabel = new QLabel(m_controlGroup);
    m_payloadLabel->setWordWrap(true);
    controlLayout->addWidget(m_mappingEnableButton, 0, 0);
    controlLayout->addWidget(m_mappingStartButton, 0, 1);
    controlLayout->addWidget(m_readMappingResultButton, 0, 2);
    controlLayout->addWidget(m_summaryLabel, 1, 0, 1, 3);
    controlLayout->addWidget(m_payloadLabel, 2, 0, 1, 3);

    // 当前主板 SJTC-SM-Main_V3.3-P 没有 0x31 Mapping Enable 分支，
    // 只保留 0x32 开始 Mapping 和 0x83 读取结果。
    m_mappingEnableButton->setEnabled(false);
    m_mappingEnableButton->setVisible(false);

    m_resultGroup = new QGroupBox(this);
    auto *resultLayout = new QVBoxLayout(m_resultGroup);
    m_hintLabel = new QLabel(m_resultGroup);
    m_hintLabel->setWordWrap(true);
    m_slotTable = new QTableWidget(25, 4, m_resultGroup);
    m_slotTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_slotTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_slotTable->verticalHeader()->setVisible(false);
    m_slotTable->horizontalHeader()->setStretchLastSection(true);
    m_slotTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_slotTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_slotTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_slotTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    resultLayout->addWidget(m_hintLabel);
    resultLayout->addWidget(m_slotTable);

    rootLayout->addWidget(m_controlGroup);
    rootLayout->addWidget(m_resultGroup, 1);

    connect(m_mappingEnableButton, &QPushButton::clicked, this, &MappingPage::mappingEnableClicked);
    connect(m_mappingStartButton, &QPushButton::clicked, this, &MappingPage::mappingStartClicked);
    connect(m_readMappingResultButton, &QPushButton::clicked, this, &MappingPage::requestMappingResultClicked);

    applyLanguage();
    updateSlotTable(QList<QString>(), QList<int>());
    updateSummary(DeviceState());
}

void MappingPage::applyLanguage()
{
    auto &lang = LanguageManager::instance();
    if (m_controlGroup != nullptr) {
        m_controlGroup->setTitle(lang.choose(zh(u8"Mapping \u63a7\u5236"), QStringLiteral("Mapping Control")));
    }
    if (m_resultGroup != nullptr) {
        m_resultGroup->setTitle(lang.choose(zh(u8"Mapping \u7ed3\u679c"), QStringLiteral("Mapping Result")));
    }

    m_mappingEnableButton->setText(lang.choose(zh(u8"\u5141\u8bb8 Mapping"), QStringLiteral("Mapping Enable")));
    m_mappingStartButton->setText(lang.choose(zh(u8"\u5f00\u59cb Mapping"), QStringLiteral("Mapping Start")));
    m_readMappingResultButton->setText(lang.choose(zh(u8"\u8bfb\u53d6 Mapping \u7ed3\u679c"), QStringLiteral("Read Mapping Result")));
    m_hintLabel->setText(
        lang.choose(
            zh(u8"\u70b9\u51fb\u201c\u5f00\u59cb Mapping\u201d\u540e\uff0c\u7a0b\u5e8f\u4f1a\u81ea\u52a8\u5ef6\u65f6\u8bfb\u53d6\u4e00\u6b21\u7ed3\u679c\uff0c\u4e5f\u53ef\u624b\u52a8\u70b9\u51fb\u201c\u8bfb\u53d6 Mapping \u7ed3\u679c\u201d\u3002Raw \u5217\u663e\u793a 0x83 \u6bcf\u69fd\u539f\u59cb\u56de\u4f20\u503c\uff0cCode/Status \u5217\u89e3\u6790\u4e3a\uff1a0=\u672a\u77e5\uff0c1=\u6709\u7247\uff0c2=\u7a7a\uff0c3=\u5f02\u5e38/\u53e0\u7247\uff0c4=\u4ea4\u53c9\u69fd\u4f4d\u3002"),
            QStringLiteral("Click Mapping Start and the app will read the result once after a delay. You can also click Read Mapping Result manually. Raw shows the original per-slot 0x83 value. Code/Status decode it as: 0=Unknown, 1=Wafer present, 2=Empty, 3=Abnormal/stacked, 4=Cross slotted.")));

    QStringList headers;
    headers << lang.choose(zh(u8"\u69fd\u4f4d"), QStringLiteral("Slot"));
    headers << lang.choose(zh(u8"\u539f\u59cb\u503c"), QStringLiteral("Raw"));
    headers << lang.choose(zh(u8"\u72b6\u6001\u7801"), QStringLiteral("Code"));
    headers << lang.choose(zh(u8"\u72b6\u6001"), QStringLiteral("Status"));
    m_slotTable->setHorizontalHeaderLabels(headers);

    updateSlotTable(m_lastMappingRawValues, m_lastMappingSlots);
}

void MappingPage::setState(const DeviceState &state)
{
    // 只有 Mapping payload 变化时才重绘表格，避免频繁刷新造成闪烁。
    if (m_lastMappingPayload != state.lastMappingPayload) {
        m_lastMappingPayload = state.lastMappingPayload;
        m_lastMappingRawValues = state.mappingSlotRawValues;
        m_lastMappingSlots = state.mappingSlotStatuses;
        updateSlotTable(state.mappingSlotRawValues, state.mappingSlotStatuses);
    }
    updateSummary(state);
}

QString MappingPage::statusText(int status)
{
    switch (status) {
    case 1:
        return QStringLiteral("Wafer");
    case 2:
        return QStringLiteral("Empty");
    case 3:
        return QStringLiteral("Abnormal");
    case 4:
        return QStringLiteral("Cross");
    case 0:
    default:
        return QStringLiteral("Unknown");
    }
}

QString MappingPage::statusDescription(int status)
{
    switch (status) {
    case 1:
        return zh(u8"\u6709\u7247");
    case 2:
        return zh(u8"\u7a7a");
    case 3:
        return zh(u8"\u5f02\u5e38/\u53e0\u7247");
    case 4:
        return zh(u8"\u4ea4\u53c9\u69fd\u4f4d");
    case 0:
    default:
        return zh(u8"\u672a\u77e5");
    }
}

void MappingPage::updateSlotTable(const QList<QString> &rawValues, const QList<int> &slotStatuses)
{
    // 一行对应一个槽位，Raw 列保留主板原始回传值，Code/Status 是解析后的语义。
    for (int row = 0; row < 25; ++row) {
        const bool hasResult = row < slotStatuses.size();
        const int status = hasResult ? slotStatuses.at(row) : -1;
        const QString rawText = row < rawValues.size() ? rawValues.at(row) : QStringLiteral("--");
        auto *slotItem = new QTableWidgetItem(QStringLiteral("Wafer %1").arg(row + 1));
        auto *rawItem = new QTableWidgetItem(rawText);
        auto *codeItem = new QTableWidgetItem(hasResult ? QString::number(status) : QStringLiteral("--"));
        auto *statusItem = new QTableWidgetItem(
            hasResult
                ? QStringLiteral("%1 / %2").arg(statusText(status), statusDescription(status))
                : QStringLiteral("No result / %1").arg(zh(u8"\u672a\u6536\u5230 Mapping \u7ed3\u679c")));

        const QColor color = mappingStatusColor(status);
        slotItem->setBackground(QBrush(color.darker(180)));
        rawItem->setBackground(QBrush(color.darker(150)));
        codeItem->setBackground(QBrush(color));
        statusItem->setBackground(QBrush(color.darker(160)));

        slotItem->setForeground(QBrush(QColor(Qt::white)));
        rawItem->setForeground(QBrush(QColor(Qt::white)));
        codeItem->setForeground(QBrush(QColor(Qt::white)));
        statusItem->setForeground(QBrush(QColor(Qt::white)));

        m_slotTable->setItem(row, 0, slotItem);
        m_slotTable->setItem(row, 1, rawItem);
        m_slotTable->setItem(row, 2, codeItem);
        m_slotTable->setItem(row, 3, statusItem);
    }
}

void MappingPage::updateSummary(const DeviceState &state)
{
    // 汇总栏把 Mapping 使能、事件位、回包长度和统计结果集中展示。
    int waferCount = 0;
    int emptyCount = 0;
    int abnormalCount = 0;
    int crossCount = 0;
    for (const int status : state.mappingSlotStatuses) {
        if (status == 1) {
            ++waferCount;
        } else if (status == 2) {
            ++emptyCount;
        } else if (status == 3) {
            ++abnormalCount;
        } else if (status == 4) {
            ++crossCount;
        }
    }

    m_summaryLabel->setText(
        QStringLiteral("Enable=%1 | WriteFlashReady=%2 | Event=%3 | PayloadLen=%4 | Wafer=%5 | Empty=%6 | Abnormal=%7 | Cross=%8")
            .arg(statusFlagValue(state, QStringLiteral("Flag_Mapping_ENABLE")) ? QStringLiteral("ON") : QStringLiteral("OFF"))
            .arg(statusFlagValue(state, QStringLiteral("MappingWFlashRDY")) ? QStringLiteral("ON") : QStringLiteral("OFF"))
            .arg(statusFlagValue(state, QStringLiteral("MAPPING_EVENT")) ? QStringLiteral("ON") : QStringLiteral("OFF"))
            .arg(state.lastMappingPayload.size())
            .arg(waferCount)
            .arg(emptyCount)
            .arg(abnormalCount)
            .arg(crossCount));

    if (state.lastMappingPayload.isEmpty()) {
        m_payloadLabel->setText(zh(u8"\u5c1a\u672a\u6536\u5230 0x83 Mapping \u7ed3\u679c\u5e27\uff0c\u8868\u683c\u4e2d\u7684\u201c\u672a\u6536\u5230\u7ed3\u679c\u201d\u4e0d\u4ee3\u8868\u8bbe\u5907\u5224\u65ad\u4e3a\u672a\u77e5\u3002"));
    } else {
        m_payloadLabel->setText(
            QStringLiteral("Mapping Payload: %1").arg(mappingPayloadPreview(state.lastMappingPayload)));
    }
}
