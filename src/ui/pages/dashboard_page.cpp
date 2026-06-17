#include "ui/pages/dashboard_page.h"

#include <QFormLayout>
#include <QLabel>
#include <QTextEdit>
#include <QVBoxLayout>

#include "protocol/frame_codec.h"
#include "ui/language_manager.h"

DashboardPage::DashboardPage(QWidget *parent)
    : QWidget(parent)
{
    // 概览页用于集中展示连接状态、计数器、错误字和最近一帧摘要，
    // 适合作为上位机打开后的默认总览页。
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;

    m_connectionTitleLabel = new QLabel(this);
    m_countersTitleLabel = new QLabel(this);
    m_errorTitleLabel = new QLabel(this);
    m_summaryTitleLabel = new QLabel(this);
    m_metricsTitleLabel = new QLabel(this);
    m_lastFrameTitleLabel = new QLabel(this);
    m_connectionLabel = new QLabel(this);
    m_countersLabel = new QLabel(this);
    m_errorLabel = new QLabel(this);
    m_summaryLabel = new QLabel(this);
    m_metricsLabel = new QLabel(this);
    m_lastFrameEdit = new QTextEdit(this);
    m_lastFrameEdit->setReadOnly(true);
    m_metricsLabel->setWordWrap(true);

    form->addRow(m_connectionTitleLabel, m_connectionLabel);
    form->addRow(m_countersTitleLabel, m_countersLabel);
    form->addRow(m_errorTitleLabel, m_errorLabel);
    form->addRow(m_summaryTitleLabel, m_summaryLabel);
    form->addRow(m_metricsTitleLabel, m_metricsLabel);

    layout->addLayout(form);
    layout->addWidget(m_lastFrameTitleLabel);
    layout->addWidget(m_lastFrameEdit);

    applyLanguage();
}

void DashboardPage::applyLanguage()
{
    auto &lang = LanguageManager::instance();
    m_connectionTitleLabel->setText(lang.choose(QStringLiteral("连接状态"), QStringLiteral("Connection")));
    m_countersTitleLabel->setText(lang.choose(QStringLiteral("计数信息"), QStringLiteral("Counters")));
    m_errorTitleLabel->setText(lang.choose(QStringLiteral("错误码"), QStringLiteral("Errors")));
    m_summaryTitleLabel->setText(lang.choose(QStringLiteral("最近摘要"), QStringLiteral("Latest Summary")));
    m_metricsTitleLabel->setText(lang.choose(QStringLiteral("关键数值"), QStringLiteral("Key Metrics")));
    m_lastFrameTitleLabel->setText(lang.choose(QStringLiteral("最近原始帧"), QStringLiteral("Last Raw Frame")));
    refreshState();
}

void DashboardPage::setState(const DeviceState &state)
{
    m_state = state;
    refreshState();
}

void DashboardPage::refreshState()
{
    auto &lang = LanguageManager::instance();

    // 这里只挑最关键的少量信息做概览展示，详细内容放到 Debug 页查看。
    m_connectionLabel->setText(
        m_state.connected
            ? lang.choose(QStringLiteral("已连接: %1"), QStringLiteral("Connected: %1")).arg(m_state.connectionName)
            : lang.choose(QStringLiteral("未连接"), QStringLiteral("Disconnected")));

    m_countersLabel->setText(
        QStringLiteral("TX=%1, RX=%2, GlobalCounter=%3")
            .arg(m_state.framesSent)
            .arg(m_state.framesReceived)
            .arg(m_state.globalCounter));

    m_errorLabel->setText(
        QStringLiteral("Word1=0x%1, Word2=0x%2, Active=%3, Current=%4")
            .arg(m_state.errorWord1, 8, 16, QLatin1Char('0'))
            .arg(m_state.errorWord2, 8, 16, QLatin1Char('0'))
            .arg(m_state.activeErrorCodes.size())
            .arg(m_state.errorCurrentCode)
            .toUpper());

    m_summaryLabel->setText(m_state.lastFrameSummary);
    if (m_state.metrics.isEmpty()) {
        m_metricsLabel->setText(QStringLiteral("-"));
    } else {
        QStringList parts;
        for (int i = 0; i < m_state.metrics.size() && i < 6; ++i) {
            const auto &metric = m_state.metrics.at(i);
            parts.append(QStringLiteral("%1=%2").arg(metric.key, metric.value));
        }
        m_metricsLabel->setText(parts.join(QStringLiteral(" | ")));
    }
    m_lastFrameEdit->setPlainText(FrameCodec::toHex(m_state.lastRawFrame));
}
