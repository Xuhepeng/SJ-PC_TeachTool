#include "ui/pages/debug_page.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollBar>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QVBoxLayout>

#include "protocol/frame_codec.h"
#include "ui/language_manager.h"

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}

QString formatIndexedBytes(const QByteArray &bytes)
{
    // 调试页里除了纯 HEX，也保留按偏移量分行的展示方式，
    // 便于和协议文档里的字段偏移直接对照。
    if (bytes.isEmpty()) {
        return QStringLiteral("-");
    }

    QStringList lines;
    for (int offset = 0; offset < bytes.size(); offset += 16) {
        QStringList chunk;
        const int lineEnd = qMin(offset + 16, bytes.size());
        for (int index = offset; index < lineEnd; ++index) {
            chunk.append(QStringLiteral("%1").arg(static_cast<quint8>(bytes.at(index)), 2, 16, QLatin1Char('0')).toUpper());
        }
        lines.append(QStringLiteral("[%1] %2")
                         .arg(offset, 3, 10, QLatin1Char('0'))
                         .arg(chunk.join(' ')));
    }

    return lines.join('\n');
}

QString formatCodeList(const QList<int> &codes)
{
    if (codes.isEmpty()) {
        return QStringLiteral("-");
    }

    QStringList parts;
    for (const int code : codes) {
        parts.append(QString::number(code));
    }
    return parts.join(QStringLiteral(", "));
}
}

DebugPage::DebugPage(QWidget *parent)
    : QWidget(parent)
{
    // 调试页左边放解析后的状态/指标，右边放串口日志、错误解码和原始载荷。
    auto *rootLayout = new QVBoxLayout(this);
    auto *buttonLayout = new QHBoxLayout;

    m_statusButton = new QPushButton(this);
    m_stringButton = new QPushButton(this);
    m_errorButton = new QPushButton(this);

    buttonLayout->addWidget(m_statusButton);
    buttonLayout->addWidget(m_stringButton);
    buttonLayout->addWidget(m_errorButton);
    buttonLayout->addStretch();

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setWordWrap(true);

    m_statusSectionLabel = new QLabel(this);
    m_metricsSectionLabel = new QLabel(this);

    m_statusTable = new QTableWidget(this);
    m_statusTable->setColumnCount(2);
    m_statusTable->horizontalHeader()->setStretchLastSection(false);
    m_statusTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_statusTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_statusTable->verticalHeader()->setVisible(false);
    m_statusTable->setAlternatingRowColors(true);
    m_statusTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_statusTable->setSelectionMode(QAbstractItemView::NoSelection);

    m_metricsTable = new QTableWidget(this);
    m_metricsTable->setColumnCount(2);
    m_metricsTable->horizontalHeader()->setStretchLastSection(false);
    m_metricsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_metricsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_metricsTable->verticalHeader()->setVisible(false);
    m_metricsTable->setAlternatingRowColors(true);
    m_metricsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_metricsTable->setSelectionMode(QAbstractItemView::NoSelection);

    m_serialTraceEdit = new QTextEdit(this);
    m_serialTraceEdit->setReadOnly(true);
    m_errorDecodeEdit = new QTextEdit(this);
    m_errorDecodeEdit->setReadOnly(true);
    m_debugStringsEdit = new QTextEdit(this);
    m_debugStringsEdit->setReadOnly(true);
    m_payloadInspectorEdit = new QTextEdit(this);
    m_payloadInspectorEdit->setReadOnly(true);
    m_clearTraceButton = new QPushButton(this);
    m_autoScrollCheck = new QCheckBox(this);
    m_lockScrollCheck = new QCheckBox(this);
    m_autoScrollCheck->setChecked(true);

    auto *statusPanel = new QWidget(this);
    auto *statusLayout = new QVBoxLayout(statusPanel);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->addWidget(m_statusSectionLabel);
    statusLayout->addWidget(m_summaryLabel);
    statusLayout->addWidget(m_statusTable, 1);
    statusLayout->addWidget(m_metricsSectionLabel);
    statusLayout->addWidget(m_metricsTable, 1);

    auto *traceTab = new QWidget(this);
    auto *traceLayout = new QVBoxLayout(traceTab);
    traceLayout->setContentsMargins(0, 0, 0, 0);
    auto *traceToolbar = new QHBoxLayout;
    traceToolbar->addWidget(m_clearTraceButton);
    traceToolbar->addWidget(m_autoScrollCheck);
    traceToolbar->addWidget(m_lockScrollCheck);
    traceToolbar->addStretch();
    traceLayout->addLayout(traceToolbar);
    traceLayout->addWidget(m_serialTraceEdit, 1);

    m_textTabs = new QTabWidget(this);
    m_textTabs->addTab(traceTab, QString());
    m_textTabs->addTab(m_errorDecodeEdit, QString());
    m_textTabs->addTab(m_debugStringsEdit, QString());
    m_textTabs->addTab(m_payloadInspectorEdit, QString());

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(statusPanel);
    splitter->addWidget(m_textTabs);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);

    rootLayout->addLayout(buttonLayout);
    rootLayout->addWidget(splitter);

    connect(m_statusButton, &QPushButton::clicked, this, &DebugPage::requestStatusClicked);
    connect(m_stringButton, &QPushButton::clicked, this, &DebugPage::requestDebugStringsClicked);
    connect(m_errorButton, &QPushButton::clicked, this, &DebugPage::requestGlobalErrorsClicked);
    connect(m_clearTraceButton, &QPushButton::clicked, this, [this]() {
        m_state.serialTraceLines.clear();
        refreshSerialTrace();
        emit clearSerialTraceClicked();
    });

    applyLanguage();
}

void DebugPage::applyLanguage()
{
    auto &lang = LanguageManager::instance();

    m_statusButton->setText(lang.choose(zh(u8"\u8bf7\u6c42\u72b6\u6001"), QStringLiteral("Request Status")));
    m_stringButton->setText(lang.choose(zh(u8"\u8bf7\u6c42\u8c03\u8bd5\u5b57\u7b26\u4e32"), QStringLiteral("Request Debug Strings")));
    m_errorButton->setText(lang.choose(zh(u8"\u8bf7\u6c42\u5168\u5c40\u9519\u8bef"), QStringLiteral("Request Error Words")));
    m_clearTraceButton->setText(lang.choose(zh(u8"\u6e05\u7a7a\u65e5\u5fd7"), QStringLiteral("Clear Log")));
    m_autoScrollCheck->setText(lang.choose(zh(u8"\u81ea\u52a8\u6eda\u52a8"), QStringLiteral("Auto Scroll")));
    m_lockScrollCheck->setText(lang.choose(zh(u8"\u9501\u5b9a\u6eda\u52a8"), QStringLiteral("Lock Scroll")));
    m_statusSectionLabel->setText(lang.choose(zh(u8"\u89e3\u6790\u72b6\u6001"), QStringLiteral("Parsed Device Status")));
    m_metricsSectionLabel->setText(lang.choose(zh(u8"\u89e3\u6790\u6307\u6807"), QStringLiteral("Parsed Metrics")));
    m_statusTable->setHorizontalHeaderLabels({
        lang.choose(zh(u8"\u4fe1\u53f7"), QStringLiteral("Signal")),
        lang.choose(zh(u8"\u503c"), QStringLiteral("Value"))
    });
    m_metricsTable->setHorizontalHeaderLabels({
        lang.choose(zh(u8"\u6307\u6807"), QStringLiteral("Metric")),
        lang.choose(zh(u8"\u503c"), QStringLiteral("Value"))
    });
    m_textTabs->setTabText(0, lang.choose(zh(u8"\u4e32\u53e3\u6536\u53d1\u8bb0\u5f55"), QStringLiteral("Serial Trace")));
    m_textTabs->setTabText(1, lang.choose(zh(u8"\u9519\u8bef\u89e3\u6790"), QStringLiteral("Error Decode")));
    m_textTabs->setTabText(2, lang.choose(zh(u8"\u8c03\u8bd5\u5b57\u7b26\u4e32"), QStringLiteral("Debug Strings")));
    m_textTabs->setTabText(3, lang.choose(zh(u8"\u63a5\u6536\u6570\u636e"), QStringLiteral("Received Data")));
    refreshState();
}

void DebugPage::setState(const DeviceState &state)
{
    m_state = state;
    refreshState();
}

void DebugPage::refreshState()
{
    auto &lang = LanguageManager::instance();

    // 顶部摘要把最近一次回包解析结果和关键错误字放在一起，便于快速定位问题。
    m_summaryLabel->setText(
        lang.choose(
            zh(u8"\u5168\u5c40\u8ba1\u6570: %1 | Flash\u5199\u5165\u72b6\u6001: %2 | \u9519\u8bef1: 0x%3 | \u9519\u8bef2: 0x%4 | \u6700\u8fd1\u4e8b\u4ef6: %5"),
            QStringLiteral("GlobalCounter: %1 | FlashWriteStatus: %2 | Error1: 0x%3 | Error2: 0x%4 | Last: %5"))
            .arg(m_state.globalCounter)
            .arg(m_state.flashWriteStatus)
            .arg(m_state.errorWord1, 8, 16, QLatin1Char('0'))
            .arg(m_state.errorWord2, 8, 16, QLatin1Char('0'))
            .arg(m_state.lastFrameSummary)
            .toUpper());

    m_statusTable->setRowCount(m_state.statusFlags.size());
    // statusFlags 是 0x82 状态帧里的布尔量解析结果。
    for (int row = 0; row < m_state.statusFlags.size(); ++row) {
        const auto &flag = m_state.statusFlags.at(row);

        auto *nameItem = new QTableWidgetItem(QStringLiteral("%1 (%2)").arg(flag.label, flag.key));
        auto *valueItem = new QTableWidgetItem(flag.value
                                                   ? lang.choose(zh(u8"\u5f00"), QStringLiteral("ON"))
                                                   : lang.choose(zh(u8"\u5173"), QStringLiteral("OFF")));
        valueItem->setTextAlignment(Qt::AlignCenter);

        m_statusTable->setItem(row, 0, nameItem);
        m_statusTable->setItem(row, 1, valueItem);
    }

    m_metricsTable->setRowCount(m_state.metrics.size());
    // metrics 是 0x82 状态帧里的数值型字段解析结果。
    for (int row = 0; row < m_state.metrics.size(); ++row) {
        const auto &metric = m_state.metrics.at(row);

        auto *nameItem = new QTableWidgetItem(QStringLiteral("%1 (%2)").arg(metric.label, metric.key));
        auto *valueItem = new QTableWidgetItem(metric.value);
        valueItem->setTextAlignment(Qt::AlignCenter);

        m_metricsTable->setItem(row, 0, nameItem);
        m_metricsTable->setItem(row, 1, valueItem);
    }

    const QString errorText = lang.choose(
        zh(u8"\u5f53\u524d\u7f6e\u4f4d\u9519\u8bef\u7801:\n%1\n\n\u7d2f\u8ba1\u9519\u8bef\u6570:\n%2\n\n\u4e0a\u4e00\u5468\u671f\u9519\u8bef\u6570:\n%3\n\n\u5f53\u524d\u5468\u671f\u9519\u8bef\u6570:\n%4\n\n\u4e0a\u4e00\u9519\u8bef\u53f7:\n%5\n\n\u5f53\u524d\u9519\u8bef\u53f7:\n%6\n\n\u5386\u53f2\u9519\u8bef\u5217\u8868:\n%7"),
        QStringLiteral("Active Error Codes:\n%1\n\nTotal Error Count:\n%2\n\nLast Cycle Error Count:\n%3\n\nCurrent Cycle Error Count:\n%4\n\nLast Error Code:\n%5\n\nCurrent Error Code:\n%6\n\nHistory Error Codes:\n%7"))
            .arg(formatCodeList(m_state.activeErrorCodes))
            .arg(m_state.errorTotalCount)
            .arg(m_state.errorLastCycleCount)
            .arg(m_state.errorCurrentCycleCount)
            .arg(m_state.errorLastCode)
            .arg(m_state.errorCurrentCode)
            .arg(formatCodeList(m_state.historyErrorCodes));

    refreshSerialTrace();
    m_errorDecodeEdit->setPlainText(errorText);
    m_debugStringsEdit->setPlainText(m_state.debugLines.join('\n'));
    m_payloadInspectorEdit->setPlainText(
        lang.choose(
            zh(u8"\u6700\u8fd1\u72b6\u6001\u8f7d\u8377:\n%1\n\n\u6700\u8fd1 Mapping \u8f7d\u8377:\n%2\n\n\u6700\u8fd1\u5168\u5c40\u9519\u8bef\u8f7d\u8377:\n%3\n\n\u6700\u8fd1\u539f\u59cb\u5e27:\n%4"),
            QStringLiteral("Last Status Payload:\n%1\n\nLast Mapping Payload:\n%2\n\nLast Global Error Payload:\n%3\n\nLast Raw Frame:\n%4"))
            .arg(formatIndexedBytes(m_state.lastStatusPayload))
            .arg(formatIndexedBytes(m_state.lastMappingPayload))
            .arg(formatIndexedBytes(m_state.lastGlobalErrorPayload))
            .arg(FrameCodec::toHex(m_state.lastRawFrame)));
}

void DebugPage::refreshSerialTrace()
{
    // 串口日志支持自动滚动和锁定滚动，方便一边观察新日志一边回看旧日志。
    const QString traceText = m_state.serialTraceLines.join('\n');
    if (m_serialTraceEdit->toPlainText() == traceText) {
        return;
    }

    QScrollBar *scrollBar = m_serialTraceEdit->verticalScrollBar();
    const int previousValue = scrollBar ? scrollBar->value() : 0;
    const bool lockScroll = m_lockScrollCheck && m_lockScrollCheck->isChecked();
    const bool autoScroll = m_autoScrollCheck && m_autoScrollCheck->isChecked();

    m_serialTraceEdit->setPlainText(traceText);

    if (!scrollBar) {
        return;
    }

    if (lockScroll) {
        scrollBar->setValue(previousValue);
        return;
    }

    if (autoScroll) {
        scrollBar->setValue(scrollBar->maximum());
        return;
    }

    scrollBar->setValue(previousValue);
}
